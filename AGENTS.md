# Project instructions

## TV access and testing

- The user performs every command and test on the TV manually and provides any needed files, logs, and results.
- Never connect to or operate the TV directly or indirectly. This includes SSH, SCP/SFTP, TV-facing `ares-*` commands, remote Luna calls, HTTP requests to the TV, and scripts or tools that contact it.
- Do not inspect the TV, transfer files to or from it, install or launch apps, stop processes, run probes or benchmarks, change settings, or clean up files on it.
- Prepare commands, scripts, and test packages locally for the user to review and run. Wait for the user's results before claiming that a TV check passed or proceeding with work that depends on those results.
- Local source inspection, public-project research, compilation, linting, and host-only tests are allowed. Keep build and packaging commands separate from deployment and TV execution; inspect unfamiliar scripts before running them.
- A configured TV connection, available credentials, earlier access, or a general request to build or experiment does not override this rule. Only an explicit user instruction changing this rule can do so.

## Primary target

- Prioritize the user's LG 32LK628BPTF: webOS SDK 4.4.0, firmware 05.50.70, board M3_DVB_EU, ARMv7 userspace (~641 MiB total RAM).
- Design for limited memory and GLES2 hardware. Desktop Linux portability is secondary; other TV platforms are out of scope unless explicitly requested.
- Distinguish source-level compatibility, host test results, and user-confirmed TV behavior. Results from newer LG TVs do not establish compatibility with this model.

## Workspace and architecture

- This repo (`mkv9903/origin-nuvio`) is a C11 / SDL2 / OpenGL ES 2.0 fork of `stremio-origin/webos` (`upstream`).
- The previous Rust prototype (Arka) is archived separately in `archive/arka/` (gitignored, with its own `.git/`). Do not mix Arka code or Cargo setup into this repo.
- Keep core logic under `src/core/`, shared UI primitives under `src/ui/`, screens under `src/screens/`, and platform code under `src/platform/{webos,linux,mac}/`.
- Keep changes minimal and modular relative to `upstream` so upstream fixes remain easy to review and merge. Put Nuvio integration in dedicated modules (e.g. `src/core/nuvio*.c`) with small, clean hooks in `stremio.c`, `store.c`, `login.c`, and `whos.c`.
- Keep file and network I/O off the render thread and keep image/cache budgets bounded for ~641 MiB RAM.

## Building and testing

- **Linux UI preview:** `KEYS=/dev/null tools/build.sh linux` (uses `src/platform/linux/` with a simulated playback clock; launch with `SB_SHOW=1 SB_ASSETS="$PWD/assets" ./build/linux/stremioorigin`). Add `SB_MEMMB=641` to mirror the TV's RAM budget.
- **webOS ARMv7 build:** `tools/build.sh webos` and `tools/package.sh` (Zig + openlgtv webOS SDK sysroot + `ares-package`). Never run TV install/launch commands.
- **Local configuration:** Keep Nuvio/TMDB/Trakt keys in gitignored `local.properties` (or an external keys file outside Git). Never commit, print, or bake secret keys into tracked files or logs.

## Git

- `origin` is `https://github.com/mkv9903/origin-nuvio.git`; `upstream` is `https://github.com/stremio-origin/webos.git`.
- Save completed, verified milestones in focused Git commits only when asked.
- Keep `local.properties`, `local.properties.example` (if untracked), `research/`, `archive/`, and `build/` out of commits unless explicitly requested.
