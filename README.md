# CS236 — Operating Systems Lab (IIT Bombay, Spring 2026)

Lab work for CS236 (Instructor: Prof. Purushottam Kulkarni). Extends the xv6 RISC-V
teaching kernel and includes Linux systems programming.

Highlights across the labs:
- 15+ new xv6 syscalls: futex based synchronization (`futex_wait`/`futex_wake`),
  batched process creation, `mmap`/`munmap`, page table inspection, file-to-block tracing
- Kernel level threading with per-thread trapframes (trampoline + trap handler changes)
- Transmit/receive paths for the e1000 Ethernet driver; UART keystroke interception
- Lazy memory allocation, context switch tracking, priority aware futex locks
- Linux shells (pipes, I/O redirection, background jobs, signals) and multithreaded
  pthreads programs (mutexes, condition variables, producer-consumer)

Large test inputs, build artifacts and course-provided solution archives are excluded.
