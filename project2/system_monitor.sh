#!/bin/bash
#
# system_monitor.sh - Linux System Health and Resource Monitoring Manager
# Author:  Wisdom Okechukwu
#
# What it does:
#   A menu program that shows system information, checks CPU, memory and
#   disk usage against a threshold you type, lists and searches running
#   processes, terminates a process safely, writes a health report to a
#   file, and keeps an activity log (activity.log) next to this script.
#
# How to run (on Linux):
#   bash system_monitor.sh
#
# Commands used: hostname, uname, date, uptime, top, ps, free, df, kill.

set -u

# The log file lives in the same folder as this script.
SCRIPT_DIR=$(cd "$(dirname "$0")" && pwd)
LOG_FILE="$SCRIPT_DIR/activity.log"

# Processes that must never be terminated (names, separated by spaces).
PROTECTED_PROCESSES="systemd init kthreadd sshd dbus-daemon login"

# Shared variables that the helper functions fill in.
answer=""          # the last line typed by the user
threshold=0        # the threshold typed for options 2, 3 and 4
cpu_usage=0        # CPU usage in percent
total_mb=0         # memory numbers in MB
used_mb=0
avail_mb=0
mem_usage=0        # memory usage in percent

# ---------------------------------------------------------------
# Helper functions
# ---------------------------------------------------------------

# Write one line to activity.log: [date time] [LEVEL] message
log_activity() {
    local level="$1"
    local message="$2"
    local now
    now=$(date '+%Y-%m-%d %H:%M:%S')
    echo "[$now] [$level] $message" >> "$LOG_FILE"
}

# Say goodbye, log it and stop the program.
quit_program() {
    echo "Goodbye."
    log_activity "INFO" "Program exited"
    exit 0
}

# Read one line into $answer. If the input ends (EOF), quit the program.
read_line() {
    read -r -p "$1" answer || quit_program
}

# Check that a command exists. Print an error and return 1 if it does not.
require_command() {
    if ! command -v "$1" > /dev/null 2>&1; then
        echo "ERROR: Required command '$1' is not installed."
        log_activity "ERROR" "Required command '$1' is not installed"
        return 1
    fi
    return 0
}

# Ask for a threshold (whole number 1 to 100) and store it in $threshold.
# Returns 1 when the input is not valid.
read_threshold() {
    read_line "$1"
    if [[ "$answer" =~ ^([1-9][0-9]?|100)$ ]]; then
        threshold="$answer"
        return 0
    fi
    echo "ERROR: Threshold must be a whole number from 1 to 100."
    log_activity "ERROR" "Invalid threshold entered: '$answer'"
    return 1
}

# Ask a yes/no question. Returns 0 only for y or Y.
confirm() {
    read_line "$1"
    if [[ "$answer" == "y" || "$answer" == "Y" ]]; then
        return 0
    fi
    return 1
}

# Print the column titles of the process table.
print_process_header() {
    printf "%-8s %-12s %-6s %-6s %s\n" "PID" "USER" "%CPU" "%MEM" "COMMAND"
}

# Read ps lines (pid user cpu mem command) from input and print them as a table.
print_process_rows() {
    awk '{ printf "%-8s %-12s %-6s %-6s %s\n", $1, $2, $3, $4, $5 }'
}

# Read the CPU usage with top and store it in $cpu_usage. Returns 1 on failure.
read_cpu_usage() {
    local idle
    # The first top sample is an average since boot, so use the second one.
    idle=$(top -bn2 -d 1 | grep "Cpu(s)" | tail -n 1 | tr ',' ' ' \
        | awk '{ for (i = 1; i <= NF; i++) if ($i == "id") print $(i - 1) }')
    if [[ -z "$idle" ]]; then
        echo "ERROR: Could not read the CPU usage from top."
        log_activity "ERROR" "Could not read the CPU usage from top"
        return 1
    fi
    cpu_usage=$(awk -v idle="$idle" 'BEGIN { printf "%.0f", 100 - idle }')
    return 0
}

# Read the memory numbers with free and fill total_mb, used_mb, avail_mb, mem_usage.
read_memory() {
    local line
    line=$(free -m | grep "^Mem:")
    total_mb=$(echo "$line" | awk '{ print $2 }')
    used_mb=$(echo "$line" | awk '{ print $3 }')
    avail_mb=$(echo "$line" | awk '{ print $7 }')
    mem_usage=$(awk -v used="$used_mb" -v total="$total_mb" \
        'BEGIN { printf "%d", used * 100 / total }')
}

# ---------------------------------------------------------------
# Menu option functions
# ---------------------------------------------------------------

# Option 1: show hostname, operating system, kernel, uptime, date and time.
show_system_info() {
    require_command uptime || return
    local os_name
    os_name=$(grep "^PRETTY_NAME=" /etc/os-release | cut -d= -f2 | tr -d '"')
    echo "----- System Information -----"
    echo "Hostname: $(hostname)"
    echo "Operating System: $os_name"
    echo "Kernel Version: $(uname -r)"
    echo "Uptime: $(uptime -p)"
    echo "Date and Time: $(date)"
    log_activity "INFO" "Displayed system information"
}

# Option 2: show CPU usage, the busiest processes and a warning above the threshold.
monitor_cpu() {
    require_command top || return
    require_command ps || return
    read_threshold "Enter CPU usage threshold (1-100): " || return
    read_cpu_usage || return

    echo "----- CPU Utilization -----"
    echo "CPU Usage: ${cpu_usage}%"
    echo "Top 5 processes by CPU:"
    print_process_header
    ps -eo pid,user:20,%cpu,%mem,comm --no-headers --sort=-%cpu | head -n 5 | print_process_rows
    log_activity "INFO" "Checked CPU usage: ${cpu_usage}% (threshold ${threshold}%)"

    if [[ "$cpu_usage" -gt "$threshold" ]]; then
        echo "WARNING: CPU usage ${cpu_usage}% is above the threshold of ${threshold}%"
        log_activity "WARNING" "CPU usage ${cpu_usage}% is above the threshold of ${threshold}%"
    fi

    # List every process whose CPU use is above the threshold.
    local busy
    busy=$(ps -eo pid,user:20,%cpu,%mem,comm --no-headers --sort=-%cpu \
        | awk -v limit="$threshold" '$3 > limit' | print_process_rows)
    if [[ -n "$busy" ]]; then
        echo "Processes above ${threshold}% CPU:"
        print_process_header
        echo "$busy"
        log_activity "WARNING" "Processes found above ${threshold}% CPU"
    else
        echo "No process is above ${threshold}% CPU."
    fi
}

# Option 3: show memory numbers and a warning above the threshold.
monitor_memory() {
    require_command free || return
    read_threshold "Enter memory usage threshold (1-100): " || return
    read_memory

    echo "----- Memory Utilization -----"
    echo "Total Memory: ${total_mb} MB"
    echo "Used Memory: ${used_mb} MB"
    echo "Available Memory: ${avail_mb} MB"
    echo "Memory Usage: ${mem_usage}%"
    log_activity "INFO" "Checked memory usage: ${mem_usage}% (threshold ${threshold}%)"

    if [[ "$mem_usage" -gt "$threshold" ]]; then
        echo "WARNING: Memory usage ${mem_usage}% is above the threshold of ${threshold}%"
        log_activity "WARNING" "Memory usage ${mem_usage}% is above the threshold of ${threshold}%"
    fi
}

# Option 4: show the disk table and warn about filesystems at or above the threshold.
monitor_disk() {
    require_command df || return
    read_threshold "Enter disk usage threshold (1-100): " || return

    echo "----- Disk Utilization -----"
    df -hP
    log_activity "INFO" "Checked disk usage (threshold ${threshold}%)"

    # Each line looks like: /home is at 91% (threshold 80%)
    local warnings
    warnings=$(df -P | awk -v limit="$threshold" '
        NR > 1 {
            use = $5
            sub("%", "", use)
            if (use + 0 >= limit) print $6 " is at " use "% (threshold " limit "%)"
        }')

    if [[ -z "$warnings" ]]; then
        echo "All filesystems are below ${threshold}%."
        return
    fi

    local line
    while read -r line; do
        echo "WARNING: $line"
        log_activity "WARNING" "$line"
    done <<< "$warnings"
}

# Option 5 (second part): search the processes by name or by PID.
search_process() {
    read_line "Search by 1) name, 2) PID, 0) back: "
    local type="$answer"

    if [[ "$type" == "0" ]]; then
        return
    fi
    if [[ "$type" != "1" && "$type" != "2" ]]; then
        echo "ERROR: Invalid search type. Enter 1, 2 or 0."
        log_activity "ERROR" "Invalid process search type: '$type'"
        return
    fi

    local found
    if [[ "$type" == "1" ]]; then
        read_line "Enter the process name to search for: "
        local name="$answer"
        if [[ -z "$name" ]]; then
            echo "ERROR: The process name cannot be empty."
            log_activity "ERROR" "Empty process name entered"
            return
        fi
        # Case-insensitive "contains" match on the command name (column 5).
        found=$(ps -eo pid,user:20,%cpu,%mem,comm --no-headers --sort=-%cpu \
            | awk -v text="$name" 'index(tolower($5), tolower(text)) > 0' | print_process_rows)
        shown="$name"
    else
        read_line "Enter the PID to search for: "
        local pid="$answer"
        if [[ ! "$pid" =~ ^[0-9]+$ ]]; then
            echo "ERROR: PID must be a number."
            log_activity "ERROR" "Invalid PID entered for search: '$pid'"
            return
        fi
        found=$(ps -eo pid,user:20,%cpu,%mem,comm --no-headers \
            | awk -v wanted="$pid" '$1 == wanted' | print_process_rows)
        shown="$pid"
    fi

    if [[ -z "$found" ]]; then
        echo "No process found matching '$shown'."
        log_activity "INFO" "Process search for '$shown' found nothing"
    else
        print_process_header
        echo "$found"
        log_activity "INFO" "Process search for '$shown' found a match"
    fi
}

# Option 5: show the top 15 processes by CPU, then offer a search.
view_processes() {
    require_command ps || return
    echo "----- Top 15 processes by CPU -----"
    print_process_header
    ps -eo pid,user:20,%cpu,%mem,comm --no-headers --sort=-%cpu | head -n 15 | print_process_rows
    log_activity "INFO" "Viewed the running processes"
    search_process
}

# Option 6: terminate a process after safety checks and a confirmation.
terminate_process() {
    require_command ps || return
    read_line "Enter the PID to terminate: "
    local pid="$answer"

    if [[ ! "$pid" =~ ^[0-9]+$ ]]; then
        echo "ERROR: PID must be a number."
        log_activity "ERROR" "Terminate: invalid PID entered: '$pid'"
        return
    fi
    # 10# makes bash read the number as decimal, so 0001 becomes 1.
    pid=$((10#$pid))

    local name
    name=$(ps -p "$pid" -o comm=)
    if [[ -z "$name" ]]; then
        echo "ERROR: No process with PID $pid."
        log_activity "ERROR" "Terminate: no process with PID $pid"
        return
    fi

    # Never touch PID 1, this script, its parent or a protected name.
    local protected="no"
    if [[ "$pid" -eq 1 || "$pid" -eq "$$" || "$pid" -eq "$PPID" ]]; then
        protected="yes"
    fi
    local item
    for item in $PROTECTED_PROCESSES; do
        if [[ "$name" == "$item" ]]; then
            protected="yes"
        fi
    done
    if [[ "$protected" == "yes" ]]; then
        echo "ERROR: $name (PID $pid) is a protected system process."
        log_activity "ERROR" "Terminate refused: $name (PID $pid) is protected"
        return
    fi

    # A normal user may only terminate their own processes.
    local owner me
    owner=$(ps -p "$pid" -o user:32= | awk '{ print $1 }')
    me=$(id -un)
    if [[ "$(id -u)" -ne 0 && "$owner" != "$me" ]]; then
        echo "ERROR: Permission denied: PID $pid belongs to $owner."
        log_activity "ERROR" "Terminate refused: PID $pid belongs to $owner"
        return
    fi

    if ! confirm "Terminate $name (PID $pid)? (y/n): "; then
        echo "Cancelled."
        log_activity "INFO" "Terminate cancelled for $name (PID $pid)"
        return
    fi

    if kill "$pid" 2> /dev/null; then
        echo "Process $pid terminated."
        log_activity "INFO" "Terminated process $name (PID $pid)"
    else
        echo "ERROR: Failed to terminate process $pid."
        log_activity "ERROR" "Failed to terminate process $name (PID $pid)"
    fi
}

# Option 7: write a health report file into a folder chosen by the user.
generate_report() {
    require_command top || return
    require_command ps || return
    require_command free || return
    require_command df || return
    require_command uptime || return

    read_line "Enter the directory for the report (Enter = ./reports): "
    local dir="$answer"
    if [[ -z "$dir" ]]; then
        dir="./reports"
    fi

    # Create the folder, then make sure a file can be written in it.
    local stamp file
    stamp=$(date '+%Y%m%d_%H%M%S')
    file="$dir/health_report_${stamp}.txt"
    if ! mkdir -p "$dir" 2> /dev/null || ! touch "$file" 2> /dev/null; then
        echo "ERROR: Cannot write to directory $dir."
        log_activity "ERROR" "Report failed: cannot write to directory $dir"
        return
    fi

    read_cpu_usage || cpu_usage="unknown"
    read_memory

    {
        echo "===== SYSTEM HEALTH REPORT ====="
        echo "Report generated: $(date '+%Y-%m-%d %H:%M:%S')"
        echo "Hostname: $(hostname)"
        echo ""
        echo "== CPU =="
        echo "CPU Usage: ${cpu_usage}%"
        echo "Top 5 processes by CPU:"
        print_process_header
        ps -eo pid,user:20,%cpu,%mem,comm --no-headers --sort=-%cpu | head -n 5 | print_process_rows
        echo ""
        echo "== MEMORY =="
        echo "Total Memory: ${total_mb} MB"
        echo "Used Memory: ${used_mb} MB"
        echo "Available Memory: ${avail_mb} MB"
        echo "Memory Usage: ${mem_usage}%"
        echo ""
        echo "== DISK =="
        df -hP
        echo ""
        echo "== UPTIME =="
        echo "Uptime: $(uptime -p)"
        uptime
    } > "$file"

    echo "Report saved to $file"
    log_activity "INFO" "Health report saved to $file"
}

# Option 8: print the activity log, or say that it is empty.
view_log() {
    echo "----- Activity History -----"
    if [[ -s "$LOG_FILE" ]]; then
        cat "$LOG_FILE"
    else
        echo "The activity log is empty."
    fi
    log_activity "INFO" "Viewed the activity history"
}

# Option 9: empty the activity log after a confirmation.
clear_log() {
    if confirm "Clear the activity log? (y/n): "; then
        : > "$LOG_FILE"
        echo "Activity log cleared."
    else
        echo "Cancelled."
        log_activity "INFO" "Clearing the activity log was cancelled"
    fi
}

# Print the main menu.
show_menu() {
    echo ""
    echo "===== SYSTEM HEALTH MONITOR ====="
    echo "1. Display system information"
    echo "2. Monitor CPU utilization"
    echo "3. Monitor memory utilization"
    echo "4. Monitor disk utilization"
    echo "5. View and search running processes"
    echo "6. Terminate a process"
    echo "7. Generate system health report"
    echo "8. View activity history"
    echo "9. Clear activity log"
    echo "10. Exit"
}

# The main loop: show the menu, read a choice, run the matching function.
main() {
    while true; do
        show_menu
        read_line "Enter your choice (1-10): "
        case "$answer" in
            1) show_system_info ;;
            2) monitor_cpu ;;
            3) monitor_memory ;;
            4) monitor_disk ;;
            5) view_processes ;;
            6) terminate_process ;;
            7) generate_report ;;
            8) view_log ;;
            9) clear_log ;;
            10) quit_program ;;
            *)
                echo "ERROR: Invalid option. Enter a number from 1 to 10."
                log_activity "ERROR" "Invalid menu option: '$answer'"
                ;;
        esac
    done
}

main
