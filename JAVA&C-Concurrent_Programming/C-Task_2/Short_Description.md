# Asynchronous Executor in C

## Motivation
Modern computer systems often need to handle multiple tasks simultaneously: network connections, large data processing, or device communication. Traditional multithreading can introduce significant overhead and scalability issues.

**Asynchronous executors** manage tasks cooperatively rather than creating a thread per task. Tasks yield the CPU when waiting for resources (e.g., file I/O, device signals, database responses), enabling thousands or millions of concurrent operations with few threads.

---

## Example Applications
- **HTTP Servers:** Nginx and Rust's Tokio handle thousands of connections efficiently using asynchronous executors.
- **Embedded Systems:** Microcontrollers benefit from asynchronous task management for sensor reading and device control.
- **Interactive Applications:** UI remains responsive during network or computation tasks.
- **Data Processing:** Efficient handling of concurrent I/O operations avoids bottlenecks.

---

## Task Objective
Implement a simplified **single-threaded asynchronous executor in C**, inspired by Tokio. All tasks run in the main thread without creating additional threads.

Key components include:
- **Executor:** Runs tasks using `executor_run()` and manages a task queue.
- **Mio:** Interacts with the OS to wait on events (e.g., file descriptor readiness) via `epoll`.
- **Future:** Encapsulates tasks and their state; includes a coroutine pointer (`progress`) and local state.
- **Waker:** Callback to notify the executor that a task can continue.

---

## Execution Flow
Task (Future) states:
- **COMPLETED:** Finished with a result.
- **FAILURE:** Finished with an error.
- **PENDING (queued):** Waiting or running in executor queue.
- **PENDING (waker):** Waiting for a resource, waker will resume it.

Executor loop:
1. Spawn tasks with `executor_spawn`.
2. Call `executor_run()` in the main thread.
3. While tasks are active:
   - If none are active, call `mio_poll()` to wait for events.
   - For each active Future, call `future.progress(future, waker)`.

`future.progress()` may:
- Attempt task progress (read bytes, computation step).
- Return **FAILURE** on error, **COMPLETED** on success, or **PENDING** if waiting.
- Register interest with Mio via `mio_register()` or schedule continuation via `waker_wake()`.
- Spawn sub-tasks with `executor_spawn`.

---

## Mio (OS Interface)
- `mio_register()`: Register waker for read/write readiness.
- `mio_poll()`: Block until an event occurs, then call the corresponding waker.
- Uses `epoll_create1(0)`, `epoll_ctl()`, `epoll_wait()`, and `close()`.

---

## Futures and Combinators
- **ThenFuture:** Execute `fut1` then `fut2`, passing `fut1` result as input.
- **JoinFuture:** Run `fut1` and `fut2` concurrently, completing when both finish.
- **SelectFuture:** Run `fut1` and `fut2` concurrently, completing when the first finishes; the other is abandoned.