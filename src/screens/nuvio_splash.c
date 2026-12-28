#include "screens/nuvio_splash.h"
#include "ui/gfx.h"
#include "ui/gl.h"
#include "stb_image.h"
#include <math.h>
#include <stdio.h>

/* Full-screen single-quad GLES2 / GL2.1 shader matching origin_nuvio_blood_splash_v1_hq_final.mp4.
   IMPORTANT (LG 32LK628BPTF / Mali-470 MP GLES2):
   mediump float is IEEE binary16 (max 65504.0). Do NOT use raw pixel coordinates (-960..960)
   or large Gaussian divisors (108000.0+) in the fragment shader — they overflow to +inf in FP16
   and saturate exp(-x/+inf) to 1.0 across the whole screen (solid blue wash).
   All coordinates here are normalized by 540.0 (p in [-1.78..1.78] x [-1.0..1.0]), and every
   exponent argument is clamped to <= 18.0. */

static GLuint gProg, gIconTex;
static int gTried, gOk, gIconTried, gIconOk, gIconW, gIconH;
static GLint aPosLoc;
static GLint uIconParams, uTimeParams, uRot, uOrb1, uOrb2, uLead, uTexLoc, uFadeLoc;

static const char *VS =
  "attribute vec2 aPos;\n"
  "varying vec2 vP;\n"
  "void main() {\n"
  "  vP = vec2(aPos.x * 1.777778, -aPos.y);\n" /* 960/540 = 1.777778; y<0 is top */
  "  gl_Position = vec4(aPos, 0.0, 1.0);\n"
  "}\n";

static const char *FS =
  "varying vec2 vP;\n"
  "uniform sampler2D uTex;\n"
  "uniform vec4 uIconParams;\n" /* x=scale, y=hasTex, z=masterFade, w=auraAmp */
  "uniform vec4 uTimeParams;\n" /* x=revPos, y=sheenPos, z=sheenOn, w=twinkleOn */
  "uniform vec4 uRot;\n"        /* x=sinY, y=cosY, z=sinP, w=cosP */
  "uniform vec4 uOrb1;\n"       /* x=orb1x, y=orb1y, z=t, w=framePhase */
  "uniform vec4 uOrb2;\n"       /* x=orb2x, y=orb2y, z=leadOn, w=outScale */
  "uniform vec4 uLead;\n"       /* x=leadX, y=leadY, z=halfNorm, w=halfBoundNorm */
  "uniform float uFade;\n"
  "float clamp01(float x) { return clamp(x, 0.0, 1.0); }\n"
  "float ease_io(float x) { float t = clamp01(x); return t * t * (3.0 - 2.0 * t); }\n"
  "float gauss(float dist2, float invVar) { return exp(-min(dist2 * invVar, 18.0)); }\n"
  "float dither(vec2 p, float f) {\n"
  "  float a = fract(p.x * 17.13 + p.y * 29.71 + f);\n"
  "  return fract(52.98 * a) - 0.5;\n"
  "}\n"
  "void main() {\n"
  "  vec2 p = vP;\n"
  "  float pxn = p.x * 0.5625;\n" /* 540/960 = 0.5625 */
  "  float auraAmp = uIconParams.w;\n"
  "  float vig = clamp01(1.0 - 0.30 * (pxn * pxn + p.y * p.y));\n"
  "  vec3 col = vec3(0.04706, 0.04314, 0.07451) * vig;\n" /* #0c0b13 */
  "  vec2 d1 = p - uOrb1.xy;\n"
  "  vec2 d2 = p - uOrb2.xy;\n"
  "  /* 540^2 / {108000, 118000, 195000, 58000} = {2.70, 2.4712, 1.4954, 5.0276} */\n"
  "  float g1 = gauss(dot(d1, d1), 2.70) * 0.145 * auraAmp;\n"
  "  float g2 = gauss(dot(d2, d2), 2.4712) * 0.135 * auraAmp;\n"
  "  float gv = gauss(dot(p, p), 1.4954) * 0.082 * auraAmp;\n"
  "  col += vec3(0.12, 0.84, 1.00) * g1 + vec3(0.88, 0.22, 0.96) * g2 + vec3(0.42, 0.26, 0.98) * gv;\n"
  "  float leadOn = uOrb2.z;\n"
  "  if (leadOn > 0.002) {\n"
  "    vec2 dl = p - uLead.xy;\n"
  "    float lg = gauss(dot(dl, dl), 5.0276) * 0.19 * leadOn;\n"
  "    col += vec3(0.48, 0.82, 1.00) * lg;\n"
  "  }\n"
  "  float halfBound = uLead.w * uOrb2.w;\n"
  "  if (uIconParams.y > 0.5 && abs(p.x) <= halfBound && abs(p.y) <= halfBound) {\n"
  "    float sc = uIconParams.x * uOrb2.w;\n"
  "    float sx = p.x / sc;\n"
  "    float sy = p.y / sc;\n"
  "    float sinY = uRot.x, cosY = uRot.y, sinP = uRot.z, cosP = uRot.w;\n"
  "    /* 540 / 1480 = 0.364865 */\n"
  "    float denom = cosY * cosP - (sx * sinY * cosP - sy * sinP) * 0.364865;\n"
  "    if (denom >= 0.25) {\n"
  "      float lx = sx * cosP / denom;\n"
  "      float ly = (sy * cosY + sx * sinY * sinP) / denom;\n"
  "      float halfN = uLead.z;\n"
  "      vec2 uv = vec2(lx / halfN + 1.0, ly / halfN + 1.0) * 0.5;\n"
  "      if (uv.x >= 0.0 && uv.y >= 0.0 && uv.x <= 1.0 && uv.y <= 1.0) {\n"
  "        vec4 ic = texture2D(uTex, uv);\n"
  "        if (ic.a > 0.002) {\n"
  "          /* Tightly-cropped splashicon.png spans [-0.92..0.92]; scale to match 1024 master [-0.545..0.545] */\n"
  "          float nu = (uv.x * 2.0 - 1.0) * 0.592;\n"
  "          float nv = (uv.y * 2.0 - 1.0) * 0.592;\n"
  "          float diag = nu * 0.78 - nv * 0.52;\n"
  "          float revPos = uTimeParams.x;\n"
  "          float behind = revPos - diag;\n"
  "          float mask = ease_io((behind + 0.14) * 3.3333);\n"
  "          if (mask > 0.002) {\n"
  "            float lum = ic.r * 0.28 + ic.g * 0.52 + ic.b * 0.20;\n"
  "            float bevel = clamp01((lum - 0.30) * 1.8182);\n"
  "            float rb = behind - 0.015;\n"
  "            float rimBand = gauss(rb * rb, 71.4286) * leadOn;\n"
  "            float sd = diag - uTimeParams.y;\n"
  "            float sheenOn = uTimeParams.z;\n"
  "            float shCore = gauss(sd * sd, 83.3333) * sheenOn;\n"
  "            float sc1 = sd - 0.085;\n"
  "            float shCyan = gauss(sc1 * sc1, 55.5556) * sheenOn;\n"
  "            float sm1 = sd + 0.085;\n"
  "            float shMag  = gauss(sm1 * sm1, 55.5556) * sheenOn;\n"
  "            float spec = 0.32 + 1.55 * bevel;\n"
  "            float t = uOrb1.z;\n"
  "            float twWave = 0.5 + 0.5 * sin(nu * 6.5 + nv * 4.2 - t * 3.0);\n"
  "            float twLit = twWave * bevel * bevel * uTimeParams.w * 0.26;\n"
  "            float shim = 0.045 * (0.5 + 0.5 * sin(nu * 5.2 - nv * 3.6 + t * 2.2)) * lum * auraAmp;\n"
  "            vec3 gr = ic.rgb * (1.0 + shim)\n"
  "              + (shCore * vec3(0.94, 0.96, 1.00) + shCyan * vec3(0.16, 0.88, 1.00) + shMag * vec3(0.90, 0.24, 0.98)) * (spec * 0.58)\n"
  "              + rimBand * vec3((0.36 + bevel) * 0.58, (0.80 + bevel * 0.68) * 0.58, 1.02 * 0.68)\n"
  "              + twLit * vec3(0.92, 0.94, 1.05);\n"
  "            float aEff = clamp01(ic.a * mask * uIconParams.z);\n"
  "            col = col * (1.0 - aEff) + gr * aEff;\n"
  "          }\n"
  "        }\n"
  "      }\n"
  "    }\n"
  "  }\n"
  "  col = col / (1.0 + col * 0.14);\n"
  "  float dt = dither(p, uOrb1.w) * 0.00333;\n" /* 0.85/255 */
  "  col = clamp(col + vec3(dt), 0.0, 1.0);\n"
  "  gl_FragColor = vec4(col, clamp01(uFade));\n"
  "}\n";

static float clamp01f(float x) { return x < 0.0f ? 0.0f : (x > 1.0f ? 1.0f : x); }
static float ease_out_cubic(float x) { float t = clamp01f(x), inv = 1.0f - t; return 1.0f - inv * inv * inv; }
static float ease_in_out(float x) { float t = clamp01f(x); return t * t * (3.0f - 2.0f * t); }
static float ease_out_expo(float x) { float t = clamp01f(x); return t >= 1.0f ? 1.0f : 1.0f - expf(-7.2f * t); }

static GLuint compile_one(GLenum type, const char *p, const char *src) {
  const char *arr[2] = { p, src };
  GLuint s = glCreateShader(type);
  glShaderSource(s, 2, arr, NULL);
  glCompileShader(s);
  GLint ok = 0;
  glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
  if (!ok) {
    char log[512];
    glGetShaderInfoLog(s, sizeof log, NULL, log);
    fprintf(stderr, "[splash] shader error: %s\n", log);
    glDeleteShader(s);
    return 0;
  }
  return s;
}

static int init_prog(void) {
  if (gTried) return gOk;
  gTried = 1;
  GLuint vs = compile_one(GL_VERTEX_SHADER, SB_GLSL_PRECISION, VS);
  GLuint fs = compile_one(GL_FRAGMENT_SHADER, SB_GLSL_PRECISION, FS);
  if (!vs || !fs) {
    if (vs) glDeleteShader(vs);
    if (fs) glDeleteShader(fs);
    return 0;
  }
  GLuint p = glCreateProgram();
  glAttachShader(p, vs);
  glAttachShader(p, fs);
  glBindAttribLocation(p, 0, "aPos");
  glLinkProgram(p);
  glDeleteShader(vs);
  glDeleteShader(fs);
  GLint ok = 0;
  glGetProgramiv(p, GL_LINK_STATUS, &ok);
  if (!ok) {
    char log[512];
    glGetProgramInfoLog(p, sizeof log, NULL, log);
    fprintf(stderr, "[splash] link error: %s\n", log);
    glDeleteProgram(p);
    return 0;
  }
  gProg = p;
  aPosLoc     = 0;
  uIconParams = glGetUniformLocation(p, "uIconParams");
  uTimeParams = glGetUniformLocation(p, "uTimeParams");
  uRot        = glGetUniformLocation(p, "uRot");
  uOrb1       = glGetUniformLocation(p, "uOrb1");
  uOrb2       = glGetUniformLocation(p, "uOrb2");
  uLead       = glGetUniformLocation(p, "uLead");
  uTexLoc     = glGetUniformLocation(p, "uTex");
  uFadeLoc    = glGetUniformLocation(p, "uFade");
  gOk = 1;
  return 1;
}

/* Load assets/splashicon.png synchronously once so frame 0 has the glass mark immediately
   (instead of waiting behind 45 Home posters in img.c's decode queue). */
static void init_icon(const char *path) {
  if (gIconTried || !path || !path[0]) return;
  gIconTried = 1;
  int w = 0, h = 0, ch = 0;
  unsigned char *px = stbi_load(path, &w, &h, &ch, 4);
  if (!px || w <= 0 || h <= 0) {
    fprintf(stderr, "[splash] icon load failed: %s\n", path);
    if (px) stbi_image_free(px);
    return;
  }
  glGenTextures(1, &gIconTex);
  glBindTexture(GL_TEXTURE_2D, gIconTex);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
  stbi_image_free(px);
  gIconW = w; gIconH = h; gIconOk = 1;
  fprintf(stderr, "[splash] shader ready, icon %dx%d\n", gIconW, gIconH);
}

void nuvio_splash_free(void) {
  if (gIconTex) { glDeleteTextures(1, &gIconTex); gIconTex = 0; }
  gIconOk = 0;
}

int nuvio_splash_draw(float t, float outScale, float fade, const char *iconPath) {
  if (!init_prog()) return 0;
  if (!gIconTried) init_icon(iconPath);

  static const float PI = 3.14159265f;
  static const float INV_540 = 1.0f / 540.0f;

  float enter   = ease_out_expo(t / 1.40f);
  float settle  = ease_out_cubic(t / 1.95f);
  float breathe = sinf((t - 1.6f) * 2.0f) * ease_in_out((t - 1.6f) / 0.85f);
  float scale   = 0.84f + 0.16f * enter + 0.007f * breathe;

  float damp  = 1.0f - settle;
  float yaw   = -0.33f * damp * damp + 0.025f * sinf(t * 2.5f) * damp;
  float pitch =  0.16f * damp * damp - 0.018f * cosf(t * 2.1f) * damp;

  float revT     = ease_in_out((t - 0.14f) / 1.16f);
  float revPos   = -0.82f + revT * 1.78f;

  float sheenRaw = clamp01f((t - 1.14f) / 1.08f);
  float sheenOn  = (t > 1.12f && t < 2.28f) ? sinf(sheenRaw * PI) : 0.0f;
  float sheenPos = -0.92f + sheenRaw * 1.88f;

  float twRaw     = clamp01f((t - 1.95f) / 0.90f);
  float twinkleOn = (t > 1.95f && t < 2.85f) ? sinf(twRaw * PI) : 0.0f;

  float auraIn   = ease_out_cubic(t / 0.72f);
  float auraCalm = 1.0f - 0.32f * ease_in_out((t - 1.90f) / 1.15f);
  float auraAmp  = auraIn * auraCalm;
  float masterFade = ease_out_cubic(t / 0.28f);

  float ang   = t * 0.72f;
  float orb1x = (-145.0f * cosf(ang) - 65.0f * (1.0f - enter)) * INV_540;
  float orb1y = (  52.0f * sinf(ang)) * INV_540;
  float orb2x = ( 130.0f * cosf(ang + 1.05f) + 70.0f * (1.0f - enter)) * INV_540;
  float orb2y = ( -60.0f * sinf(ang + 0.85f)) * INV_540;

  float leadX  = ( revPos * 270.0f) * INV_540;
  float leadY  = (-revPos * 150.0f) * INV_540;
  float leadOn = (gIconOk && t > 0.10f && t < 1.46f)
    ? sinf(clamp01f((t - 0.10f) / 1.36f) * PI) : 0.0f;

  /* Tightly-cropped assets/splashicon.png (glass fills ~92% of box) scaled to match 1024 master @ 760px */
  float halfNorm      = 225.0f * INV_540;
  float halfBoundNorm = 290.0f * INV_540;
  float framePhase    = fmodf(t * 0.618f, 1.0f);

  gfx_flush();
  glUseProgram(gProg);
  glBindBuffer(GL_ARRAY_BUFFER, 0);
  glEnable(GL_BLEND);
  glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, gIconOk ? gIconTex : 0);
  glUniform1i(uTexLoc, 0);
  glUniform4f(uIconParams, scale, gIconOk ? 1.0f : 0.0f, masterFade, auraAmp);
  glUniform4f(uTimeParams, revPos, sheenPos, sheenOn, twinkleOn);
  glUniform4f(uRot, sinf(yaw), cosf(yaw), sinf(pitch), cosf(pitch));
  glUniform4f(uOrb1, orb1x, orb1y, t, framePhase);
  glUniform4f(uOrb2, orb2x, orb2y, leadOn, outScale);
  glUniform4f(uLead, leadX, leadY, halfNorm, halfBoundNorm);
  glUniform1f(uFadeLoc, fade);

  static const float QUAD[8] = { -1.0f, -1.0f, 1.0f, -1.0f, -1.0f, 1.0f, 1.0f, 1.0f };
  glEnableVertexAttribArray(aPosLoc);
  glVertexAttribPointer(aPosLoc, 2, GL_FLOAT, GL_FALSE, 0, QUAD);
  glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

  gfx_invalidate_state();
  return 1;
}
