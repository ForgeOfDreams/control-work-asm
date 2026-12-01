; Растровая графика: линия Брезенхэма и контур эллипса.
; Координаты проверяются C++-обёрткой до входа в ассемблерное ядро.
include 'ctrlwork_abi.inc'

ASM_SUCCESS          = 0
ASM_ERR_NULL_POINTER = 2

RV_PIXELS = 0
RV_WIDTH  = 8
RV_HEIGHT = 16
RV_COLOR  = 24
LN_X0 = 0
LN_Y0 = 4
LN_X1 = 8
LN_Y1 = 12
EL_CX = 0
EL_CY = 4
EL_RX = 8
EL_RY = 12

public asm_graphics_draw_line
public asm_graphics_draw_ellipse

macro CW_PLOT xreg, yreg {
    movsxd rax, yreg
    imul rax, r13
    movsxd rcx, xreg
    add rax, rcx
    mov dword [r12 + rax*4], r14d
}

cw_text

; -----------------------------------------------------------------------------
; Рисует отрезок целочисленным алгоритмом Брезенхэма.
; Все вычисления координат выполняются в регистрах, пиксель записывается напрямую.
; -----------------------------------------------------------------------------
asm_graphics_draw_line:
    push rbx
    push rsi
    push rdi
    push r12
    push r13
    push r14
    push r15

    mov r10, arg1
    mov r11, arg2
    test r10, r10
    jz .err_null
    test r11, r11
    jz .err_null
    mov r12, [r10 + RV_PIXELS]
    mov r13, [r10 + RV_WIDTH]
    mov r14d, [r10 + RV_COLOR]
    test r12, r12
    jz .err_null

    movsxd r15, dword [r11 + LN_X0]      ; текущая координата X
    movsxd rbx, dword [r11 + LN_Y0]      ; текущая координата Y
    movsxd r8, dword [r11 + LN_X1]       ; конечная координата X
    movsxd r9, dword [r11 + LN_Y1]       ; конечная координата Y

    mov r10, r8
    sub r10, r15                         ; dx со знаком
    mov rsi, 1                           ; шаг X
    test r10, r10
    jns .dx_ready
    neg r10
    mov rsi, -1
.dx_ready:
    mov r11, r9
    sub r11, rbx                         ; dy со знаком
    mov rdi, 1                           ; шаг Y
    test r11, r11
    jns .dy_positive
    neg rdi                              ; при движении вверх шаг Y отрицательный
    jmp .dy_ready                        ; отрицательная разность уже задаёт -abs(dy)
.dy_positive:
    neg r11                              ; dy в алгоритме должен быть отрицательным
.dy_ready:
    mov rax, r10
    add rax, r11                         ; error = dx + dy

.line_loop:
    mov rdx, rbx
    imul rdx, r13
    add rdx, r15
    mov dword [r12 + rdx*4], r14d

    cmp r15, r8
    jne .line_continue
    cmp rbx, r9
    je .success
.line_continue:
    lea rcx, [rax + rax]                 ; e2 = 2 * error
    cmp rcx, r11
    jl .skip_x_step
    add rax, r11
    add r15, rsi
.skip_x_step:
    cmp rcx, r10
    jg .skip_y_step
    add rax, r10
    add rbx, rdi
.skip_y_step:
    jmp .line_loop

.success:
    xor eax, eax
    jmp .return
.err_null:
    mov eax, ASM_ERR_NULL_POINTER
.return:
    pop r15
    pop r14
    pop r13
    pop r12
    pop rdi
    pop rsi
    pop rbx
    ret

; -----------------------------------------------------------------------------
; Рисует эллипс симметричными точками. Две проходки устраняют разрывы при
; сильно различающихся радиусах. Точки вычисляются по уравнению эллипса.
; -----------------------------------------------------------------------------
asm_graphics_draw_ellipse:
    push rbx
    push rsi
    push rdi
    push r12
    push r13
    push r14
    push r15

    mov r10, arg1
    mov r11, arg2
    test r10, r10
    jz .err_null
    test r11, r11
    jz .err_null
    mov r12, [r10 + RV_PIXELS]
    mov r13, [r10 + RV_WIDTH]
    mov r14d, [r10 + RV_COLOR]
    test r12, r12
    jz .err_null

    movsxd r8, dword [r11 + EL_CX]       ; центр X
    movsxd r9, dword [r11 + EL_CY]       ; центр Y
    movsxd r10, dword [r11 + EL_RX]      ; радиус X
    movsxd r11, dword [r11 + EL_RY]     ; радиус Y
    test r10, r10
    jnz .ellipse_nonzero_x

    ; Вырожденный эллипс с нулевым радиусом X — вертикальный отрезок.
    xor r15d, r15d
.vertical_loop:
    cmp r15, r11
    ja .success
    mov ecx, r8d
    mov esi, r9d
    add esi, r15d
    mov edi, r9d
    sub edi, r15d
    CW_PLOT ecx, esi
    CW_PLOT ecx, edi
    inc r15
    jmp .vertical_loop

.ellipse_nonzero_x:
    ; Первый проход: для каждого X вычисляет соответствующий Y.
    xor r15d, r15d
.x_pass:
    cmp r15, r10
    ja .y_pass_start
    cvtsi2sd xmm0, r15
    cvtsi2sd xmm1, r10
    divsd xmm0, xmm1
    mulsd xmm0, xmm0
    mov rax, 0x3FF0000000000000     ; Биты IEEE 754 для числа 1.0.
    movq xmm1, rax                  ; Переносит биты числа 1.0 в XMM-регистр.
    subsd xmm1, xmm0
    sqrtsd xmm1, xmm1
    cvtsi2sd xmm0, r11
    mulsd xmm0, xmm1
    cvtsd2si eax, xmm0                   ; округляет y = ry * sqrt(1 - (x/rx)^2)

    mov ecx, r8d
    add ecx, r15d
    mov edi, r8d
    sub edi, r15d
    mov esi, r9d
    add esi, eax
    mov edx, r9d
    sub edx, eax
    CW_PLOT ecx, esi
    CW_PLOT ecx, edx
    CW_PLOT edi, esi
    CW_PLOT edi, edx

    inc r15
    jmp .x_pass

.y_pass_start:
    test r11, r11
    jz .success                           ; радиус Y равен нулю: первый проход уже отрисовал линию
    ; Второй проход заполняет пропуски на высоких и узких эллипсах.
    xor r15d, r15d
.y_pass:
    cmp r15, r11
    ja .success
    cvtsi2sd xmm0, r15
    cvtsi2sd xmm1, r11
    divsd xmm0, xmm1
    mulsd xmm0, xmm0
    mov rax, 0x3FF0000000000000     ; Биты IEEE 754 для числа 1.0.
    movq xmm1, rax                  ; Переносит биты числа 1.0 в XMM-регистр.
    subsd xmm1, xmm0
    sqrtsd xmm1, xmm1
    cvtsi2sd xmm0, r10
    mulsd xmm0, xmm1
    cvtsd2si eax, xmm0                   ; округляет x = rx * sqrt(1 - (y/ry)^2)

    mov ecx, r8d
    add ecx, eax
    mov edi, r8d
    sub edi, eax
    mov esi, r9d
    add esi, r15d
    mov edx, r9d
    sub edx, r15d
    CW_PLOT ecx, esi
    CW_PLOT ecx, edx
    CW_PLOT edi, esi
    CW_PLOT edi, edx

    inc r15
    jmp .y_pass

.success:
    xor eax, eax
    jmp .return
.err_null:
    mov eax, ASM_ERR_NULL_POINTER
.return:
    pop r15
    pop r14
    pop r13
    pop r12
    pop rdi
    pop rsi
    pop rbx
    ret
