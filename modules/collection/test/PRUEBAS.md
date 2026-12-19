MODUX LEGACY COLLECTION 0.12 — inventario y pruebas
19 diciembre 2026
Inspeccion PE de los archivos enviados (sin ejecutar instaladores).
PE32/x86 y main o VSTPluginMain indican candidato VST2; por separado se verifica AEffect y procesamiento real.

Ambience.zip -> Ambience.dll
  machine=0x14c magic=0x10b VST2=main VST3=False
  SHA256=a43bc45b537228943242513613914d02370eb7703f39b73dcd169e0eca6a67d4  bytes=2203648
  Runtime: VST session ready / KERNEL32.dll!LeaveCriticalSection

Crystal_Win32.zip -> Crystal.dll
  machine=0x14c magic=0x10b VST2=main VST3=False
  SHA256=89380cbac923a0b80c4f67d1374b5d83deb7625bc6ff73d17f06ee0721f814be  bytes=11390976
  Runtime: VST DllMain failed / USER32.dll!GetSystemMetrics

SQ8L-v0.91b.zip -> SQ8L.dll
  machine=0x14c magic=0x10b VST2=main VST3=False
  SHA256=ffbb70884a6cd2af9600d287deebb2ba8dc6ec2270150ceef04c23d0fc92ab0e  bytes=1048576
  Runtime: VST DllMain failed / USER32.dll!LoadStringA

Synth1V113beta3.zip -> Synth1/Synth1 VST.dll
  machine=0x14c magic=0x10b VST2=VSTPluginMain,main VST3=False
  SHA256=9be31edeb5a551144053385cae85e67aac9cc6819c5edb692b12274a04793edc  bytes=559616
  Runtime: VST entry failed / SHELL32.dll!SHGetFolderPathA

Synth1V113beta3.zip -> Synth1/Synth1 VST64.dll
  machine=0x8664 magic=0x20b VST2=VSTPluginMain,main VST3=False
  SHA256=51c6fe60d767c78f5a15b7023173ac5709edbcf03a55cbac9032569ba22f32c7  bytes=650240
  Runtime: excluido por arquitectura/formato

TAL-BassLine.zip -> TAL-BassLine.dll
  machine=0x14c magic=0x10b VST2=VSTPluginMain,main VST3=False
  SHA256=45bd8f468eebde06915614ab088c543a3f22e67dc6d0a05ec236072fac0a7e05  bytes=2191360
  Runtime: VST entry failed / KERNEL32.dll!TlsGetValue

TAL-Bitcrusher.zip -> TAL-Bitcrusher.dll
  machine=0x14c magic=0x10b VST2=VSTPluginMain,main VST3=False
  SHA256=bbd9b7f246028a79e1324cac33d0799a1854b0306430c73ddc22052b6218f3d9  bytes=278528
  Runtime: VST session failed / KERNEL32.dll!TlsGetValue

TAL-Flanger.zip -> TAL-Flanger.dll
  machine=0x14c magic=0x10b VST2=VSTPluginMain,main VST3=False
  SHA256=b062c5fbadb738ac961f7064ef5a9a280ce675249601d1bb1a8468a1b2cad73a  bytes=1122304
  Runtime: VST session ready / HOST

TAL-Tube.zip -> TAL-Tube.dll
  machine=0x14c magic=0x10b VST2=VSTPluginMain,main VST3=False
  SHA256=95749b668682a812354a677601f3d6b97c462f8033ae588cc1878834d93caa63  bytes=1073152
  Runtime: VST session ready / Live guest

TAL-USE.zip -> TAL-USE.dll
  machine=0x14c magic=0x10b VST2=VSTPluginMain,main VST3=False
  SHA256=4b304e632b0ec19ee9c99478d4b11a28da68b81f9d1d0555f47c50c6abbaef3e  bytes=1896448
  Runtime: VST session ready / Live guest

VOPM017_WIN.zip -> VOPM/VOPM.dll
  machine=0x14c magic=0x10b VST2=main VST3=False
  SHA256=d9575defcd2b2959ac600e420ed2f5c918c37d5ebf6ec7ac449f542d37315b50  bytes=909352
  Runtime: VST DllMain failed / KERNEL32.dll!GetAtomNameA

install_TAL-Chorus-LX (1).zip -> TAL-Chorus-LX-64.dll
  machine=0x8664 magic=0x20b VST2=VSTPluginMain VST3=False
  SHA256=3bbb8880a6624d200ebf1e8b01ff3ea42d2655593d4f7555619917e486700700  bytes=2588368
  Runtime: excluido por arquitectura/formato

install_TAL-Chorus-LX (1).zip -> TAL-Chorus-LX.vst3/Contents/x86_64-win/TAL-Chorus-LX.vst3
  machine=0x8664 magic=0x20b VST2=- VST3=True
  SHA256=249aa8af5a0274bd2f62d4bff21f19395d8081a019b39ff7ed2ce08de488522b  bytes=2693840
  Runtime: excluido por arquitectura/formato

setup.exe: PE32+ AMD64, no es un DLL VST2 verificado; no ejecutado. Se observan cadenas de Chrome updater; no asumir que es TDR.
SHA256=9bc763619d6d592c02370cc424246d082bd4555777318a662aebb7978ba0625c

PRUEBAS NATIVAS DEL HOST SIMULADO (4 s, 44.1 kHz; Eco = guest 22.05 kHz).

legacy-ambience-low
MODUX Legacy Ambience 0.12
status=closed by host
ready=0 fault=0
host_sample_rate=44100 guest_sample_rate=22050
callbacks=1379 input_channels_seen=2
submitted=344 rendered=344 matched=329 late=8 overruns=0
input_peak=0.320404 guest_peak=1.175215 output_peak=0.501516
worker_mean_us=6824 worker_max_us=81237


legacy-flanger-base
MODUX Legacy Flanger 0.12
status=closed by host
ready=0 fault=0
host_sample_rate=44100 guest_sample_rate=22050
callbacks=1379 input_channels_seen=2
submitted=344 rendered=344 matched=337 late=0 overruns=0
input_peak=0.320404 guest_peak=0.440540 output_peak=0.307741
worker_mean_us=7454 worker_max_us=23395


legacy-flanger-changed
MODUX Legacy Flanger 0.12
status=closed by host
ready=0 fault=0
host_sample_rate=44100 guest_sample_rate=22050
callbacks=1379 input_channels_seen=2
submitted=344 rendered=344 matched=337 late=0 overruns=0
input_peak=0.320404 guest_peak=0.894754 output_peak=0.505216
worker_mean_us=7519 worker_max_us=37342


legacy-flanger-missing
MODUX Legacy Flanger 0.12
status=not started / VST not found / No audio
ready=0 fault=0
host_sample_rate=44100 guest_sample_rate=0
callbacks=1379 input_channels_seen=2
submitted=0 rendered=0 matched=0 late=0 overruns=0
input_peak=0.320404 guest_peak=0.000000 output_peak=0.320404
worker_mean_us=0 worker_max_us=0


legacy-tube-base
MODUX Legacy Tube 0.12
status=closed by host
ready=0 fault=0
host_sample_rate=44100 guest_sample_rate=22050
callbacks=1379 input_channels_seen=2
submitted=344 rendered=344 matched=337 late=0 overruns=0
input_peak=0.320404 guest_peak=0.465362 output_peak=0.323431
worker_mean_us=3706 worker_max_us=12041


legacy-tube-changed
MODUX Legacy Tube 0.12
status=closed by host
ready=0 fault=0
host_sample_rate=44100 guest_sample_rate=22050
callbacks=1379 input_channels_seen=2
submitted=344 rendered=344 matched=337 late=0 overruns=0
input_peak=0.320404 guest_peak=0.662008 output_peak=0.406638
worker_mean_us=4065 worker_max_us=16743


legacy-use-base
MODUX Legacy USE 0.12
status=closed by host
ready=0 fault=0
host_sample_rate=44100 guest_sample_rate=22050
callbacks=1379 input_channels_seen=2
submitted=344 rendered=344 matched=337 late=0 overruns=0
input_peak=0.320404 guest_peak=0.347561 output_peak=0.260183
worker_mean_us=2923 worker_max_us=33368


legacy-use-changed
MODUX Legacy USE 0.12
status=closed by host
ready=0 fault=0
host_sample_rate=44100 guest_sample_rate=22050
callbacks=1379 input_channels_seen=2
submitted=344 rendered=344 matched=337 late=0 overruns=0
input_peak=0.320404 guest_peak=1.006288 output_peak=0.514612
worker_mean_us=2802 worker_max_us=29400


Promovidos al paquete de prueba: TAL-Flanger, TAL-Tube, TAL-USE. Ambience procesa audio pero tuvo 8 bloques tardios incluso con Quality/Cpu=20; queda fuera del paquete. Los cinco sintetizadores no pasan la inicializacion/ejecucion del motor actual. TAL-Bitcrusher tampoco pasa su primera llamada de audio. No se han probado estos wrappers en la MPC fisica.

PRUEBAS A 48 kHz (4 s, Eco)

legacy-flanger-48k
MODUX Legacy Flanger 0.12
status=closed by host
ready=0 fault=0
host_sample_rate=48000 guest_sample_rate=24000
callbacks=1500 input_channels_seen=2
submitted=375 rendered=374 matched=367 late=0 overruns=0
input_peak=0.320404 guest_peak=0.428659 output_peak=0.301011
worker_mean_us=7104 worker_max_us=38228

legacy-tube-48k
MODUX Legacy Tube 0.12
status=closed by host
ready=0 fault=0
host_sample_rate=48000 guest_sample_rate=24000
callbacks=1500 input_channels_seen=2
submitted=375 rendered=374 matched=367 late=0 overruns=0
input_peak=0.320404 guest_peak=0.465362 output_peak=0.323431
worker_mean_us=3759 worker_max_us=9195

legacy-use-48k
MODUX Legacy USE 0.12
status=closed by host
ready=0 fault=0
host_sample_rate=48000 guest_sample_rate=24000
callbacks=1500 input_channels_seen=2
submitted=375 rendered=375 matched=367 late=0 overruns=0
input_peak=0.320404 guest_peak=0.338360 output_peak=0.261492
worker_mean_us=2516 worker_max_us=5190

Diferencia RMS en salida al cambiar controles (normalizada a escala completa):
Flanger Feedback/Depth 0.038895; Tube Drive 0.029026; USE Bass Lift/VST Mix 0.058836.
