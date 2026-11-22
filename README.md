# Diabetes Clock

A $50 pixel clock that shows live CGM glucose readings across the room, with an urgent-low alarm that keeps sounding until someone responds.

**[Install it and preview the clock faces](https://josephfanpm.github.io/Blood-Sugar-Clock/)** · [User guide](docs/USER_GUIDE.md) · [Product spec](docs/PRD.md)

Diabetes Clock is my fork of [Nightscout Clock](https://github.com/ktomy/nightscout-clock) by Artiom Kenibasov ([@ktomy](https://github.com/ktomy)) and its contributors, licensed under [LGPL-2.1](LICENSE). Upstream built the firmware, the data sources, the settings page and the alarm system. This README covers what I changed and why.

### Current version: 1.1.2

<!-- TODO(Joseph): add a photo or short GIF of the clock in use. The settings screenshots in docs/images still show the upstream 16-face UI, so they are not embedded here. -->

## Problem

People with Type 1 diabetes, and the people who care for them, rely on a continuous glucose monitor (CGM). Its readings live in a phone app, so checking means picking up and unlocking a phone. At night, a missed low is the dangerous case.

Nightscout Clock already solved the glanceable display. Using it day to day, I hit four gaps:

| Gap | Effect |
| --- | ------ |
| A data source could stop sending readings without reporting an error | The clock showed stale data until someone restarted it by hand ([861472a](https://github.com/josephfanpm/diabetesclock/commit/861472a)) |
| Urgent low played once, waited 5 minutes, and four different events could silence it for good | The most safety-critical alert could go quiet without anyone pressing a button ([dc2951d](https://github.com/josephfanpm/diabetesclock/commit/dc2951d)) |
| Setup meant joining a separate `nsclock` Wi-Fi network on a phone | The installer had a Wi-Fi step, but the clock dropped its messages ([30758c6](https://github.com/josephfanpm/diabetesclock/commit/30758c6)) |
| 16 faces, many of them novelty faces | Lots of choice for a device whose job is one number and one alarm ([b5894ab](https://github.com/josephfanpm/diabetesclock/commit/b5894ab)) |

<!-- TODO(Joseph): add one real line on how you found these (for example, the night the urgent low went quiet). It's stronger than the table alone. -->

## Target users

- **Primary:** an adult with Type 1 diabetes who wants glucose visible from bed or a desk without a phone. I live with Type 1 diabetes and built this for myself first.
- **Secondary:** a parent or partner watching someone else's glucose, the audience Nightscout Clock was built for.

Both need a CGM that shares data through Dexcom Share, Nightscout, LibreLink Up or Medtrum EasyFollow.

## Solution

Firmware for the [Ulanzi TC001](https://www.ulanzi.com/products/ulanzi-pixel-smart-clock-2882), installed from the browser over USB. It fetches the latest reading, shows it with a trend arrow and range color, and sounds high, low and urgent-low alarms.

What this fork changes:

- **Urgent low that doesn't stop.** Replays back to back until a button is pressed, on every face, through Wi-Fi drops and missing data.
- **Self-recovery.** Restarts and signs in again after 15 minutes without a new reading.
- **Five focused faces.** Value and delta, Weather, Glucose graph and value, Current time and BG value, Time only. All on by default.
- **Weather face.** City, icon and temperature from Open-Meteo, with city suggestions and location fill-in on the settings page.
- **Wi-Fi in the installer.** Pick a network right after flashing. The `nsclock` network stays as a fallback.
- **Face previews.** The install page draws every face on a simulated 32x8 display with the firmware's own font, before you buy or flash anything.

## My role

Product owner and sole maintainer of this fork. Since forking upstream 1.1.2 on 2026-10-29, I've made [12 commits](https://github.com/josephfanpm/diabetesclock/commits/main?author=josephfanpm). I chose the problems, set scope and specified the behavior. The code was written with Claude as a coding partner, as the `Co-Authored-By` trailers show.

<!-- TODO(Joseph): add how you test changes (on your own clock overnight, with scripts/ns_emulator.py, etc.) if you want to claim it. -->

## Key decisions and trade-offs

| Decision | Alternatives | Chose | Gave up | Why |
| -------- | ------------ | ----- | ------- | --- |
| How urgent low behaves | Keep the shared repeat interval; add an urgent-only setting | Replay until a button press. Ignore the Time only face, Wi-Fi drops and stale data. Stop on its own only on a fresh reading above the threshold. Never inherit another alarm's snooze. | User control over urgent-low repetition, and the Time only face's promise of silence | A missed urgent low is the worst failure this device can have. A noisy alarm costs one button press. ([dc2951d](https://github.com/josephfanpm/diabetesclock/commit/dc2951d)) |
| Recovering from silent data stalls | Fix each source's session handling; ask the user to restart | Restart automatically after 15 minutes with no new reading | A short blackout during restart, and less pressure to find each root cause | Sources can stop without an error (expired session, hung connection). One rule covers every source and needs nobody awake. ([861472a](https://github.com/josephfanpm/diabetesclock/commit/861472a)) |
| Face catalog | Keep all 16 upstream faces; hide some | Keep 4 upstream faces, add Weather, turn all 5 on by default | Rainbow, character and dark faces; easy merges from upstream | Fewer faces to preview, document and keep working. ([b5894ab](https://github.com/josephfanpm/diabetesclock/commit/b5894ab), [b4ddd7e](https://github.com/josephfanpm/diabetesclock/commit/b4ddd7e)) <!-- TODO(Joseph): confirm the reason in your own words; the commit records what changed, not why. --> |
| Wi-Fi setup | Keep the phone-joins-`nsclock` flow | Fix the installer's Improv step (buffer too small for a name and password, no reset between messages) and keep `nsclock` as a fallback | Little; a bit more firmware to maintain | Removes the most confusing setup step without stranding anyone whose browser skips it. ([30758c6](https://github.com/josephfanpm/diabetesclock/commit/30758c6)) |
| Weather data and location | Keyed weather API; typed city only | Open-Meteo (no account or key), city suggestions, location from the internet address | Exact location on the clock's settings page | No key to leak or expire on a device in someone's home. Browsers share exact location only over HTTPS, and the clock's page is plain HTTP. ([b5894ab](https://github.com/josephfanpm/diabetesclock/commit/b5894ab), [01e9ccc](https://github.com/josephfanpm/diabetesclock/commit/01e9ccc)) |

Alternatives are the obvious options for each problem. The linked commits record the choice and its reasoning.

## Success metrics

**Measured so far:** nothing. The firmware has no telemetry, and the repo has no usage data or user feedback yet. The debug log is a 16 KB in-memory buffer in debug builds only, and it clears on restart.

**KPIs I'd track** (proposed, not yet measured):

| KPI | Target direction | What it would take |
| --- | ---------------- | ------------------ |
| Urgent lows that end with a button press or a recovered reading | 100% | A persistent event counter on the clock |
| Hours per week showing stale data | Near zero | Same counter: time since last reading |
| Self-restarts per week | Low and steady; a rise points to a source worth fixing at the root | Same counter |
| Minutes from unboxing to first reading | Down, after the installer Wi-Fi fix | Time a fresh setup <!-- TODO(Joseph): record a before/after timing if you want a real number. --> |
| Installs | Up | GitHub traffic on the install page <!-- TODO(Joseph): check whether repo traffic is worth citing. --> |

## Roadmap

| | Item | Source |
| - | ---- | ------ |
| **Now** | Run the urgent-low change through real overnight lows | Shipped in [dc2951d](https://github.com/josephfanpm/diabetesclock/commit/dc2951d) |
| **Now** | Pull upstream fixes made since the fork: LibreLinkUp TLS handshake ([#260](https://github.com/ktomy/nightscout-clock/pull/260)), "Switch face now" card ([#232](https://github.com/ktomy/nightscout-clock/pull/232)) | [Upstream](https://github.com/ktomy/nightscout-clock) 1.2.0 |
| **Next** | Add a persistent event counter so the KPIs above can be measured | Success metrics |
| **Next** | Regenerate the settings screenshots for the five-face UI | [docs/images](docs/images) still shows 16 faces |
| **Next** | Cut a release with its own version and changelog | Still labelled upstream 1.1.2; [scripts/release.py](scripts/release.py) handles it |
| **Later** | Make urgent glucose ranges configurable | `TODO` in [BGDisplayManager.cpp](src/BGDisplayManager.cpp) |
| **Later** | More data sources | Upstream TODO list |

## Technical overview

```
CGM cloud (Dexcom / Nightscout / LibreLink Up / Medtrum)
        │ HTTPS, polled
        ▼
BGSourceManager ──► BGDisplayManager ──► 32x8 LED matrix
        │
        ▼
BGAlarmManager ──► buzzer          ServerManager ──► settings page (web/src)
```

- **Stack:** C++ on ESP32 (Arduino framework, PlatformIO). Settings page in plain HTML, CSS and JavaScript with no npm packages, built by [web/build.mjs](web/build.mjs) and served from the clock's LittleFS. Browser installer on GitHub Pages ([www/](www)).
- **Data sources:** one class per provider behind [BGSource](src/BGSource.h), run by [BGSourceManager](src/BGSourceManager.cpp), which also owns the 15-minute self-restart.
- **Alarms:** [BGAlarmManager](src/BGAlarmManager.cpp) ticks outside the Wi-Fi check in [main.cpp](src/main.cpp), so a dropped connection can't cut off a sounding alarm.
- **Faces:** one class per face, registered with a stable ID in `BGDisplayManager::setup()`. [Weather](src/BGDisplayFaceWeather.cpp) gets its data from [WeatherManager](src/WeatherManager.cpp).
- **Wi-Fi setup:** Improv over serial in [improv_consume.cpp](src/improv_consume.cpp).
- **Previews:** [www/preview/faces.js](www/preview/faces.js) redraws the face layouts in the browser with the firmware's font.
- **CI:** GitHub Actions builds firmware and filesystem on every push to `main` ([build.yaml](.github/workflows/build.yaml)) and publishes release and debug builds to GitHub Pages on tags ([build_release.yml](.github/workflows/build_release.yml)). No automated tests.

## Getting started

- **Use it:** the [install page](https://josephfanpm.github.io/Blood-Sugar-Clock/) (Chrome or Edge, USB-C cable), then the [user guide](docs/USER_GUIDE.md) for install steps, updates, faces, alarms and settings.
- **Fix it:** the [troubleshooting guide](TROUBLESHOOTING.md).
- **Build it:** [CONTRIBUTING.md](CONTRIBUTING.md) for PlatformIO setup, build scripts and releases. [AGENTS.md](AGENTS.md) describes the repo layout.

## Credits and license

Built on [Nightscout Clock](https://github.com/ktomy/nightscout-clock) by Artiom Kenibasov and contributors, including Nishan (alert windows, alarm sound presets, repeat interval), adamecker, Waldo Kilian, Chris McConnell and others in the git history. Weather from [Open-Meteo](https://open-meteo.com/).

Licensed under [LGPL-2.1](LICENSE), same as upstream.

**Not a medical device.** Always confirm readings with your CGM app or meter.
