# Real-Time-Event-Monitor
Linux System Event Monitoring Project
# Real-Time System Event Monitoring with Alert

## 1. Project Overview

Real-Time System Event Monitoring with Alert is a Linux-based monitoring application developed in C++17. The purpose of this project is to monitor important system activities in real time, detect unusual resource usage, and identify changes occurring inside a selected folder.

The application continuously monitors CPU usage, memory usage, and file system activities. Whenever a specified resource limit is exceeded or an important file event occurs, the system generates an alert or event message in the terminal. All monitoring activities are also saved in a log file named `events.log`.

This project demonstrates the practical use of Operating System concepts, including multithreading, file system monitoring, system resource monitoring, synchronization, and signal handling.

## 2. Project Objectives

- Monitor CPU utilization in real time.
- Monitor RAM (memory) utilization.
- Generate alerts when CPU or memory usage exceeds user-defined limits.
- Detect file creation, modification, deletion, and renaming.
- Display monitoring information and alerts in the terminal.
- Maintain a record of events in a log file.
- Use multiple threads to perform monitoring tasks simultaneously.
- Allow the user to stop the monitoring application safely using Ctrl+C.

## 3. Main Features

### CPU Monitoring
The application reads CPU statistics from the Linux `/proc/stat` file and calculates CPU usage as a percentage.

If CPU usage exceeds the configured threshold, an alert is generated.

### Memory Monitoring
The application reads memory information from `/proc/meminfo` to calculate the percentage of RAM currently in use.

If memory usage exceeds the configured threshold, the application generates a memory alert.

### File System Monitoring
The application uses the Linux `inotify` mechanism to monitor a selected directory.

It detects the following activities:

- **File Creation:** Detects when a new file is created.
- **File Modification:** Detects when an existing file is modified.
- **File Deletion:** Detects when a file is deleted.
- **File Renaming or Moving:** Detects when a file is moved out of or into the monitored directory.

### Alert System
The application displays different types of messages:

- `INFO` – General monitoring information.
- `EVENT` – File system activity.
- `ALERT` – Important events such as high CPU usage, high memory usage, or file deletion.

Alerts are displayed in red in the terminal and include an audible terminal bell.

### Event Logging
All monitoring messages are saved in `events.log`, allowing users to review previous system activities and alerts.

## 4. Technologies and Tools Used

| Technology | Purpose |
|---|---|
| C++17 | Main programming language |
| Linux / Ubuntu | Operating system environment |
| GCC / G++ | C++ compiler |
| POSIX Threads | Multithreading |
| Linux inotify | File system event monitoring |
| `/proc/stat` | CPU information |
| `/proc/meminfo` | Memory information |
| Mutex | Synchronization between threads |
| Atomic Variables | Safe shared-state access |
| Signal Handling | Handling Ctrl+C |
| GitHub Codespaces | Development and testing environment |

## 5. Operating System Concepts Used

### Multithreading
The application uses two separate threads:

1. **System Monitoring Thread:** Continuously checks CPU and memory usage.
2. **File Monitoring Thread:** Watches the selected folder for file system events.

Both threads work simultaneously.

### Mutex Synchronization
A mutex is used to protect the reporting function so that multiple threads do not print or write monitoring messages at the same time.

### Atomic Variables
Atomic variables are used for shared monitoring information, including the program's running state and total alert count.

### Signal Handling
The application handles the SIGINT signal. When the user presses Ctrl+C, the monitoring process is instructed to stop.

### File System Monitoring
Linux inotify provides notifications when changes occur in the monitored directory.

### System Resource Monitoring
The application uses Linux virtual files in the `/proc` directory to obtain CPU and memory statistics.

## 6. Project Requirements

To run this project, you need:

- A Linux-based operating system such as Ubuntu.
- GCC/G++ compiler.
- C++17 support.
- POSIX thread support.
- Linux inotify support.

## 7. How to Compile and Run

### Step 1: Clone the Repository

Open the Linux terminal and execute:

```bash
git clone YOUR_GITHUB_REPOSITORY_URL
```

Move into the project directory:

```bash
cd Real-Time-Event-Monitor
```

### Step 2: Compile the Program

Run the following command:

```bash
g++ -std=c++17 -Wall -Wextra monitor.cpp -o monitor -pthread
```

### Step 3: Create a Folder to Monitor

```bash
mkdir test_folder
```

### Step 4: Start the Monitoring Application

Run:

```bash
./monitor test_folder
```

The application uses default CPU and memory limits of 80%.

You can also provide your own limits:

```bash
./monitor test_folder 80 80
```

The general command format is:

```bash
./monitor <folder> <cpu_limit> <memory_limit>
```

Both limits should be between 1 and 100.

## 8. Testing the Project

The following tests were performed to verify the functionality of the application.

### Test 1: CPU Alert

Start the monitor with a low CPU threshold:

```bash
./monitor test_folder 5 80
```

Generate CPU activity using:

```bash
for i in $(seq $(nproc)); do timeout 10 yes > /dev/null & done
```

The application should generate a high CPU usage alert when the measured CPU usage exceeds the configured limit.

### Test 2: Memory Alert

Run:

```bash
./monitor test_folder 80 2
```

The deliberately low memory threshold allows the memory alert mechanism to be tested.

### Test 3: File Creation

```bash
touch test_folder/hello.txt
```

Expected event: File creation detected.

### Test 4: File Modification

```bash
echo "Testing file modification" >> test_folder/hello.txt
```

Expected event: File modification detected.

### Test 5: File Deletion

```bash
rm test_folder/hello.txt
```

Expected event: File deletion detected.

### Test 6: File Renaming

```bash
touch test_folder/old.txt
mv test_folder/old.txt test_folder/new.txt
```

Expected events: File moved out or renamed, and file moved in or renamed to a new name.

### Test 7: Event Log Verification

```bash
cat events.log
```

This displays the monitoring messages and recorded events.

### Test 8: Safe Shutdown

Press:

```text
Ctrl + C
```

The application stops monitoring and displays the total number of alerts.

## 9. Project Structure

```text
Real-Time-Event-Monitor/
│
├── monitor.cpp       # Main C++ source code
├── README.md         # Project documentation
├── events.log        # Recorded monitoring events
└── test_folder/      # Directory used for testing
```

The `monitor` executable is generated after compilation and does not need to be committed to GitHub.

## 10. Limitations

- The application monitors one selected directory at a time.
- Subdirectories are not monitored recursively.
- CPU and memory information is checked approximately every two seconds.
- Very short resource-usage spikes may not be detected.
- Alerts are displayed in the terminal rather than through desktop or email notifications.
- File monitoring uses Linux-specific inotify functionality.

## 11. Conclusion

The Real-Time System Event Monitoring with Alert project demonstrates how Operating System concepts can be implemented in a practical application using C++17 and Linux system facilities.

It combines multithreading, synchronization, atomic variables, signal handling, system resource monitoring, and file system event detection in one application.

Through continuous monitoring, threshold-based alerts, and event logging, the application provides a simple way to observe system resource usage and file activities in a Linux environment.

## 12. Author

**Project:** Real-Time System Event Monitoring with Alert

**Course:** Operating Systems

**Language:** C++17

**Platform:** Linux / Ubuntu

**Development Environment:** GitHub Codespaces
