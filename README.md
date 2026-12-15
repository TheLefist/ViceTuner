# Anti-Lag Minimal (PS5)

A minimal PS5 payload that installs only the standalone GPU EOP queue limiter for **GTA VI**.

## What it does

- Watches for GTA VI with Title ID PPSA38500.
- Waits for the game's sceAgcDriverSubmitDcb import slot to become available.
- Installs one hook on that function.
- Reads the terminal GPU RELEASE_MEM EOP fence from the submitted command buffer, submits the current buffer, and briefly waits for the previous EOP fence.
- Keeps running in the background so it can attach again after the game is restarted.

The wait is bounded to 120 x 100 microseconds (nominally up to 12 ms). This is a GPU queue limiter inspired by low-latency techniques; it is not NVIDIA Reflex SDK and does not guarantee a specific input-latency reduction. Actual results must be measured in-game.

## What is deliberately not included

No FPS unlock, frame generation, LFC, HDMI 120 Hz negotiation, resolution scaling, graphics-quality patches, weather/camera controls, ReShade, DualSense shortcuts, web server, UI, configuration system, or telemetry panels.

## Supported game profile

The hook address comes from the existing PPSA38500 profile documented for AppVer 01.000.000 through 01.002.002. The payload rejects other Title IDs and checks the resolved libSceAgcDriver export against the GOT value when that export is available. Do not assume compatibility with later game updates until the profile is re-verified.

## Installation and logs

Build the payload through the Build Anti-Lag Minimal GitHub Actions workflow and load the resulting AntiLag_Minimal_v1.0.0.elf with your PS5 payload loader. It can be started before or after GTA VI; it waits for the game if necessary.

Log file: /data/vicetuner/antilag-minimal.log

The payload uses the same single-instance lock as the previous ViceTuner build, so loading it replaces an already-running ViceTuner/Anti-Lag payload instance.

## Build locally

    cd src
    PS5_PAYLOAD_SDK=/opt/ps5-payload-sdk make

License: GPL-3.0-only.
