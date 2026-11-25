# Project 2: Linux System Health and Resource Monitoring Manager

An interactive bash menu that shows system information, checks CPU, memory and disk usage against a threshold the user types, lists and searches processes, terminates a process safely, writes a timestamped health report and keeps an activity log.

## Files

- [`system_monitor.sh`](system_monitor.sh): the script.
- [`sample_run/output.txt`](sample_run/output.txt): the terminal output of a real run on Ubuntu 24.04, typed from [`sample_run/input.txt`](sample_run/input.txt).
- [`sample_run/health_report_20261125_101812.txt`](sample_run/health_report_20261125_101812.txt): the health report that run generated.
- [`sample_run/activity.log`](sample_run/activity.log): the activity log that run wrote.

## How to run

On Linux:

```
bash system_monitor.sh
```

It needs `top`, `ps`, `free`, `df` and `uptime`, which come with the `procps` and `coreutils` packages on Ubuntu. macOS does not have `free` or `top -bn1`, so the script runs on Linux only.

## Screenshots

Taken in a real Ubuntu 24.04 terminal as a normal user, one menu option per screen.

| Screen | Shows |
|---|---|
| ![System information](screenshots/1_system_info.png) | Option 1: hostname, OS, kernel, uptime, date and time |
| ![CPU](screenshots/2_cpu.png) | Option 2: CPU usage and the busiest processes, threshold 80% |
| ![Memory](screenshots/3_memory.png) | Option 3: memory in MB, the usage percentage and a WARNING above the 10% threshold |
| ![Disk](screenshots/4_disk.png) | Option 4: disk space per filesystem and WARNING lines at the 2% threshold |
| ![Process search](screenshots/5_process_search.png) | Option 5: the top 15 processes, then a search by name for `sleep` |
| ![Terminate](screenshots/6_terminate.png) | Option 6: PID 1 refused as protected, a root process refused with Permission denied, then the user's own process terminated after `y` |
| ![Health report](screenshots/7_health_report.png) | Option 7: the report saved to `./reports`, then the top of the timestamped report file |
| ![Activity log](screenshots/8_activity_log.png) | Option 8: the activity log with INFO, WARNING and ERROR lines |

## Script structure

The script starts with its settings: the log file path (`activity.log` next to the script) and the list of protected process names. Then come small helper functions, then one function per menu option, then `show_menu` and `main`. `main` runs a `while` loop that prints the menu, reads a choice and calls the matching function through a `case` statement. Option 10, or the end of input, prints `Goodbye.` and exits.

## Commands used

| Command | Used for |
|---|---|
| `hostname`, `uname -r`, `/etc/os-release`, `uptime`, `date` | system information |
| `top -bn2 -d 1` | CPU usage (the second sample, because the first one is an average since boot) |
| `ps -eo pid,user,%cpu,%mem,comm` | the process list, the busy processes and the process search |
| `free -m` | total, used and available memory |
| `df -h` and `df -P` | disk space per mounted filesystem |
| `kill` | terminating a process after confirmation |
| `awk`, `grep`, `mkdir -p` | reading numbers out of command output and creating the report folder |

## Functions

- Helpers: `log_activity` writes one timestamped line to the log. `read_line` reads one line and ends the program on end of input. `require_command` checks that a command exists. `read_threshold` reads a whole number from 1 to 100. `confirm` asks a y/n question. `read_cpu_usage` and `read_memory` read the numbers. `print_process_header` and `print_process_rows` print the process table.
- Menu options: `show_system_info`, `monitor_cpu`, `monitor_memory`, `monitor_disk`, `view_processes` (with `search_process`), `terminate_process`, `generate_report`, `view_log` and `clear_log`.
- Menu: `show_menu` prints the options and `main` runs the loop. `quit_program` logs the exit and says goodbye.

## Error-handling mechanisms

- Menu choice: anything other than 1 to 10 prints `ERROR: Invalid option. Enter a number from 1 to 10.` and the menu comes back.
- Thresholds: anything other than a whole number from 1 to 100 prints an error and cancels that option.
- Missing utilities: before using `top`, `ps`, `free`, `df` or `uptime` the script checks for it with `command -v` and prints `ERROR: Required command '<name>' is not installed.` instead of failing.
- Process IDs: a PID that is not a number, or that does not exist, is rejected with an error.
- Protected processes: the script refuses to terminate PID 1, itself, its parent, and the names in `PROTECTED_PROCESSES` (systemd, init, kthreadd, sshd, dbus-daemon, login).
- Permissions: when not run as root, the script refuses to terminate a process that belongs to another user. It also reports when `kill` itself fails.
- Directories: if the report directory cannot be created or written to, the script prints `ERROR: Cannot write to directory <dir>.` and continues.
- Confirmation: terminating a process and clearing the log both ask y/n first. Only `y` goes ahead.
- Logging: every action, warning and error is written to `activity.log` with a timestamp and a level (INFO, WARNING or ERROR).

## Sample run

The sample run shows every option: system information, CPU with an 80% threshold, a memory warning at a 10% threshold, a rejected threshold `abc`, disk warnings at a 2% threshold, a search by name and by PID, termination refused for PID 1 and for a root process, a cancelled and then a confirmed termination, a report, an invalid menu choice, the activity history and a cancelled log clear.
