# POSIX User-Space Shell & Process Monitor (`nsh`)

Unix shell and `/proc` process inspector written in C11 using POSIX syscalls.

## Features
- Foreground & background (`&`) process execution (`fork`, `execvp`, `waitpid`)
- Single-stage pipes (`cmd1 | cmd2`) and file redirection (`<`, `>`)
- Signal handling (`SIGINT` isolation and `SIGCHLD` background reaping)
- Built-in `procmon <pid>` command reading `/proc/[pid]/status` (state, PID/PPID, `VmRSS`, threads)

## Build & Run
```bash
make
./nsh
nsh> ls -la | grep shell
nsh> sleep 5 &
[bg 14208]
nsh> procmon 14208
nsh> exit
