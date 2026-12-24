/* Small adapter bridging betterstremio-origin's nuvio.c onto stremio-origin/webos.
   Keeps upstream store.c / net.c / tmdb.c untouched for easy upstream merges. */
#include "core/nuvio_glue.h"
#include "core/store.h"
#include "core/stremio.h"
#include "core/tmdb.h"
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

int acct_is_nuvio(void) {
  return !strcmp(store_root_get("acctKind", ""), "nuvio");
}

void recs_account_changed(void) {
  /* stremio-origin keeps TMDB/Taste recommendations inside Discover, not on Home. */
}

int tmdb_key_from_nuvio(void) {
  return !strcmp(tmdb_key_source(), "nuvio");
}

int tmdb_key_offer(const char *key, int fromNuvio) {
  if (!fromNuvio) return TKO_SAME;
  return tmdb_key_apply_nuvio(key);
}

unsigned net_get_bg(const char *url, int timeoutMs, NetCb cb, void *ud) {
  return net_get_timeout(url, timeoutMs, cb, ud);
}

int store_write_atomic(const char *path, const void *data, size_t len) {
  static unsigned seq;
  char tmp[1400];
  if (snprintf(tmp, sizeof tmp, "%s.%u.tmp", path, __sync_add_and_fetch(&seq, 1)) >= (int)sizeof tmp)
    return 0;
  FILE *f = fopen(tmp, "wb");
  if (!f) return 0;
  size_t w = fwrite(data, 1, len, f);
  if (fclose(f) != 0 || w != len) {
    remove(tmp);
    return 0;
  }
  return rename(tmp, path) == 0;
}

static void acct_dir(char *out, size_t cap) {
  snprintf(out, cap, "%s/acct", store_data_dir());
  mkdir(out, 0755);
}

static int safe_scope_name(const char *s, char *out, size_t cap) {
  if (!s || !s[0]) return 0;
  size_t o = 0;
  for (const char *p = s; *p && o + 1 < cap; p++) {
    unsigned char c = (unsigned char)*p;
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_')
      out[o++] = (char)c;
    else
      out[o++] = '_';
  }
  out[o] = 0;
  return o > 0;
}

void store_scope_swap(const char *from, const char *to, const char *const *keys, int nkeys) {
  char d[1200], p[1400], name[160];
  acct_dir(d, sizeof d);
  if (from && safe_scope_name(from, name, sizeof name) && strcmp(name, "none")) {
    cJSON *out = cJSON_CreateObject();
    if (out) {
      for (int i = 0; i < nkeys; i++) {
        cJSON *n = store_root_node(keys[i]);
        if (n) cJSON_AddItemToObject(out, keys[i], cJSON_Duplicate(n, 1));
      }
      snprintf(p, sizeof p, "%s/%s.json", d, name);
      store_write_json(p, out);
      cJSON_Delete(out);
    }
  }
  for (int i = 0; i < nkeys; i++)
    store_root_remove(keys[i]);
  if (to && safe_scope_name(to, name, sizeof name) && strcmp(name, "none")) {
    snprintf(p, sizeof p, "%s/%s.json", d, name);
    int bad = 0;
    cJSON *in = store_read_json(p, &bad);
    if (cJSON_IsObject(in)) {
      for (int i = 0; i < nkeys; i++) {
        cJSON *n = cJSON_GetObjectItemCaseSensitive(in, keys[i]);
        if (n) store_root_set_node(keys[i], cJSON_Duplicate(n, 1));
      }
    }
    cJSON_Delete(in);
  }
}

static int in_key_list(const char *k, const char *const *keys, int nkeys) {
  for (int i = 0; i < nkeys; i++)
    if (!strcmp(keys[i], k)) return 1;
  return 0;
}

/* nuvio: swap SCOPED[] plus all store_is_person_key() entries (PERSON[], adOn_*, aspect_*).
   Collects keys before removing because mutating a cJSON object during iteration is unsafe.
   When from == NULL and no file exists yet for `to` (first login), existing prefs stay intact. */
void store_scope_swap_person(const char *from, const char *to, const char *const *keys, int nkeys) {
  char d[1200], p[1400], name[160];
  acct_dir(d, sizeof d);
  cJSON *root = store_tree(1);
  if (from && safe_scope_name(from, name, sizeof name) && strcmp(name, "none")) {
    cJSON *out = cJSON_CreateObject();
    if (out) {
      const cJSON *e;
      cJSON_ArrayForEach(e, root) {
        if (!e->string) continue;
        if (in_key_list(e->string, keys, nkeys) || store_is_person_key(e->string))
          cJSON_AddItemToObject(out, e->string, cJSON_Duplicate(e, 1));
      }
      snprintf(p, sizeof p, "%s/%s.json", d, name);
      store_write_json(p, out);
      cJSON_Delete(out);
    }
  }
  cJSON *in = NULL;
  if (to && safe_scope_name(to, name, sizeof name) && strcmp(name, "none")) {
    snprintf(p, sizeof p, "%s/%s.json", d, name);
    int bad = 0;
    in = store_read_json(p, &bad);
    if (!cJSON_IsObject(in)) { cJSON_Delete(in); in = NULL; }
  }
  int clearPerson = (from != NULL) || (in != NULL);
  for (int i = 0; i < nkeys; i++)
    store_root_remove(keys[i]);
  if (clearPerson) {
    char **drop = NULL;
    int nd = 0, cap = 0;
    const cJSON *e;
    cJSON_ArrayForEach(e, root) {
      if (!e->string || !store_is_person_key(e->string)) continue;
      if (nd == cap) {
        int ncap = cap ? cap * 2 : 32;
        char **tmp = realloc(drop, (size_t)ncap * sizeof *tmp);
        if (!tmp) break;
        drop = tmp;
        cap = ncap;
      }
      size_t len = strlen(e->string) + 1;
      drop[nd] = malloc(len);
      if (drop[nd]) { memcpy(drop[nd], e->string, len); nd++; }
    }
    for (int i = 0; i < nd; i++) {
      store_root_remove(drop[i]);
      free(drop[i]);
    }
    free(drop);
  }
  if (in) {
    const cJSON *e;
    cJSON_ArrayForEach(e, in) {
      if (!e->string) continue;
      if (in_key_list(e->string, keys, nkeys) || store_is_person_key(e->string))
        store_root_set_node(e->string, cJSON_Duplicate(e, 1));
    }
    cJSON_Delete(in);
  }
}

void store_scope_forget(const char *prefix) {
  if (!prefix || !prefix[0]) return;
  char d[1200], p[1500];
  acct_dir(d, sizeof d);
  DIR *dd = opendir(d);
  if (!dd) return;
  struct dirent *de;
  size_t plen = strlen(prefix);
  while ((de = readdir(dd))) {
    if (!strncmp(de->d_name, prefix, plen)) {
      snprintf(p, sizeof p, "%s/%s", d, de->d_name);
      store_remove_file(p);
    }
  }
  closedir(dd);
}

int store_sign_out(void) {
  store_flush();
  return 1;
}
