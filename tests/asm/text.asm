; Ассемблерные процедуры шифрования и форматирования текста.
; Структуры ABI описаны в ctrlwork/common/types/text.hpp.
include 'ctrlwork_abi.inc'

ASM_SUCCESS                 = 0
ASM_ERR_DIMENSION_MISMATCH  = 1
ASM_ERR_NULL_POINTER        = 2
ASM_ERR_INVALID_FORMAT      = 6
ASM_ERR_BUFFER_TOO_SMALL    = 7
ASM_ERR_INVALID_ARGUMENT    = 8

TV_DATA     = 0
TV_LENGTH   = 8
TB_DATA     = 0
TB_CAPACITY = 8
TB_LENGTH   = 16
TS_WORDS    = 0
TS_SENTENCES= 8
TS_PARAGRAPHS=16

public asm_text_xor
public asm_text_collapse_spaces
public asm_text_align_line
public asm_text_statistics

cw_text

; -----------------------------------------------------------------------------
; Обратимое побайтовое преобразование: data[i] ^= key[i % key.length].
; -----------------------------------------------------------------------------
asm_text_xor:
    push rbx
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
    mov r12, [r10 + TB_DATA]
    mov r13, [r10 + TB_LENGTH]
    mov r14, [r11 + TV_DATA]
    mov r15, [r11 + TV_LENGTH]
    test r14, r14
    jz .err_null
    test r15, r15
    jz .err_argument
    test r13, r13
    jz .success
    test r12, r12
    jz .err_null
    cmp [r10 + TB_CAPACITY], r13
    jb .err_buffer

    xor ebx, ebx                         ; индекс данных
    xor r10d, r10d                       ; индекс ключа
.xor_loop:
    cmp rbx, r13
    jae .success
    mov al, byte [r14 + r10]
    xor byte [r12 + rbx], al
    inc rbx
    inc r10
    cmp r10, r15
    jb .xor_loop
    xor r10d, r10d
    jmp .xor_loop

.success:
    xor eax, eax
    jmp .return
.err_null:
    mov eax, ASM_ERR_NULL_POINTER
    jmp .return
.err_argument:
    mov eax, ASM_ERR_INVALID_ARGUMENT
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

; -----------------------------------------------------------------------------
; Схлопывает горизонтальные пробелы, не меняя переводы строк.
; Пробел перед переводом строки и в конце текста не выводится.
; -----------------------------------------------------------------------------
asm_text_collapse_spaces:
    push rbx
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
    mov r12, [r10 + TV_DATA]
    mov r13, [r10 + TV_LENGTH]
    mov r14, [r11 + TB_DATA]
    mov r15, [r11 + TB_CAPACITY]
    test r14, r14
    jz .err_null
    cmp r15, r13
    jb .err_buffer
    test r13, r13
    jz .empty_input
    test r12, r12
    jz .err_null

    xor ebx, ebx                         ; индекс входа
    xor r8d, r8d                         ; длина результата
    xor r9d, r9d                         ; отложенный пробел
.process_loop:
    cmp rbx, r13
    jae .finish
    mov al, byte [r12 + rbx]
    cmp al, ' '
    je .horizontal_space
    cmp al, 9                            ; табуляция нормализуется в пробел
    je .horizontal_space

    ; Отложенный пробел выводится только между содержимым одной строки.
    cmp al, 10                           ; LF
    je .write_non_space
    cmp al, 13                           ; CR
    je .write_non_space
    test r9d, r9d
    jz .write_non_space
    test r8, r8
    jz .clear_pending
    mov r10, r8
    dec r10
    cmp byte [r14 + r10], 10
    je .clear_pending
    cmp byte [r14 + r10], 13
    je .clear_pending
    mov byte [r14 + r8], ' '
    inc r8
.clear_pending:
    xor r9d, r9d
.write_non_space:
    mov byte [r14 + r8], al
    inc r8
    xor r9d, r9d
    jmp .next_char

.horizontal_space:
    test r8, r8
    jz .next_char                       ; убирает пробелы в начале строки/текста
    mov r10, r8
    dec r10
    cmp byte [r14 + r10], 10
    je .next_char
    cmp byte [r14 + r10], 13
    je .next_char
    mov r9d, 1                           ; пробел будет выведен только при следующем символе
.next_char:
    inc rbx
    jmp .process_loop

.finish:
    mov [r11 + TB_LENGTH], r8
    xor eax, eax
    jmp .return
.empty_input:
    mov qword [r11 + TB_LENGTH], 0
    xor eax, eax
    jmp .return
.err_null:
    mov eax, ASM_ERR_NULL_POINTER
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

; -----------------------------------------------------------------------------
; Выравнивает одну строку в поле фиксированной ширины.
; -----------------------------------------------------------------------------
asm_text_align_line:
    push rbx
    push r12
    push r13
    push r14
    push r15

    mov r10, arg1
    mov r11, arg2
    mov r8, arg3                          ; ширина поля
    mov r9, arg4                          ; вариант выравнивания
    test r10, r10
    jz .err_null
    test r11, r11
    jz .err_null
    mov r12, [r10 + TV_DATA]
    mov r13, [r10 + TV_LENGTH]
    mov r14, [r11 + TB_DATA]
    mov r15, [r11 + TB_CAPACITY]
    test r14, r14
    jz .err_null
    test r13, r13
    jz .input_pointer_ready
    test r12, r12
    jz .err_null
.input_pointer_ready:
    cmp r9, 2
    ja .err_argument
    cmp r13, r8
    ja .err_dimension
    cmp r15, r8
    jb .err_buffer

    mov r10, r8
    sub r10, r13                          ; количество заполняющих пробелов
    xor ebx, ebx                          ; число пробелов слева
    cmp r9, 1
    je .all_padding_left
    cmp r9, 2
    jne .padding_ready
    mov rbx, r10
    shr rbx, 1
    jmp .padding_ready
.all_padding_left:
    mov rbx, r10
.padding_ready:
    xor eax, eax
.fill_left:
    cmp rax, rbx
    jae .copy_start
    mov byte [r14 + rax], ' '
    inc rax
    jmp .fill_left
.copy_start:
    xor ecx, ecx
.copy_loop:
    cmp rcx, r13
    jae .fill_right_start
    mov dl, byte [r12 + rcx]
    mov rax, rbx
    add rax, rcx
    mov byte [r14 + rax], dl
    inc rcx
    jmp .copy_loop
.fill_right_start:
    mov rax, rbx
    add rax, r13
.fill_right:
    cmp rax, r8
    jae .store_length
    mov byte [r14 + rax], ' '
    inc rax
    jmp .fill_right
.store_length:
    mov [r11 + TB_LENGTH], r8
    xor eax, eax
    jmp .return
.err_null:
    mov eax, ASM_ERR_NULL_POINTER
    jmp .return
.err_argument:
    mov eax, ASM_ERR_INVALID_ARGUMENT
    jmp .return
.err_dimension:
    mov eax, ASM_ERR_DIMENSION_MISMATCH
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

; -----------------------------------------------------------------------------
; Подсчитывает слова, предложения и абзацы по простым текстовым правилам.
; -----------------------------------------------------------------------------
asm_text_statistics:
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 56                         ; локальные счётчики и состояния

    mov r10, arg1
    mov r11, arg2
    test r10, r10
    jz .err_null
    test r11, r11
    jz .err_null
    mov r12, [r10 + TV_DATA]
    mov r13, [r10 + TV_LENGTH]
    mov r14, r11
    test r13, r13
    jz .init_counters
    test r12, r12
    jz .err_null

.init_counters:
    mov qword [rsp], 0                  ; слова
    mov qword [rsp + 8], 0              ; предложения
    mov qword [rsp + 16], 0             ; абзацы
    mov qword [rsp + 24], 0             ; текущая последовательность слова
    mov qword [rsp + 32], 0             ; последовательность конечной пунктуации
    mov qword [rsp + 40], 0             ; внутри абзаца
    mov qword [rsp + 48], 0             ; текущая строка содержит текст
    xor r15d, r15d                      ; индекс входа

.stats_loop:
    cmp r15, r13
    jae .stats_finish
    movzx ebx, byte [r12 + r15]

    ; Классификация ASCII-разделителей: пробелы, табуляция и управляющие пробелы.
    cmp ebx, 32
    je .is_whitespace
    cmp ebx, 9
    jb .not_whitespace
    cmp ebx, 13
    jbe .is_whitespace
.not_whitespace:
    ; Начало нового слова.
    cmp qword [rsp + 24], 0
    jne .word_state_done
    inc qword [rsp]
    mov qword [rsp + 24], 1
.word_state_done:
    mov qword [rsp + 48], 1            ; на текущей строке есть содержимое
    cmp qword [rsp + 40], 0
    jne .paragraph_state_done
    inc qword [rsp + 16]
    mov qword [rsp + 40], 1
.paragraph_state_done:
    ; Последовательность .!? учитывается как одно окончание предложения.
    cmp bl, '.'
    je .sentence_terminator
    cmp bl, '!'
    je .sentence_terminator
    cmp bl, '?'
    je .sentence_terminator
    mov qword [rsp + 32], 0
    jmp .next_character
.sentence_terminator:
    cmp qword [rsp + 32], 0
    jne .next_character
    inc qword [rsp + 8]
    mov qword [rsp + 32], 1
    jmp .next_character

.is_whitespace:
    mov qword [rsp + 24], 0
    cmp bl, 10                           ; LF завершает строку
    jne .next_character
    cmp qword [rsp + 48], 0
    jne .line_finished
    mov qword [rsp + 40], 0             ; пустая строка завершает абзац
    jmp .next_character
.line_finished:
    mov qword [rsp + 48], 0

.next_character:
    inc r15
    jmp .stats_loop

.stats_finish:
    mov rax, [rsp]
    mov [r14 + TS_WORDS], rax
    mov rax, [rsp + 8]
    mov [r14 + TS_SENTENCES], rax
    mov rax, [rsp + 16]
    mov [r14 + TS_PARAGRAPHS], rax
    xor eax, eax
    jmp .return
.err_null:
    mov eax, ASM_ERR_NULL_POINTER
.return:
    add rsp, 56
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret
