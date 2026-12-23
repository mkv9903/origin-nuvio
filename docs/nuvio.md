# Nuvio integration (`nuvio` branch)

`mkv9903/webos-origin` keeps **both** Stremio and Nuvio sign-in on top of `stremio-origin/webos` (`upstream/main`).

## App identity

- **App ID:** `io.github.mkv9903.originnuvio`
- **Tile title:** `Origin Nuvio`
- **Telemetry / crash reports:** Off (`CRASH_URL` unset in `sbkeys.h`)
- **Upstream links/URLs:** Left unchanged from `upstream/main` for now.

## Branch & merge workflow

- `main` is an exact, untouched mirror of `upstream/main` (`stremio-origin/webos`).
- `nuvio` carries all fork changes (Linux preview, app ID/title, and Nuvio support).

Pulling future upstream updates:

```sh
git checkout main && git pull upstream main && git push origin main
git checkout nuvio && git merge main
```

## Files added (ours — zero upstream conflicts)

- `src/core/nuvio.h`, `src/core/nuvio.c` — Nuvio Supabase client (device-code QR + email sign-in, session refresh, profiles, addon sync, library/progress/watched sync, Home catalog order fetch). Adapted from `betterstremio/origin`.
- `src/core/nuvio_home.h`, `src/core/nuvio_home.c` — Applies Nuvio's `nvHomeCats` catalog ordering/filtering on Home.
- `src/core/nuvio_merge.h`, `src/core/nuvio_merge.c` — Pure cJSON merge for library, watch progress, and watched state.
- `src/core/nuvio_glue.h`, `src/core/nuvio_glue.c` — Small adapter bridging `nuvio.c` to `stremio-origin`'s `store.c`, `net.c`, and `tmdb.c` without modifying them.
- `src/platform/linux/{mem,plat,video}_linux.c` — Linux SDL2 + OpenGL 2.1 UI preview backend (simulated playback clock).

## Minimal hooks in upstream files (marked `/* nuvio */`)

- `src/core/stremio.c` — Routes `sb_signed_in` (requiring a chosen Nuvio profile), `sb_user_email`, `sb_user_id`, `sb_logout`, `sb_session_gone_take`, `sb_sync_addons`, `sb_pull_library`, `sb_lib_sync_age`, library push (`nv_push_soon`), and `sb_home_defs` (`nvHomeCats` order) when `acct_is_nuvio()` is true; exposes `lib_all`, `lib_commit`, `sb_addons_account`, `sb_account_moved`.
- `src/core/sync.c` — Calls `nv_tick()` inside `sync_tick()` when signed into Nuvio.
- `src/screens/login.c` — Adds a **Stremio | Nuvio** glass switcher pill above the login box with Nuvio QR code and email sign-in flows.
- `src/core/profiles.{h,c}` — Bumps `PROF_MAX` to 6, adds `profiles_sync_nuvio()` to project Nuvio's profiles (names, slots, PIN locks) into `Who's watching?`, and routes profile switching through `nv_profile_select()`.
- `src/screens/whos.{h,c}` — Adds shared `whos_profile_color()` and `whos_draw_profile()` (renders Nuvio's real catalog/custom avatars via `img_get_shaped` with exact `avatar_color_hex` + initial fallback; Stremio keeps procedural faces), enables creating (`+ Add`), renaming, recoloring (20 hex colors), picking catalog avatars, and deleting slots 2–6 (`sync_push_profiles` / `sync_delete_profile_data`), and verifies Nuvio PINs via `verify_profile_pin` (Nuvio's public API has no PIN-write RPC, so PIN changes stay in the Nuvio app).
- `src/screens/settings.c` — Calls `nv_addons_force_next()` in `sync_now()` for Nuvio; uses `whos_profile_color()` / `whos_draw_profile()` on **Profiles** cards; always shows the TMDB row under **Keys** with the active source (`phone` / `Nuvio` / `built-in`), a **Use Nuvio’s TMDB key** option when available, and **Remove the TMDB key** falling back to built-in (or English).
- `src/core/app.c`, `src/screens/detail.c`, `src/screens/board.c` — Hides the top bar (tabs + Settings/Search pill) completely on the Detail page while keeping the top-right clock/profile pill visible; adds **Auto-hide top bar** (`topBarAutoHide`) under **Home Studio → Layout** (and the Appearance fallback list), sliding the bar away after 3s on other screens (re-shown when focusing the bar, switching screens, or hovering the pointer near the top edge).
- `src/core/tmdb.{h,c}` — Tracks TMDB key source with priority **phone > Nuvio cloud > built-in (`local.properties`)**; validates Nuvio keys asynchronously via `/configuration` (`net_get_hdr`) before activating, persists to `store_root` (`tmdbNvKey`, `tmdbNoNuvio`), and drops active Nuvio keys on logout / account switch.
- `tools/build.sh` — Adds the `linux` target and generates Nuvio keys into `build/<target>/sbkeys.h` (reads `$KEYS`, falling back to gitignored `local.properties`).
- `pkg/appinfo.json`, `tools/package.sh`, and `SB_APP_ID` fallbacks — Updated to `io.github.mkv9903.originnuvio` / `Origin Nuvio`.

## Local keys (never committed)

`tools/build.sh` reads these keys from `$KEYS` or gitignored `local.properties` into `build/<target>/sbkeys.h` (scrambled in the binary, never printed):

- `NUVIO_SUPABASE_URL`
- `NUVIO_SUPABASE_FALLBACK_URL` (optional)
- `NUVIO_SUPABASE_ANON_KEY`
- `DEVICE_LOGIN_WEB_BASE_URL` (optional, defaults to `https://nuvio.tv/link`)
- `TRAKT_CLIENT_ID` (optional)
- `TMDB_API_KEY` (optional)

Pass `KEYS=/dev/null` to build without embedded keys.

## Building & testing on Linux

```sh
tools/build.sh linux
SB_SHOW=1 SB_ASSETS="$PWD/assets" ./build/linux/stremioorigin
```

- Add `SB_MEMMB=641` to simulate the LG 32LK628BPTF's ~641 MiB total RAM budget.
- Preview data & logs live in `~/.local/share/StremioOrigin`.
- Controls: arrows, `Enter` (OK), `Esc`/`Backspace` (Back), `Space` (Play/Pause), `F1–F4` (Red/Green/Yellow/Blue), `PgUp`/`PgDn` (CH+/CH−).
- Nuvio profiles (real avatars, exact hex colors, switching, PIN check, create, rename, recolor, avatar picker, and delete for slots 2–6) work in **Who's watching?** and **Settings → Profiles**. Setting/changing/clearing Nuvio cloud PINs stays in the official Nuvio app because Nuvio's public server API does not expose a PIN-write RPC.
