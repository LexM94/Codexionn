*This activity has been created as part of the 42 curriculum by amaillet.*

# Codexion

## Description

Codexion is a concurrency simulation written in C with POSIX threads.
`number_of_coders` coders sit around a circular table with one USB dongle
between each pair of neighbours (so there are as many dongles as coders).
To **compile**, a coder needs both the dongle on their left and the one on
their right. After compiling, they release both dongles, **debug**, then
**refactor**, then try to compile again.

A coder **burns out** if they do not *start* compiling within
`time_to_burnout` ms of the start of their previous compile (or of the
simulation). The simulation ends when a coder burns out, or when every
coder has compiled at least `number_of_compiles_required` times.

On top of the classic dining-philosophers problem, Codexion adds:

* a **cooldown**: a released dongle cannot be taken again before
  `dongle_cooldown` ms;
* a **scheduler** that decides who gets a contended dongle:
  `fifo` (first request first) or `edf` (Earliest Deadline First, where the
  deadline is `last_compile_start + time_to_burnout`), implemented with a
  hand-written binary **min-heap** per dongle.

## Instructions

```sh
make            # builds ./codexion (cc -Wall -Wextra -Werror -pthread)
make clean      # removes object files
make fclean     # removes object files and the binary
make re         # rebuilds everything
```

```sh
./codexion number_of_coders time_to_burnout time_to_compile time_to_debug \
           time_to_refactor number_of_compiles_required dongle_cooldown scheduler
```

All arguments are mandatory. Times are in milliseconds. Numbers must be
non-negative integers (an optional leading `+` is accepted, values above
`INT_MAX` are rejected), `number_of_coders` must be at least 1, and
`scheduler` must be exactly `fifo` or `edf`. Invalid input prints an error
on stderr and exits with status 1.

Examples:

```sh
./codexion 5 800 200 200 200 10 0 edf     # nobody should burn out
./codexion 4 410 200 100 100 10 0 fifo    # nobody should burn out
./codexion 2 2000 200 50 50 3 150 fifo    # cooldown is visible in logs
./codexion 4 310 200 100 100 5 0 edf      # infeasible: burnout at ~310
./codexion 1 800 200 200 200 5 0 fifo     # one dongle only: burnout at 800
```

Output format (one line per state change):

```
timestamp_in_ms X has taken a dongle
timestamp_in_ms X is compiling
timestamp_in_ms X is debugging
timestamp_in_ms X is refactoring
timestamp_in_ms X burned out
```

### Source layout

| File | Role |
|------|------|
| `src/main.c` | entry point, thread creation and join |
| `src/parse.c` | argument validation |
| `src/init.c` | allocation / initialisation / cleanup |
| `src/heap.c` | binary min-heap (priority queue) of requests |
| `src/arbiter.c` | scheduling decision (FIFO / EDF) for a coder |
| `src/dongle.c` | taking two dongles (locking, waiting) |
| `src/coder.c` | coder thread routine, dongle release |
| `src/monitor.c` | monitor thread: burnout and completion detection |
| `src/utils.c` | time, stop flag, serialized logging, precise sleep |

## Blocking cases handled

### Deadlock (Coffman's conditions)

A deadlock needs four conditions at once: mutual exclusion, hold-and-wait,
no preemption and circular wait. Codexion breaks two of them:

* **No hold-and-wait on dongles**: a coder never holds one dongle while
  waiting for the other. Both dongles are taken *atomically*, in a single
  critical section, only when both are available. A coder therefore either
  holds zero or two dongles.
* **No circular wait on mutexes**: to make that atomic decision a coder
  locks a small set of dongle mutexes (its two dongles and the "other"
  dongle of each neighbour, at most 4). The set is sorted by dongle index
  and is always locked in that global order, so two threads can never wait
  on each other's mutexes in a cycle. While waiting, the coder releases all
  of them but the lowest one, and re-acquires them in order.

### Starvation and fairness

Each dongle owns a priority queue (min-heap) of pending requests. A request
is pushed into the queues of both of the coder's dongles. The heap order is:

1. `key`: arrival sequence number (`fifo`) or burnout deadline (`edf`);
2. arrival sequence number (tie-breaker);
3. coder id (final tie-breaker, the order is total and deterministic).

A request with a higher priority always wins a dongle over a lower one,
**unless** the higher-priority coder cannot use that dongle right now (its
other dongle is in use or cooling down) **and** letting the lower-priority
coder compile first cannot make it miss its deadline
(`now + time_to_compile + dongle_cooldown + 10 ms < deadline`).
This "work-conserving EDF" rule avoids the convoy effect where a blocked
coder reserves a free dongle for nothing and serializes the whole table,
while still guaranteeing that the most urgent coder is never delayed past
its deadline by a less urgent one. Because the priority order is total,
the most urgent waiting coder is always allowed to proceed as soon as its
two dongles are free: there is no livelock either.

### Cooldown

When a dongle is released, its `free_at` field is set to
`now + dongle_cooldown`. A dongle is considered usable only when it is not
taken **and** `now >= free_at`. Waiting coders sleep with
`pthread_cond_timedwait` (at most 0.5 ms) so they notice the end of a
cooldown promptly.

### Precise burnout detection

A dedicated **monitor thread** scans every coder about every 0.5 ms and
compares `now - last_compile_start` with `time_to_burnout` (all times are
kept in microseconds internally). The burnout line is therefore printed
well within the required 10 ms. Coders sleep in small slices
(`smart_sleep`, ≤ 0.5 ms) and check the stop flag, so they stop quickly.

### Single coder

With one coder there is only one dongle. The coder takes it, can never get
a second one, and burns out at `time_to_burnout`, as expected.

### Log serialization

Every message is printed while holding `log_mtx`, so two lines can never
interleave. The stop flag is checked under the same mutex, and the monitor
raises the stop flag while holding `log_mtx` before printing the burnout
line: nothing can ever be printed after `burned out`.

## Thread synchronization mechanisms

| Primitive | Protects / used for |
|-----------|---------------------|
| `dongle.mtx` (`pthread_mutex_t`, one per dongle) | the dongle state: `taken`, `free_at` and its request heap |
| `dongle.cond` (`pthread_cond_t`, one per dongle) | waking waiting coders when a dongle is taken/released or the simulation stops |
| `coder.mtx` (one per coder) | `last_compile` and `compiles`, written by the coder, read by the monitor |
| `sim.stop_mtx` | the global `stop` flag |
| `sim.log_mtx` | stdout, so log lines never interleave |
| `sim.seq_mtx` | the global request counter used for FIFO order |

How race conditions are prevented, with examples:

* **Two coders grabbing the same dongle**: `taken` is read and written only
  with the dongle's mutex held, and the check "both dongles usable and my
  turn" plus the write `taken = 1` happen inside the same critical section.
* **Monitor vs. coder on `last_compile`**: the coder updates
  `last_compile` / `compiles` under `coder.mtx`; the monitor copies them
  under the same mutex before comparing.
* **Coder ↔ monitor communication**: the only shared signal is the `stop`
  flag (read via `is_stopped()`, written via `set_stop()`, both under
  `stop_mtx`). After stopping, the monitor broadcasts on every dongle
  condition variable (holding each dongle mutex, so no wake-up is lost) and
  every waiting coder sees the flag, releases what it holds and exits.
  Then `main` joins all threads and frees everything.
* **No global variables**: all shared state lives in one `t_sim` structure
  created in `main` and passed by pointer to the threads.

The program was checked with Valgrind memcheck (no leaks), DRD (0 errors)
and Helgrind (no data race and no lock-order report).

## Resources

* `man pthread_create`, `pthread_mutex_lock`, `pthread_cond_timedwait`,
  `gettimeofday`.
* E. W. Dijkstra, *Hierarchical ordering of sequential processes* (dining
  philosophers problem).
* E. G. Coffman, M. Elphick, A. Shoshani, *System Deadlocks* (1971): the
  four necessary conditions of deadlock.
* C. L. Liu, J. W. Layland, *Scheduling Algorithms for Multiprogramming in
  a Hard-Real-Time Environment* (1973): Earliest Deadline First.
* Cormen et al., *Introduction to Algorithms*, chapter "Heapsort" (binary
  heaps and priority queues).
* [POSIX Threads Programming (LLNL)](https://hpc-tutorials.llnl.gov/posix/)

### Use of AI

An AI assistant (Claude) was used to draft the implementation, the test
scenarios (feasible / infeasible parameters, cooldown, single coder,
invalid arguments) and this README. Every part was then reviewed, tested
(Valgrind, Helgrind, DRD, norminette, stress runs) and is fully explained
above.
