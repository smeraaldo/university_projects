#include <stddef.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdatomic.h>
#include "common/io.h"
#include "common/sumset.h"
#include "common/err.h"

#define MAX_SIZE 2048
int border;

static InputData input_data;
static Solution best_solution;

typedef struct State State;

struct State {
    Sumset A;
    Sumset B;
    bool visited;
    atomic_int howManyThreads;
    struct State* previous;
};

// Stack structure that uses State objects directly.
typedef struct stack {
    State data[MAX_SIZE];
    int top;
    pthread_mutex_t mutex; // Mutex for exclusive access to stack.
    pthread_cond_t elements; // Signaled when stack has elements to do.
} Stack;

static Stack GlobalStack;

void stack_initialize(Stack *stack) {
    ASSERT_ZERO(pthread_mutex_init(&stack->mutex, NULL));
    ASSERT_ZERO(pthread_cond_init(&stack->elements, NULL));
    stack->top = -1;
}

void stack_destroy(Stack *stack)
{
    ASSERT_ZERO(pthread_cond_destroy(&stack->elements));
    ASSERT_ZERO(pthread_mutex_destroy(&stack->mutex));
}

bool isEmpty(Stack *stack) {
    return stack->top == -1;
}

void push(Stack *stack, const State *value) {
    ASSERT_ZERO(pthread_mutex_lock(&stack->mutex));

    stack->data[++stack->top] = *value;
    
    ASSERT_ZERO(pthread_mutex_unlock(&stack->mutex));
}

State *peek(Stack *stack) {
    return &stack->data[stack->top];
}

State *pop(Stack *stack) {
    ASSERT_ZERO(pthread_mutex_lock(&stack->mutex));

    // Wait until some element arrive
    while (atomic_load(&peek(stack)->howManyThreads) != 0) {
        ASSERT_ZERO(pthread_cond_wait(&stack->elements, &stack->mutex));
    }

    State *temp = &stack->data[stack->top--]; 
    if (temp->visited == true) {
        ASSERT_ZERO(pthread_mutex_unlock(&stack->mutex));
        return pop(&GlobalStack);
    }
    
    ASSERT_ZERO(pthread_mutex_unlock(&stack->mutex));
    return temp;
}

static void solve(const Sumset* a, const Sumset* b)
{
    if (a->sum > b->sum) {
        return solve(b, a);
    }

    if (is_sumset_intersection_trivial(a, b)) { // s(a) ∩ s(b) = {0}.
        for (size_t i = a->last; i <= input_data.d; ++i) {
            if (!does_sumset_contain(b, i)) {
                Sumset a_with_i;
                sumset_add(&a_with_i, a, i);

                solve(&a_with_i, b);
            }
        }
    } else if ((a->sum == b->sum) && (get_sumset_intersection_size(a, b) == 2)) { // s(a) ∩ s(b) = {0, ∑b}.
        if (b->sum > best_solution.sum) {
            solution_build(&best_solution, &input_data, a, b);
        }
    }
}

// Worker function for threads
void* worker_function(void* arg) {
    State *beginning;

    while (!isEmpty(&GlobalStack)) {
        beginning = pop(&GlobalStack);
        
        //printf("Beginning sum: %d %d \n", beginning->A.sum, beginning->B.sum);
        atomic_fetch_add(&beginning->previous->howManyThreads, 1);

        // Computing my states.
        solve(&beginning->A, &beginning->B);

        // Finished with my states.
        atomic_fetch_sub(&beginning->previous->howManyThreads, 1);
        beginning->previous->visited = true;
        ASSERT_ZERO(pthread_cond_signal(&GlobalStack.elements));
    }

    return NULL;
}

int main()
{
    input_data_read(&input_data);
    //input_data_init(&input_data, 16, 34, (int[]){0}, (int[]){1, 0});

    solution_init(&best_solution);

    // Initialize the stack.
    stack_initialize(&GlobalStack);

    // Initialize the initial state.
    State initial_state;
    initial_state.A = input_data.a_start;
    initial_state.B = input_data.b_start;
    atomic_store(&initial_state.howManyThreads, 0);
    initial_state.previous = NULL;

    // Make some states which firstly will be computed by threads.
    for (size_t i = input_data.d; i >= input_data.a_start.last; --i) {
        if (!does_sumset_contain(&input_data.b_start, i)) {
            State new_state;
            sumset_add(&new_state.A, &input_data.a_start, i);

            // If yes, we swap immediately for optimization.
            if (new_state.A.sum > input_data.b_start.sum) {
                new_state.B = new_state.A;
                new_state.A = input_data.b_start;
            } else {
                new_state.B = input_data.b_start;
            }

            new_state.visited = false;
            atomic_store(&new_state.howManyThreads, 0);
            new_state.previous = &initial_state;

            push(&GlobalStack, &new_state);
        }
    }

    // Make threads.
    pthread_t threads[input_data.t];
    for (int i = 0; i < input_data.t; i++) {
        pthread_create(&threads[i], NULL, worker_function, NULL);
    }

    // Join threads.
    for (int i = 0; i < input_data.t; i++) {
        pthread_join(threads[i], NULL);
    }

    solution_print(&best_solution);

    stack_destroy(&GlobalStack);
    return 0;
}
