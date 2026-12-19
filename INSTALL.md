# Install on MPC standalone

Experimental preview; save your project, back up your existing plugin folder outside `VST2 Plugins`, and start on a new project with low output volume. No firmware changes. The SDK snapshot documents External Plugin Support on MPC OS 3.10.1+; exact hardware/firmware compatibility is unverified beyond the reported tests.

1. Enable External Plugin Support in MPC preferences if available on your firmware.
2. Download `MODUX_Public_Collection_0.13.2-preview.zip` from Releases.
3. On Windows, check that your USB is the intended drive (example I:). Extract the archive at the USB root so `VST2 Plugins` is directly under it. Example CMD, after downloading the ZIP to Downloads:

```cmd
tar -m -xf "%USERPROFILE%\Downloads\MODUX_Public_Collection_0.13.2-preview.zip" -C I:\
mkdir "I:\VST32"
dir "I:\VST2 Plugins" /ad /b
```

4. Obtain your own authorised original 32-bit VST2 DLL files and copy them directly into `I:\VST32`. The bridge is pinned to specific binary versions; other versions will not load. Do not copy VST3 files or 64-bit DLLs.
5. Check SHA-256 with CMD; example:

```cmd
certutil -hashfile "I:\VST32\TAL-BassLine.dll" SHA256
```

| Original filename | SHA-256 |
|---|---|
| TAL-BassLine.dll | `45bd8f468eebde06915614ab088c543a3f22e67dc6d0a05ec236072fac0a7e05` |
| Claw.dll | `2a952eefa4b6717db2793094ebf4261d6c0d44c3f7e0dea4b47a44c6427d3dd2` |
| more feedback machine v1.0.dll | `7ddaa5171d67a72d628741181cdbb23414daac10f23ce6f80274f52af1e15928` |
| TAL-Flanger.dll | `b062c5fbadb738ac961f7064ef5a9a280ce675249601d1bb1a8468a1b2cad73a` |
| TAL-Tube.dll | `95749b668682a812354a677601f3d6b97c462f8033ae588cc1878834d93caa63` |
| TAL-USE.dll | `4b304e632b0ec19ee9c99478d4b11a28da68b81f9d1d0555f47c50c6abbaef3e` |

6. Safely eject USB, connect to MPC, open an empty project and select the MODUX external instrument or effect. Test one instance. For BassLine explicitly select Eco (Quality parameter or Eco diagnostic preset); Full is experimental and has stopped sounding on Live III. Some musical presets may select Lite. For Flanger Lite begin with Lite, and for MFM Safe begin with Eco, low feedback and Bridge Mix zero, then raise gradually. Effects may fall back to dry audio on guest failure. 
7. Stop transport and close/remove the plugin before powering off or safely disconnecting storage. Return to your backup if unstable. Do not use this preview for live performance.

The Windows originals are not a part of this package, and this software is not a security sandbox. Never use unknown DLL files. See [COMPATIBILITY](COMPATIBILITY.md).
