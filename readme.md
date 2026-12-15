*This project has been created as part of the 42 curriculum by mitrakot.*

## Description

**Codexion** is a concurrency simulation project inspired by the classic dining philosophers problem, set in a shared co-working hub for coders. The goal is to orchestrate multiple coder threads competing for limited USB dongles (resources) required to compile quantum code, while avoiding burnout (deadlock/starvation) and ensuring fair access according to a chosen scheduling policy.

The simulation models:
- **Coders** as POSIX threads, each cycling through three states: compiling, debugging, and refactoring.
- **USB dongles** as shared resources protected by mutexes, with a cooldown period after release.
- **A Quantum Compiler** requiring two dongles simultaneously to compile.
- **Schedulers** (FIFO or EDF) implemented via a custom binary heap priority queue to arbitrate dongle access fairly.
- **A monitor thread** that detects burnout precisely and terminates the simulation.

The program stops either when a coder burns out (fails to start compiling within `time_to_burnout` ms) or when every coder has compiled at least `number_of_compiles_required` times.

## Instructions

### Compilation

```bash
make
```

This produces the `codexion` executable at the root of the repository. The Makefile uses `cc` with `-Wall -Wextra -Werror -pthread`.

### Execution

```bash
./codexion number_of_coders time_to_burnout time_to_compile time_to_debug \
           time_to_refactor number_of_compiles_required dongle_cooldown scheduler
```

**Arguments (all mandatory):**

| Argument | Description |
|---|---|
| `number_of_coders` | Number of coders (and dongles). Must be ≥ 1. |
| `time_to_burnout` | Max ms a coder can go without starting a compile. |
| `time_to_compile` | Duration of the compiling phase (ms). |
| `time_to_debug` | Duration of the debugging phase (ms). |
| `time_to_refactor` | Duration of the refactoring phase (ms). |
| `number_of_compiles_required` | Compiles each coder must complete before simulation ends. |
| `dongle_cooldown` | Time (ms) a dongle is unavailable after release. |
| `scheduler` | `fifo` (First In, First Out) or `edf` (Earliest Deadline First). |

**Example:**

```bash
./codexion 5 1000 200 200 200 3 50 edf
```

### Log format

Each state change is printed as:

```
timestamp_in_ms X has taken a dongle
timestamp_in_ms X is compiling
timestamp_in_ms X is debugging
timestamp_in_ms X is refactoring
timestamp_in_ms X burned out
```

Output is serialized through a dedicated log mutex so messages never interleave.

### Cleanup

```bash
make clean    # remove object files
make fclean   # remove object files and binary
make re       # rebuild from scratch
```

## Blocking cases handled

### Deadlock prevention (Coffman's conditions)

- **Mutual exclusion**: Each dongle has a dedicated `pthread_mutex_t` protecting its `taken` state and `available_at` cooldown timestamp.
- **Hold and wait**: Dongles are acquired **atomically as a pair**. A coder's request is only granted when *both* its left and right dongles are simultaneously available (unlocked and past cooldown). A coder never holds one dongle while waiting for the other.
- **No preemption**: Dongles are only released by their holder after compiling. No other thread can forcibly take them.
- **Circular wait**: Because acquisition is atomic (both-or-nothing) and arbitrated centrally by the scheduler queue, the classic circular-wait cycle cannot form. Dongles are also ordered canonically (`first`/`second` pointers) to ensure consistent lock ordering when inspecting availability.

### Starvation prevention

- **FIFO**: Requests are queued in a priority queue keyed by arrival sequence (`seq`), guaranteeing older requests are served first.
- **EDF**: Requests are keyed by `last_compile_start + time_to_burnout`. The coder closest to its burnout deadline is served first, preventing any coder from being starved under feasible parameters.
- **Tie-breaker**: When keys are equal, the sequence number `seq` is used, giving a fully deterministic order even in edge cases.
- **Liveness guarantee**: The monitor periodically invokes `scheduler_tick()` to dispatch newly available resources, and `release_dongles()` immediately triggers dispatch and broadcasts the condition variable so waiting coders re-check.

### Cooldown handling

Each dongle stores `available_at = now_ms() + dongle_cooldown` upon release. A dongle is only considered available when `taken == 0 && now >= available_at`. This prevents immediate reacquisition by the same or another coder.

### Precise burnout detection

A dedicated **monitor thread** polls every 500 µs and checks each coder's `last_compile` timestamp against `time_to_burnout`. Burnout is announced immediately via `announce_burnout()`, well within the 10 ms tolerance required by the subject. The monitor also terminates the simulation cleanly when all coders have reached the required compile count.

### Log serialization

All `printf` calls go through `log_state()`, which acquires `sim->log_mutex` before writing. This guarantees that two threads never interleave output on a single line. Burnout messages use a dedicated path under the same mutex.

### Single-coder edge case

When `number_of_coders == 1`, the coder has only one dongle (`first == second`). The `lonely_coder()` routine handles this case: the coder takes the single dongle and waits until simulation stop (it can never compile since two dongles are required), avoiding any deadlock or crash.

### Atomic acquisition and release

`take_dongles()` pushes a request onto the scheduler heap under `scheduler_mutex` and waits on `scheduler_cond` until `c->granted` is set. `dispatch_locked()` inspects the heap in priority order and only grants requests whose coder has *both* dongles free. `release_dongles()` clears both dongles' `taken` flags, sets cooldown timestamps, and re-dispatches.

## Thread synchronization mechanisms

### Primitives used

| Primitive | Purpose |
|---|---|
| `pthread_mutex_t` (`sim->state`) | Protects shared simulation state: `stop` flag, per-coder `last_compile` and `compiles` counters. |
| `pthread_mutex_t` (`sim->log_mutex`) | Serializes all log output (`printf`). |
| `pthread_mutex_t` (`sim->scheduler_mutex`) | Protects the scheduler priority queue and `request_seq`. |
| `pthread_cond_t` (`sim->scheduler_cond`) | Signals waiting coders when resources may have become available. |
| `pthread_mutex_t` (per-dongle `mutex`) | Protects each dongle's `taken` and `available_at` fields. |

### How they coordinate access

- **Coder threads** call `take_dongles()`, which locks `scheduler_mutex`, pushes a `t_request` onto the heap, and enters a `pthread_cond_wait` loop. The condition is re-evaluated each time `scheduler_cond` is broadcast (on release or monitor tick).
- **`dispatch_locked()`** iterates the heap and calls `resources_available()` — which locks the relevant dongle mutexes — to determine which requests can be granted atomically. Granted requests have both dongles marked `taken` under dongle mutexes before the coder is woken.
- **`release_dongles()`** acquires `scheduler_mutex`, locks both dongle mutexes in canonical order (`first` then `second`), clears `taken`, sets cooldown, unlocks, then calls `dispatch_locked()` and broadcasts the condition variable. This guarantees any waiting coder sees the updated state.
- **The monitor thread** uses `state` mutex to read `last_compile` and `compiles` safely, calls `scheduler_tick()` (which locks `scheduler_mutex` and dispatches), and on burnout locks `log_mutex`, sets the stop flag under `state`, prints the message, and calls `wake_all()` (which locks `scheduler_mutex` and broadcasts).

### Race condition prevention examples

- **Concurrent dongle inspection**: `resources_available()` locks `a->mutex` then `b->mutex` (in canonical order) before reading both `taken`/`available_at` fields, preventing torn reads and inconsistent snapshots.
- **Stop flag visibility**: All reads/writes of `sim->stop` go through `is_stopped()`/`set_stop()`, both of which lock `sim->state`. This ensures the monitor's stop decision is visible to all coder threads.
- **Heap consistency**: Every heap operation (`heap_push`, `heap_pop`, `heap_remove_coder`) is performed under `scheduler_mutex`. `heap_remove_coder` is called both on grant and on wakeup-cancel, keeping the queue consistent even when a coder aborts its wait.
- **Output atomicity**: `log_state()` checks `is_stopped()` *inside* the log mutex before printing, preventing post-stop log lines from racing with the burnout message.

### Thread-safe communication between coders and monitor

The `t_coder` struct carries `last_compile` and `compiles`, both only written by the owning coder under `sim->state` and only read by the monitor under `sim->state`. The `granted` flag is written by the dispatcher under `scheduler_mutex` and read by the owning coder under the same mutex, guaranteeing visibility. The monitor communicates termination via `sim->stop`, and all threads poll it cooperatively, ensuring a clean, race-free shutdown.

## Resources

- **POSIX Threads Programming** — Lawrence Livermore National Laboratory: https://hpc-tutorials.llnl.gov/posix/
- **Dining Philosophers Problem** — Wikipedia: https://en.wikipedia.org/wiki/Dining_philosophers_problem
- **Coffman conditions (deadlock)** — Wikipedia: https://en.wikipedia.org/wiki/Deadlock#Coffman_conditions
- **Earliest Deadline First scheduling** — Wikipedia: https://en.wikipedia.org/wiki/Earliest_deadline_first_scheduling
- **Linux Programmer's Manual** — `pthread_mutex_lock(3)`, `pthread_cond_wait(3)`, `gettimeofday(2)`, `usleep(3)`
- **Binary heap / priority queue** — CLRS, *Introduction to Algorithms*, Chapter 6

### AI usage

AI (Claude) was used in this project for the following tasks:
- **Code review and debugging assistance**: reviewing the scheduler dispatch logic (`dispatch_locked`, `resources_available`) for race conditions and lock-ordering issues, and suggesting the canonical `first`/`second` dongle ordering to prevent deadlock during dual-dongle locking.
- **Documentation drafting**: structuring this README according to the 42 subject requirements, including the "Blocking cases handled" and "Thread synchronization mechanisms" sections.
- **Test scenario generation**: suggesting edge-case parameter combinations (single coder, zero cooldown, EDF with tight deadlines) to validate liveness.

All AI-generated content was reviewed, tested, and validated by the author, who takes full responsibility for the final implementation and can explain every part of the code.