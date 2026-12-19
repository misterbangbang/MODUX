.intel_syntax noprefix
.code32
.text
.global cipow,cifmod,flr
cipow:
fxch st(1)
fyl2x
fld st(0)
frndint
fxch st(1)
fsub st(0),st(1)
f2xm1
fld1
faddp st(1),st(0)
fscale
fstp st(1)
ret
.p2align 8
cifmod:
fxch st(1)
again:
fprem
fnstsw ax
test ax,0x400
jnz again
fstp st(1)
ret
.p2align 8
flr:
fld QWORD PTR [esp+4]
sub esp,4
fnstcw [esp]
mov ax,[esp]
and ax,0xf3ff
or ax,0x0400
mov [esp+2],ax
fldcw [esp+2]
frndint
fldcw [esp]
add esp,4
ret
