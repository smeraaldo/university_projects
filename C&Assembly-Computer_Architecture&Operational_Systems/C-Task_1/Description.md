# NAND Gates Library Specification

The task is to implement a dynamically loaded library in C that supports combinational Boolean circuits composed of NAND gates.

## Gate Logic
- A NAND gate has a non-negative number of inputs ($n$) and one output.
- **0 inputs:** The output is always `false`.
- **1 input:** The gate acts as a NOT (negation) operator.
- **$n$ inputs ($n > 0$):** Inputs are numbered from $0$ to $n - 1$.
- **Output:** The gate outputs `false` if all its inputs are `true`, and `true` otherwise.
- **Connectivity:** A gate's output can be connected to multiple gate inputs. However, each input can only be connected to exactly one signal source.

---

## Library Interface
The interface is defined in `nand.h`. Additional details should be inferred from `nand_example.c`, which is an integral part of the specification.

### Data Types
`typedef struct nand nand_t;`  
The structural type representing a NAND gate. This must be defined/implemented as part of the task.

### Functions

#### `nand_t *nand_new(unsigned n);`
Creates a new NAND gate with $n$ inputs.
- **Returns:** A pointer to the structure or `NULL` if memory allocation fails (sets `errno` to `ENOMEM`).

#### `void nand_delete(nand_t *g);`
Disconnects all input and output signals of gate `g`, deletes the gate, and frees all associated memory.
- Does nothing if `g` is `NULL`.
- The pointer `g` becomes invalid after this call.

#### `int nand_connect_nand(nand_t *g_out, nand_t *g_in, unsigned k);`
Connects the output of gate `g_out` to input `k` of gate `g_in`, replacing any existing connection.
- **Returns:** `0` on success; `-1` if pointers are `NULL`, `k` is invalid, or memory allocation fails (sets `errno` accordingly).

#### `int nand_connect_signal(bool const *s, nand_t *g, unsigned k);`
Connects a Boolean signal `s` to input `k` of gate `g`, replacing any existing connection.
- **Returns:** `0` on success; `-1` if pointers are `NULL`, `k` is invalid, or memory allocation fails.

#### `ssize_t nand_evaluate(nand_t **g, bool *s, size_t m);`
Evaluates gate outputs and calculates the critical path length.
- **Critical Path:**
    - Boolean signals and gates with 0 inputs have a length of $0$.
    - Gate output path length: $1 + \max(S_0, S_1, \dots, S_{n-1})$ where $S_i$ is the path length at input $i$.
    - Circuit path length: The maximum path length among all gates in the array `g`.
- **Returns:** Critical path length on success; `-1` on error (e.g., cyclic dependency, `NULL` pointers, or memory failure). Sets `errno` to `EINVAL`, `ECANCELED`, or `ENOMEM`.

#### `ssize_t nand_fan_out(nand_t const *g);`
Returns the number of gate inputs connected to the output of gate `g`.
- **Returns:** Fan-out count or `-1` if `g` is `NULL` (`errno = EINVAL`).

#### `void* nand_input(nand_t const *g, unsigned k);`
Returns a pointer to the source (either `bool*` or `nand_t*`) connected to input `k`.
- **Returns:** Pointer to the source, or `NULL` if nothing is connected (sets `errno` to `0` if no error, or `EINVAL` for invalid params).

#### `nand_t* nand_output(nand_t const *g, ssize_t k);`
Allows iteration over gates connected to the output of `g`.
- **Note:** If connected to multiple inputs of the same gate, that gate appears multiple times.
- **Returns:** Pointer to the $k$-th connected `nand_t`.