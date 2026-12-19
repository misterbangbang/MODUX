# MODUX — Legacy Windows VST2 on MPC standalone

**Preserve the instrument, not just its sound.** MODUX is an independent, experimental open-source bridge that runs selected original 32-bit Windows VST2 binaries on ARM Linux-based MPC hardware. The original guest DLL is supplied by the user and is not modified on disk. No VST3 conversion, sample playback substitute, or reimplementation of the instrument's DSP is intended.

![Original MODUX BassLine skin, development preview](docs/BassLine-preview.png)

## First public preview — 0.13.2

- **[Download the MPC plugin bundle and exact build dependencies](../../releases)**.
- [Installation and original DLL fingerprints](INSTALL.md) · [Compatibility and evidence](COMPATIBILITY.md) · [Build from source](BUILD.md) · [Contributing](CONTRIBUTING.md).
- Two synthesizers and four effects: Legacy Live (Claw), Legacy BassLine, Legacy MFM Safe, Legacy Flanger Lite, Legacy Tube and Legacy USE.

**Physical test:** MPC Live III running MPC 3, user-reported. BassLine 0.13.2 in Eco mode plays successfully; Full mode can play the first note and then stop. Several effects and the prior Claw release were also tried on hardware. See compatibility table for exact status. It is not a universal host and other models/firmware and multiple instances are not certified.

## How it works

```mermaid
flowchart LR
  A["MPC pads / MIDI / Q-Links"] --> B["Native ARM VST2 wrapper"]
  B --> C["Worker + PE32 loader"]
  D["Original Windows x86 DLL on USB"] --> C
  C --> E["Unicorn x86 + partial Win32 services"]
  E --> F["VST2 dispatcher and original DSP"]
  F --> G["Buffered audio back to MPC"]
  B --> H["Native MPC skin and parameter controls"]
```

The wrapper validates the exact DLL by SHA-256, maps its PE sections and resolves selected imports and relocations **in memory**, then executes guest x86 instructions with Unicorn. Native plugin processing, parameter updates, and MIDI are integrated through the MPC Plugin SDK. Guest work is asynchronous; reduced-rate modes trade bandwidth for CPU headroom. The guest DLL bytes remain unchanged on storage. The UI is an original MODUX skin, not the Windows editor.

## Español

MODUX es un proyecto de preservación de instrumentos y efectos antiguos. Queremos recuperar VST2 originales de Windows de 32 bits en hardware MPC autónomo, sin convertirlos a VST3 ni modificar sus DLL. El código del puente está abierto a la comunidad; cada usuario debe obtener legalmente su DLL original. La prueba inicial se hizo en una MPC Live III. **BassLine: usar Eco; Full aún no es estable.** No es un puente universal: cada perfil necesita validación.

Invitamos a músicos, desarrolladores y conservadores de software musical a aportar perfiles, pruebas de hardware, mejoras de rendimiento y controles gráficos. Por favor, no adjuntar DLL de terceros a Issues o pull requests.

## License and credits

MODUX wrapper code: GPL-2.0-only. Unicorn 2.1.4 and its component license notices, MPC Plugin SDK (inMusic, MIT), and Open MPC (sd88me, MIT; worker-affinity inspiration) retain their licenses. See [LICENSE](LICENSE), [licenses](licenses/) and [NOTICE](NOTICE.md). Neither Akai nor the original plugin developers endorse this independent project. The names identify the guest binaries only. Original DLLs are excluded from this repository and its packages.
