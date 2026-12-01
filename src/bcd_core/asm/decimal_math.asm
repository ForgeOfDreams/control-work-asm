; Ассемблерное ядро арифметики над десятичными цифрами.
; Цифры хранятся от младшей к старшей: индекс 0 содержит цифру единиц.
; Входные и выходные структуры объявлены в ctrlwork/common/types/decimal.hpp.
include 'ctrlwork_abi.inc'

ASM_SUCCESS                 = 0
ASM_ERR_DIMENSION_MISMATCH  = 1
ASM_ERR_NULL_POINTER        = 2
ASM_ERR_DIV_BY_ZERO         = 3
ASM_ERR_OVERFLOW            = 4
ASM_ERR_INVALID_FORMAT      = 6
ASM_ERR_BUFFER_TOO_SMALL    = 7
ASM_ERR_INVALID_ARGUMENT    = 8

DD_DATA     = 0
DD_LENGTH   = 8
DB_DATA     = 0
DB_CAPACITY = 8
DB_LENGTH   = 16

public asm_decimal_add
public asm_decimal_sub
public asm_decimal_mul
public asm_decimal_divmod

cw_text

; -----------------------------------------------------------------------------------------
; Складывает два модуля. Выходной буфер должен вмещать максимум входных длин + 1.
; -----------------------------------------------------------------------------------------
asm_decimal_add:
    push rbx
    push r12
    push r13
    push r14
    push r15

    mov r10, arg1                         ; дескриптор первого числа
    mov r11, arg2                         ; дескриптор второго числа
    mov r9, arg3                          ; дескриптор результата
    test r10, r10
    jz .err_null
    test r11, r11
    jz .err_null
    test r9, r9
    jz .err_null

    mov r12, [r10 + DD_DATA]
    mov r13, [r10 + DD_LENGTH]
    mov r14, [r11 + DD_DATA]
    mov r15, [r11 + DD_LENGTH]
    mov rbx, [r9 + DB_DATA]
    test r12, r12
    jz .err_null
    test r14, r14
    jz .err_null
    test rbx, rbx
    jz .err_null
    test r13, r13
    jz .err_argument
    test r15, r15
    jz .err_argument

    mov r8, r13                           ; максимум длин входных модулей
    cmp r8, r15
    jae .max_ready
    mov r8, r15
.max_ready:
    lea rax, [r8 + 1]
    cmp [r9 + DB_CAPACITY], rax
    jb .err_buffer

    ; Проверяет корректность цифр обоих входных массивов.
    xor eax, eax
.validate_a:
    cmp rax, r13
    jae .validate_b_start
    cmp byte [r12 + rax], 9
    ja .err_format
    inc rax
    jmp .validate_a
.validate_b_start:
    xor eax, eax
.validate_b:
    cmp rax, r15
    jae .clear_start
    cmp byte [r14 + rax], 9
    ja .err_format
    inc rax
    jmp .validate_b

.clear_start:
    xor eax, eax
.clear_result:
    cmp rax, [r9 + DB_CAPACITY]
    jae .add_start
    mov byte [rbx + rax], 0
    inc rax
    jmp .clear_result

.add_start:
    xor eax, eax                         ; индекс цифры
    xor r10d, r10d                       ; десятичный перенос
.add_loop:
    cmp rax, r8
    jae .add_finish
    xor ecx, ecx
    xor edx, edx
    cmp rax, r13
    jae .a_digit_zero
    movzx ecx, byte [r12 + rax]
.a_digit_zero:
    cmp rax, r15
    jae .b_digit_zero
    movzx edx, byte [r14 + rax]
.b_digit_zero:
    add ecx, edx
    add ecx, r10d
    xor r10d, r10d
    cmp ecx, 10
    jb .add_store
    sub ecx, 10
    mov r10d, 1
.add_store:
    mov byte [rbx + rax], cl
    inc rax
    jmp .add_loop

.add_finish:
    mov byte [rbx + r8], r10b
    mov r11, r8
    add r11, r10
.trim_result:
    cmp r11, 1
    jbe .store_length
    mov rax, r11
    dec rax
    cmp byte [rbx + rax], 0
    jne .store_length
    dec r11
    jmp .trim_result
.store_length:
    mov [r9 + DB_LENGTH], r11
    xor eax, eax
    jmp .return

.err_null:
    mov eax, ASM_ERR_NULL_POINTER
    jmp .return
.err_argument:
    mov eax, ASM_ERR_INVALID_ARGUMENT
    jmp .return
.err_format:
    mov eax, ASM_ERR_INVALID_FORMAT
    jmp .return
.err_buffer:
    mov eax, ASM_ERR_BUFFER_TOO_SMALL
.return:
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; -----------------------------------------------------------------------------------------
; Вычитает модуль b из модуля a. Предусловие: a >= b.
; -----------------------------------------------------------------------------------------
asm_decimal_sub:
    push rbx
    push r12
    push r13
    push r14
    push r15

    mov r10, arg1
    mov r11, arg2
    mov r9, arg3
    test r10, r10
    jz .err_null
    test r11, r11
    jz .err_null
    test r9, r9
    jz .err_null

    mov r12, [r10 + DD_DATA]
    mov r13, [r10 + DD_LENGTH]
    mov r14, [r11 + DD_DATA]
    mov r15, [r11 + DD_LENGTH]
    mov rbx, [r9 + DB_DATA]
    test r12, r12
    jz .err_null
    test r14, r14
    jz .err_null
    test rbx, rbx
    jz .err_null
    test r13, r13
    jz .err_argument
    test r15, r15
    jz .err_argument
    cmp r13, r15
    jb .err_overflow
    cmp [r9 + DB_CAPACITY], r13
    jb .err_buffer

    xor eax, eax
.validate_a:
    cmp rax, r13
    jae .validate_b_start
    cmp byte [r12 + rax], 9
    ja .err_format
    inc rax
    jmp .validate_a
.validate_b_start:
    xor eax, eax
.validate_b:
    cmp rax, r15
    jae .clear_start
    cmp byte [r14 + rax], 9
    ja .err_format
    inc rax
    jmp .validate_b
.clear_start:
    xor eax, eax
.clear_result:
    cmp rax, [r9 + DB_CAPACITY]
    jae .sub_start
    mov byte [rbx + rax], 0
    inc rax
    jmp .clear_result

.sub_start:
    xor r8d, r8d                         ; индекс цифры
    xor r10d, r10d                       ; заём
.sub_loop:
    cmp r8, r13
    jae .sub_finish
    movzx eax, byte [r12 + r8]
    xor ecx, ecx
    cmp r8, r15
    jae .sub_b_zero
    movzx ecx, byte [r14 + r8]
.sub_b_zero:
    sub eax, ecx
    sub eax, r10d
    xor r10d, r10d
    test eax, eax
    jns .sub_store
    add eax, 10
    mov r10d, 1
.sub_store:
    mov byte [rbx + r8], al
    inc r8
    jmp .sub_loop
.sub_finish:
    test r10d, r10d
    jnz .err_overflow
    mov r11, r13
.trim_result:
    cmp r11, 1
    jbe .store_length
    mov rax, r11
    dec rax
    cmp byte [rbx + rax], 0
    jne .store_length
    dec r11
    jmp .trim_result
.store_length:
    mov [r9 + DB_LENGTH], r11
    xor eax, eax
    jmp .return

.err_null:
    mov eax, ASM_ERR_NULL_POINTER
    jmp .return
.err_argument:
    mov eax, ASM_ERR_INVALID_ARGUMENT
    jmp .return
.err_format:
    mov eax, ASM_ERR_INVALID_FORMAT
    jmp .return
.err_buffer:
    mov eax, ASM_ERR_BUFFER_TOO_SMALL
    jmp .return
.err_overflow:
    mov eax, ASM_ERR_OVERFLOW
.return:
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; -----------------------------------------------------------------------------------------
; Перемножает модули классическим алгоритмом умножения в столбик по основанию 10.
; -----------------------------------------------------------------------------------------
asm_decimal_mul:
    push rbx
    push r12
    push r13
    push r14
    push r15
    push rsi

    mov r10, arg1
    mov r11, arg2
    mov r9, arg3
    test r10, r10
    jz .err_null
    test r11, r11
    jz .err_null
    test r9, r9
    jz .err_null

    mov r12, [r10 + DD_DATA]
    mov r13, [r10 + DD_LENGTH]
    mov r14, [r11 + DD_DATA]
    mov r15, [r11 + DD_LENGTH]
    mov rbx, [r9 + DB_DATA]
    test r12, r12
    jz .err_null
    test r14, r14
    jz .err_null
    test rbx, rbx
    jz .err_null
    test r13, r13
    jz .err_argument
    test r15, r15
    jz .err_argument

    mov rax, r13
    add rax, r15
    jc .err_overflow
    cmp [r9 + DB_CAPACITY], rax
    jb .err_buffer

    xor eax, eax
.validate_a:
    cmp rax, r13
    jae .validate_b_start
    cmp byte [r12 + rax], 9
    ja .err_format
    inc rax
    jmp .validate_a
.validate_b_start:
    xor eax, eax
.validate_b:
    cmp rax, r15
    jae .clear_start
    cmp byte [r14 + rax], 9
    ja .err_format
    inc rax
    jmp .validate_b
.clear_start:
    xor eax, eax
.clear_result:
    cmp rax, [r9 + DB_CAPACITY]
    jae .mul_start
    mov byte [rbx + rax], 0
    inc rax
    jmp .clear_result

.mul_start:
    xor r8d, r8d                         ; индекс цифры первого множителя
.mul_outer:
    cmp r8, r13
    jae .mul_finish
    xor esi, esi                         ; индекс цифры второго множителя
    xor r10d, r10d                       ; перенос
.mul_inner:
    cmp rsi, r15
    jae .mul_propagate_start

    movzx eax, byte [r12 + r8]
    movzx ecx, byte [r14 + rsi]
    imul eax, ecx
    mov r11, r8
    add r11, rsi
    movzx ecx, byte [rbx + r11]
    add eax, ecx
    add eax, r10d
    xor edx, edx
    mov ecx, 10
    div ecx                              ; EAX = перенос, EDX = текущая цифра
    mov byte [rbx + r11], dl
    mov r10d, eax
    inc rsi
    jmp .mul_inner

.mul_propagate_start:
    mov r11, r8
    add r11, r15
.mul_propagate:
    test r10d, r10d
    jz .mul_next_outer
    movzx eax, byte [rbx + r11]
    add eax, r10d
    xor edx, edx
    mov ecx, 10
    div ecx
    mov byte [rbx + r11], dl
    mov r10d, eax
    inc r11
    jmp .mul_propagate
.mul_next_outer:
    inc r8
    jmp .mul_outer

.mul_finish:
    ; Нормализация выполняется по фактической максимальной длине a.length + b.length.
    mov r11, r13
    add r11, r15
.trim_result:
    cmp r11, 1
    jbe .store_length
    mov rax, r11
    dec rax
    cmp byte [rbx + rax], 0
    jne .store_length
    dec r11
    jmp .trim_result
.store_length:
    mov [r9 + DB_LENGTH], r11
    xor eax, eax
    jmp .return

.err_null:
    mov eax, ASM_ERR_NULL_POINTER
    jmp .return
.err_argument:
    mov eax, ASM_ERR_INVALID_ARGUMENT
    jmp .return
.err_format:
    mov eax, ASM_ERR_INVALID_FORMAT
    jmp .return
.err_buffer:
    mov eax, ASM_ERR_BUFFER_TOO_SMALL
    jmp .return
.err_overflow:
    mov eax, ASM_ERR_OVERFLOW
.return:
    pop rsi
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; -----------------------------------------------------------------------------------------
; Длинное деление в десятичной системе счисления.
; Остаток хранится в рабочем буфере и на каждом шаге обновляется как r = r*10 + d.
; -----------------------------------------------------------------------------------------
asm_decimal_divmod:
    push rbx
    push r12
    push r13
    push r14
    push r15
    push rsi
    push rdi
    sub rsp, 24

    mov r10, arg1                         ; дескриптор делимого
    mov r11, arg2                         ; дескриптор делителя
    mov rax, arg3                         ; дескриптор частного
    mov rcx, arg4                         ; дескриптор остатка
    test r10, r10
    jz .err_null
    test r11, r11
    jz .err_null
    test rax, rax
    jz .err_null
    test rcx, rcx
    jz .err_null

    mov r12, [r10 + DD_DATA]
    mov r13, [r10 + DD_LENGTH]
    mov r14, [r11 + DD_DATA]
    mov r15, [r11 + DD_LENGTH]
    mov rbx, [rax + DB_DATA]
    mov r9, [rcx + DB_DATA]
    mov [rsp + 8], rax                   ; дескриптор частного
    mov [rsp + 16], rcx                  ; дескриптор остатка
    mov r10, [rcx + DB_CAPACITY]
    mov [rsp], r10                       ; размер рабочего буфера остатка

    test r12, r12
    jz .err_null
    test r14, r14
    jz .err_null
    test rbx, rbx
    jz .err_null
    test r9, r9
    jz .err_null
    test r13, r13
    jz .err_argument
    test r15, r15
    jz .err_argument
    cmp [rax + DB_CAPACITY], r13
    jb .err_buffer
    lea r10, [r15 + 1]
    cmp [rsp], r10
    jb .err_buffer

    ; Проверяет цифры и одновременно обнаруживает деление на ноль.
    xor r10d, r10d
    xor edi, edi
.validate_b:
    cmp r10, r15
    jae .validate_b_done
    movzx eax, byte [r14 + r10]
    cmp eax, 9
    ja .err_format
    or edi, eax
    inc r10
    jmp .validate_b
.validate_b_done:
    test edi, edi
    jz .err_zero
    xor r10d, r10d
.validate_a:
    cmp r10, r13
    jae .clear_start
    cmp byte [r12 + r10], 9
    ja .err_format
    inc r10
    jmp .validate_a

.clear_start:
    xor r10d, r10d
.clear_q:
    cmp r10, r13
    jae .clear_r_start
    mov byte [rbx + r10], 0
    inc r10
    jmp .clear_q
.clear_r_start:
    xor r10d, r10d
.clear_r:
    cmp r10, [rsp]
    jae .division_start
    mov byte [r9 + r10], 0
    inc r10
    jmp .clear_r

.division_start:
    mov r8, r13                          ; количество необработанных цифр
.dividend_loop:
    test r8, r8
    jz .division_finish
    dec r8                               ; индекс очередной цифры делимого

    ; Сдвиг остатка на одну десятичную позицию влево и добавление новой цифры.
    movzx r10d, byte [r12 + r8]          ; перенос равен новой цифре
    xor r11d, r11d
.shift_remainder:
    movzx eax, byte [r9 + r11]
    imul eax, 10
    add eax, r10d
    xor edx, edx
    mov ecx, 10
    div ecx
    mov byte [r9 + r11], dl
    mov r10d, eax
    inc r11
    cmp r11, [rsp]
    jb .shift_remainder
    test r10d, r10d
    jnz .err_overflow

    xor esi, esi                         ; цифра частного в текущей позиции
.try_subtract:
    ; Определяет фактическую длину остатка.
    mov r10, [rsp]
.trim_remainder:
    cmp r10, 1
    jbe .remainder_length_ready
    mov r11, r10
    dec r11
    cmp byte [r9 + r11], 0
    jne .remainder_length_ready
    dec r10
    jmp .trim_remainder
.remainder_length_ready:
    cmp r10, r15
    ja .subtract_divisor
    jb .store_quotient_digit

    ; При одинаковой длине сравнивает остаток и делитель от старшей цифры.
    mov r11, r15
.compare_loop:
    test r11, r11
    jz .subtract_divisor               ; числа равны
    dec r11
    movzx eax, byte [r9 + r11]
    movzx ecx, byte [r14 + r11]
    cmp eax, ecx
    ja .subtract_divisor
    jb .store_quotient_digit
    jmp .compare_loop

.subtract_divisor:
    xor r11d, r11d
    xor edi, edi                         ; заём при вычитании
.subtract_loop:
    movzx eax, byte [r9 + r11]
    xor ecx, ecx
    cmp r11, r15
    jae .subtract_without_b_digit
    movzx ecx, byte [r14 + r11]
.subtract_without_b_digit:
    sub eax, ecx
    sub eax, edi
    xor edi, edi
    test eax, eax
    jns .subtract_store
    add eax, 10
    mov edi, 1
.subtract_store:
    mov byte [r9 + r11], al
    inc r11
    cmp r11, r10
    jb .subtract_loop
    inc esi
    cmp esi, 10
    jae .err_overflow
    jmp .try_subtract

.store_quotient_digit:
    mov byte [rbx + r8], sil
    jmp .dividend_loop

.division_finish:
    ; Убирает ведущие нули из частного.
    mov r10, r13
.trim_quotient:
    cmp r10, 1
    jbe .store_quotient_length
    mov r11, r10
    dec r11
    cmp byte [rbx + r11], 0
    jne .store_quotient_length
    dec r10
    jmp .trim_quotient
.store_quotient_length:
    mov r11, [rsp + 8]
    mov [r11 + DB_LENGTH], r10

    mov r10, [rsp]
.trim_final_remainder:
    cmp r10, 1
    jbe .store_remainder_length
    mov r11, r10
    dec r11
    cmp byte [r9 + r11], 0
    jne .store_remainder_length
    dec r10
    jmp .trim_final_remainder
.store_remainder_length:
    mov r11, [rsp + 16]
    mov [r11 + DB_LENGTH], r10
    xor eax, eax
    jmp .return

.err_null:
    mov eax, ASM_ERR_NULL_POINTER
    jmp .return
.err_argument:
    mov eax, ASM_ERR_INVALID_ARGUMENT
    jmp .return
.err_format:
    mov eax, ASM_ERR_INVALID_FORMAT
    jmp .return
.err_buffer:
    mov eax, ASM_ERR_BUFFER_TOO_SMALL
    jmp .return
.err_zero:
    mov eax, ASM_ERR_DIV_BY_ZERO
    jmp .return
.err_overflow:
    mov eax, ASM_ERR_OVERFLOW
.return:
    add rsp, 24
    pop rdi
    pop rsi
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret
