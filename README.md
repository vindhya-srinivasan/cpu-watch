# CPU-Watch: Real-Time Process Monitor

CPU Watch is a real-time terminal-based process monitoring tool written in C for macOS and Linux. It scans running processes, identifies high CPU usage, classifies applications contextually, and optionally adjusts process priority to maintain system responsiveness.

## Features

### Real-Time Monitoring
- Continuously scans active processes using the system `ps` command
- Displays:
  - Process ID (PID)
  - CPU usage (%)
  - Process status (RUN, SLEEP, etc.)
  - Process name
  - Contextual label

### High CPU Detection
- Detects processes exceeding a configurable CPU threshold
- Tracks the number of high-CPU ("hot") processes

### Color-Coded Output
- Low CPU (<50%)
- Medium CPU (50–79%)
- High CPU (80%+)

### Process Classification
Processes are categorized based on command patterns:
- browser (chrome, firefox, safari)
- script (python, node, bash, sh)
- build (gcc, clang, make)
- background (default)

### Dynamic Priority Adjustment
- Uses `setpriority()` to lower the priority of high-CPU processes
- Helps prevent runaway processes from monopolizing CPU resources
- Can be toggled on/off during runtime

### CPU-Based Sorting
- Processes are sorted in descending order of CPU usage
- Highest CPU-consuming processes appear first
- Ties are resolved by PID

### Interactive Controls
The application supports non-blocking keyboard input:

| Key | Action |
|-----|--------|
| q   | Quit program |
| p   | Pause or resume updates |
| r   | Toggle automatic priority adjustment |
| +   | Increase CPU threshold |
| -   | Decrease CPU threshold |

### Pause Mode
- Freezes the dashboard output
- Allows inspection of process state without updates

### Configurable Options

```bash
./monitor --threshold 60 --interval 1
./monitor --quiet
