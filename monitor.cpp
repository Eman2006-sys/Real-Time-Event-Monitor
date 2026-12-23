#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <thread>
#include <mutex>
#include <atomic>
#include <chrono>
#include <csignal>
#include <ctime>
#include <cstdlib>
#include <cstdio>

#include <unistd.h>
#include <poll.h>
#include <sys/inotify.h>

using namespace std;

atomic<bool> running(true);
mutex printLock;
atomic<int> alertCount(0);

// Ctrl + C stops the program safely
void stopMonitor(int)
{
    running = false;
}

string currentTime()
{
    time_t now = time(nullptr);
    char buffer[32];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", localtime(&now));
    return buffer;
}

// Show a message on screen and save it in the log file
void report(const string &level, const string &message)
{
    lock_guard<mutex> guard(printLock);

    string line = "[" + currentTime() + "] [" + level + "] " + message;

    if (level == "ALERT")
    {
        alertCount++;
        cout << "\033[1;31m" << line << "\033[0m\a" << endl;
    }
    else
    {
        cout << line << endl;
    }

    ofstream log("events.log", ios::app);
    log << line << endl;
}

// Read total and idle CPU time from /proc/stat
bool readCpu(long long &total, long long &idle)
{
    ifstream file("/proc/stat");
    string name;
    long long user, nice, sys, idl, iowait, irq, softirq, steal;

    if (!(file >> name >> user >> nice >> sys >> idl >> iowait >> irq >> softirq >> steal))
        return false;

    idle = idl + iowait;
    total = user + nice + sys + idl + iowait + irq + softirq + steal;
    return true;
}

// Percentage of RAM in use, from /proc/meminfo
double memoryUsage()
{
    ifstream file("/proc/meminfo");
    string key, unit;
    long long value, total = 0, available = 0;

    while (file >> key >> value >> unit)
    {
        if (key == "MemTotal:")
            total = value;
        else if (key == "MemAvailable:")
        {
            available = value;
            break;
        }
    }

    if (total == 0)
        return -1;

    return 100.0 * (total - available) / total;
}

// Thread 1: check CPU and memory every 2 seconds
void watchSystem(double cpuLimit, double memoryLimit)
{
    long long oldTotal = 0, oldIdle = 0;
    readCpu(oldTotal, oldIdle);

    bool cpuHigh = false, memoryHigh = false;

    while (running)
    {
        for (int i = 0; i < 20 && running; i++)
            this_thread::sleep_for(chrono::milliseconds(100));

        if (!running)
            break;

        long long total, idle;

        if (!readCpu(total, idle) || total == oldTotal)
            continue;

        double cpu = 100.0 * (1.0 - double(idle - oldIdle) / (total - oldTotal));
        oldTotal = total;
        oldIdle = idle;

        double memory = memoryUsage();

        char status[64];
        snprintf(status, sizeof(status), "CPU: %.1f%%  Memory: %.1f%%", cpu, memory);
        report("INFO", status);

        // Alert only once when the limit is crossed
        if (cpu > cpuLimit && !cpuHigh)
            report("ALERT", "High CPU usage detected!");

        if (cpuHigh && cpu <= cpuLimit)
            report("INFO", "CPU usage is back to normal");

        cpuHigh = cpu > cpuLimit;

        if (memory > memoryLimit && !memoryHigh)
            report("ALERT", "High memory usage detected!");

        if (memoryHigh && memory <= memoryLimit)
            report("INFO", "Memory usage is back to normal");

        memoryHigh = memory > memoryLimit;
    }
}

// Thread 2: watch a folder for file events using inotify
void watchFolder(int notifier)
{
    char buffer[4096] __attribute__((aligned(__alignof__(inotify_event))));

    while (running)
    {
        pollfd item = {notifier, POLLIN, 0};

        // Wait up to half a second for an event
        if (poll(&item, 1, 500) <= 0)
            continue;

        ssize_t length = read(notifier, buffer, sizeof(buffer));

        if (length <= 0)
            continue;

        for (char *ptr = buffer; ptr < buffer + length;)
        {
            inotify_event *event = (inotify_event *)ptr;

            if (event->mask & IN_IGNORED)
            {
                report("ALERT", "Watched folder was removed!");
            }
            else if (event->len > 0 && string(event->name) != "events.log")
            {
                string name = event->name;

                if (event->mask & IN_CREATE)
                    report("EVENT", "Created: " + name);
                if (event->mask & IN_MODIFY)
                    report("EVENT", "Modified: " + name);
                if (event->mask & IN_DELETE)
                    report("ALERT", "Deleted: " + name);
                if (event->mask & IN_MOVED_FROM)
                    report("ALERT", "Moved out or renamed: " + name);
                if (event->mask & IN_MOVED_TO)
                    report("EVENT", "Moved in or renamed to: " + name);
            }

            ptr += sizeof(inotify_event) + event->len;
        }
    }
}

int main(int argc, char *argv[])
{
    if (argc != 2 && argc != 4)
    {
        cout << "Usage: ./monitor <folder> [cpu_limit memory_limit]\n";
        return 1;
    }

    double cpuLimit = 80, memoryLimit = 80;

    if (argc == 4)
    {
        cpuLimit = atof(argv[2]);
        memoryLimit = atof(argv[3]);

        if (cpuLimit <= 0 || cpuLimit > 100 || memoryLimit <= 0 || memoryLimit > 100)
        {
            cout << "Limits must be between 1 and 100.\n";
            return 1;
        }
    }

    int notifier = inotify_init();

    if (notifier == -1)
    {
        perror("inotify_init failed");
        return 1;
    }

    int watch = inotify_add_watch(
        notifier, argv[1],
        IN_CREATE | IN_MODIFY | IN_DELETE | IN_MOVED_FROM | IN_MOVED_TO);

    if (watch == -1)
    {
        perror("Cannot watch this folder");
        close(notifier);
        return 1;
    }

    signal(SIGINT, stopMonitor);

    report("INFO", string("Monitoring started on folder: ") + argv[1]);

    thread systemThread(watchSystem, cpuLimit, memoryLimit);
    thread folderThread(watchFolder, notifier);

    systemThread.join();
    folderThread.join();

    close(notifier);

    report("INFO", "Monitoring stopped. Total alerts: " + to_string(alertCount.load()));

    return 0;
}
