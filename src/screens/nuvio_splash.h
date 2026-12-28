/* Real-time GLES2 / GL2.1 port of the Origin Nuvio Blood v1 HQ splash animation.
   All shader math is normalized for IEEE FP16 (mediump float) safety on Mali-470 MP. */
#ifndef SB_NUVIO_SPLASH_H
#define SB_NUVIO_SPLASH_H

/* Returns 1 if drawn via the GPU shader, 0 if shader init failed (caller falls back to gfx_image). */
int  nuvio_splash_draw(float t, float outScale, float fade, const char *iconPath);
/* Frees the synchronously loaded splash icon texture once the splash exits. */
void nuvio_splash_free(void);
#endif
