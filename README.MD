*This activity has been created as part of the 42 curriculum by rfeghali.*

# Codexion

## Description

Codexion is a concurrent programming activity focused on thread synchronization, scheduling, shared-resource management, and precise timing.

The simulation models a group of **coders** competing for a fixed set of **dongles**. Each coder needs two adjacent dongles to compile. After compiling, the coder enters a debugging and refactoring phase before requesting the dongles again.

The main goal of the project is to implement a correct and thread-safe simulation where multiple coder threads can compete for shared dongles without producing race conditions, inconsistent resource ownership, deadlocks, or incorrect burnout detection.

The program supports two scheduling policies:

* **FIFO** — requests are handled according to their arrival order.
* **EDF (Earliest Deadline First)** — requests are prioritized according to the coder's earliest burnout deadline, with request sequence numbers used as a tie-breaker.

Each dongle maintains its own scheduling heap. A request is inserted into the two heaps corresponding to the dongles required by its coder. A coder can acquire its dongles only when both requested dongles are available and its request is the highest-priority request for both of them.

The simulation terminates when either:

* every coder has completed the required number of compilations; or
* a coder reaches its burnout deadline.

## Features

* Multiple coder threads running concurrently.
* One monitor thread responsible for burnout detection.
* Two-dongle atomic resource acquisition.
* FIFO and EDF scheduling.
* Per-dongle priority queues implemented as binary heaps.
* Dongle cooldown periods after release.
* Coder burnout deadlines.
* Thread-safe event logging.
* Condition-variable based communication between waiting coders and the monitor.
* Graceful simulation shutdown.
* Special handling for the one-coder case.

## Instructions

### Compilation

The project uses the provided `Makefile`.

Compile the project with:

```bash
make
```

This produces the `codexion` executable.

To remove object files:

```bash
make clean
```

To remove object files and the executable:

```bash
make fclean
```

To rebuild everything:

```bash
make re
```

### Execution

The program expects eight arguments:

```text
./codexion number_of_coders time_to_burnout time_to_compile time_to_debug time_to_refactor number_of_compiles_required dongle_cooldown scheduler
```

The scheduler must be either `fifo` or `edf`.

Example:

```bash
./codexion 5 1500 200 200 100 5 100 edf
```

This starts a simulation with:

* 5 coders
* 1500 ms before burnout
* 200 ms compilation time
* 200 ms debugging time
* 100 ms refactoring time
* 5 required compilations per coder
* 100 ms dongle cooldown
* EDF scheduling

Another example using FIFO:

```bash
./codexion 5 900 200 200 100 5 0 fifo
```

### Output

Events are printed using timestamps relative to the beginning of the simulation.

For example:

```text
0 1 has taken a dongle
0 1 has taken a dongle
0 1 is compiling (1)
200 1 is debugging
400 1 is refactoring
```

The timestamp is expressed in milliseconds.

## Blocking cases handled

### Deadlock prevention

A coder requires two dongles before it can compile. Acquiring the two resources independently could create a circular wait:

```text
Coder 1 -> holds dongle A, waits for B
Coder 2 -> holds dongle B, waits for A
```

The implementation avoids this pattern by checking the availability of **both dongles while holding the shared simulation mutex**. A coder does not acquire one dongle and then wait while holding it for the second one.

The request is granted only when both dongles satisfy the readiness conditions.

### Coffman's conditions

The implementation reduces the possibility of circular wait by coordinating dongle acquisition through `state_mutex`. The two dongles are checked and marked as occupied as one synchronized operation.

There is therefore no sequence where a coder holds one dongle while independently waiting for the other.

### Scheduler ordering

Each request is inserted into both dongle scheduling heaps.

For EDF:

```text
earliest deadline -> highest priority
```

For FIFO:

```text
earliest request sequence number -> highest priority
```

A request is eligible only if it is the head of the scheduling heap for **both** dongles it requires.

This prevents a coder from bypassing an earlier or higher-priority request simply because the dongle happens to be physically free.

### Starvation prevention

FIFO provides ordering based on request arrival. EDF prioritizes the earliest burnout deadline, which is intended to prevent coders with imminent deadlines from being indefinitely postponed.

The request sequence number also provides deterministic ordering when EDF deadlines are equal.

The implementation does not use a separate aging mechanism.

### Dongle cooldown

After a coder releases its dongles, each dongle receives a new `available_at` timestamp:

```text
available_at = current_time + dongle_cooldown
```

A dongle cannot be granted again until this timestamp has been reached.

This prevents another coder from immediately reusing a recently released dongle when a cooldown period is required.

### Precise burnout detection

The monitor thread continuously checks every coder's deadline.

Each coder's deadline is updated when compilation begins:

```text
deadline = current_timestamp + time_to_burnout
```

The monitor compares the current timestamp against each deadline and stops the simulation when a coder reaches its burnout time.

### Simulation termination

Access to the `should_stop` state is synchronized through `state_mutex`.

When the simulation must terminate, `should_stop` is set and `state_cond` is broadcast so that waiting coder threads can wake up and terminate instead of remaining blocked.

### Log serialization

All output is protected by `log_mutex`.

This prevents multiple coder or monitor threads from writing to `stdout` simultaneously and producing interleaved or corrupted log messages.

## Thread synchronization mechanisms

### `pthread_mutex_t`

The implementation uses mutexes to protect shared state.

#### `state_mutex`

`state_mutex` protects simulation state such as:

* `should_stop`
* coder deadlines
* coder compilation counters
* dongle ownership
* dongle cooldown timestamps
* scheduling heaps
* request sequence numbers

For example, a request is inserted into both dongle heaps while `state_mutex` is held. This prevents another coder from modifying the same scheduling state simultaneously.

The acquisition process also locks `state_mutex` while checking both dongles and granting them.

This makes the following operations atomic from the point of view of competing coder threads:

```text
check both dongles
        ↓
verify request priority
        ↓
remove request from both heaps
        ↓
mark both dongles as in use
```

### `log_mutex`

`log_mutex` serializes access to the output.

Without it, two threads could execute:

```text
printf(...)
```

at the same time and produce interleaved output.

The logging functions therefore lock `log_mutex`, print the event, flush the output, and release the mutex.

### `pthread_cond_t`

The simulation uses `state_cond` to communicate state changes between threads.

Coders waiting for dongles sleep on the condition variable instead of continuously modifying the scheduling state.

When relevant state changes occur, the condition is broadcast.

For example, when dongles are released:

```text
coder releases dongles
        ↓
dongle state is updated
        ↓
state_cond is broadcast
        ↓
waiting coders wake up
        ↓
each coder rechecks its request
```

The condition variable is always used together with `state_mutex`, which protects the state being waited on.

### Monitor-to-coder communication

The monitor thread periodically checks for burnout.

When a coder burns out:

```text
monitor detects deadline
        ↓
should_stop = 1
        ↓
state_cond is broadcast
        ↓
waiting coders wake up
        ↓
coders detect should_stop
        ↓
threads terminate
```

This prevents coder threads from remaining blocked on the condition variable after the simulation has ended.

### Heap synchronization

Each dongle owns a scheduling heap containing requests for that dongle.

The heap operations themselves are not protected by an individual mutex. Instead, access to the heaps is performed while holding `state_mutex`.

This provides one synchronization point for operations such as:

* adding a request;
* removing a request;
* checking the highest-priority request;
* changing dongle ownership.

This is particularly important because a single request exists in two heaps at the same time.

### Race-condition example

Consider two coders trying to acquire the same dongles at nearly the same time.

Without synchronization, both could observe:

```text
dongle->in_use == 0
```

and both could subsequently mark the dongle as occupied.

With `state_mutex`:

```text
Coder A locks state_mutex
Coder A checks dongles
Coder A marks dongles as occupied
Coder A unlocks state_mutex

Coder B locks state_mutex
Coder B sees that the dongles are occupied
Coder B waits
```

Only one coder can therefore perform the check-and-grant operation at a time.

## Technical choices

### Request scheduling

Requests are represented by `t_request` structures containing:

* coder ID;
* burnout deadline;
* sequence number.

The sequence number is assigned when the request is submitted:

```text
seq = sim->seq_counter++
```

This gives every request a unique ordering value.

### Binary heap

Each dongle has its own binary heap.

The heap provides efficient insertion and removal while keeping the highest-priority request at the top.

The comparison depends on the selected scheduler:

```text
EDF:
    lower deadline = higher priority

FIFO:
    lower sequence number = higher priority
```

### Two-heap acquisition rule

Because every coder needs two dongles, its request is inserted into both relevant heaps.

The request can only be granted when it is simultaneously the highest-priority request in both heaps.

This prevents a coder from taking a dongle that belongs to a higher-priority request waiting for that same resource.

## Resources

### POSIX threads

The implementation uses the POSIX threads API:

* `pthread_create`
* `pthread_join`
* `pthread_mutex_t`
* `pthread_mutex_lock`
* `pthread_mutex_unlock`
* `pthread_cond_t`
* `pthread_cond_wait`
* `pthread_cond_timedwait`

Documentation:

* POSIX Threads — The Open Group
* `pthread_create(3)`
* `pthread_mutex_lock(3)`
* `pthread_cond_wait(3)`

### C documentation

* GNU C Library documentation
* `man pthreads`
* `man pthread_mutex`
* `man pthread_cond`

### Concurrency concepts

The project is based on classic concurrency concepts including:

* mutual exclusion;
* race conditions;
* deadlock;
* circular wait;
* starvation;
* condition variables;
* producer/consumer-style synchronization;
* resource allocation;
* priority scheduling.

Classic reference:

* *The Little Book of Semaphores* — Allen B. Downey
* *Operating System Concepts* — Abraham Silberschatz, Peter B. Galvin, Greg Gagne

### AI usage

AI was used as a development and review assistant during the project.

It was used for:

* identifying potential race conditions in the dongle acquisition mechanism;
* analysing the interaction between the two dongle scheduling heaps;
* reviewing code organization and reducing functions to comply with the 42 coding-style line limits;
* helping prepare and structure this README.


## Project structure

```text
.
├── coder.c
├── codexion.h
├── dongle.c
├── dongle_bis.c
├── heap.c
├── heap_bis.c
├── init.c
├── log.c
├── main.c
├── Makefile
├── monitor.c
├── parsing.c
├── utils.c
├── utils_bis.c
└── README.md
```

### Main components

| File          | Responsibility                                         |
| ------------- | ------------------------------------------------------ |
| `main.c`      | Simulation startup, thread creation and shutdown       |
| `coder.c`     | Coder lifecycle and compilation workflow               |
| `dongle.c`    | Dongle acquisition and release coordination            |
| `heap.c`      | Heap ordering and heap operations                      |
| `heap_bis.c`  | Heap insertion, removal and access                     |
| `monitor.c`   | Burnout monitoring                                     |
| `init.c`      | Simulation and resource initialization                 |
| `parsing.c`   | Command-line argument parsing                          |
| `log.c`       | Thread-safe logging                                    |
| `utils.c`     | Timing and memory utilities                            |
| `utils_bis.c` | Simulation utility functions                           |
| `codexion.h`  | Shared structures, constants and function declarations |
| `Makefile`    | Compilation rules                                      |

