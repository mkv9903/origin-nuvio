<p align="center">
  <img src="pkg/largeIcon.png" width="128" alt="Origin Nuvio" align="middle">
  &nbsp;&nbsp;&nbsp;&nbsp;
  <img src="docs/platform-lg.svg" height="72" alt="LG" align="middle">
</p>

<h1 align="center">Origin Nuvio for LG webOS</h1>

<p align="center">A native app for Stremio and Nuvio addons, written in C.</p>

<p align="center"><em>Stremio™ is a trademark of its owner. Origin Nuvio is an independent, unofficial fork of Stremio Origin and is not affiliated with, endorsed by, or sponsored by Stremio. LG is a trademark of its owner; its logo only shows which platform this is for.</em></p>

<p align="center">You bring your own Stremio or Nuvio account and your own addons. The app ships empty and plays only the stream links your addons return.</p>

## What's New in Origin Nuvio
An unofficial fork of [`stremio-origin/webos`](https://github.com/stremio-origin/webos) (`io.github.mkv9903.originnuvio`, default branch `nuvio`):

- **Nuvio integration**
  - Sign in with Nuvio (QR code or email) alongside existing Stremio login
  - Profiles synced with Nuvio: real avatars, hex colors, PIN verification, and create / rename / recolor / delete
  - Addon, Home catalog order, library, watch progress, and watched history sync
  - TMDB API key fallback from your Nuvio profile (alongside phone entry and build-time `local.properties`)
- **UI & remote UX**
  - New Origin Nuvio icon and name
  - Detail page hides the top bar (keeping the clock/profile pill)
  - **Home Studio → Layout:** **Auto-hide top bar** toggle
  - **Home Studio → Trailers:** **Delay** setting (`1s`–`8s`, default `3s`)

See [docs/nuvio.md](docs/nuvio.md) for fork architecture, local keys, Linux preview, and webOS ARMv7 build steps.

## Features
- Seek previews: a picture of the film on the seek bar, for debrid and direct links
- Trakt: link with a code, scrobbling, rows on Home, watched marks and Continue Watching from Trakt
- Home, Discover, Library and Search, with the addons from your Stremio account
- Profiles: up to five people per account, with faces and an optional lock. They follow your Stremio account, and addons can be on or off per profile
- Home Studio: three Home layouts (Classic, Cinema, Unfold), Arrange rows, trailers in the poster, and Play from Home
- Player Studio: try the player's settings on a playing sample
- Taste: Love, Like or Not for me, and a For you shelf with mood pills on Discover
- Film collections in order, in the Library too, and the next film after the credits
- Live TV and sports from your addons, with All channels, Favorites, Recent and a preview as you browse
- The best stream picked in one press, and a sources tray with a tab for each addon
- Styled subtitles as the film made them, with fonts (Arabic too), size, colour, position, brightness and sync
- Forced-only subtitles; each show remembers its subtitles and audio, original language by default
- Subtitle sizes up to 300%, a format tag on every track (ASS, PGS, VobSub), and picture subtitles (PGS, VobSub, DVB) drawn by the app
- Speed from 0.5x to 2x; if a stream is refused, the next best one starts by itself
- Play a link or magnet from Search, or send one from the phone page; a Torrent server setting for a Stremio service on another computer
- Real country flags, and a short guide for people who update
- Chapters, skip intro and recap, and a next-episode card in two sizes
- Auto-play next episode, and a trailer behind Home
- Spoilers blurred for episodes you haven't watched, and upcoming episodes on Home
- A viewer notice as a film starts: an age and its reasons, from IMDb's Parents Guide
- A row for every catalog, with artwork, logos, trailers, people, reviews and ratings
- Titles and descriptions in your language
- Library, watched state and Continue Watching synced with your Stremio account
- Accent colour, a 12 or 24 hour clock and interface sounds
- Dolby Vision on TVs that support it
- DTS sound converted on the TV
- Torrents, with an optional USB drive
- Picture size: original, fill or zoom
- The app's own screen saver
- The pointer hides when idle, and OK presses what you point at
- 28 languages, Arabic included (right to left); updates and Share logs from the app

## Install
LG TVs on webOS 3 or later (ARM). Install the `.ipk` from [Origin Nuvio Releases](https://github.com/mkv9903/origin-nuvio/releases) (or build your own using [docs/nuvio.md](docs/nuvio.md)) with the TV in Developer Mode (`ares-install`) or the Homebrew Channel.

## Compatibility
Tested on **LG webOS 4.4.3** (LG 32LK628BPTF, ARMv7).

## Privacy
- Sign-in goes directly to Stremio or Nuvio. Your account stays on the TV.
- Device telemetry and automatic crash reporting are **disabled** in this fork.

## Support
- Report bugs/issues for this fork: [mkv9903/origin-nuvio/issues](https://github.com/mkv9903/origin-nuvio/issues)
- Upstream project: [stremio-origin/webos](https://github.com/stremio-origin/webos) (please do not report Origin Nuvio issues there).

## Credits
- Upstream app: [stremio-origin/webos](https://github.com/stremio-origin/webos) (original Stremio Origin native LG webOS app, GPL-3.0).
- Nuvio sync client modules adapted from [betterstremio/origin](https://github.com/betterstremio/origin) (GPL-3.0).
- Interface sounds: [Interface Sounds](https://kenney.nl/assets/interface-sounds) by Kenney (CC0).
- The glass look: [liquid-glass-react](https://github.com/rdev/liquid-glass-react) by rdev; the app ships a modified version.
- Torrents: [Nuvio Engine](https://github.com/NuvioMedia/nuvio-engine) (GPL-3.0); the app ships a modified version.
- Country flags: [Twemoji](https://github.com/jdecked/twemoji) by Twitter, Inc. and other contributors (CC-BY 4.0).

## Licence
GPL-3.0, see [LICENSE](LICENSE). Third-party components and their licences: [third_party/licenses/README.txt](third_party/licenses/README.txt).

Provided as is, for personal use on devices you own.
