# <img src="assets/icon0.png" alt="" width="40" align="top"> ps5-discord-rpc

A standalone background payload for jailbroken PS5 consoles that shows the
game you are playing on your Discord profile, with cover art. It talks to
Discord directly from the console: no PC bridge, no companion app. Settings
live on a small web page served by the console itself.

Built against [ps5-payload-dev/sdk](https://github.com/ps5-payload-dev/sdk)
v0.50. Targets firmware 13.60.

> **Account risk.** The daemon logs in to the Discord Gateway with your own
> user token. Discord's terms of service do not allow automated use of user
> accounts, and accounts doing so can be suspended. The token is stored in
> plain text on the console. Use an account you can afford to lose.

## Setup

1. Send `ps5-discord-rpc.elf` to the console's ELF loader (port 9021), or
   install it through PS5 Payload Manager by adding this source:
   `https://github.com/percdotdev/ps5-discord-rpc/releases/latest/download/repo.json`
2. A toast shows the control panel address, e.g. `http://192.168.1.50:9480`.
   Open it in a browser on any device on your network.
3. Paste your Discord token and save. The daemon connects straight away.

Sending the payload again restarts it: the new copy asks the running one to
stop and takes its place. That is also how you update to a newer build.

## Updating

If you installed the payload through
[PS5 Payload Manager](https://github.com/itsPLK/ps5-payload-manager) 0.6.5 or
newer, the control panel updates it for you. When a newer version is in the
source you installed from, the console shows a toast and the panel shows an
**Update** button. Pressing it asks Payload Manager to download and verify the
new version and start it; the new copy then takes over and the page reloads.

This uses Payload Manager's
[Payload API](https://github.com/itsPLK/ps5-payload-manager/blob/v0.6.5/PAYLOAD_API.md)
with the catalogue id `ps5-discord-rpc` (the `id` in `repo.json`). The daemon
never touches Payload Manager's files. The update line stays hidden when
Payload Manager is not running or the payload was sent to the console another
way, and says so when the API is turned off in Payload Manager's settings.

## The control panel

- **Live preview** of the card on your Discord profile, with a running timer.
- **Connection status** and the most recent log lines.
- **Settings**, applied the moment you save them, without a restart.
- **Show another game**, **Pause sharing** and **Hide**, described below.

The panel has no password. Anyone on your home network can open it and change
the settings; the saved token is never sent back to the browser.

## Choosing what your profile shows

These take effect at once and survive a restart.

- **Show another game.** Type a name and, if you want a cover, the game's
  title ID (for example `PPSA04610` for a PS5 game or `CUSA07408` for a PS4
  one), then press **Show on my profile**. Your profile shows that name
  exactly as typed, with a timer that starts when you pick it, whatever is
  really running. The cover is looked up by the title ID, the same way as for
  a running game. **Show the real game** ends it.
- **Played on this console.** The games the payload has seen running, with the
  time played in each, most recent first. **Show** puts one on your profile.
  The time only counts while the payload is running and connected.
- **Hide.** A hidden game never appears: while it runs, your profile shows the
  Home Screen text instead.
- **Pause sharing.** Your profile shows nothing until you resume.

The play history is kept in `/data/ps5-discord-rpc/history.tsv`.

## What the card shows

| Part | Source |
| --- | --- |
| Title | The game's name from `param.json` (PS5) or `param.sfo` (PS4). |
| Cover | Sony's title database for PS4 titles, then the PlayStation Store (Americas, Europe, Japan and Asia stores in turn). |
| Badge | The icon of the Discord application (PlayStation Network by default). |
| First and second line | Your own text, see below. |
| Timer | Time since the game started. |

The two text lines accept placeholders:

| Placeholder | Becomes |
| --- | --- |
| `{game}` | The game's name |
| `{title_id}` | For example `PPSA01234` |
| `{platform}` | `PlayStation 5` |
| `{edition}` | `PS5` or `PS4`, depending on the game |
| `{psversion}` | The console firmware, for example `13.60` |

### Cover art and DNS filters

Many jailbroken consoles run a DNS filter such as NanoDNS that blocks Sony's
domains, and the cover lookup needs one PlayStation server
(`tmdb.np.dl.playstation.net` or `store.playstation.com`). When the console's DNS has no usable address for that server, the
daemon asks a public DNS server (1.1.1.1, then 8.8.8.8) for it instead and
notes this in the log. Only the cover lookup does this; the request is a plain
anonymous download and the connection is still verified by TLS. Turn it off
with "Find cover art even if the console's DNS blocks PlayStation servers" in
the panel's Advanced section, or `cover_art_public_dns=0`; covers are then
simply left out when the lookup is blocked.

If Discord drops the connection right after a detailed card twice in a row,
the daemon falls back to the plain card (title and timer) and says so in the
log. Saving the settings gives the detailed card another try.

## config.ini

Everything in the panel is stored in `/data/ps5-discord-rpc/config.ini`, which
can also be edited by hand. Hand edits take effect the next time the payload
starts, which means after the console restarts.

```ini
discord_token=YOUR_TOKEN_HERE
discord_application_id=1008890872156405890
poll_interval_sec=5
show_elapsed_time=1
show_cover_art=1
cover_art_public_dns=1
idle_status=PS5 Home Screen
details_text=Playing on {platform}
state_text=
web_port=9480
sharing_paused=0
picked_game_name=
picked_game_title_id=
hidden_titles=
```

`idle_status` is shown when no game is running; leave it empty to show nothing.
`web_port` is the only setting that is not in the panel. The last four lines
hold the choices from "Choosing what your profile shows"; `hidden_titles` is a
comma-separated list of title IDs.

Events and errors are written to `/data/ps5-discord-rpc/rpc.log` (rotated to
`rpc.log.1` at 256 KB).

## Building

```sh
./build.sh            # Docker, or a local SDK if PS5_PAYLOAD_SDK is set
make check            # host-side unit tests
make test PS5_HOST=192.168.1.50
```

Mbed TLS 3.6.4 is downloaded (checksum-verified) and compiled into the
payload, because the SDK does not ship a TLS library.

## Releasing

Releases are automatic. Every push to `main` runs
[semantic-release](https://github.com/semantic-release/semantic-release),
which reads the [Conventional Commits](https://www.conventionalcommits.org/)
since the last tag, picks the next version and writes the release notes:

| Commit | Example | Version |
| --- | --- | --- |
| `fix:` | `fix: keep the timer right after a reconnect` | patch, 0.3.0 → 0.3.1 |
| `feat:` | `feat: show the PS4 edition on the card` | minor, 0.3.0 → 0.4.0 |
| `feat!:` or `fix!:` | `feat!: rename the config keys` | major, 0.3.0 → 1.0.0 |
| `docs:`, `ci:`, `chore:`, `refactor:`, `test:` | | no release |

When a push contains a `fix:` or `feat:`, the workflow builds the payload with
the new version, tags it, and publishes the GitHub release with the `.elf`, a
`repo.json` stamped with the version and the build's checksum, and
`icons.json`. There is no release pull request. The one thing committed back
is the stamped `repo.json`, so the copy in the repository always matches the
latest release. A build made any other way reports its version as `dev`.

A commit that does not follow the convention does not cause a release.

The icon lives in `assets/` (`icon.svg` is the source, `icon0.png` is what
payload catalogues pick up). After changing it, run
`tools/build_icons_manifest.sh` to refresh `icons.json` and the `icon_key` in
`repo.json`.

## How the code is organised

Each directory under `src/` is one concern of the daemon, named for what it
does. Directories hold files only, and files include each other by full path
(`#include "game_detection/title_id.h"`).

| Directory | Responsibility |
| --- | --- |
| `daemon/` | Entry point and the main loop that ties the others together. |
| `control_panel/` | The web page and its small HTTP server. |
| `presence_card/` | What the card says: text lines, artwork, plain-card fallback. |
| `game_watch/` | Noticing when the running game changes. |
| `game_detection/` | Which title ID is running right now. |
| `game_metadata/` | Turning a title ID into a game name. |
| `game_artwork/` | Finding a public cover image for a title. |
| `shown_game/` | Which game the card is about: the running one, a picked one, or none for a hidden game. |
| `play_history/` | Which games were played here and for how long. |
| `discord_gateway/` | The Gateway session: Hello, Identify, heartbeat, presence, backoff. |
| `discord_api/` | Discord REST calls: image registration, application icon. |
| `self_update/` | Checking for and installing newer versions through PS5 Payload Manager. |
| `network_watch/` | Noticing Rest Mode and the network dropping, coming back or changing address, so the panel and the Discord link recover on their own. |
| `console_info/` | Facts about the console itself, such as its firmware version. |
| `runtime_state/` | Live settings and status shared by the daemon and the panel. |
| `config/` | Reading and writing `config.ini`. |
| `websocket/` | RFC 6455 handshake, frames and message reassembly. |
| `http_client/` | One-shot HTTPS requests. |
| `dns/` | Asking a public DNS server directly when the console's DNS blocks a host. |
| `tls/` | Verified TLS connection (Mbed TLS) and the trusted root certificates. |
| `json/` | Minimal JSON reading and writing. |
| `journal/` | The rotating log file. |
| `toast/` | PS5 toast notifications. |
| `storage/` | The data directory and whole-file reads. |
| `clock/` | Monotonic time, wall-clock time and sleeping. |

`daemon` and `control_panel` sit at the top and only meet through
`runtime_state` and `play_history`. `game_watch` reports what is running and
`shown_game` turns that into what the card is about, so everything in
`presence_card` works the same for a real game and a picked one. `self_update` runs on its own thread and talks only to
Payload Manager; the panel reads its progress and passes on button presses.
`network_watch` also runs on its own thread: when the console wakes from Rest
Mode or its address appears, changes or disappears, the panel re-opens its
port and the daemon drops its Discord connection and opens a new one at once,
as PS5 Payload Manager does for its own server.
Below them, dependencies point one way:
`presence_card` → `game_artwork` / `discord_api` → `http_client` → `tls`, and
`discord_gateway` → `websocket` → `tls`.

## Known limits

- A game that is suspended in the background (PS button pressed) still counts
  as running, as it does on PSN.
- Cover art depends on Sony's public servers having an image for the title;
  homebrew and some regional releases have none, and then only the badge shows.
- `tls/trust_anchors.c` embeds the root certificates that Discord and the
  PlayStation servers chain to today. If one of them moves to a different
  certificate authority, regenerate it with `tools/generate_trust_anchors.sh`.
