# MODUX Legacy BassLine 0.13.2
Rebuild: bash build.sh with Zig 0.17.1, GNU build, CMake, Python3/Pillow.

MODUX Legacy BassLine 0.13.2 — PERFORMANCE PILOT
Only TAL-BassLine bridge is updated. Same UID M4BL, 92 host parameters,
same original 12 MODUX patches and three diagnostic programs, same retro skin.
Guest DLL SHA-256 45bd8f468eebde06915614ab088c543a3f22e67dc6d0a05ec236072fac0a7e05.
Guest loader, Unicorn execution paths, MIDI, DSP, profile and musical presets unchanged from 0.13.1.
No DLL included. ARM binaries rebuilt. Subsequent user-reported physical test: Eco works; Full stops after first note.

NEW
* Safe worker affinity inspired by Open MPC: choose permitted fast cores on heterogeneous
  CPUs, reserve last fast core when 3+ available and never touch audio thread or realtime
  scheduling priority. If sysfs is missing, CPUs are homogeneous, only one fast core is
  available or affinity is rejected, preserve inherited CPU scheduling.
* Per-instance status file: MODUX_M4BL_0132_STATUS_<pid>_<instance>.txt.
* Worker p95/p99 (upper edge of 500us histogram, top bin >=31500us), deadline,
  count of jobs exceeding that block period, peak pending request queue, effective CPU mask.
  The deadline is the host block period; buffered audio can remain continuous despite some
  worker jobs exceeding the period. "late" counts missed playback deadlines.
* Optional empty file MODUX_NO_FAST_CORES.txt at USB root: disable affinity (next plugin load).
  Policy 5 means explicitly disabled, mask zero in this case means not measured.

MPC TEST
Backup installed Legacy BassLine 0.13.1 to a directory OUTSIDE VST2 Plugins.
Extract ZIP root to USB, keep VST32/TAL-BassLine.dll. Start project empty, Legacy BassLine.
First test Lite, preset Deep Sub. Play a short MIDI sequence 20-30s, tweak Cutoff & Resonance,
save or remove plugin/close project. Turn off MPC or safely remove storage. Inspect:
  type I:\MODUX_M4BL_0132_STATUS_*.txt
Note which status file is newest. Verify ready/verified, guest rate, late, overrun and peak.
Check policy=1 for successful fast CPU selection; mask may be 0x70 for cores 4,5,6 if all allowed.
Do not assume exact core arrangement; preserve inherited mask on unknown system.
If Lite works, try Eco on a new project with the same MIDI and settings. Full is experimental.
If trouble, create MODUX_NO_FAST_CORES.txt at USB root, reload plugin and test same sequence in Lite.
Remove marker to re-enable auto selection (when not using plugin).
If stability is worse, restore 0.13.1 from backup. No firmware changes.

LAB ONLY
Native paced host 4.4 s, four MIDI notes for sound-positive tests. Topology decision
logic and histogram tested on synthetic CPU layouts. Native host sysfs missing /
incomplete, so actual ARM affinity is not measured. No claim of MPC speedup.
lite           guest=1 rate=11025 rendered=378 late=0 overrun=0 peak=0.060248 p95=5000us p99=10500us queue=1 policy=3
eco            guest=1 rate=22050 rendered=378 late=5 overrun=0 peak=0.094777 p95=8000us p99=12000us queue=11 policy=3
full           guest=1 rate=44100 rendered=378 late=28 overrun=0 peak=0.097882 p95=15000us p99=19500us queue=14 policy=3
no-fast-cores  guest=1 rate=11025 rendered=378 late=0 overrun=0 peak=0.048996 p95=4500us p99=7000us queue=1 policy=5
no-dll         guest=0 rate=0 rendered=0 late=0 overrun=0 peak=0.000000 p95=0us p99=0us queue=0 policy=3
mismatch       guest=0 rate=0 rendered=0 late=0 overrun=0 peak=0.000000 p95=0us p99=0us queue=0 policy=3

Lite has no late blocks. Eco and Full produce sound but miss deadlines; start with Lite.
No guest / modified guest: silence, zero rendered blocks.
