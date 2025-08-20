#include <iostream>
#include <string>
#include <vector>
#include <filesystem>
#include <fstream>
#include <stdexcept>

// A POSIX header for the pid_t type
#include <sys/types.h>

/**
 * @brief Finds the PID of a running process by its name and one of its arguments.
 *
 * This function iterates through the /proc directory, reads the command line
 * for each process, and checks if it contains both the specified process name
 * and argument.
 *
 * @param process_name The name of the process executable (e.g., "myproc").
 * @param process_arg The argument to search for (e.g., "myarg").
 * @return The PID of the first matching process, or -1 if no match is found.
 */
pid_t find_pid(const std::string& process_name, const std::string& process_arg) {
    // The /proc directory contains information about running processes
    const std::filesystem::path proc_dir("/proc");

    for (const auto& entry : std::filesystem::directory_iterator(proc_dir)) {
        if (entry.is_directory()) {
            pid_t pid = -1;
            try {
                // Directory names in /proc that are numbers correspond to PIDs
                pid = std::stoi(entry.path().filename().string());
            } catch (const std::invalid_argument&) {
                // Not a numeric directory, so skip (e.g., /proc/sys)
                continue;
            } catch (const std::out_of_range&) {
                continue; // PID too large, skip
            }

            // Construct the path to the cmdline file for this process
            std::filesystem::path cmdline_path = entry.path() / "cmdline";

            if (std::filesystem::exists(cmdline_path)) {
                std::ifstream cmdline_file(cmdline_path);
                if (cmdline_file.is_open()) {
                    std::string cmdline_content;
                    // Read the entire file content. Note: args are null-separated.
                    std::getline(cmdline_file, cmdline_content, '\0'); 
                    
                    // The first part is the executable path
                    std::string exe_path = cmdline_content;

                    // Read the rest of the arguments
                    std::string all_args = exe_path;
                    while(std::getline(cmdline_file, cmdline_content, '\0')) {
                        all_args += " " + cmdline_content;
                    }
                    
                    // Check if both the process name and the argument are present
                    if (exe_path.find(process_name) != std::string::npos &&
                        all_args.find(process_arg) != std::string::npos) {
                        return pid; // Found it! 🎉
                    }
                }
            }
        }
    }

    return -1; // Process not found
}

// --- Example Usage ---
int main() {
    std::string proc_to_find = "myproc";
    std::string arg_to_find = "myarg";

    // To test this, you can run a command in another terminal like:
    // sleep 1000 /some/path/myproc -argu1 -myarg -argu3
    // Note: The executable "myproc" doesn't need to exist for `sleep` to run with it as an argument.

    std::cout << "Searching for process '" << proc_to_find
              << "' with argument '" << arg_to_find << "'..." << std::endl;

    pid_t pid = find_pid(proc_to_find, arg_to_find);

    if (pid != -1) {
        std::cout << "✅ Found PID: " << pid << std::endl;
    } else {
        std::cout << "❌ Process not found." << std::endl;
    }

    return 0;
}