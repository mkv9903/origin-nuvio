#include "screens/nuvio_splash.h"
#include "ui/gfx.h"
#include <math.h>
#include <stdio.h>

/* Full-screen single-quad GLES2 / GL2.1 shader matching origin_nuvio_blood_splash_v1_hq_final.mp4:
   - Deep obsidian radial vignette (#0c0b13) with orbiting cyan / orchid-magenta / royal-violet aurora
   - Soft diagonal reveal wavefront glow
   - 2.5D inverse perspective tilt settle + smooth diagonal light-fill reveal
   - Chromatic specular sheen sweeping across the glass bevels (no horizontal streak, no text)
   - Subtle resting bevel shimmer + filmic shoulder + anti-banding interleaved-gradient dither */

static GLuint gProg;
static int gTried, gOk;
static GLint aPosLoc;
static GLint uIconParams, uTimeParams, uRot, uOrb1, uOrb2, uLead, uTexLoc, uFadeLoc;

static const char *VS =
  "attribute vec2 aPos;\n"
  "varying vec2 vScreen;\n"
  "void main() {\n"
  "  vScreen = vec2(aPos.x * 960.0, -aPos.y * 540.0);\n"
  "  gl_Position = vec4(aPos, 0.0, 1.0);\n"
  "}\n";

static const char *FS =
  "varying vec2 vScreen;\n"
  "uniform sampler2D uTex;\n"
  "uniform vec4 uIconParams;\n" /* x=scale, y=hasTex, z=masterFade, w=auraAmp */
  "uniform vec4 uTimeParams;\n" /* x=revPos, y=sheenPos, z=sheenOn, w=twinkleOn */
  "uniform vec4 uRot;\n"        /* x=sinY, y=cosY, z=sinP, w=cosP */
  "uniform vec4 uOrb1;\n"       /* x=orb1x, y=orb1y, z=t, w=frameWrap */
  "uniform vec4 uOrb2;\n"       /* x=orb2x, y=orb2y, z=leadOn, w=outScale */
  "uniform vec4 uLead;\n"       /* x=leadX, y=leadY, z=halfPx, w=halfBound */
  "uniform float uFade;\n"
  "float clamp01(float x) { return clamp(x, 0.0, 1.0); }\n"
  "float ease_io(float x) { float t = clamp01(x); return t * t * (3.0 - 2.0 * t); }\n"
  "float dither(vec2 p, float f) {\n"
  "  float fx = p.x + 960.0 + mod(f, 17.0) * 5.588238;\n"
  "  float fy = p.y + 540.0 + mod(f, 13.0) * 3.141593;\n"
  "  return fract(52.9829189 * fract(fx * 0.06711056 + fy * 0.00583715)) - 0.5;\n"
  "}\n"
  "void main() {\n"
  "  float dx = vScreen.x;\n"
  "  float dy = vScreen.y;\n"
  "  float dxn = dx / 960.0;\n"
  "  float dyn = dy / 540.0;\n"
  "  float auraAmp = uIconParams.w;\n"
  "  float vig = clamp01(1.0 - 0.30 * (dxn * dxn + dyn * dyn));\n"
  "  vec3 col = vec3(12.0, 11.0, 19.0) * (vig / 255.0);\n"
  "  vec2 d1 = vec2(dx - uOrb1.x, dy - uOrb1.y);\n"
  "  vec2 d2 = vec2(dx - uOrb2.x, dy - uOrb2.y);\n"
  "  float g1 = exp(-dot(d1, d1) / 108000.0) * 0.145 * auraAmp;\n"
  "  float g2 = exp(-dot(d2, d2) / 118000.0) * 0.135 * auraAmp;\n"
  "  float gv = exp(-(dx * dx + dy * dy) / 195000.0) * 0.082 * auraAmp;\n"
  "  col += vec3(0.12, 0.84, 1.00) * g1 + vec3(0.88, 0.22, 0.96) * g2 + vec3(0.42, 0.26, 0.98) * gv;\n"
  "  float leadOn = uOrb2.z;\n"
  "  if (leadOn > 0.002) {\n"
  "    vec2 dl = vec2(dx - uLead.x, dy - uLead.y);\n"
  "    float lg = exp(-dot(dl, dl) / 58000.0) * 0.19 * leadOn;\n"
  "    col += vec3(0.48, 0.82, 1.00) * lg;\n"
  "  }\n"
  "  float halfBound = uLead.w * uOrb2.w;\n"
  "  if (uIconParams.y > 0.5 && abs(dx) <= halfBound && abs(dy) <= halfBound) {\n"
  "    float sc = uIconParams.x * uOrb2.w;\n"
  "    float sx = dx / sc;\n"
  "    float sy = dy / sc;\n"
  "    float sinY = uRot.x, cosY = uRot.y, sinP = uRot.z, cosP = uRot.w;\n"
  "    float denom = cosY * cosP - (sx * sinY * cosP - sy * sinP) / 1480.0;\n"
  "    if (denom >= 0.25) {\n"
  "      float lx = sx * cosP / denom;\n"
  "      float ly = (sy * cosY + sx * sinY * sinP) / denom;\n"
  "      float halfPx = uLead.z;\n"
  "      vec2 uv = vec2(lx / halfPx + 1.0, ly / halfPx + 1.0) * 0.5;\n"
  "      if (uv.x >= 0.0 && uv.y >= 0.0 && uv.x <= 1.0 && uv.y <= 1.0) {\n"
  "        vec4 ic = texture2D(uTex, uv);\n"
  "        if (ic.a > 0.002) {\n"
  "          /* Tightly-cropped splashicon.png maps glass span to [-0.92..0.92]; scale to match 1024 master [-0.545..0.545] */\n"
  "          float nu = (uv.x * 2.0 - 1.0) * 0.592;\n"
  "          float nv = (uv.y * 2.0 - 1.0) * 0.592;\n"
  "          float diag = nu * 0.78 - nv * 0.52;\n"
  "          float revPos = uTimeParams.x;\n"
  "          float behind = revPos - diag;\n"
  "          float mask = ease_io((behind + 0.14) / 0.30);\n"
  "          if (mask > 0.002) {\n"
  "            float lum = ic.r * 0.28 + ic.g * 0.52 + ic.b * 0.20;\n"
  "            float bevel = clamp01((lum - 0.30) / 0.55);\n"
  "            float rimBand = exp(-((behind - 0.015) * (behind - 0.015)) / 0.014) * leadOn;\n"
  "            float sd = diag - uTimeParams.y;\n"
  "            float sheenOn = uTimeParams.z;\n"
  "            float shCore = exp(-(sd * sd) / 0.012) * sheenOn;\n"
  "            float shCyan = exp(-((sd - 0.085) * (sd - 0.085)) / 0.018) * sheenOn;\n"
  "            float shMag  = exp(-((sd + 0.085) * (sd + 0.085)) / 0.018) * sheenOn;\n"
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
  "  float dt = dither(vScreen, uOrb1.w) * (0.85 / 255.0);\n"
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
  aPosLoc = 0;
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

int nuvio_splash_draw(float tBg, float tIcon, float outScale, float fade, GLuint iconTex, int hasIcon) {
  if (!init_prog()) return 0;

  static const float PI = 3.14159265f;
  float enter   = ease_out_expo(tIcon / 1.40f);
  float settle  = ease_out_cubic(tIcon / 1.95f);
  float breathe = sinf((tIcon - 1.6f) * 2.0f) * ease_in_out((tIcon - 1.6f) / 0.85f);
  float scale   = 0.84f + 0.16f * enter + 0.007f * breathe;

  float damp  = 1.0f - settle;
  float yaw   = -0.33f * damp * damp + 0.025f * sinf(tIcon * 2.5f) * damp;
  float pitch =  0.16f * damp * damp - 0.018f * cosf(tIcon * 2.1f) * damp;

  float revT     = ease_in_out((tIcon - 0.14f) / 1.16f);
  float revPos   = -0.82f + revT * 1.78f;

  float sheenRaw = clamp01f((tIcon - 1.14f) / 1.08f);
  float sheenOn  = (tIcon > 1.12f && tIcon < 2.28f) ? sinf(sheenRaw * PI) : 0.0f;
  float sheenPos = -0.92f + sheenRaw * 1.88f;

  float twRaw     = clamp01f((tIcon - 1.95f) / 0.90f);
  float twinkleOn = (tIcon > 1.95f && tIcon < 2.85f) ? sinf(twRaw * PI) : 0.0f;

  float auraIn   = ease_out_cubic(tBg / 0.72f);
  float auraCalm = 1.0f - 0.32f * ease_in_out((tIcon - 1.90f) / 1.15f);
  float auraAmp  = auraIn * auraCalm;
  float masterFade = ease_out_cubic(tIcon / 0.28f);

  float ang   = tBg * 0.72f;
  float orb1x = -145.0f * cosf(ang) - 65.0f * (1.0f - enter);
  float orb1y =   52.0f * sinf(ang);
  float orb2x =  130.0f * cosf(ang + 1.05f) + 70.0f * (1.0f - enter);
  float orb2y =  -60.0f * sinf(ang + 0.85f);

  float leadX  = revPos * 270.0f;
  float leadY  = -revPos * 150.0f;
  float leadOn = (hasIcon && tIcon > 0.10f && tIcon < 1.46f)
    ? sinf(clamp01f((tIcon - 0.10f) / 1.36f) * PI) : 0.0f;

  /* Tightly-cropped assets/splashicon.png (glass fills ~92% of box) scaled so visible mark matches 1024 master @ 760px */
  float halfPx    = 225.0f;
  float halfBound = 290.0f;
  float frameWrap = (float)(((int)(tBg * 60.0f)) % 221);

  gfx_flush();
  glUseProgram(gProg);
  glBindBuffer(GL_ARRAY_BUFFER, 0);
  glEnable(GL_BLEND);
  glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, hasIcon ? iconTex : 0);
  glUniform1i(uTexLoc, 0);
  glUniform4f(uIconParams, scale, hasIcon ? 1.0f : 0.0f, masterFade, auraAmp);
  glUniform4f(uTimeParams, revPos, sheenPos, sheenOn, twinkleOn);
  glUniform4f(uRot, sinf(yaw), cosf(yaw), sinf(pitch), cosf(pitch));
  glUniform4f(uOrb1, orb1x, orb1y, tIcon, frameWrap);
  glUniform4f(uOrb2, orb2x, orb2y, leadOn, outScale);
  glUniform4f(uLead, leadX, leadY, halfPx, halfBound);
  glUniform1f(uFadeLoc, fade);

  static const float QUAD[8] = { -1.0f, -1.0f, 1.0f, -1.0f, -1.0f, 1.0f, 1.0f, 1.0f };
  glEnableVertexAttribArray(aPosLoc);
  glVertexAttribPointer(aPosLoc, 2, GL_FLOAT, GL_FALSE, 0, QUAD);
  glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

  gfx_invalidate_state();
  return 1;
}
