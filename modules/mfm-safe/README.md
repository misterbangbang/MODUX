# MODUX Legacy MFM Safe 0.10.1
Linux, Zig 0.17.1, GNU build tools, CMake, Python 3 and Pillow. Run bash build.sh.
Build script uses the included exact SDK and Unicorn sources and compiles
native, arm32 and arm64. Original guest DLL is user-supplied, pinned by SHA256;
not part of either archive. SDK source and GNU licenses are included.
Output: modux_sdk/plugins/Legacy MFM Safe/build/.
For tests, compile the wall-clock paced simulator:
g++ -std=c++17 -O2 -I modux_sdk/framework test/host_sim_paced.cpp -lpthread -ldl -o host_sim_paced
Create a private temporary tree with VST32/more feedback machine v1.0.dll
and VST2 Plugins/MODUX - VST - Legacy MFM Safe (copy generated plugin folder).
Set MPC_PLUGIN_FOLDER to the full plugin folder, then:
./host_sim_paced "modux_sdk/plugins/Legacy MFM Safe/build/native/legacy-mfm-safe.so" render --seconds 4 --input test/burst.wav --set "Bridge Mix=35" --set "Quality=Eco" --out eco.wav
Repeat with Quality=Full, --sr 48000, or remove the DLL to test dry fallback.
Unpaced SDK host overloads async worker by design and is useful only as a
fault-injection test of passthrough. Logs and previews in test/.
