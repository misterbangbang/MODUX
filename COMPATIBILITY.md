# Compatibility and evidence

Status is limited to the reported experiments. A UI opening does not prove original guest DSP execution. Positive audio, changing parameters and diagnostic counters are stronger evidence. Native simulator results are not ARM hardware benchmarks.

| Module | Version | Physical MPC Live III | Lab evidence |
|---|---|---|---|
| Legacy BassLine | 0.13.2 | Eco plays successfully (user report); Full stops after first sound; Lite latest not confirmed | 378 blocks rendered each mode; late 0/5/28 in Lite/Eco/Full, zero overruns; absent/modified DLL produces silence |
| Legacy Live (Claw) | 0.9.1 | Earlier 0.9 + retro skin played and controls shown; new 0.9.1 presets not yet confirmed on hardware | 12 original MODUX patches, each 551 rendered blocks, zero late/overrun |
| Legacy MFM Safe | 0.10.1 | User reported working, needed volume reduction | Paced host test and dry fallback |
| Legacy Flanger Lite | 0.12.1 | Initial Full test indicated worker fault/dry fallback; subsequent user reported working, exact settings not recorded | Reduced-rate paced tests |
| Legacy Tube | 0.12 | Status log showed 10,800 submitted/rendered blocks, 10,758 matched, guest output nonzero, no late/overrun; report does not establish all parameter behavior | Paced host evidence |
| Legacy USE | 0.12 | Not confirmed | Paced host evidence |

Detailed native results: [BassLine](modules/bassline/test/performance_results.json), [Claw](modules/claw/presets_results.json), [MFM](modules/mfm-safe/test/), [Flanger](modules/flanger-lite/test/), [Collection](modules/collection/test/).

## Heritage (separate native ARM emulator)

| Module | Version | Physical MPC Live III | Lab evidence |
|---|---|---|---|
| A4000 Diagnostic | 0.2.2.1 | User confirmed different instrument and waveform sounds, including after removing the previous A4000 version | 15 choices produced nonzero audio; diagnostic trace records 15 target programs |
| A4000 Diagnostic | 0.2.2.2 | User confirmed instruments-first update worked | Default Electric Keys sounded without parameter changes; all 15 choices produced audio; ARM32/64 cross-compiled |

Heritage uses user-supplied A4000 firmware and the original A-Series emulator, not the Legacy Windows DLL bridge. No independent hardware test or multi-instance certification.

## BassLine original verification

The pinned guest is 2,191,360 bytes, Windows PE32 (x86 machine 0x014c), with exports VSTPluginMain and main. SHA-256 is listed in INSTALL.md. The simulator tests with an absent and one-byte-modified guest generated zero rendered audio blocks, as expected. The native wrapper rejects altered binaries. No VST3 or substitute synthesizer is supplied. The project still needs independent replication of the physical result.

## Known limitations

- Highly profile-specific subset of Win32 services; not a general Windows compatibility layer.
- No original Windows editor; independent native skin controls.
- CPU overload, latency, quality trade-offs and potential unexpected audio interruptions.
- ARM32 and ARM64 compiled; only the stated Live III physical experiments reported. Other hardware is unverified.
- Optional fast-core policy is worker-only; no hardware speedup or actual affinity mask confirmed.
- No assurance of safe simultaneous instances or all preset/parameter combinations.
