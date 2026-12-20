# MODUX Heritage A4000 — 0.2.2.2

An independent experimental ARM Linux VST2 instrument for MPC standalone, based on the GPLv3 [A-Series](https://github.com/sneak-thief/A-Series) hardware emulator by sneak-thief and contributors. Thanks to the upstream developers. Unlike MODUX Legacy, it does not run an x86 Windows DLL: the emulator is compiled for ARM and runs user-supplied original A4000 firmware.

**Reported physical test:** MPC Live III, December 20, 2026. The user confirmed distinct instrument and waveform sounds on 0.2.2.1, then confirmed that the 0.2.2.2 instruments-first update worked. This is a user report, not independent certification. ARM32 builds are untested on physical devices; other models, multiple instances and long sessions are not certified.

## What is included

- 10 original procedurally generated musical samples (Keys, Bass, Mallets, Textures) and 5 firmware-provided wave choices. The samples are not Yamaha factory instrument banks.
- 15 native MPC presets. Electric Keys is the initial instrument; waveform presets are last.
- Native ARM32/ARM64 wrappers, source and MPC skins in the build workflow below. The visible plugin name remains **A4000 Diagnostic**, UID H4D1, for compatibility with the successfully tested diagnostic build.
- Root diagnostic file `MODUX_HERITAGE_DIAG.txt` (when loaded from USB), and Content diagnostics.

## Quick install: firmware identification and sources

1. Download the [complete USB installer](https://github.com/misterbangbang/MODUX/releases/tag/heritage-a4000-v0.2.2.2) (Complete_USB.zip) and extract to the root of your USB. It already contains the ARM adapters, skins, presets and HERITAGE.img.
2. You need the **Yamaha A4000 OS 1.50 main firmware**, precisely `0475mst1.pgm`. MODUX does not include or grant rights to the firmware. Ask [Yamaha support/downloads](https://download.yamaha.com/) for an authorised copy or use an authorised original update you already have. No current official direct download was located when this guide was prepared.
3. Historical identification references: [Sweetwater's original A4000 OS update instructions](https://www.sweetwater.com/sweetcare/articles/downloading-installing-latest-os-update-for-a4000/) identify the required filename; [A-Series upstream](https://github.com/sneak-thief/A-Series) identifies the same firmware dependency. The third-party [Alex's Piano Service EPROM archive](https://www.alexanderpeppe.com/eprom-bins/) lists **A4000 - OSv1.5** under Yamaha, archive name `Yamaha - A4000 - OSv1.5.zip`. This is a historical reference, not a Yamaha-authorised distribution channel that MODUX has verified. Only obtain and use firmware where your rights permit.
4. Extract only `0475mst1.pgm` (not the ZIP, not the macOS metadata file). The firmware used for the reported working tests was **1,358,815 bytes**, SHA-256:

```
d3f730e49ff1591f4e06e3e9f9aa6a7a1f0e7d1cfab5f742fd1d085d91594957
```

On Windows, if the USB is drive I:, copy the file to this exact folder, alongside HERITAGE.img:

```
I:\VST2 Plugins\MODUX Heritage - VST - A4000 Diagnostic\Content\0475mst1.pgm
```

Verify the file in CMD:

```cmd
certutil -hashfile "I:\VST2 Plugins\MODUX Heritage - VST - A4000 Diagnostic\Content\0475mst1.pgm" SHA256
```

The hash identifies the tested file; it is not proof of licensing or official origin. If it differs, do not assume compatibility. Do not execute firmware updater programs or flash the MPC. This is simply a data file read by the emulator.

5. Open **A4000 Diagnostic** in a new project with your supported external-plugin setup and wait for the firmware and sample bank to finish loading.

**Español:** descarga el paquete completo, consigue una copia autorizada del firmware A4000 OS 1.50 (`0475mst1.pgm`), extráela y colócala en Content junto a HERITAGE.img. Arriba tienes referencias históricas, tamaño y SHA-256 del archivo probado. Sin ese archivo el emulador no puede arrancar; no se incluye en MODUX.

## Compile from source

Dependencies: GCC/G++ with C++20, Python 3 (NumPy for the sample bank), Zig 0.15.2, and the exact SDK snapshot below. This module has its own GPLv3-only license; the Legacy bridge stays GPLv2-only.

1. Download the [A-Series snapshot](https://github.com/sneak-thief/A-Series/archive/7332755517c2a57eff60d8fcbe4af03d9e0cbc5a.zip) (commit `7332755517c2a57eff60d8fcbe4af03d9e0cbc5a`). The original tested archive, named A-Series-main.zip, had SHA256 `a9b998119c0cdad9ab6424d8e3f67b5da7281fc5074f45cca95da4df04ac2517`; archive metadata may differ when downloaded by commit.
2. Extract `mpc-sdk-0e1866d.tar.gz` from the existing [MODUX build dependencies release](https://github.com/misterbangbang/MODUX/releases). SDK SHA256: `02ccc4644a307ca01c8d814f6dbcdb5f85d487786f42643d7ec626d0a30729fb`.
3. From this module directory:

```sh
python3 build.py --upstream /absolute/path/to/A-Series --sdk /absolute/path/to/modux_sdk --zig /absolute/path/to/zig
```

The build produces `build/native/a4000-native.so`, `build/arm32/a4000-arm32.so`, and `build/arm64/a4000-arm64.so`. The shipped MPC skin, presets and parameter mappings are included in this module.

Generate the original Heritage bank (no Yamaha samples):

```sh
python3 make_bank.py
g++ -std=c++20 -O2 -I/path/to/A-Series/src make_disk.cpp /path/to/A-Series/src/fat_volume.cpp -o make_disk
./make_disk HERITAGE.img wav/*.WAV
```

## Install on USB

Under `VST2 Plugins/MODUX Heritage - VST - A4000 Diagnostic/`, copy both ARM shared libraries into `VST/`, copy `plugin.json`, `version.xml`, `Plugin Skins/` and `Presets/` from this module. Create `Content/` and add the generated `HERITAGE.img` and your own authorised A4000 OS 1.5 firmware file `0475mst1.pgm`. Proprietary firmware is NOT distributed or licensed by MODUX. An earlier diagnostic build also searches the original sibling A4000 Content folder; standalone installation requires the files in its own Content.

Use a new MPC project, one instance, low volume and wait for firmware boot and bank import before playing. The first preset is Electric Keys. To select a waveform, select Bank = Waves first. Do not mix versions or remove the USB while the MPC is using it.

## Test evidence

The local VST2 host test on Linux x86_64 selected the initial instrument without parameter changes (normalised Bank = 0.25), then all 15 choices. The first note had stereo RMS 0.025618; each choice produced different recorded PCM levels. The ARM32 and ARM64 adapters were cross-compiled. The host test is not a real-time ARM performance benchmark.

See [LICENSE](LICENSE) and [NOTICE.md](NOTICE.md). A4000/A5000 and Yamaha are trademarks of Yamaha; MPC is an inMusic trademark. Independent project, no affiliation or endorsement implied.
