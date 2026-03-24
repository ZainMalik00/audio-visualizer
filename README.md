# Audio visualizer (raylib + miniaudio)

An audio visualizer tool to view audio signals in a fun way. Works with an audio interface. Designed with Guitar in mind. Vibe Coded With Cursor AI

# Detailed Explanation

C++17 app designed with Windows and MSYS2 UCRT64: pick a **capture device** (no default capture), then view waveform, level meter, and a simple spectrum. Last chosen device is saved next to the executable as `last_input_device.prefs` (still requires **Enter** to confirm on each run).

## Requirements (MSYS2 UCRT64)

Use the **MSYS2 UCRT64** terminal. Install toolchain and raylib:

```bash
pacman -S --needed \
  mingw-w64-ucrt-x86_64-gcc \
  mingw-w64-ucrt-x86_64-cmake \
  mingw-w64-ucrt-x86_64-ninja \
  mingw-w64-ucrt-x86_64-raylib \
  mingw-w64-ucrt-x86_64-curl
```

Fetch **miniaudio** (not packaged for UCRT64; use `curl` from this shell):

```bash
bash scripts/fetch_third_party.sh
```

## Build

From the project root, still in **UCRT64**:

```bash
cmake -G Ninja -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Run:

```bash
./build/audio_visualizer.exe
```

## Controls

- **Device screen:** Up / Down, PgUp / PgDn, mouse click, **Enter** to start; **F5** refresh list.
- **Visualizer:** **Esc** return to device list; **V** cycles **Classic** (spectrum + waveform + meter) → **Sparkles** (waveform peaks → particles along the strip) → **Fireworks** (12-bin chromagram + major/minor triad template match; a particle burst fires when the debounced chord label changes). Capture opens at the **device’s native sample rate** so chord frequencies match the buffer (important for line-in / USB interfaces). **Gain** does not affect chord detection.
- **Sensitivity (visual gain only; does not change interface hardware gain):** **+** / **-** (or numpad **+** / **-**) fine step; **[** / **]** coarser; **0** reset to default (40×). The HUD shows raw and scaled peak/RMS. Waveform uses `tanh` so loud hits do not clip off-screen; the RMS bar uses a soft curve so quiet input still moves the meter.

## Notes

- Do **not** call raylib `InitAudioDevice()`; capture uses miniaudio only.
- Ship `raylib.dll` next to the `.exe` if you copy the binary elsewhere (from `/ucrt64/bin`).
