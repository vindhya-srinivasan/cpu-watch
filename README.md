# CPU Watch: Real-Time Process Monitor

A small terminal dashboard for macOS and Linux that scans running processes, labels them contextually, highlights high CPU users, and optionally lowers priority for runaway tasks.

## Build

```bash
make
```

## Run

```bash
./monitor
```

Optional flags:

```bash
./monitor --threshold 60 --interval 1
./monitor --quiet
```

## Requirements

- macOS: Xcode Command Line Tools (`xcode-select --install`)
- Linux: GCC or Clang, plus make

The project uses only standard C library calls, POSIX process tools, and your system `ps` command.
