global mdiv
section .text

mdiv:
    push r13
    push rbp
    push rbx
    push r14
    mov r14, rdx                 ; Dzielnik (y) będzie w r14.
    mov rbx, rsi                 ; Aktualny indeks, początkowo: n.
    mov r13, rsi                 ; Rozmiar x będzie w r13.    
    xor r10, r10                 ; Reszta będzie w r10.
    xor rcx, rcx                 ; Flaga dla dzielnej.
    xor rbp, rbp                 ; Flaga dla dzielnika.
    test r14, r14                ; Sprawdź, czy dzielnik jest ujemny.
    jns .main_loop
    neg r14                      ; Jeżeli tak, zmień go znak.
    mov rbp, 1                   ; A potem ustaw flagę.
.main_loop:
    mov rax, [rdi + 8 * rbx - 8] ; Załaduj starsze 64 bity z x.
    test rax, rax                ; Sprawdź, czy dzielna jest ujemna.
    jns .check_remainder
    neg rax                      ; Jeżeli tak, zmień go znak.
    mov rcx, 1                   ; A potem ustaw flagę.
.check_remainder:
    test r10, r10                ; Sprawdź, czy reszta była ujemna i odwróc znak, jeżeli tak.
    jns .division
    neg r10
.division:
    mov rdx, r10                 ; Przenieś resztę.
    div r14
    test rbp, rbp                ; Jeśli flaga dzielnika ustalona, neguj rax (iloraz).
    jz .check_dividend
    neg rax
.check_dividend:
    test rcx, rcx                ; Jeśli flaga dzielnej ustalona, neguj rax (iloraz) i rdx (resztę).
    jz .result
    neg rdx
    neg rax
.result:
    mov [rdi + 8 * rbx - 8], rax ; Zapisz iloraz z powrotem do x
    mov r10, rdx
    xor rdx, rdx
    dec rbx                      ; Zmniejsz licznik pętli.
    jg .main_loop
    mov rax, r10                 ; Zwróć resztę.
    pop r14
    pop rbx
    pop rbp
    pop r13
    ret