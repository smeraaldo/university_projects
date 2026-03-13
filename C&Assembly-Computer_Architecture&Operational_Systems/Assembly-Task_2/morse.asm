global _start

; Stałe dla funkcji systemowych.
SYS_READ        equ 0
SYS_WRITE       equ 1
SYS_EXIT        equ 60

; Stałe dla parametrów wywołania funkcji.
STDIN           equ 0
STDOUT          equ 1

; Moje stałe.
LETTERS_COUNT   equ 26               ; Liczba liter w angielskim alfabecie.
SYMBOLS_COUNT   equ 36               ; Liczba symboli, które trzeba konwertować do kodu Morse'a.
NUMBER_LENGTH   equ 5                ; Długość kodów Morse'a dla cyfr.
INPUT_LENGTH    equ 255              ; Długość bufora "input".

; Flagi typu konwersji. Używane żeby wykrywać wejścia, kiedy są mieszane symboli z kodami Morse'a ("A .- ").
FLAG_TO_MORSE   equ 0
EMPTY_FLAG      equ 1
FLAG_FROM_MORSE equ 2

section .data

; Tablica kodów Morse'a. Każdy kod jest szyfrowany w następujący sposób:
; - pierwszy bajt to jest sam kod Morse'a, gdzie 1 to kropka, a 0 to kreska.
; - drugi bajt to jest długość tego kodu Morse'a.
morse_table db 0b10000000, 2,  ; A: .-
            db 0b01110000, 4,  ; B: -...
            db 0b01010000, 4,  ; C: -.-.
            db 0b01100000, 3,  ; D: -..
            db 0b10000000, 1,  ; E: .
            db 0b11010000, 4,  ; F: ..-.
            db 0b00100000, 3,  ; G: --.
            db 0b11110000, 4,  ; H: ....
            db 0b11000000, 2,  ; I: ..
            db 0b10000000, 4,  ; J: .---
            db 0b01000000, 3,  ; K: -.-
            db 0b10110000, 4,  ; L: .-..
            db 0b00000000, 2,  ; M: --
            db 0b01000000, 2,  ; N: -.
            db 0b00000000, 3,  ; O: ---
            db 0b10010000, 4,  ; P: .--.
            db 0b00100000, 4,  ; Q: --.-
            db 0b10100000, 3,  ; R: .-.
            db 0b11100000, 3,  ; S: ...
            db 0b00000000, 1,  ; T: -
            db 0b11000000, 3,  ; U: ..-
            db 0b11100000, 4,  ; V: ...-
            db 0b10000000, 3,  ; W: .--
            db 0b01100000, 4,  ; X: -..-
            db 0b01000000, 4,  ; Y: -.--
            db 0b00110000, 4   ; Z: --..
            db 0b00000000, 5   ; 0: -----
            db 0b10000000, 5   ; 1: .----
            db 0b11000000, 5   ; 2: ..---
            db 0b11100000, 5   ; 3: ...--
            db 0b11110000, 5   ; 4: ....-
            db 0b11111000, 5   ; 5: .....
            db 0b01111000, 5   ; 6: -....
            db 0b00111000, 5   ; 7: --...
            db 0b00011000, 5   ; 8: ---..
            db 0b00001000, 5   ; 9: ----.

section .bss

input resb INPUT_LENGTH       ; Bufor dla wejścia.
delimiter resb 1              ; Separator między buforami wejścia a wyjścia, żeby wiedzieć kiedy jest koniec "input".
output resb 1530              ; Bufor dla wyjścia, jest równy 255 (rozmiar bufora input) * 6 (NUMBER_LENGTH + spacja).

section .text

; Program czyta dane ze standardowego wejścia, następnie sprawdza każdy znak. Gdy znak jest spacją, jest przepisuje go
; na wyjście. Gdy znak jest liczbą arabską lub literą z alfabetu angielskiego, bierze odpowiedni kod Morse'a, konwertuje
; go do tekstowego i zapisuje w "output" oraz ustawia "FLAG_TO_MORSE".
; Gdy znak jest kodem Morse'a (czyli są tylko kropki i kreski), konwertuje go do bajtowego i sprawdza,
; czy ten kod znajduje się w "morse_table", i gdy tak - bierze odpowiednią liczbę arabską lub literę z alfabetu
; angielskiego zapisuje w "output" oraz ustawia "FLAG_FROM_MORSE". Jeżeli jakieś kod Morse'a nie można całkiem
; przeczytać (jest na końcu bufora "input"), przenosimy go na początek "input" i czytamy dalej.

_start:
    ; W rejestrze r8 będzie długość części kodu Morse'a, którą zdążyliśmy przeczytać, a potem był koniec bufora "input".
    ; Więc na początku programy wartość r8 będzie 0.
    xor r8, r8

main:
    mov rcx, INPUT_LENGTH    ; W rcx będzie liczba bajt do czytania.
    sub rcx, r8              ; Jeżeli w buforze "input" już znajduje się część kodu Morse'a, musimy mniej przeczytać.

    mov rax, SYS_READ        ; Czytamy dane ze standardowego wejścia.
    mov rdi, STDIN
    lea rsi, [input + r8]    ; Musimy też przekazać inne miejśce dla zapisu danych wejściowych.
    mov rdx, rcx
    syscall

    test rax, rax
    js error                 ; Sprawdzamy poprawność wykonania funkcji systemowych.
    jz exit                  ; Sprawdzamy EOF (Ctrl+D).

    ; Przygotowujemy rejestry przed przetwarzaniem danych wejściowych.
    add r8, rax              ; W r8 będzie długość danych wejściowych, a potem długość części kodu Morse'a.
    mov rdi, input           ; W rdi wskaznik na bufor "input".
    mov dl, EMPTY_FLAG       ; W dl będzie flaga typu konwersji. O tym było napisane wyżej.
    xor r9, r9               ; W r9 będziemy zapisywać liczbę znaków w buforze "output".

; Najpierw sprawdzamy podany znak na spację.
check_space:
    movzx rax, byte [rdi]           ; Ładujemy znak do rax.
    cmp al, ' '
    jne check_number

    mov byte [output + r9], al      ; Dodajemy spacje do bufora "output".
    inc r9                          ; Zwiększamy liczbę znaków w buforze "output".
    jmp process_to_morse

; Teraz sprawdzamy podany znak na liczbę.
check_number:
    cmp dl, EMPTY_FLAG                     ; Jeszcze musimy sprawdzić, czy flaga była ustawiona na FROM_MORSE.
    jg check_morse                         ; Jeżeli tak, możemy nie sprawdzać na liczbę, a tylko na kod Morse'a.

    cmp al, '0'                            ; Tutaj sprawdzamy kody ASCII.
    jl check_letter
    cmp al, '9'
    jg check_letter

    ; Znak jest liczbą, więc bierzemy odpowiednie bajtowe przedstawienie tej liczby w morse_table.
    sub al, '0'
    ; Liczby w morse_table są po literach, więc pominamy je przez LETTERS_COUNT (mnożymy przez 2, bo kod ma 2 bajty).
    lea rsi, [morse_table + LETTERS_COUNT * 2 + rax * 2]
    jmp add_morse

; Teraz sprawdzamy podany znak na literę.
check_letter:
    cmp al, 'A'                            ; Tutaj też sprawdzamy kody ASCII.
    jl check_morse
    cmp al, 'Z'
    jg check_morse

    ; Znak jest literą, więc bierzemy odpowiednie bajtowe przedstawienie tej litery w morse_table.
    sub al, 'A'
    lea rsi, [morse_table + rax * 2]

; Dodajemy odpowiedni kod Morse'a do bufora "output".
add_morse:
    mov al, [rsi]                   ; W al będzie bajt kodu Morse'a (o tym było napisane wyżej).
    mov bl, [rsi + 1]               ; W bl będzie długość kodu Morse'a.
    mov rcx, rbx                    ; Ładujemy rbx do rcx, żeby używać rcx dla instrukcji "loop".

add_morse_loop:
    test al, 0b10000000             ; Sprawdzamy starszy bit.
    jz add_dash                     ; Jeżeli jest 0, dodajemy do bufora kreskę.
    mov byte [output + r9], '.'     ; Jeżeli jest 1, dodajemy kropkę.
    jmp next_symbol

add_dash:
    mov byte [output + r9], '-'

next_symbol:
    inc r9                          ; Zwiększamy liczbę znaków w buforze "output", bo dodaliśmy nowy znak.
    shl al, 1                       ; Przesuwamy w lewo o 1, żeby sprawdzić kolejny bit.
    loop add_morse_loop

    ; Już dodaliśmy cały kod Morse'a do bufora, została tylko spacja, więc dodajemy ją.
    mov byte [output + r9], ' '
    inc r9

    mov dl, FLAG_TO_MORSE           ; Tutaj już na pewno wiemy, że jest konwersja do kodu Morse'a, ustawiamy flagę.

; Tutaj aktualizujemy wskaznik na bufor "input" (rdi) i liczbę pozostałych znaków (r8).
process_to_morse:
    inc rdi
    dec r8

    cmp r8, 0                       ; I jeszcze sprawdzamy, czy są jeszcze jakieś znaki.
    jg check_space
    jmp final_print                 ; Jeżeli nie, trzeba wydrukować wynik.

; Teraz sprawdzamy podany znak na kropkę lub kreskę.
check_morse:
    cmp dl, EMPTY_FLAG              ; Jeszcze musimy sprawdzić, czy flaga była ustawiona na TO_MORSE.
    jl error                        ; Jeżeli tak, kończymy program z kodem 1.
    xor rcx, rcx                    ; rcx będziemy używali dla iterowania.

; Sprawdzamy kod Morse'a do pierwszej spacji.
validate_morse:
    mov al, [rdi + rcx]             ; Ładujemy aktualny znak.
    cmp al, ' '                     ; Jeżeli znak jest spacją, możemy przejść do wyszukiwania kodu Morse'a w tablice.
    je process_morse_code

    cmp al, 0                       ; Sprawdzamy, czy jesteśmy w końcu bufora "input".
    jne validate_dots_and_dash
    mov r8, rcx                     ; Zapamiętywamy długość przyciętą części kodu Morse'a.

; Przenosimy przyciętą część kodu Morse'a na początek bufora "input".
process_end_of_buffer:
    mov al, [rdi + rcx - 1]         ; Ładujemy do al znak przyciętą części kodu Morse'a.
    mov [input + rcx - 1], al       ; A potem ładujemy ten znak do odpowiedniego miejśca na początku bufora "input".

    dec rcx
    jnz process_end_of_buffer       ; Idziemy do process_end_of_buffer, jeżeli rcx nie jest równy 0.
    jmp final_print

validate_dots_and_dash:
    cmp al, '.'                     ; Jeżeli kropka, idziemy do następnego znaku.
    je next_char
    cmp al, '-'                     ; Jeżeli kreska, idziemy do następnego znaku.
    je next_char

    ; Jeżeli trafiliśmy tutaj, wtedy znak jest ani kropką, ani kreską, ani spacją. Więc kończymy program z kodem 1.
    jmp error

; Aktualizujemy licznik i kontynuujemy.
next_char:
    inc cl
    jmp validate_morse

; Przygotowanie do konwersji kodu Morse'a na reprezentację bajtową.
process_morse_code:
    xor rax, rax                    ; W al będzie znak.
    xor rcx, rcx                    ; W cl będzie długość kodu Morse'a.
    xor rbx, rbx                    ; W bl będzie reprezentacja bajtowa.

; Konwersja kodu Morse'a na reprezentację bajtową.
convert_loop:
    mov al, [rdi + rcx]
    cmp al, ' '                     ; Jeżeli spotykamy spację, kończymy konwersję.
    je end_convert

    shl bl, 1
    cmp al, '.'                     ; Sprawdzamy, czy znak to kropka.
    jne next_convert                ; Jeżeli nie, to jest to kreska, więc nic nie robimy, bo to jest 0.
    or bl, 1                        ; Jeżeli tak, ustalamy bit.

; Zwiększamy licznik i idziemy dalej.
next_convert:
    inc cl
    jmp convert_loop

; Kończymy konwersję.
end_convert:
    mov byte r10b, cl               ; W r10b będzie długość kodu Morse'a.

    ; Musimy jeszcze zrobić przesunięcie bitowe o 8 - cl dla reprezentacji bajtowej, żeby było poprawne.
    sub cl, 8
    neg cl
    shl bl, cl

    mov byte r11b, bl               ; W r11b będzie reprezentacja bajtowa kodu Morse'a.

    lea rsi, [morse_table]          ; W rsi będzie wskaźnik na morse_table.
    xor cl, cl                      ; W rcx będzie licznik.

; Szukamy odpowiedniego kodu Morse'a dla reprezentacji bajtowej.
find_morse:
    mov al, [rsi]                   ; W al będzie bajt kodu Morse'a, z którym porównywamy.
    mov bl, [rsi + 1]               ; W bl będzie długość kodu Morse'a, z którym porównywamy.

    cmp bl, byte r10b
    jne next_morse                  ; Jeżeli długość jest różna, idziemy dalej.
    cmp al, byte r11b
    jne next_morse                  ; Jeżeli reprezentacja jest różna, idziemy dalej.

    ; Znaleźliśmy odpowiedni kod, ale trzeba jeszcze sprawdzić, czy to jest cyfra czy litera.
    cmp bl, NUMBER_LENGTH           ; Jeżeli długość mniej niż 5 (NUMBER_LENGTH), to jest litera.
    jl letter

; Przygotowanie do dodawania odpowiedniej liczby.
number:
    mov al, '0'
    sub cl, LETTERS_COUNT           ; Trzeba odjąć od cl 26 w przypadku liczby, bo w morse_table najpierw idą litery.
    jmp add_letter_or_number

; Przygotowanie do dodawania odpowiedniej litery.
letter:
    mov al, 'A'

; Dodawanie litery lub liczby do bufora "output".
add_letter_or_number:
    add al, cl                      ; Obliczamy odpowiedni kod ASCII dla znaku.
    mov byte [output + r9], al      ; Dodajemy ten znak do bufora.
    inc r9                          ; Zwiększamy liczbę znaków w buforze "output".

    inc r10b                        ; Zwiększ długość kodu Morse'a o 1, ponieważ po num znajduje się spacja.
    add rdi, r10                    ; Przesuwamy wskaźnik bufora "input" o długość kodu Morse'a (+ spacja).
    sub r8, r10                     ; Zmniejszamy liczbę pozostałych znaków o długość kodu Morse'a (+ spacja).
    mov dl, FLAG_FROM_MORSE         ; Ustawiamy flagę FROM_MORSE.

    cmp r8, 0                       ; I sprawdzamy, czy są jeszcze jakieś znaki.
    jg check_space
    jmp final_print                 ; Jeżeli nie, trzeba wydrukować wynik.

; Jeszcze nie znaleźliśmy odpowiedniego kodu Morse'a, więc musimy iść dalej.
next_morse:
    add rsi, 2                      ; Idziemy do następnego kodu w morse_table.

    inc cl                          ; Zwiększamy licznik.
    cmp cl, SYMBOLS_COUNT
    jne find_morse                  ; Jeżeli nie koniec, idziemy dalej.

    jmp error                       ; Jeżeli nie znaleźliśmy kod Morse'a, kończymy program z kodem 1.

; Wydruk bufora "output".
final_print:
    mov eax, SYS_WRITE
    mov edi, STDOUT
    mov rsi, output
    mov rdx, r9                     ; W r9 jest liczba znaków w buforze "output".
    syscall

    test rax, rax                   ; Sprawdzamy poprawność wykonania funkcji systemowej.
    js error

    jmp main                        ; Czytamy dalej.

; Poprawne zakończenie programu.
exit:
    mov eax, SYS_EXIT
    xor edi, edi
    syscall

; Błędne zakończenie programu.
error:
    mov eax, SYS_EXIT
    mov edi, 1
    syscall
