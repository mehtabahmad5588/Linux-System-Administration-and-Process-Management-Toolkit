// ============================================================
// Linux System Administration and Process Management Toolkit
// Operating Systems - Major Project
// Compile: g++ -Wall -o toolkit main.cpp
// ============================================================
#include <iostream>
#include <string>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <ctime>
#include <vector>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <cerrno>
#include <limits>

using namespace std;

// ---------- Global log file (Challenge Feature 4) ----------
const string LOG_FILE = "toolkit_log.txt";

void logOperation(const string &op) {
    ofstream log(LOG_FILE, ios::app);
    if (!log) return;
    time_t now = time(nullptr);
    char buf[64];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", localtime(&now));
    log << "[" << buf << "] " << op << "\n";
}

// ---------- Input helpers ----------
int getIntInput() {
    string line;
    while (true) {
        if (!getline(cin, line)) return -1;
        try {
            size_t pos;
            int val = stoi(line, &pos);
            if (pos == line.size()) return val;
        } catch (...) {}
        cout << "Invalid input. Please enter a number: ";
    }
}

string getStringInput(const string &prompt) {
    string s;
    cout << prompt;
    getline(cin, s);
    return s;
}

// Run a shell command and capture output (allowed for Modules 1-3)
string runCommand(const string &cmd) {
    string result;
    FILE *pipe = popen(cmd.c_str(), "r");
    if (!pipe) return "Error: could not run command.";
    char buffer[256];
    while (fgets(buffer, sizeof(buffer), pipe) != nullptr)
        result += buffer;
    pclose(pipe);
    return result;
}

// ============================================================
// MODULE 1: System Information and Monitoring
// ============================================================
void moduleSystemInfo() {
    cout << "\n---- SYSTEM INFORMATION ----\n";
    cout << "Username: " << runCommand("whoami");
    cout << "Operating System: " << runCommand("uname -s");
    cout << "Kernel: " << runCommand("uname -r");
    cout << "Current Date/Time: " << runCommand("date");
    cout << "\nCPU Information:\n" << runCommand("lscpu | head -n 15");
    cout << "\nMemory Usage:\n" << runCommand("free -h");
    cout << "\nDisk Usage:\n" << runCommand("df -h /");
    cout << "\nSystem Uptime: " << runCommand("uptime -p");
    cout << "\nSystem information displayed successfully!\n";
    logOperation("Module 1: System information displayed");
}

// ============================================================
// MODULE 2: Process Monitoring and Management
// ============================================================
void moduleProcessMonitoring() {
    while (true) {
        cout << "\n---- PROCESS MONITORING ----\n";
        cout << "1. Display Running Processes\n";
        cout << "2. Search for a Process\n";
        cout << "3. Terminate a Process\n";
        cout << "4. Back\n";
        cout << "Enter choice: ";
        int choice = getIntInput();

        if (choice == 1) {
            cout << runCommand("ps -eo pid,ppid,user,stat,comm --sort=-pid | head -n 25");
            logOperation("Module 2: Listed running processes");
        } else if (choice == 2) {
            string name = getStringInput("Enter process name: ");
            if (name.empty()) { cout << "Invalid name.\n"; continue; }
            string out = runCommand("pgrep -a " + name);
            if (out.empty())
                cout << "Process not found: " << name << "\n";
            else {
                cout << "Process Found!\n" << out;
                logOperation("Module 2: Searched process " + name);
            }
        } else if (choice == 3) {
            string name = getStringInput("Enter process name to terminate: ");
            string pids = runCommand("pgrep " + name);
            if (pids.empty()) {
                cout << "Error: process '" << name << "' does not exist.\n";
                continue;
            }
            cout << "Found PIDs:\n" << pids;
            string pidStr = getStringInput("Enter PID to terminate: ");
            int pid = -1;
            try { pid = stoi(pidStr); } catch (...) { cout << "Invalid PID.\n"; continue; }
            if (kill(pid, SIGTERM) == 0) {
                cout << "Process " << pid << " terminated successfully.\n";
                logOperation("Module 2: Terminated PID " + to_string(pid));
            } else {
                cout << "Error: could not terminate process " << pid
                     << " (" << strerror(errno) << ")\n";
            }
        } else if (choice == 4) {
            break;
        } else {
            cout << "Invalid choice.\n";
        }
    }
}

// ============================================================
// MODULE 3: File and Directory Management
// ============================================================
void moduleFileManagement() {
    while (true) {
        cout << "\n---- FILE MANAGEMENT ----\n";
        cout << "1. Create File\n2. Create Directory\n3. Copy File\n";
        cout << "4. Rename/Move File\n5. Delete File\n6. List Files\n";
        cout << "7. File Information\n8. Back\nEnter choice: ";
        int choice = getIntInput();

        if (choice == 1) {
            string name = getStringInput("Enter file name: ");
            if (name.empty()) { cout << "Invalid name.\n"; continue; }
            ofstream f(name);
            if (!f) cout << "Error: could not create file (duplicate or permission issue).\n";
            else { f << "Created by toolkit\n"; cout << "File created successfully!\n"; }
        } else if (choice == 2) {
            string name = getStringInput("Enter directory name: ");
            if (mkdir(name.c_str(), 0755) == 0)
                cout << "Directory created successfully!\n";
            else
                cout << "Error: " << strerror(errno) << "\n";
        } else if (choice == 3) {
            string src = getStringInput("Source file: ");
            string dst = getStringInput("Destination file: ");
            if (access(src.c_str(), F_OK) != 0) { cout << "Error: source file missing.\n"; continue; }
            if (access(dst.c_str(), F_OK) == 0) { cout << "Error: destination already exists.\n"; continue; }
            ifstream in(src, ios::binary);
            ofstream out(dst, ios::binary);
            if (!in || !out) { cout << "Error copying file.\n"; continue; }
            out << in.rdbuf();
            cout << "File copied successfully!\n";
        } else if (choice == 4) {
            string src = getStringInput("Current name: ");
            string dst = getStringInput("New name: ");
            if (access(src.c_str(), F_OK) != 0) { cout << "Error: file not found.\n"; continue; }
            if (rename(src.c_str(), dst.c_str()) == 0)
                cout << "Renamed successfully!\n";
            else
                cout << "Error: " << strerror(errno) << "\n";
        } else if (choice == 5) {
            string name = getStringInput("File to delete: ");
            if (access(name.c_str(), F_OK) != 0) { cout << "Error: file not found.\n"; continue; }
            if (remove(name.c_str()) == 0) cout << "Deleted successfully!\n";
            else cout << "Error: " << strerror(errno) << "\n";
        } else if (choice == 6) {
            cout << runCommand("ls -l");
        } else if (choice == 7) {
            string name = getStringInput("File name: ");
            if (access(name.c_str(), F_OK) != 0) { cout << "Error: file not found.\n"; continue; }
            cout << runCommand("stat " + name);
        } else if (choice == 8) {
            break;
        } else {
            cout << "Invalid choice.\n";
        }
    }
}

// ============================================================
// MODULE 4: Process Creation Using fork()
// ============================================================
void moduleProcessCreation() {
    cout << "\n---- PROCESS CREATION ----\nCreating child processes...\n";
    logOperation("Module 4: fork() demonstration");

    pid_t p1 = fork();
    if (p1 < 0) { perror("fork"); return; }
    if (p1 == 0) {
        cout << "Child 1 PID: " << getpid() << " | Parent PID: " << getppid() << "\n";
        cout << "Child 1: Task completed.\n";
        exit(0);
    }

    pid_t p2 = fork();
    if (p2 < 0) { perror("fork"); return; }
    if (p2 == 0) {
        cout << "Child 2 PID: " << getpid() << " | Parent PID: " << getppid() << "\n";
        cout << "Child 2: Task completed.\n";
        exit(0);
    }

    cout << "Parent PID: " << getpid() << "\n";
    waitpid(p1, nullptr, 0);
    waitpid(p2, nullptr, 0);
    cout << "Parent: Both child processes completed.\n";
}

// ============================================================
// MODULE 5: Process Execution Using exec()
// ============================================================
void moduleProcessExecution() {
    cout << "\n-------- PROCESS EXECUTION --------\n";
    cout << "Before exec() call\nExecuting another program...\n";
    logOperation("Module 5: exec() demonstration");

    pid_t pid = fork();
    if (pid < 0) { perror("fork"); return; }
    if (pid == 0) {
        // execlp replaces the child process image with /bin/ls
        execlp("ls", "ls", "-l", (char *)nullptr);
        // If exec succeeds, this line NEVER runs:
        perror("exec failed");
        exit(1);
    }
    int status;
    waitpid(pid, &status, 0);
    cout << "Execution completed.\n";
    // Explanation: exec() replaces the current process image; successful exec()
    // never returns, so code after it cannot execute.
    cout << "Note: Statements after a successful exec() never execute because\n"
            "exec() replaces the process image entirely.\n";
}

// ============================================================
// MODULE 6: Process Termination and Synchronization
// ============================================================
void moduleProcessSync() {
    cout << "\n-------- PROCESS SYNCHRONIZATION --------\n";
    logOperation("Module 6: Synchronization demonstration");

    // Normal termination + wait + exit status
    cout << "\n[1] Normal child termination with exit(0):\n";
    pid_t pid = fork();
    if (pid == 0) {
        cout << "Child: Performing task...\n";
        cout << "Child: Task completed. Terminating with exit(0).\n";
        exit(0);
    }
    int status;
    cout << "Parent: Waiting for child...\n";
    waitpid(pid, &status, 0);
    cout << "Parent: Child finished. Exit status: "
         << WEXITSTATUS(status) << "\n";

    // Child with exit(1)
    cout << "\n[2] Child terminating with exit(1):\n";
    pid = fork();
    if (pid == 0) {
        cout << "Child: Simulating failure, exit(1).\n";
        exit(1);
    }
    waitpid(pid, &status, 0);
    cout << "Parent: Retrieved exit status: " << WEXITSTATUS(status) << "\n";

    // Zombie demonstration (parent delays wait)
    cout << "\n[3] Zombie process demonstration:\n";
    pid = fork();
    if (pid == 0) {
        cout << "Zombie-child PID " << getpid() << " exiting immediately.\n";
        exit(0);
    }
    cout << "Parent: Sleeping 3s while child is a zombie (check 'ps' state Z)...\n";
    sleep(3);
    waitpid(pid, &status, 0);
    cout << "Parent: Zombie reaped.\n";

    // Orphan demonstration
    cout << "\n[4] Orphan process demonstration:\n";
    pid = fork();
    if (pid == 0) {
        cout << "Orphan-child PID " << getpid() << " sleeping 5s; parent will exit.\n";
        sleep(5);
        cout << "Orphan-child: my new parent is PID " << getppid() << " (init/systemd).\n";
        exit(0);
    }
    cout << "Parent: Exiting before child finishes -> child becomes orphan.\n";
    // Parent does not wait; init adopts the child.
}

// ============================================================
// MODULE 7: File Permissions Management
// ============================================================
void modulePermissions() {
    cout << "\n-------- FILE PERMISSIONS --------\n";
    string name = getStringInput("Enter file name: ");
    if (access(name.c_str(), F_OK) != 0) {
        cout << "Error: file not found.\n";
        return;
    }
    cout << runCommand("stat -c 'Current Permissions: %a' " + name);
    string permStr = getStringInput("Enter new permissions (e.g., 755): ");
    int perm = -1;
    try { perm = stoi(permStr, nullptr, 8); } catch (...) {}
    if (perm < 0) { cout << "Invalid permission value.\n"; return; }
    if (chmod(name.c_str(), perm) == 0) {
        cout << "Permissions updated successfully!\n";
        cout << runCommand("stat -c 'New Permissions: %a' " + name);
        cout << "Explanation: r=read(4), w=write(2), x=execute(1).\n"
                "755 = owner rwx, group r-x, others r-x.\n"
                "644 = owner rw-, group r--, others r--.\n"
                "700 = owner rwx, group ---, others ---.\n";
    } else {
        cout << "Error changing permissions: " << strerror(errno) << "\n";
    }
    logOperation("Module 7: Changed permissions of " + name);
}

// ============================================================
// ADVANCED FEATURES (Challenge) - 2 implemented here
// ============================================================
void advancedFeatures() {
    while (true) {
        cout << "\n---- ADVANCED FEATURES ----\n";
        cout << "1. System Health Report\n";
        cout << "2. Automatic Backup\n";
        cout << "3. Execution Log\n";
        cout << "4. Integration Challenge (Student File Processing)\n";
        cout << "5. Back\nEnter choice: ";
        int c = getIntInput();

        if (c == 1) {
            ofstream r("health_report.txt");
            r << "===== SYSTEM HEALTH REPORT =====\n" << runCommand("date");
            r << "\nCPU:\n" << runCommand("lscpu | head -n 10");
            r << "\nMemory:\n" << runCommand("free -h");
            r << "\nDisk:\n" << runCommand("df -h /");
            r << "\nUptime:\n" << runCommand("uptime");
            r.close();
            cout << "Report generated: health_report.txt\n";
        } else if (c == 2) {
            string src = getStringInput("File to back up: ");
            if (access(src.c_str(), F_OK) != 0) { cout << "File missing.\n"; continue; }
            mkdir("backup", 0755);
            string dst = "backup/" + src;
            ifstream in(src, ios::binary);
            ofstream out(dst, ios::binary);
            out << in.rdbuf();
            cout << "Backup created: " << dst << "\n";
        } else if (c == 3) {
            cout << "\n---- EXECUTION LOG ----\n" << runCommand("cat " + LOG_FILE);
        } else if (c == 4) {
            // Integration Challenge (5 marks)
            cout << "\n---- INTEGRATION CHALLENGE ----\n";
            mkdir("StudentRecords", 0755);
            cout << "1. Created StudentRecords directory.\n";

            ofstream f("StudentRecords/student.txt");
            f << "Student Name: Example\nRoll: 123\n";
            f.close();
            cout << "2. Created StudentRecords/student.txt.\n";

            chmod("StudentRecords/student.txt", 0644);
            cout << "3. Set permission 644.\n";

            pid_t pid = fork();
            if (pid == 0) {
                cout << "4. Child created (PID " << getpid() << "), calling exec...\n";
                execlp("ls", "ls", "-l", "StudentRecords", (char *)nullptr);
                perror("exec failed");
                exit(1);
            }
            int status;
            waitpid(pid, &status, 0);
            cout << "6. Parent waited; child exit status = "
                 << WEXITSTATUS(status) << "\n";
            cout << "7. Final process status displayed.\n";

            mkdir("backup", 0755);
            ifstream in("StudentRecords/student.txt", ios::binary);
            ofstream out("backup/student.txt", ios::binary);
            out << in.rdbuf();
            cout << "8. Backup created at backup/student.txt.\n";
            logOperation("Integration Challenge completed");
        } else if (c == 5) break;
        else cout << "Invalid choice.\n";
    }
}

// ============================================================
// MAIN MENU
// ============================================================
int main() {
    while (true) {
        cout << "\n============================================\n";
        cout << "  LINUX SYSTEM ADMINISTRATION TOOLKIT\n";
        cout << "============================================\n";
        cout << "1. System Information\n";
        cout << "2. Process Monitoring\n";
        cout << "3. File and Directory Management\n";
        cout << "4. Process Creation (fork)\n";
        cout << "5. Process Execution (exec)\n";
        cout << "6. Process Termination and Synchronization\n";
        cout << "7. File Permissions Management\n";
        cout << "8. Advanced Features\n";
        cout << "9. Exit\n";
        cout << "Enter your choice: ";

        int choice = getIntInput();
        switch (choice) {
            case 1: moduleSystemInfo(); break;
            case 2: moduleProcessMonitoring(); break;
            case 3: moduleFileManagement(); break;
            case 4: moduleProcessCreation(); break;
            case 5: moduleProcessExecution(); break;
            case 6: moduleProcessSync(); break;
            case 7: modulePermissions(); break;
            case 8: advancedFeatures(); break;
            case 9:
                cout << "Exiting toolkit. Goodbye!\n";
                return 0;
            default:
                cout << "Invalid choice. Please enter 1-9.\n";
        }
    }
}
