/* Real-time GLES2 / GL2.1 port of the Origin Nuvio Blood v1 HQ splash animation.
   Renders directly on the GPU from assets/splashicon.png (no video decoder, <1 MB RAM). */
#ifndef SB_NUVIO_SPLASH_H
#define SB_NUVIO_SPLASH_H
#include "ui/gl.h"

/* Returns 1 if drawn via the GPU shader, 0 if shader init failed (caller falls back to gfx_image). */
int nuvio_splash_draw(float tBg, float tIcon, float outScale, float fade, GLuint iconTex, int hasIcon);
#endif
