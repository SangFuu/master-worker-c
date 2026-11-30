# Master / Workers in C: a set of numbers spread across processes

A Linux program in C where a set of numbers is not stored in one place but spread across a tree of processes. A client sends orders to a master (insert, exist, min, max, sum, count, print, stop), and the master forwards them to the workers, which are organised as a binary search tree: each worker holds one value and how many times it was inserted, smaller values go to its left child, bigger ones to its right child.

We made it as a pair for our advanced C programming course (third year of the Computer Science degree at the University of Poitiers). The whole project is about system programming: processes, pipes, semaphores and threads, with every system call checked.

## What we used

- **Named pipes (FIFOs)** between the client and the master, created with `mkfifo` and removed with `unlink`.
- **System V semaphores** (`ftok`, `semget`, `semop`, `semctl`): a mutex so that only one client talks to the master at a time, and a second semaphore to synchronise the client and the master.
- **Processes**: the master starts the first worker, and each worker starts its own children with `fork` + `execv` when a new value has to go left or right. The tree of processes grows with the data.
- **Anonymous pipes** between each worker and its children, and from any worker straight back to the master to send an answer.
- **Recursive orders**: an order travels down the tree. The minimum is always found by going left and the maximum by going right, the sum and the count are gathered from both sides, and the print shows the values in order (left, current, right).
- **Clean stop**: on `stop`, each worker forwards the order to its children and waits for them with `waitpid` before ending, so no process is left behind.
- **Threads**: the `local` order runs a count on the client side with POSIX threads (`pthread_create`, `pthread_join`) sharing a counter protected by a mutex.
- **Robustness**: every system call is checked with an assert macro, and we used valgrind to find and close file descriptors that were inherited by the workers by mistake.

## The team

- **Marwane El Fadily (me):** the master–worker side. I wrote the pipe helpers (create, close, send and receive ints and floats) and the launch of a worker with `fork` and `execv`. In the workers I did the argument parsing, the stop in cascade, the insertion in the tree, the minimum, the maximum and the print, and in the master the matching orders (insert, insert many, min, max, print, stop). I also wrote the multithreaded `local` order in the client and fixed the file descriptor leaks found with valgrind.
- **Orell Delavaud:** the client–master side. He set up the master with its named pipes and semaphores and wrote its main loop, the sending of the orders and the reading of the answers in the client, and the count, exist and sum orders in the master and the workers. He also wrote our report.

## Build and run

Linux only (System V semaphores, `fork`, named pipes).

```bash
make
```

Start the master in its own terminal:

```bash
./master
```

Then send orders from another terminal, one client per order:

```bash
./client insertmany 10 95 105    # insert 10 random values in [95, 105[
./client insert 100
./client exist 100
./client howmany
./client min
./client max
./client sum
./client print                   # the values are printed in the master's terminal
./client local 3 5 20 0 10       # count with 3 threads, no master needed
./client stop
```

`test_client.sh` runs all these orders in a row. If the master is stopped abnormally, `rmsempipe.sh` removes the semaphores and the pipes it left behind.

## About this repository

This is the version we submitted in November 2026. The project was first hosted on our university GitLab, so the whole history is here, with the commit messages in French and in English.
