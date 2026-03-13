**Short Description:**  

This task is about **computationally verifying a combinatorial hypothesis**. Given two multisets of natural numbers `A0` and `B0` bounded by a parameter `d ≥ 3`, the goal is to find **disjoint d-bounded supersets** `A ⊇ A0` and `B ⊇ B0` that are *unambiguous*, meaning all nonempty subsets of `A` and `B` have distinct sums except the full sets. The target is to **maximize the sum** of elements (`∑A = ∑B`), denoted `α(d, A0, B0)`.

The problem uses a **recursive backtracking approach** with efficient sumset tracking (via bitsets) and requires two implementations:  
1. **Non-recursive single-threaded**  
2. **Parallel multi-threaded** for better scalability  

Input specifies the number of threads, `d`, and initial multisets. Output is the maximal sum and the corresponding multisets. Performance, correctness, and scalability of the parallel version are evaluated, and a **report with scalability plots** is required.

The task focuses on **parallelization of combinatorial search**, not on mathematical proofs or low-level bit optimizations.