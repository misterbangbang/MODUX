# MODUX Legacy Collection 0.12
Three experimental native MPC VST2 wrappers using a persistent x86 guest and
user-supplied digest-pinned Windows DLL. The guest executable code is not
included. Build with Zig 0.17.1, GNU build tools, CMake, Python 3 and Pillow,
using `bash build.sh`. Exact SDK and Unicorn source archives are included,
as are native host simulator source and original synthetic test input.
Final ARM output is under modux_sdk/plugins/<profile>/build/.
Probe and skin sources are included for reproducibility. The initial probes also
record rejected guest profiles; the effects promoted here passed the native
paced simulation. The machine is not a physical MPC; hardware test pending.
