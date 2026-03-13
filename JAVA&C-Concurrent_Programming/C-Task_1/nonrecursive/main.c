#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>

#include "common/io.h"
#include "common/sumset.h"

#define MAX_SIZE 2048

typedef struct {
    Sumset A;
    Sumset B;
    bool visited;
} State;

// Stack structure that uses State objects directly.
typedef struct stack {
    State data[MAX_SIZE];
    int top;
} Stack;

void stack_initialize(Stack *stack) {
    stack->top = -1;
}

bool isEmpty(Stack *stack) {
    return stack->top == -1;
}

void push(Stack *stack, const State *value) {
    stack->data[++stack->top] = *value;
}

State *pop(Stack *stack) {
    return &stack->data[stack->top--];
}

State *peek(Stack *stack) {
    return &stack->data[stack->top];
}

void printStack(Stack *stack) {
    printf("------STACK: \n");
    for (int i = 0; i <= stack->top; ++i) {
        printf("i: %d, a.sum: %d, b.sum: %d \n", i, stack->data[i].A.sum, stack->data[i].B.sum);
    }
    printf("-----------\n");
}

int main() {
    InputData input_data;
    //input_data_init(&input_data, 1, 10, (int[]){0}, (int[]){1, 0});
    input_data_read(&input_data);

    Solution best_solution;
    solution_init(&best_solution);

    // Initialize the stack.
    Stack stack;
    stack_initialize(&stack);

    // Initialize the initial state.
    State initial_state;
    initial_state.A = input_data.a_start;
    initial_state.B = input_data.b_start;
    initial_state.visited = false;

    push(&stack, &initial_state);
    while (!isEmpty(&stack)) {
        State *current = peek(&stack);

        if (current->visited) {
            pop(&stack);
            continue;
        }

        // Swap.
        if (current->A.sum > current->B.sum) {
            State swapped = { .A = current->B, .B = current->A, .visited = false };
            pop(&stack);
            push(&stack, &swapped);
            continue;
        }

        if (is_sumset_intersection_trivial(&current->A, &current->B)) { // s(a) ∩ s(b) = {0}.
            for (size_t i = input_data.d; i >= current->A.last; --i) {
                if (!does_sumset_contain(&current->B, i)) {
                    State new_state;
                    sumset_add(&new_state.A, &current->A, i);

                    // If yes, we swap immediately for optimization.
                    if (new_state.A.sum > current->B.sum) {
                        new_state.B = new_state.A;
                        new_state.A = current->B;
                    } else {
                        new_state.B = current->B;
                    }

                    new_state.visited = false;

                    push(&stack, &new_state);
                }
            }

            current->visited = true;
        } else if ((current->A.sum == current->B.sum) && (get_sumset_intersection_size(&current->A, &current->B) == 2)) {
            if (current->B.sum > best_solution.sum) {
                solution_build(&best_solution, &input_data, &current->A, &current->B);
            }

            current->visited = true;
        } else {
            pop(&stack);
        }
    }

    solution_print(&best_solution);
    return 0;
}
