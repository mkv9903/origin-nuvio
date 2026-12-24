/* Small adapter bridging betterstremio-origin's nuvio.c onto stremio-origin/webos with minimal upstream edits. */
#ifndef SB_NUVIO_GLUE_H
#define SB_NUVIO_GLUE_H
#include "cJSON.h"
#include "core/net.h"
#include <stddef.h>

#ifndef ADDONS_MAX
#define ADDONS_MAX 64
#endif
#ifndef ADDON_URL_MAX
#define ADDON_URL_MAX 4096
#endif

enum { TKO_SAME = 0, TKO_CHECKING = 1, TKO_NOT_A_KEY = 2 };

int acct_is_nuvio(void);
int acct_other_kept(void);
void acct_switch(void);
void acct_begin_add(void);
int acct_restore_kept(void);

void recs_account_changed(void);
int tmdb_key_from_nuvio(void);
int tmdb_key_offer(const char *key, int fromNuvio);

unsigned net_get_bg(const char *url, int timeoutMs, NetCb cb, void *ud);

int store_write_atomic(const char *path, const void *data, size_t len);
void store_scope_swap(const char *from, const char *to, const char *const *keys, int nkeys);
void store_scope_swap_person(const char *from, const char *to, const char *const *keys, int nkeys);
void store_scope_forget(const char *prefix);
int store_sign_out(void);

/* Exposed from stremio.c for nuvio.c */
cJSON *lib_all(void);
void lib_commit(void);
cJSON *sb_addons_account(void);
void sb_account_moved(void);
void sync_home_changed(void);

#endif
