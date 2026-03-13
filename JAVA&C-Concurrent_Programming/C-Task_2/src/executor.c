#include "executor.h"

#include <fcntl.h> // For O_NONBLOCK
#include <stdio.h> // For printf
#include <stdlib.h> // For exit
#include <string.h> // For strlen
#include <unistd.h> // For pipe, read, write

#include "err.h"
#include "debug.h"
#include "future.h"
#include "mio.h"
#include "waker.h"

/**
 * @brief Structure to represent the current-thread executor.
 */
struct Executor {
    Future** queue;        // cykliczna kolejka zadań
    size_t queue_size;     // aktualna liczba zadań w kolejce
    size_t queue_capacity; // maksymalna liczba zadań (max_queue_size)
    size_t pending_count;  // liczba wszystkich niezakończonych (PENDING) Future'ów
    size_t head;
    size_t tail;
    Mio* mio;              // instancja Mio (obsługa epoll)
};

Executor* executor_create(size_t max_queue_size) { 
    Executor* executor = malloc(sizeof(Executor));
    if (!executor) fatal("Malloc failed.");

    executor->queue = malloc(max_queue_size * sizeof(Future*));
    if(!executor->queue) {
        free(executor);
        fatal("Malloc failed.");
    }

    executor->queue_capacity = max_queue_size;
    executor->queue_size = 0;
    executor->pending_count = 0;
    executor->head = 0;
    executor->tail = 0;

    executor->mio = mio_create(executor);
    if (!executor->mio) {
        free(executor->queue);
        free(executor);
        fatal("Mio_create failed.");
    }

    return executor;
}

// Dodaje zadanie do kolejki egzekutora.
static void executor_enqueue(Executor* executor, Future* fut) {
    size_t next_tail = (executor->tail + 1) % executor->queue_capacity;

    if (next_tail == executor->head) {
        fatal("Overflow.");
    }

    executor->queue[executor->tail] = fut;
    executor->tail = next_tail;
}

void waker_wake(Waker* waker) { 
    executor_enqueue(waker->executor, waker->future);
}

void executor_spawn(Executor* executor, Future* fut) { 
    executor->pending_count++;
    fut->is_active = true;
    executor_enqueue(executor, fut);
}

void executor_run(Executor* executor) {
    // Jeśli nie ma już niezakończonych (PENDING) zadań, kończy pętlę.
    while (executor->pending_count > 0) {
        size_t tasks_to_process = (executor->tail >= executor->head) 
                                    ? (executor->tail - executor->head)
                                    : (executor->queue_capacity - executor->head + executor->tail);
        
        // Dla każdego aktywnego zadania future, woła future.progress(future, waker)...
        for (size_t i = 0; i < tasks_to_process; ++i) {
            Future* fut = executor->queue[executor->head];
            executor->head = (executor->head + 1) % executor->queue_capacity;

            if (!fut) break; // Na wszelki wypadek.

            // ...tworząc przy tym Waker który doda zadanie z powrotem do kolejki, jeśli będzie potrzeba.
            Waker waker = {executor, fut};
            int state = fut->progress(fut, executor->mio, waker);

            if (state == FUTURE_COMPLETED || state == FUTURE_FAILURE) {
                fut->is_active = false;
                executor->pending_count--;
            }
        }

        // Jeśli nie ma aktywnych zadań, woła mio_poll() żeby uśpić wątek egzekutora aż się to zmieni.
        if (executor->pending_count > 0) {
            mio_poll(executor->mio);
        }
        
    }
}

void executor_destroy(Executor* executor) { 
    if (executor) {
        if (executor->mio) {
            mio_destroy(executor->mio);
        }
        free(executor->queue);
        free(executor);
    } 
}
