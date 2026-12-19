# MODUX Legacy Live 0.9.1
Rebuild with Zig 0.17.1, GNU build tools, CMake and Python3/Pillow: bash build.sh. Windows DLL not included.

MODUX Legacy Live (Claw) 0.9.1 — 12 nuevos presets musicales
Mismo UID M39L, 23 parámetros host (22 del instrumento + Output), mismos tres primeros programas.
Se mantiene la sesión de emulación de la versión 0.9 y la skin retro validada 0.11.
Claw.dll original (no incluido, no sustituir).
SHA-256: 2a952eefa4b6717db2793094ebf4261d6c0d44c3f7e0dea4b47a44c6427d3dd2
Nuevos programas 3-14: diseños de sonido propios MODUX, no sonidos oficiales del fabricante.
No alteramos el DSP original; los presets cambian únicamente parámetros.
La versión 0.9 con skin retro 0.11 fue validada en MPC on physical hardware; actualización 0.9.1
validada en simulador nativo y pendiente de prueba MPC.
Hacer copia de 0.9 fuera de VST2 Plugins antes de actualizar.

PRUEBAS HOST SIMULADOR (3 notas MIDI, 3.2 s, 44.1 kHz)
03 Acid Claw            pico=0.101807 bloques=551 tardios=0 overrun=0
04 Sub Claw             pico=0.048523 bloques=551 tardios=0 overrun=0
05 Rubber Bass          pico=0.054962 bloques=551 tardios=0 overrun=0
06 Electro Bite         pico=0.091797 bloques=551 tardios=0 overrun=0
07 Dark Techno          pico=0.069580 bloques=551 tardios=0 overrun=0
08 Classic Mono         pico=0.063171 bloques=551 tardios=0 overrun=0
09 PWM Pulse            pico=0.043793 bloques=551 tardios=0 overrun=0
10 Claw Lead            pico=0.044891 bloques=551 tardios=0 overrun=0
11 Space Echo           pico=0.063538 bloques=551 tardios=0 overrun=0
12 Laser Cut            pico=0.057800 bloques=551 tardios=0 overrun=0
13 Grit Bass            pico=0.062805 bloques=551 tardios=0 overrun=0
14 Retro Glide          pico=0.059937 bloques=551 tardios=0 overrun=0
