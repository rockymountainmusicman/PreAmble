# PreAmble

Eleven microphone preamps in one plugin, by Umberfield Audio. VST3 and a standalone app for Windows, Mac and Linux, and an Audio Unit
for the Mac. PreAmble is a working title.

- [The manual](docs/MANUAL.md)
- [What each model measures](docs/MEASUREMENTS.md)

## Building

CMake 3.22 or later and a C++20 compiler. JUCE 8.0.12 is fetched by itself.

    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release --parallel 4
    ctest --test-dir build -C Release --output-on-failure

`EngineTest` measures every model and needs no JUCE. `cmake --build build --target FaceShots` makes a program that draws the
eleven panels to PNG and checks presets, saved state and mono.

- `Source/dsp/PreambleEngine.h` the models, their controls and presets
- `Source/dsp/Filters.h`, `Source/dsp/Adaa.h` filters that keep their shape near Nyquist, and curves without oversampling
- `Source/PreambleFace.h` the panels, drawn in code

## Installing (Windows, Mac and Linux)

Every push builds all three on GitHub. Open the run under **Actions** and download from its artifacts:

- **PreAmble-Windows** (from *Build*): run `PreAmble-Setup.exe`. The VST3 goes to `C:\Program Files\Common Files\VST3\Umberfield Audio`,
  the app to `C:\Program Files\Umberfield Audio`, with a Desktop shortcut if you want one. The app offers ASIO drivers.
- **PreAmble-Mac** (from *Build Mac*): open `PreAmble-Mac.pkg`, for Intel and Apple Silicon, macOS 11 or later. It is not signed
  with an Apple developer account, so the first time macOS blocks it: open *System Settings > Privacy & Security* and click
  *Open Anyway*.
- **PreAmble-Linux** (from *Build*): unpack `PreAmble-Linux.tar.gz` and run `./install.sh`. `./install.sh --uninstall` removes it.
  Built on Ubuntu 24.04 (needs glibc 2.39 or later).

## Bookends

The strip along the bottom puts the two amplifiers of Umberto's hand-built pedal around the whole plugin: a MOSFET booster with a
fixed 5k resistor in front and a Fetzer Valve JFET stage behind, with a volume knob ahead of the JFET. It is off by default and then a plain wire, so songs
saved before it sound the same. **Volume** at 0 dB is as loud as without Bookends; higher is louder and warmer. Switched on, the
two stages add about one sample of delay (0.02 ms), which is not reported to the host. Factory presets leave the strip as it is.
