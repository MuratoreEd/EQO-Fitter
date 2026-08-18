# EQO-Fitter

A minimalist, dark-mode Windows desktop app that helps you find your optimal
equalizer settings by ear. EQO-Fitter is a wizard-style frontend for
[EqualizerAPO](https://sourceforge.net/projects/equalizerapo/): it writes
`GraphicEQ` profiles to `config.txt` in real time (with automatic backups)
while you listen to your own music.

Native C++20 · Qt 6 / QML · miniaudio (WASAPI) · DWM Mica backdrop

<p align="center">
  <img src="docs/screenshot-welcome.png" width="49%" alt="EQO-Fitter welcome screen with live EqualizerAPO detection" />
  <img src="docs/screenshot-calibration.png" width="49%" alt="Loudness calibration — the volume-anchor step" />
</p>

## Calibration routes

- **Preference Matcher** — Layer 1 offers five baseline target curves
  (Flat Studio, Harman Warmth, Warm & Smooth, V-Shaped, Vocal Presence);
  every click is applied instantly so you hear it in whatever is playing.
  Layer 2 refines the winner with subtle offsets (sub-bass, bass slope,
  presence, air).
- **Loudness Calibration** — pulsing sine tones at 7 ISO center frequencies
  (125 Hz – 8 kHz). A volume-anchor step first plays a fixed 1 kHz reference
  and asks you to trim Windows volume until it's barely audible, pinning your
  1 kHz threshold near −60 dBFS so every band lands inside the slider range
  (and nothing can blast at full volume). You then lower a slider (−110 to
  −20 dBFS) until each tone is barely audible; if a tone is still audible at
  the slider floor, EQO-Fitter flags it and suggests turning Windows volume
  down. The thresholds map to an inverse compensation curve (relative to the
  1 kHz anchor, clamped to ±12 dB) that flattens the perceived response of
  your hardware and hearing.

## Safety lifecycle

Before every write, the current `config.txt` is copied to
`%LOCALAPPDATA%\EQO-Fitter\backups\` and logged in `history.json`; writes are
atomic (`QSaveFile`), so EqualizerAPO's live-reload can never observe a
half-written file. `APOManager::rollback()` restores any snapshot
byte-for-byte. A preamp computed from the curve's maximum boost prevents
digital clipping.

## Architecture

| Layer | Target | Contents |
|---|---|---|
| `src/core` | `eqo_core` (static, GUI-free) | `EqCurve` (band model + GraphicEQ serialization), `APOManager` (detection, installer flows, backups, atomic writes, rollback) |
| `src/audio` | `eqo_audio` | `ToneGenerator` — click-free sine via miniaudio/WASAPI |
| `src/wizard` | `eqo_wizard` | `WizardController` (transition-table FSM), `PreferenceMatcher`, `LoudnessCalibrator` |
| `src/platform` | app | `WindowEffects` — DWM Mica + immersive dark mode |
| `qml/` | app | wizard screens (QML module `EqoFitter`) |
| `tests/` | `core_tests` | console harness; sandbox by default, `--live` for the real install |

EqualizerAPO detection reads `HKLM\SOFTWARE\EqualizerAPO` (`InstallPath`,
`ConfigPath`) with the standard path as fallback. The endpoint selector is
launched via `DeviceSelector.exe` (APO ≥ 1.4) or `Configurator.exe` (older).

## Building

Prerequisites: Visual Studio 2022+ (MSVC x64), CMake ≥ 3.24, Ninja, and
Qt 6.8+ MSVC binaries (e.g. via `pip install aqtinstall` then
`aqt install-qt windows desktop 6.10.3 win64_msvc2022_64 -O C:\Qt`).
Adjust `CMAKE_PREFIX_PATH` in `CMakePresets.json` if Qt lives elsewhere.

From an *x64 Native Tools* prompt (or any shell after `vcvars64.bat`):

```
cmake --preset default
cmake --build build
```

Run the tests (sandboxed, never touches your real config):

```
build\core_tests.exe
```

`build\core_tests.exe --live` additionally smoke-tests against the real
installation — it applies a test curve and rolls it back, leaving
`config.txt` byte-identical.

Run the app during development with Qt's bin directory on `PATH`:

```
set PATH=C:\Qt\6.10.3\msvc2022_64\bin;%PATH%
build\EQOFitter.exe
```

For a distributable folder use
`C:\Qt\6.10.3\msvc2022_64\bin\windeployqt.exe --qmldir qml build\EQOFitter.exe`.

### Editing the UI without rebuilding (dev mode)

The QML is compiled into the executable, so a normal run ignores edits to the
`qml/` sources until you rebuild. Set `EQO_QML_DIR` to the `qml/` folder and the
app loads the interface straight from disk instead — edit a `.qml` file, relaunch,
see the change, no C++ compile:

```
set PATH=C:\Qt\6.10.3\msvc2022_64\bin;%PATH%
set EQO_QML_DIR=%CD%\qml
build\EQOFitter.exe
```

The `qml/qmldir` file registers the `Theme` singleton for this filesystem path;
the compiled build ignores it. Unset `EQO_QML_DIR` (or start a fresh shell) to go
back to the built-in UI. Colors, radius, and spacing live in `qml/Theme.qml`;
per-component look in `Card.qml` / `PrimaryButton.qml`; page layout in
`WizardScreen.qml`.

## License

Released under the [MIT License](LICENSE). The vendored
[miniaudio](https://github.com/mackron/miniaudio) single-header library is in
the public domain (MIT-0).
