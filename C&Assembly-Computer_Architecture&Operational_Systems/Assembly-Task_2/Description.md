# Morse Telegraph

Implement a program in assembly called **morse** to convert English alphabet letters and Arabic numerals into Morse code and vice versa. The program reads data from standard input and prints the result to standard output.

## Conversion Rules

### 1. Text to Morse Code
* **Input:** Uppercase English letters, Arabic numerals, and spaces.
* **Output:** * Spaces are copied to the output unchanged.
    * Other characters are replaced by their corresponding sequences of dots and dashes (`.` and `-`), followed by an **additional space**.
    * Numerals are encoded using full five-character sequences.

### 2. Morse Code to Text
* **Input:** Dots, dashes, and spaces.
* **Output:** * Morse sequences are converted into uppercase English letters or Arabic numerals.
    * A single space is used to separate Morse codes.
    * There is also a space after the last Morse code.
    * Any additional spaces (beyond the single separators) are copied to the output unchanged.

### 3. Direction Detection
The direction of conversion is determined based on the **first non-space character** encountered in the input.

---

## Requirements
* The program must use Linux system calls: `sys_read`, `sys_write`, and `sys_exit`.
* **Submission:** Submit a file named `morse.asm`.
* **Compilation:** The solution will be compiled using:
    ```bash
    nasm -f elf64 -w+all -w+error -o morse.o morse.asm
    ld --fatal-warnings -o morse morse.o
    ```
* The solution must compile and run in the laboratory environment.

---

## Usage Examples
* **Input:** `AKSO□2024`  
    **Output:** `.-□-.-□...□---□□..---□-----□..---□....-□`
* **Input:** `...□---□...□□...□---□...□`  
    **Output:** ` SOS□SOS`
    *(Note: In the examples above, a space is represented by □).*

---

## Program Termination and Error Handling
* **Termination:** The program should exit when the standard input stream is closed (e.g., via Ctrl-D).
* **System Calls:** The program must check the success of all system calls (except `sys_exit`).
* **Exit Codes:**
    * **0:** Successful completion.
    * **1:** If a system call fails, an error occurs during conversion, or invalid data appears on the input.