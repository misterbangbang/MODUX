.intel_syntax noprefix
.code32
.text
sub esp,16
fnstcw [esp]
mov ax,[esp]
or ax,0xc00
mov [esp+2],ax
fldcw [esp+2]
fistp QWORD PTR [esp+4]
fldcw [esp]
mov eax,[esp+4]
mov edx,[esp+8]
add esp,16
ret
