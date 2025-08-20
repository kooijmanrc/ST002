#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <unistd.h>
#include <dirent.h>

/**
 * @brief Finds the Process ID (PID) of a process with a specific name and argument.
 * * This function iterates through all running processes by checking directories in /proc.
 * For each process, it reads the command line arguments from the 'cmdline' file and the
 * process name from the 'comm' file. It returns the PID of the first process that
 * matches both the given name and argument.
 * * @param process_name The name of the process to search for (e.g., "myproc").
 * @param argument The specific argument to match within the process's command line.
 * @return The PID of the matching process, or -1 if no such process is found.
 */
int find_pid_by_name_and_arg(const std::string& process_name, const std::string& argument) {
    // Open the /proc directory
    DIR* proc_dir = opendir("/proc");
    if (!proc_dir) {
        std::cerr << "Error: Unable to open /proc directory." << std::endl;
        return -1;
    }

    // Iterate through entries in /proc
    struct dirent* entry;
    while ((entry = readdir(proc_dir)) != nullptr) {
        // Check if the entry name is a directory representing a PID
        if (entry->d_type == DT_DIR) {
            std::string dir_name = entry->d_name;
            bool is_pid_dir = true;
            for (char c : dir_name) {
                if (!isdigit(c)) {
                    is_pid_dir = false;
                    break;
                }
            }

            if (is_pid_dir) {
                // Construct file paths
                std::string pid_str = dir_name;
                std::string cmdline_path = "/proc/" + pid_str + "/cmdline";
                std::string comm_path = "/proc/" + pid_str + "/comm";

                // Read process name from /proc/[pid]/comm
                std::ifstream comm_file(comm_path);
                std::string current_process_name;
                if (comm_file) {
                    std::getline(comm_file, current_process_name);
                }
                comm_file.close();

                // Check if the process name matches
                if (current_process_name == process_name) {
                    // Read command line arguments from /proc/[pid]/cmdline
                    std::ifstream cmdline_file(cmdline_path);
                    if (cmdline_file) {
                        std::string cmdline;
                        // Read the entire file into a string, replacing null bytes with spaces
                        char c;
                        while (cmdline_file.get(c)) {
                            if (c == '\0') {
                                cmdline += ' ';
                            } else {
                                cmdline += c;
                            }
                        }
                        cmdline_file.close();

                        // Check if the command line contains the specific argument
                        if (cmdline.find(argument) != std::string::npos) {
                            closedir(proc_dir);
                            return std::stoi(pid_str);
                        }
                    }
                }
            }
        }
    }

    closedir(proc_dir);
    return -1; // Process not found
}

int main() {
    std::string process_to_find = "myproc";
    std::string argument_to_find = "-myarg";
    int pid = find_pid_by_name_and_arg(process_to_find, argument_to_find);

    if (pid != -1) {
        std::cout << "Found PID for process '" << process_to_find << "' with argument '" << argument_to_find << "': " << pid << std::endl;
    } else {
        std::cout << "Could not find a process '" << process_to_find << "' with argument '" << argument_to_find << "'." << std::endl;
    }

    return 0;
}