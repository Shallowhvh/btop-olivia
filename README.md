<p align="center">
  <img src="Img/olivia/banner.svg" alt="btop-olivia: an unofficial Olivia Rodrigo inspired fan edition of btop++" width="100%">
</p>

<p align="center">
  <a href="https://github.com/Shallowhvh/btop-olivia/actions/workflows/build.yml"><img alt="Build" src="https://github.com/Shallowhvh/btop-olivia/actions/workflows/build.yml/badge.svg"></a>
  <a href="https://github.com/Shallowhvh/btop-olivia/releases/latest"><img alt="Release" src="https://img.shields.io/github/v/release/Shallowhvh/btop-olivia?color=b44dff&label=release"></a>
  <img alt="Platform" src="https://img.shields.io/badge/macOS-Apple%20Silicon%20(arm64)-8a3ffc">
  <a href="LICENSE"><img alt="License" src="https://img.shields.io/badge/license-Apache--2.0-c77dff"></a>
  <a href="https://github.com/aristocratos/btop"><img alt="Based on btop++" src="https://img.shields.io/badge/based%20on-btop%2B%2B%201.4.8-6c2bd9"></a>
</p>

<p align="center"><b>A purple, star-sprinkled fork of btop++ for Apple Silicon Macs, with six SOUR / GUTS era themes and extra M-series sensors.</b></p>

> [!IMPORTANT]
> **Unofficial fan project.** btop-olivia is not affiliated with, authorised, sponsored or endorsed by
> Olivia Rodrigo, her management or her record labels, nor by the btop++ authors. It contains **no**
> album artwork, photographs, lyrics or logos: every color, ASCII drawing and graphic was made for this
> project. "SOUR" and "GUTS" are named only to describe the aesthetic inspiration.

<p align="center">
  <img src="Img/olivia/screenshots/guts.png" alt="btop-olivia running with the default GUTS theme on an M4 MacBook Air" width="100%">
  <br><sub>The default <b>GUTS</b> theme running on an M4 MacBook Air. Real capture, nothing mocked up.</sub>
</p>

## Contents

- [Highlights](#highlights)
- [Themes](#themes)
- [Demo](#demo)
- [Apple Silicon readings](#apple-silicon-readings)
- [Compared with upstream btop++](#compared-with-upstream-btop)
- [Performance](#performance)
- [Install](#install)
- [Usage](#usage)
- [Configuration](#configuration)
- [CSV performance logging](#csv-performance-logging)
- [Building from source](#building-from-source)
- [Credits, license and AI disclosure](#credits-license-and-ai-disclosure)

## Highlights

- **Six built-in themes** inspired by the SOUR and GUTS eras. They're compiled into the binary, so they work without installing any files. GUTS is the default.
- **Purple gradient graphs.** Every theme has three-stop gradients for CPU, memory, network, temperatures and processes. All text colors pass WCAG contrast checks, enforced in CI.
- **Original artwork:** a dripping "btop" wordmark banner, a butterfly, and small ✦ ♡ ✦ motifs on the box borders and around the clock.
- **Minimal mode** (`shift + m`, `--minimal` or `minimal_mode = True`) removes every decoration.
- **Optional animated intro** (`--intro` or `startup_animation = True`). It lasts under 0.7 s, runs while the first sample is being collected, and any key skips it.
- **Apple Silicon panel:** performance/efficiency core usage, P/E cluster and GPU temperatures, system/GPU/CPU/ANE power, unified memory pressure and compression, thermal pressure, battery health and cycle count.
- **Session statistics** (`shift + s`): now / min / avg / max for every reading since launch.
- **CSV performance logging** for every reading, with a configurable path and interval.
- **Battery-conscious adaptive refresh:** slows down on battery, at low charge and under heavy thermal pressure.
- **Never fabricates a reading.** Anything the hardware doesn't report, or that would need root, shows `N/A`.
- **Installs next to upstream btop** as `btop-olivia`, with its own config directory. Your existing `btop` setup is left alone.
- **Same C++ architecture as upstream.** No Electron, no AI or network dependencies, no root needed.

## Themes

All six palettes are original. They live in [`tools/olivia/gen_themes.py`](tools/olivia/gen_themes.py), which generates both the embedded themes and standalone [`themes/olivia/*.theme`](themes/olivia) files. Those standalone files also work in upstream btop.

<sub>All screenshots are real captures made with <a href="tools/olivia/capture_all.sh"><code>tools/olivia/capture_all.sh</code></a> under a light synthetic CPU load. For privacy, the process list in published images is filtered to root-owned system processes (<code>-f '!^root$'</code>). macOS doesn't let an unprivileged process read their memory or CPU use, which is why that column shows 0.</sub>

| | |
|:---:|:---:|
| <img src="Img/olivia/screenshots/guts.png" alt="GUTS theme" width="100%"><br>**GUTS** (default): deep violet, black and electric purple | <img src="Img/olivia/screenshots/sour.png" alt="SOUR theme" width="100%"><br>**SOUR**: pastel lavender, soft pink and light purple |
| <img src="Img/olivia/screenshots/guts-spilled.png" alt="GUTS (spilled) theme" width="100%"><br>**GUTS (spilled)**: magenta, violet and dark pink | <img src="Img/olivia/screenshots/vampire.png" alt="vampire theme" width="100%"><br>**vampire**: black, crimson and burgundy |
| <img src="Img/olivia/screenshots/deja-vu.png" alt="deja vu theme" width="100%"><br>**deja vu**: mint green, lavender and pastel tones | <img src="Img/olivia/screenshots/favorite-crime.png" alt="favorite crime theme" width="100%"><br>**favorite crime**: muted purple, dusty pink and charcoal |

Select a theme in the options menu (`o`), or set `color_theme = "sour"` (or `guts`, `guts-spilled`, `vampire`, `deja-vu`, `favorite-crime`) in the config. The upstream `Default` and `TTY` themes and all upstream theme files are still available.

<details>
<summary><b>Contrast report</b> (from <code>python3 tools/olivia/gen_themes.py --check</code>)</summary>

Contrast ratio against each theme's background. Minimums: 7:1 for `main_fg`/`title`, 3:1 for `graph_text`, 4.5:1 for everything else.

| Theme | `main_fg` | `title` | `hi_fg` | `selected_fg` | `graph_text` | `proc_misc` | `cached_start` | `cpu_start` | `temp_start` | `cpu_end` | `temp_end` | `used_end` | `process_end` |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| guts | 15.7 | 17.9 | 6.5 | 13.6 | 6.1 | 8.2 | 4.6 | 5.4 | 5.2 | 7.3 | 6.2 | 7.6 | 6.6 |
| sour | 14.2 | 15.8 | 9.1 | 9.8 | 6.5 | 9.0 | 5.5 | 4.7 | 10.1 | 10.2 | 8.0 | 11.4 | 9.1 |
| guts-spilled | 15.8 | 18.3 | 6.6 | 12.8 | 5.7 | 7.9 | 4.5 | 5.4 | 5.8 | 6.8 | 5.4 | 7.4 | 5.9 |
| vampire | 15.5 | 18.8 | 5.7 | 15.1 | 5.5 | 6.8 | 4.6 | 5.3 | 6.6 | 6.1 | 5.5 | 5.7 | 5.4 |
| deja-vu | 15.8 | 17.3 | 13.0 | 10.4 | 8.2 | 9.3 | 5.6 | 5.6 | 12.5 | 10.2 | 9.2 | 11.0 | 9.4 |
| favorite-crime | 13.0 | 15.0 | 8.1 | 10.3 | 6.0 | 7.6 | 4.7 | 5.5 | 5.5 | 8.3 | 6.1 | 8.6 | 6.5 |

</details>

## Demo

<p align="center">
  <img src="Img/olivia/demo.gif" alt="Terminal recording: intro animation, live monitoring, session statistics and minimal mode" width="100%">
  <br><sub>Recorded with <a href="https://github.com/charmbracelet/vhs">vhs</a> on the same M4 MacBook Air: intro, live view, session statistics (<code>shift + s</code>) and minimal mode (<code>shift + m</code>).</sub>
</p>

<table>
<tr>
<td width="50%"><img src="Img/olivia/screenshots/menu.png" alt="Main menu with the btop-olivia banner"><br><sub>Main menu with the theme-colored banner</sub></td>
<td width="50%"><img src="Img/olivia/screenshots/session.png" alt="Session statistics overlay"><br><sub>Session statistics (<code>shift + s</code>)</sub></td>
</tr>
<tr>
<td width="50%"><img src="Img/olivia/screenshots/minimal.png" alt="Minimal mode"><br><sub>Minimal mode: no decorations</sub></td>
<td width="50%"><img src="Img/olivia/screenshots/options.png" alt="Options menu with the btop-olivia settings"><br><sub>Options menu (<code>o</code>) with the theme picker and btop-olivia settings</sub></td>
</tr>
</table>

## Apple Silicon readings

On Apple Silicon, the CPU box gains up to five extra rows. They only appear when the box has room, so small terminals keep the upstream layout. Each value comes from a documented or widely used macOS interface, and none of them need root:

| Row | Reading | Source | When it shows `N/A` |
|---|---|---|---|
| `P×4 … E×6 …` | Performance / efficiency cluster utilisation | Per-core usage (upstream) grouped by `cluster-type` from `IODeviceTree:/cpus` | Core types not exposed |
| `Temp` | P-cluster, E-cluster and GPU temperature | Average of the SMC `Tp*`, `Te*` and `Tg*` die sensors | SMC sensors missing, or power-gated (an idle GPU can park its sensors at ~0 °C, which is ignored) |
| `Power` | System power (`sys`) | SMC `PSTR` | Key not present |
| | GPU power | IOReport *Energy Model* `GPU Energy` (upstream sampler) | GPU sampling disabled |
| | CPU and ANE power | IOReport *Energy Model* `CPU Energy` / `ANE` | **Counters not live without root**: see below |
| | Charger input (`ac`, on AC only) | SMC `PDTR` | Key not present |
| `Mem` | Memory pressure level, kernel "free" level | `kern.memorystatus_vm_pressure_level`, `kern.memorystatus_level` | sysctl missing |
| | Compressed memory and compression ratio, wired, app memory | `host_statistics64(HOST_VM_INFO64)` | — |
| `Thermal` | Thermal pressure (nominal / moderate / heavy / trapping / sleeping) | `notify(3)` key `com.apple.system.thermalpressurelevel` | notify key missing |
| | Battery health and cycle count | `AppleSmartBattery`: `AppleRawMaxCapacity ÷ DesignCapacity`, `CycleCount` | No battery |

GPU temperature in the upstream GPU line is fixed too. Upstream shows **0 °C** on M4 because the M4 exposes no IOHID sensor labeled "GPU". btop-olivia falls back to the SMC `Tg*` sensors, and if neither source exists it hides the value instead of printing 0.

> [!NOTE]
> **CPU and ANE power show `N/A` on the M4 test machine (macOS 27.2.1).** The IOReport *Energy Model* millijoule
> counters for the CPU clusters and ANE are frozen for unprivileged processes there. The values never change
> between samples, while the nanojoule GPU counter keeps working. Apple's `powermetrics` needs root. btop-olivia
> only shows CPU/ANE power once their counters have produced a real, non-zero delta. It never estimates them.

## Compared with upstream btop++

| Feature | btop++ 1.4.8 (upstream) | btop-olivia 1.0.0 |
|---|:---:|:---:|
| CPU / memory / disks / network / processes, menus, presets, mouse, signals | ✅ | ✅ unchanged |
| Apple Silicon GPU usage, frequency and power | ✅ | ✅ |
| GPU temperature on M4 | ⚠️ shows 0 °C | ✅ SMC `Tg*` sensors |
| Performance / efficiency core utilisation | — | ✅ |
| P-cluster / E-cluster temperatures | — | ✅ |
| System power (SMC) | — | ✅ |
| CPU / ANE power | — | ✅ when the counter is live, otherwise `N/A` |
| Memory pressure, compression ratio, wired / app memory | — | ✅ |
| Thermal pressure | — | ✅ |
| Battery health and cycle count | — | ✅ |
| Session min / avg / max | — | ✅ `shift + s` |
| CSV performance logging | — | ✅ |
| Battery-conscious adaptive refresh | — | ✅ |
| Built-in themes | Default, TTY | Default, TTY + **6 Olivia Edition themes** |
| Default theme | Default | **GUTS** |
| Decorations, banner art, intro, minimal mode | — | ✅ |
| Binary / config directory | `btop` / `~/.config/btop` | `btop-olivia` / `~/.config/btop-olivia` |

## Performance

Measured on the M4 MacBook Air (16 GB, macOS 27.2.1, on battery) with [`tools/olivia/bench.sh`](tools/olivia/bench.sh). All three variants ran at the same time, each in its own 200×50 tmux session with `update_ms = 1000` and adaptive refresh off. The baseline is an unmodified btop++ 1.4.8 built from source on the same machine. Three rounds of 180 s each:

| Variant | Resident memory | CPU time per round | Average CPU |
|---|---:|---:|---:|
| upstream btop++ 1.4.8 | 14.2–14.3 MiB | 3.50–3.53 s | 1.91–1.93 % |
| btop-olivia, default (GUTS, Apple Silicon rows) | 14.5–14.6 MiB | 3.06–3.24 s | 1.67–1.77 % |
| btop-olivia, minimal (no decorations, no Apple Silicon rows) | 14.5 MiB | 2.95–3.59 s | 1.61–1.96 % |

btop-olivia uses about 0.3 MiB more memory, for the embedded themes and art. CPU use is the same or slightly lower. The likely reason: on M4, btop-olivia skips upstream's per-update IOHID scan for a GPU temperature sensor that doesn't exist, and reads SMC sensors at most every 500 ms with cached key info. Differences this small are close to measurement noise. Treat them as "no meaningful overhead", not as a speed-up.

## Install

btop-olivia needs an Apple Silicon Mac. It builds and runs on macOS 13 or later and was tested on macOS 27.2.1 with an M4. It installs as **`btop-olivia`**, so upstream `btop` keeps working as before.

### Homebrew

```sh
brew tap shallowhvh/btop-olivia https://github.com/Shallowhvh/btop-olivia
brew install btop-olivia
```

### Release binary (native arm64)

```sh
curl -LO https://github.com/Shallowhvh/btop-olivia/releases/download/olivia-v1.0.0/btop-olivia-1.0.0-macos-arm64.tar.gz
shasum -a 256 -c <(curl -sL https://github.com/Shallowhvh/btop-olivia/releases/download/olivia-v1.0.0/btop-olivia-1.0.0-macos-arm64.tar.gz.sha256)
tar xzf btop-olivia-1.0.0-macos-arm64.tar.gz
sudo cp -R btop-olivia-1.0.0-macos-arm64/{bin,share} /usr/local/
btop-olivia
```

The release binary is ad-hoc signed, not notarized. If macOS refuses to open it, run
`xattr -d com.apple.quarantine /usr/local/bin/btop-olivia`.

### From source

```sh
git clone https://github.com/Shallowhvh/btop-olivia.git && cd btop-olivia
make -j"$(sysctl -n hw.ncpu)"
sudo make install          # installs /usr/local/bin/btop-olivia and /usr/local/share/btop-olivia
```

`make uninstall` removes btop-olivia again. It never touches the files of an upstream `btop` install.

## Usage

```
btop-olivia [OPTIONS]

  --intro               Play the short animated intro
  --minimal             Minimal mode: no decorative stars, hearts or butterflies
  --csv [file]          Log every reading to a CSV file for this session
  -u, --update <ms>     Initial update interval
  -p, --preset <id>     Start with a preset (0-9)
  ... plus every upstream btop option (btop-olivia --help)
```

| Key | Action |
|---|---|
| `shift + s` | Session statistics: now / min / avg / max for every reading (`r` refreshes) |
| `shift + m` | Toggle minimal mode |
| `o`, `F2` | Options: themes and all btop-olivia settings |
| `esc`, `m` | Main menu |
| everything else | Same as upstream btop (`?` for help) |

The CPU box title shows the refresh interval actually in use. With adaptive refresh it adds the reason: `3000ms bat` (on battery), `6000ms low` (battery ≤ 20 %) or `4000ms hot` (heavy thermal pressure).

## Configuration

Config file: `~/.config/btop-olivia/btop-olivia.conf` (or `$XDG_CONFIG_HOME/btop-olivia/`). User themes: `~/.config/btop-olivia/themes/`. Log: `~/.local/state/btop-olivia.log`.

| Option | Default | Description |
|---|---|---|
| `color_theme` | `"guts"` | `guts`, `sour`, `guts-spilled`, `vampire`, `deja-vu`, `favorite-crime`, `Default`, `TTY` or any `.theme` file |
| `minimal_mode` | `False` | Remove all decorative elements |
| `startup_animation` | `False` | Play the intro on every start |
| `show_apple_silicon` | `True` | Apple Silicon rows in the CPU box |
| `adaptive_refresh` | `True` | Battery-conscious refresh interval |
| `battery_update_ms` | `3000` | Minimum interval on battery (doubled at ≤ 20 % battery) |
| `csv_logging` | `False` | Write the CSV performance log |
| `csv_log_file` | `""` | CSV path, empty for `~/.config/btop-olivia/logs/session-<date>-<time>.csv` |
| `csv_interval` | `0` | Seconds between CSV rows, `0` = every update |

All upstream btop options work as before.

## CSV performance logging

Enable it with `--csv`, `--csv ~/perf.csv` or `csv_logging = True`. Each update adds one row:

```
timestamp,unix_ms,cpu_total,cpu_p,cpu_e,cpu_temp,cpu_p_temp,cpu_e_temp,gpu_usage,gpu_temp,power_system,power_cpu,
power_gpu,power_ane,power_battery,power_adapter,mem_used,mem_app,mem_wired,mem_compressed,mem_free_level,swap_used,
battery,thermal_level,refresh_ms
```

A real excerpt (M4 MacBook Air on battery, 1 s interval):

```csv
2026-12-06T19:17:56,1796602676919,12.00,19.25,6.83,,35.48,36.07,24.00,32.21,2.26,,0.09,,2.54,0.00,8.56,5.69,1.78,1.09,81.00,0.35,52.00,0.00,1000.00
2026-12-06T19:17:57,1796602677903,3.00,1.50,4.17,28.00,37.76,36.36,5.00,32.38,2.54,,0.02,,2.03,0.00,8.57,5.69,1.78,1.09,81.00,0.35,52.00,0.00,1000.00
2026-12-06T19:17:58,1796602678910,3.00,0.50,4.50,28.00,35.79,36.17,5.00,32.27,2.13,,0.02,,1.95,0.00,8.55,5.68,1.78,1.09,81.00,0.35,52.00,0.00,1000.00
```

The first row's `cpu_temp` is empty because no CPU temperature had been sampled yet.

Unavailable readings are written as **empty fields**, never as `0`. In the sample above, CPU and ANE power are empty for that reason. Units: percent, °C, W and GiB. `thermal_level` runs from 0 (nominal) to 4 (sleeping).

## Building from source

```sh
make                       # native arm64 build -> bin/btop-olivia
cmake -B build -DBUILD_TESTING=ON && cmake --build build && ctest --test-dir build   # with unit tests
python3 tools/olivia/gen_themes.py     # regenerate the embedded themes from the palettes
python3 tools/olivia/gen_banner.py     # regenerate the README banner and icon
tools/olivia/screenshot.sh guts out.png   # real screenshot via vhs
```

Where the code lives: [`src/btop_olivia.*`](src/btop_olivia.cpp) holds the themes, artwork, intro, session stats, CSV logging and adaptive refresh. [`src/osx/apple_silicon.*`](src/osx/apple_silicon.cpp) holds the Apple Silicon sensors. Changes to upstream files are small and marked `btop-olivia:`.

## Credits, license and AI disclosure

- **btop++** by [Aristocratos](https://github.com/aristocratos) and contributors is the foundation of this project. Everything that makes btop great is their work: <https://github.com/aristocratos/btop>. If you like btop-olivia, please star and support upstream btop++. The upstream README is kept at [README.upstream.md](README.upstream.md).
- License: [Apache-2.0](LICENSE), same as upstream. [NOTICE.md](NOTICE.md) lists every modified and added file, as required by section 4.
- **AI-assisted development:** most of btop-olivia's code, artwork and documentation was written with Anthropic's Claude (Claude Code), directed and reviewed by the repository owner. Commits produced this way carry a `Co-Authored-By: Claude` trailer. Screenshots, the GIF and benchmarks were captured from the real program on real hardware.
- Upstream contributions: btop++ requires most of the code in a pull request to be written by a human (see [CONTRIBUTING.md](CONTRIBUTING.md)), so changes from this fork are **not** sent upstream as pull requests.
- Not affiliated with Olivia Rodrigo. This is a fan tribute with original art only.
