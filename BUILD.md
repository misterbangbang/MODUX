# Build and test

On Linux install Zig compatible with the original build (0.17.1), GCC/G++, CMake, GNU Make, Python 3 and Pillow. Use the exact dependency archives included in the public build dependencies release asset. From this repository's root:

```sh
unzip MODUX_Build_Dependencies.zip -d .
(cd third_party && sha256sum -c SHA256SUMS)
cd modules/bassline
bash build.sh
```

Repeat for modules/claw, mfm-safe, flanger-lite and collection. The scripts build Unicorn for x86 guest emulation on ARM32 and ARM64, and the native test host. Output is inside each module's extracted `modux_sdk/plugins/<plugin>/build/` folder. Collection includes the older Flanger source for historical comparison, not in the preview install bundle. The build scripts use the shared dependency directory, and otherwise preserve the previous module scripts.

The included simulator C++ source allows independent tests with your own original guest. Compile it after extracting SDK, for example:

```sh
g++ -std=c++17 -O2 -I modux_sdk/framework test/host_sim_paced.cpp -lpthread -ldl -o host_sim_paced
```

Claw has host_sim_paced.cpp at the module root. Recreate a separate private USB-like test root with VST32 and the native wrapper plugin folder; set MPC_PLUGIN_FOLDER to that folder. Run the simulator with `dump` or `render` using the native .so, and inspect its usage. Do not commit original DLLs, altered test guests or local guest logs. Example MFM command and historical module-specific details are in modules/mfm-safe/README.md; historical reports may mention older paths. This public restructuring has not been independently rebuilt from scratch; verify and report build issues.

## Heritage A4000

The [separate Heritage build guide](modules/heritage-a4000/README.md) uses A-Series and Zig 0.15.2, not Unicorn. It includes the source, exact upstream revision, native skins and sample-bank generation scripts.
