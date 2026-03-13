# Concurrent Circuits

Boolean circuits represent Boolean expressions using graphs. For example, the expression

`x ∧ (x ∨ ¬y) ∧ (z ∨ y)`

can be represented using a tree.

Alternatively, if operators with large arity are allowed, it can also be represented using a different tree structure.

---

## Evaluation Order

Traditionally, Boolean computations are evaluated from left to right. Thus in the expression

`x ∧ y`

we first compute the value of `x`, and then the value of `y`.

So-called **lazy evaluation** may skip computing some subexpressions if the values already computed determine the value of the whole expression. For example, the expression

`true ∨ x`

does not need to compute the value of `x` to determine the value of the whole expression, which evaluates to `true`.

Note that if expressions do **not produce side effects**, then the order of evaluation of subexpressions should not affect the value of the whole expression. Therefore, the evaluation of subexpressions can be performed **concurrently**.

---

## Task

Your task is to implement a program that allows **concurrent evaluation of Boolean expressions**. The program should allow the simultaneous evaluation of many expressions and compute the values of individual expressions concurrently.

---

# Boolean Expression

A Boolean expression is defined inductively.

- The constants `true` and `false` are Boolean expressions.
- `NOT a`, the negation of Boolean expression `a`, is a Boolean expression.
- Conjunction `AND(a1, a2, …)` and disjunction `OR(a1, a2, …)` of a number of Boolean expressions (at least two) are Boolean expressions.
- The conditional instruction `IF(a, b, c)` is a Boolean expression.
- Threshold expressions `GTx(a1, a2, …, an)` and `LTx(a1, a2, …, an)`, where `n ≥ 1` and `x ≥ 0` are integers, are also Boolean expressions.

---

# Semantics

For an expression `a`, let `[a]` denote the value of expression `a`.

- `[true] = true`
- `[false] = false`

- `[AND(a1, a2, …, an)] = true` if every expression `ai`, `1 ≤ i ≤ n`, satisfies `[ai] = true`.  
  Otherwise `[AND(a1, a2, …, an)] = false`.

- `[OR(a1, a2, …, an)] = true` if there exists an expression `ai`, `1 ≤ i ≤ n`, such that `[ai] = true`.  
  Otherwise `[OR(a1, a2, …, an)] = false`.

- `[GTx(a1, a2, …, an)] = true` if at least `x + 1` expressions `ai`, `1 ≤ i ≤ n`, satisfy `[ai] = true`.  
  Otherwise `[GTx(a1, a2, …, an)] = false`.

- `[LTx(a1, a2, …, an)] = true` if at most `x − 1` expressions `ai`, `1 ≤ i ≤ n`, satisfy `[ai] = true`.  
  Otherwise `[LTx(a1, a2, …, an)] = false`.

- `[IF(a, b, c)] = [b]` if `[a] = true`.  
  Otherwise `[IF(a, b, c)] = [c]`.