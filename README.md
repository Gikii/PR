# Distributed Processing Labs

A comprehensive collection of laboratory assignments focusing on concurrent programming, inter-process communication (IPC), network socket programming, and distributed consensus algorithms. The projects span multiple languages (C, C++, Python) and demonstrate low-level system integrations as well as high-level asynchronous design patterns.

## Technologies and Concepts
* **Languages:** C, C++, Python 3
* **Concurrency:** POSIX Threads (pthreads), Mutexes, Semaphores, Condition Variables, Python `threading`.
* **Asynchronous IO:** Python `asyncio` for non-blocking task execution.
* **Networking & IPC:** TCP/IP Sockets, POSIX `fork`/`exec`, Dynamic Link Libraries (`dlopen`, `.so`).
* **Distributed Algorithms:** Scatter-Gather pattern, Raft Consensus Algorithm.

## Laboratory Assignments Breakdown

### Lab 1-2: Thread Synchronization (C)
Implementation of a concurrent Stack data structure. Demonstrates how to prevent race conditions when multiple threads (`push`/`pop`) access shared memory.
* **Lab 1:** Basic threading structure.
* **Lab 2:** Advanced synchronization utilizing Mutexes with Condition Variables (`pthread_cond_t`), and alternatively, POSIX Semaphores (`sem_t`) to enforce strict turn-based execution.

### Lab 3: Custom Shell / Process Manager (C++)
A custom command-line interface (CLI) that reads user input and executes system commands. Demonstrates process creation using `fork()`, execution via `execvp()`, and managing background vs. foreground processes utilizing `waitpid()` and signal handling.

### Lab 4 & 5: Mastermind Game & Dynamic Libraries (C++)
A two-process implementation of the Mastermind board game.
* **Coder (Server):** Generates a secret code and listens for incoming guesses via TCP sockets.
* **Decoder (Client):** Implemented as a dynamically loaded shared library (`.so`). It connects to the server, parses feedback (black/white dots), and formulates the next guess.

### Lab 6 & 7: Client-Server Chat Application (C++)
A fully functional, multithreaded chat communicator.
* **Server:** Manages multiple connected users simultaneously, handles authentication (login/register), and routes messages. Crucially, it features an offline message queue, ensuring messages sent to disconnected users are delivered upon their next login.
* **Client:** A console-based interface utilizing separate threads for listening to incoming server broadcasts and sending user input asynchronously.

### Lab 8: CPU Password Cracking (Python)
An asynchronous brute-force SHA256 password cracker. Uses Python's `asyncio` module to spawn 8 concurrent tasks that split the mathematical combination space (`itertools.product`) to find the original string matching a given hash.

### Lab 9: Scatter-Gather Image Processing (Python)
Demonstrates the Scatter-Gather distributed computing pattern. An input image is scattered (split) into multiple vertical segments based on the number of available CPU cores. Each segment is asynchronously processed (color inverted to a negative) and finally gathered back to reconstruct the output image using the `Pillow` library.

### Lab 10: Raft Consensus Algorithm Simulation (Python)
A multi-threaded simulation of a distributed cluster finding prime numbers and agreeing on the system's state.
* **Workers:** Various nodes run different mathematical primality tests (Fermat's Little Theorem, Sieve of Eratosthenes, Miller-Rabin).
* **Leader:** Manages the cluster using core concepts of the Raft algorithm. When a worker discovers a new prime, the Leader initiates a voting phase. The prime is only committed to the persistent log (`primes.txt`) if a quorum (majority) of nodes verify and vote "YES" on the candidate.

## Setup and Compilation

### C/C++ Projects (Labs 1-7)
Most C/C++ projects can be compiled using `gcc` or `g++`. For projects utilizing threads or dynamic libraries, ensure the proper flags are set:
```bash
# Example for Lab 2
gcc lab2_mut.c -o lab2 -lpthread

# Example for Labs 6 & 7
make basic
```

### Python Projects (Labs 8-10)
Require Python 3.8+ and a virtual environment.
```bash
python3 -m venv venv
source venv/bin/activate
pip install colorama Pillow
python3 main_lab10.py
