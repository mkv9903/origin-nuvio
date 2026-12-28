#include "screens/splash.h"
#include "screens/nuvio_splash.h"
#include "screens/board.h"
#include "core/app.h"
#include "ui/gfx.h"
#include "ui/img.h"
#include "ui/icon.h"
#include "ui/text.h"
#include "ui/orbs.h"
#include "platform/plat.h"
#include "screens/login.h"
#include "screens/welcome.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

/* The start screen, quiet: on the page's own dark, the app's two glows drifting out from the middle to their corners
   as it fades in, and the mark: the circle settling from 0.96, then the play, then
   ORIGIN as its letters close up, still until Home is complete; leaving, it grows a touch and fades. Drawn, no
   picture to load. */
static int on, waitHome, gone; static float outS; static Orbs orbs; static double t0, iconAt, cap, signedAt; static Timer1 out; 
#define MIN_UP 2.8  /* let the reveal, chromatic sheen and bevel shimmer finish */
/* ready = the first two rows' visible posters are in, the hero text is set and the backdrop is up:
   Home is revealed complete, never with empty cards; 3.8 s at most (a slow network), 9 s right after signing in (nothing cached yet) */
void splash_start(int waitForHome, double signedInAt) {
  int justSignedIn = signedInAt > 0; signedAt = signedInAt;
  on = 1; gone = 0; waitHome = waitForHome; memset(&orbs, 0, sizeof orbs); orbs_place(&orbs, 0, 2.2f); /* (drawn in close, then let go) */ t0 = justSignedIn ? app_now() - 2 : app_now(); iconAt = 0; cap = justSignedIn ? 9.0 : 3.8; outS = 1; /* the restart after signing in: already up, no second entrance */
  }
static void splash_end(void) {
  if (gone) return; gone = 1; timer_start(&out, 0.36f); app_splash_done = 1;
  fprintf(stderr, "[start] ready in %.0f ms\n", (app_now() - t0) * 1000);
  if (waitHome) app_reveal_start();
  if (signedAt > 0) welcome_open_now(); /* right after signing in: the guide comes straight from the loading (Home revealed under it) */
}
int splash_up(void) { return on; }
int splash_signed_in(void) { return on && signedAt > 0; }
void splash_tick(float dt) {
  if (!on) return;
  if (gone) { if (timer_tick(&out, dt) >= 1 && !out.on) on = 0; return; }
  double el = app_now() - t0;
  double iel = iconAt > 0 ? app_now() - iconAt : 0;
  if (signedAt > 0) {
    if (el < 0.9 || (waitHome && el < cap && (!board_home_ready() || !welcome_ready()))) return;
  } else {
    if (el < cap && (iel < MIN_UP || (waitHome && !board_home_ready()))) return;
  }
  splash_end();
}
/* the mark, drawn (no tile): the circle in its violet, the rounded play in white, ORIGIN spaced out under it */
void splash_draw(void) {
  if (!on) return;
  float lv = gone ? ease_apply(EASE_CSS_EASE, timer_x(&out)) : 0, a = 1 - lv;
  if (signedAt > 0) {
    gfx_opacity_push(a);
    gfx_rect(0, 0, SB_W, SB_H, PAGE);
    login_backdrop_draw(); login_loading_draw(signedAt, 1);
    gfx_opacity_pop();
    return; /* right after signing in: the same loading carries on, no mark */
  }
  static char spIcon[1100]; if (!spIcon[0]) snprintf(spIcon, sizeof spIcon, "file://%s/splashicon.png", plat_asset_dir()); /* nuvio: use new Origin Nuvio icon */
  float asp = 1.0f; GLuint tex = img_get(spIcon, 400, 400, &asp);
  if (tex && iconAt <= 0) iconAt = app_now();
  float tBg = (float)(app_now() - t0), tIcon = iconAt > 0 ? (float)(app_now() - iconAt) : 0.0f;
  float s = gone ? (1.0f + 0.05f * lv) : 1.0f;
  if (nuvio_splash_draw(tBg, tIcon, s, a, tex, tex != 0)) return;
  /* Fallback if shader init failed */
  gfx_opacity_push(a);
  float cx = SB_W / 2, cy = SB_H / 2, R = 210;
  gfx_rect(0, 0, SB_W, SB_H, PAGE);
  { float g = ease_apply(EASE_IN_OUT, tBg / 1.1f), sp = 1 + 0.9f * (1 - ease_apply(EASE_OUT, tBg / 1.6f));
    orbs_step(&orbs, app_dt() * 2.2f, 0, sp, 2.2f); orbs_draw_col(&orbs, g, 0xb08cff, 0x7a4cf0); }
  float k = ease_apply(EASE_OUT, (tIcon - 0.05f) / 0.7f);
  gfx_scale_push(s * (0.96f + 0.04f * k), s * (0.96f + 0.04f * k), cx, cy);
  if (tex) { gfx_opacity_push(k); gfx_image(tex, cx - R, cy - R, 2 * R, 2 * R, 0, WHITE_A(255), 0, 0, 1, 1); gfx_opacity_pop(); }
  gfx_scale_pop();
  gfx_opacity_pop();
}
