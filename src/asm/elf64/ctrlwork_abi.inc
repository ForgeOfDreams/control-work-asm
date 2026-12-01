; ABI System V AMD64 (ELF64). Подключается первым во всех исходниках FASM.
; Соглашение о вызовах: аргументы RDI, RSI, RDX, RCX, R8, R9, shadow space не требуется,
; сохраняемые вызываемой функцией регистры: RBX, RBP, R12-R15.
format ELF64

CW_WIN64        = 0
CW_SHADOW_SPACE = 0

arg1 equ rdi
arg2 equ rsi
arg3 equ rdx
arg4 equ rcx

macro cw_text   { section '.text' executable }
macro cw_data   { section '.data' writeable }
macro cw_rodata { section '.rodata' }

; Пустая секция-маркер сообщает компоновщику, что стек не требует права на исполнение.
section '.note.GNU-stack'
