## Division

Implement an assembly function, callable from C, with the following declaration:

`int64_t mdiv(int64_t *x, size_t n, int64_t y);`

The function performs integer division with a remainder. The function treats the dividend, divisor, quotient, and remainder as numbers stored in **two's complement** encoding. 

The first and second parameters define the dividend: **x** is a pointer to a non-empty array of **n** 64-bit numbers. The dividend is $64 * n$ bits long and is stored in memory in **little-endian** order. The third parameter **y** is the divisor. 

The function returns the **remainder** of $x$ divided by $y$. The function places the **quotient** back into the array **x**.

### Error Handling
If the quotient cannot be stored in array **x**, an **overflow** occurs. A specific case of overflow is division by zero. The function should respond to overflow in the same way as the `div` and `idiv` instructions—by triggering interrupt number 0. In Linux, handling this interrupt involves sending a `SIGFPE` signal to the process. The description of this signal, "floating-point exception," is slightly misleading in this context.

### Assumptions
* The pointer `x` is valid.
* `n` is a positive value.