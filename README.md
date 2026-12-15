<p align="center">
  <img src="assets/banner.jpg?v=2.2.0" alt="ViceTuner — GTA VI FPS Unlocker, Frame Generation, PS5 ReShade & Live Tuner" width="100%" />
</p>

<p align="center">
  <a href="https://github.com/HSgod/ViceTuner/releases/latest"><img src="https://img.shields.io/github/v/release/HSgod/ViceTuner?style=flat-square&color=ff3b9a&label=version" alt="Latest Version" /></a>
  <a href="https://github.com/HSgod/ViceTuner/releases"><img src="https://img.shields.io/github/downloads/HSgod/ViceTuner/total?style=flat-square&color=ff8a2b&label=downloads" alt="Total Downloads" /></a>
  <img src="https://img.shields.io/badge/PS5%20Base%2FSlim%2FPro-jailbroken-22d3ee?style=flat-square" alt="PS5 Base/Slim/Pro jailbroken" />
  <a href="https://github.com/HSgod/ViceTuner/actions/workflows/build.yml"><img src="https://img.shields.io/github/actions/workflow/status/HSgod/ViceTuner/build.yml?branch=main&style=flat-square&label=build%20%26%20tests" alt="Build and Tests" /></a>
  <a href="https://discord.gg/Gv3dtgbc8"><img src="https://img.shields.io/badge/Discord-Join-5865f2?style=flat-square&logo=discord&logoColor=white" alt="Discord" /></a>
</p>

# ViceTuner *(formerly GTA VI FPS Unlocker)*

An `.elf` runtime payload for jailbroken **PlayStation 5** & **PS5 Pro** consoles with **standalone PS5 Anti-Lag** for GTA VI. This branch keeps the GTA VI FPS unlocker, 120 Hz support, PS5 ReShade, camera/world controls and Web UI, but **Frame Generation is deliberately disabled**. Anti-Lag works at native 30/40/60 FPS and does not reserve the 64 MB FrameGen pool or register extra swapchain buffers.

## Features

| Feature | What you get in-game |
|---|---|
| **FPS Unlocker, DRS & 120 Hz** | Unlock 30 FPS up to `40 / 60 FPS` (or `30 -> 60` / `40 -> 80` / `40 -> 120 FPS` with FrameGen) with exact 1.0x `fwTimer` speed, custom `TAA2U` (Base PS5) / `PSSR` (PS5 Pro) render scale (`res_pct`), **Live Dynamic Resolution Scaling (`drs`)**, `1080p`/`1440p` output, automatic HDMI 120 Hz with 60 Hz fallback (with 30 s wait + `RegisterBuffers2` fallback), **universal 120 FPS in Map menu**, **DualSense `L1 + R1 + D-Pad` shortcuts** (30 FPS Minigame toggle, live ReShade preset cycling, live FG mode switch), `pro_highres`/`base_highres`, zero-cost AOB fallback, and `CE-108255-1` close-game fix. |
| **Standalone PS5 Anti-Lag** | Hooks only `sceAgcDriverSubmitDcb`, reads the command list's terminal GPU `PKT3_RELEASE_MEM` EOP fence, submits the current work, then waits briefly for the previous submission. The CPU queue is kept close to one in-flight GPU frame. Works without Frame Generation, interpolation, extra swapchain buffers, shader dispatch or the 64 MB FG memory reservation. Controlled by `reflex=1` and can be toggled live in the Web UI. |
| **Web UI (`:6160`), Telemetry & Media Tile** | Minimalist PS5-style Web UI (`http://<PS5-IP>:6160`) with a dedicated **Frame Generation** section, **hardware-filtered PS5 Fat/Slim & Pro presets** (`CFI-7xxx` / 18 GB / PSSR Pro detection), live **VRR ON/OFF** status badge, **Live Frame-Time Graph**, **CPU/SoC temperatures**, DualSense-friendly `−`/`+` steppers, and a PS5 home Media Tile shortcut. Automatically migrates legacy `/data/gtavi-unlockfps/fps.txt`. |
| **PS5 ReShade & Live Telemetry** | Real-time PostFX calibration—not just simple color tints. Switch between **16 zero-flicker Timecycle profiles** (*Stock, Vice City Neon, Crisp & Clear, Filmic Cinema, Clear Night, Miami Sunset, OLED True Black, Natural Daylight, Gritty Liberty, Neo-Noir B&W, Cyberpunk 2084, 80s VHS Retro, Tropical HDR, Teal & Orange, Vintage Sepia, Emerald Cinema*) and fine-tune **Saturation, Exposure, Color Temperature, and Bloom** plus **4 toggles** (*Vignette, Film Grain, Chromatic Aberration, Lens Distortion*)—all persisted in `config.txt`—alongside a **Live FPS counter**. |
| **Live Camera & World Controls** | Adjust camera FOV (`0.70x–1.40x`) and **21:9 / 32:9 Ultrawide** simultaneously live, toggle **Anti-Downgrade** (Sky Fix, LOD Lock, Action-Mode Quality Lock), and control **Dynamic Weather** (`weather_fix=1..5`: chapter-aware `Auto` or seasonal cycles `Foggy / Rainy / Sunny / Stormy` — transitions gradually over a few minutes, not instant). |

## Requirements & Compatibility

* Jailbroken PlayStation 5 or PS5 Pro
* **Grand Theft Auto VI (`PPSA01547`, `PPSA29660`, `PPSA38500` — `v01.002.001` & `v01.002.002`)**
* **Compatible with `VI-Patch` & `CheatRunner`:** FrameGen and VRR LFC run from a clean game-private `.prx` tail (`libc.prx`), and all small `eboot.bin` hooks sit in `0x08F6B400–0x08F6B62F` — completely clear of `VI-Patch`'s `caves.map` (Gyro Aim, Custom Radio, Freecam, Gore, Character Swap, etc.), `RawAim`, and `CheatRunner`. When running alongside `VI-Patch`, simply disable duplicate features (FPS/Res, 120 Hz, Weather Fix, FOV/Ultrawide) in one of the two mods.

## Download

* **Direct download:** Grab the latest prebuilt `ViceTuner_v*.elf` from [**Releases**](https://github.com/HSgod/ViceTuner/releases/latest).
* **PS5 Payload Manager (auto-updates):**
  1. Open **PS5 Payload Manager** -> **Settings** -> enable **Multiple Payload Sources**.
  2. Go to **Manage Sources** -> **+ Add Source**.
  3. Paste:
     ```
     https://raw.githubusercontent.com/HSgod/ViceTuner/main/repo.json
     ```

## Usage

1. Send `ViceTuner_v*.elf` to your PS5 via **PS5 Payload Manager** (PLDMGR), `etaHEN`, or `elfldr` (port `9021`).
2. A PS5 notification appears with your Web UI address: **`ViceTuner v2.3.2` / `Ready at http://<PS5-IP>:6160`**.
3. Open `http://<PS5-IP>:6160` on your phone, PC, or PS5 browser (`http://127.0.0.1:6160`) to adjust boot options (**Performance** tab) before launching GTAVI *(or edit `/data/vicetuner/config.txt` directly)*.
4. Launch **GTAVI** *(start the payload **before** launching the game so 120 Hz negotiation, Anti-Lag hook installation, `TAA2U`/`PSSR` scaling, and boot quality tweaks apply before init)*.
5. Use the **Performance**, **Visual Presets**, **ReShade**, and **Camera & World** tabs live in-game—most options apply instantly without restarting. Sending the payload again automatically replaces any running daemon instance.

## Configuration & Presets

Settings are stored in `/data/vicetuner/config.txt` *(existing `/data/gtavi-unlockfps/fps.txt` configs are migrated automatically on first run)*.

* **[SETUP.md](SETUP.md)** — full list of all config options, `res_pct` resolution reference table, and memory limit guide.
* **[SETTINGS.md](SETTINGS.md)** — ready-to-use presets for **PS5 Fat/Slim** & **PS5 Pro** and how to combine `output_res` with `res_pct`.

Logs are saved to `/data/vicetuner/vicetuner.log`.

## Standalone Anti-Lag

This branch separates the PS5 Reflex-style queue limiter from Frame Generation. It does **not** create generated frames, allocate the 64 MB FG pool, alter the game's swapchain, or change the game's FPS cap.

The runtime hooks `sceAgcDriverSubmitDcb`, extracts the GPU EOP fence from the submitted command list, submits the current work, and then waits briefly for the previous EOP fence. The wait is capped at 120 checks with 100 µs sleeps (a nominal 12 ms check budget); if the previous frame is still running, the hook times out and lets the game continue. The purpose is to keep the CPU from building a deep queue ahead of the GPU.

Anti-Lag is ON by default in this branch. Toggle **Performance → PS5 Anti-Lag**, or set `reflex=1` in `/data/vicetuner/config.txt`. Set `reflex=0` to disable it. The switch is applied live. Existing configs that explicitly contain `reflex=0` remain OFF until changed.

**Important:** this is a native PS5 GPU-fence queue limiter inspired by the purpose of Reflex/Anti-Lag; it is not NVIDIA Reflex SDK. The claimed input-lag reduction depends on the game's CPU/GPU bottleneck and must be measured on-console.

## Community & Bug Reports

Have a bug to report, need help with settings, or want to share test results? Join the Discord server: https://discord.gg/Gv3dtgbc8.

## Known Issues

* **Expanded HUD (D-Pad Down) fallback (engine limitation):** While holding D-Pad Down to expand the HUD/minimap, GTA VI's RAGE engine clears the velocity buffer to `-10000` sentinels (leaving no motion vectors for the shader to interpolate), so Frame Generation safely falls back to native base FPS (e.g. 40 FPS) until the overlay closes. Because the game itself does not output motion vectors during this overlay, this cannot be fixed inside the FG shader.
* **`lod_lock=1` driving micro-stutter / rubberbanding:** Enabling `lod_lock=1` (Anti-Downgrade) can cause brief game-clock slowdowns or rubberbanding while driving fast as world streaming catches up. Keep `lod_lock=0` if you notice uneven driving motion.
* **HDR mismatch (PS5 System vs GTA VI in-game):** Keep **HDR** matched between PS5 System Settings and GTA VI in-game settings (both ON or both OFF, or PS5 HDR set to *On When Supported*) when using Frame Generation to avoid viewport/camera placement issues or crashes on HDR↔SDR mismatch.
* **Frame Generation ghosting (both modes):** Some ghosting can still appear in both **Smooth** (`fg_mode=1`) and **Low-Latency** (`fg_mode=0`) modes — noticeably reduced in **Smooth** (mostly subtle around the character silhouette during camera pans), and more visible in **Low-Latency** due to single-frame forward extrapolation. Report any bugs via **GitHub Issues** or **Discord** and attach `/data/vicetuner/vicetuner.log`.

## Thermals & Temperatures

Unlocking the 30 FPS cap (especially combined with a lower `res_pct`) removes the idle time between frames, so the PS5 CPU/SoC runs at sustained full load—similar to native 60 FPS titles. Seeing **5–8 °C higher CPU temperatures** compared to stock 30 FPS is expected.

* The PS5's Zen 2 APU is rated up to ~100–105 °C `TjMax` with built-in hardware thermal protection.
* If your console reaches **~88–90 °C** (especially if it already runs at 80–83 °C at stock 30 FPS), check for **dust buildup, restricted airflow, or dry/shifted liquid metal** on older PS5 Fat units.
* **Recommended steps if temps are high:**
  * Adjust your fan curve / target temperature via **etaHEN / PS5 Fan Control**.
  * Ensure open ventilation and clean the heatsink/fan of dust.
  * Optionally raise `res_pct` (e.g. `55`–`60`) or lower `fps` to reduce sustained CPU load.

## Building from Source

### Docker (macOS / Linux / Windows)
```sh
chmod +x build.sh
./build.sh
```
The compiled `.elf` is written to `src/`.

### Local `ps5-payload-sdk`
```sh
export PS5_PAYLOAD_SDK=/opt/ps5-payload-sdk
cd src
make
```

### GitHub Actions
Every code push automatically runs host unit tests and builds the payload via `.github/workflows/build.yml`; pushes to `main` also publish the `.elf` to **Releases** and update `repo.json`.

## Credits

* **[armanate](https://github.com/armanate/rdr2-60fps-runtime-patcher)** — runtime payload architecture, process/context verification, and DMAP page-table write logic.
* **[OverkillLabs3](https://github.com/OverkillLabs3)** — `pro_highres` PS5 Pro heap expansion, even render-resolution rounding (`compute_resolution`), resolution unit tests ([PR #16](https://github.com/HSgod/ViceTuner/pull/16)), and full mapping of all 108 `fwGraphicsSettings` / `fwAdvancedGraphicsSettings` offsets & runtime globals ([Issue #20](https://github.com/HSgod/ViceTuner/issues/20)).
* **[joshdurum](https://github.com/joshdurum)** — 60 Hz FrameGen VSync pacing, self-correcting VBlank phase-nudge, and photometric anti-ghosting guards ([PR #45](https://github.com/HSgod/ViceTuner/pull/45), [PR #52](https://github.com/HSgod/ViceTuner/pull/52)).
* **[AndrewsK30](https://github.com/AndrewsK30)** — Frame Generation buffer preservation across `sceVideoOutRegisterBuffers2` re-registrations and temporal motion validation anti-ghosting ([PR #55](https://github.com/HSgod/ViceTuner/pull/55), [PR #56](https://github.com/HSgod/ViceTuner/pull/56)).
* **[S01anum](https://github.com/S01anum)** — flip-rate VRR LFC (`lfc=1`) implementation and scheduler tests ([PR #69](https://github.com/HSgod/ViceTuner/pull/69)).
* **[Andrea17982](https://github.com/Andrea17982)** — Anti-Downgrade config persistence, Docker `build.sh` fix, and `.rodata`-based Sky & Side Darkening Fix ([PR #70](https://github.com/HSgod/ViceTuner/pull/70), [PR #71](https://github.com/HSgod/ViceTuner/pull/71), [PR #74](https://github.com/HSgod/ViceTuner/pull/74)).
* **[CaiMiao](https://github.com/CaiMiao)** — moving daemon `PID_PATH` to `/system_tmp` ([PR #63](https://github.com/HSgod/ViceTuner/pull/63)).
* **[TheaCriminal](https://github.com/TheaCriminal)** — additional `fwTimer` / region offsets referenced from the XML patch.
* **[Eizovoid](https://github.com/Eizovoid/gta-vi-ps5-patches)** — root-cause lead for the `CE-108255-1` close-game error (reimplemented here as a full `SPACECHECK00.dat` probe bypass).
* **[illusionyy](https://github.com/illusionyy/ps-patch-system)** — original HDMI 120 Hz output negotiation method (`sceVideoOutIsOutputSupported` / `sceVideoOutConfigureOutput` mode `15`), rewritten here as a fast direct-GOT hook with automatic 60 Hz fallback.
