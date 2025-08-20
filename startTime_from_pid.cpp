#include <iostream>
#include <string>
#include <fstream>
#include <stdexcept>
#include <vector>

// POSIX headers for system information
#include <unistd.h>
#include <sys/types.h>
#include <time.h>

/**
 * @brief Gets the system's boot time in seconds since the Unix epoch.
 *
 * It reads the 'btime' value from /proc/stat.
 *
 * @return The boot time as a time_t, or 0 on failure.
 */
time_t get_system_boot_time() {
    std::ifstream stat_file("/proc/stat");
    if (!stat_file.is_open()) {
        std::cerr << "Error: Could not open /proc/stat" << std::endl;
        return 0;
    }

    std::string line;
    while (std::getline(stat_file, line)) {
        // The btime line contains the boot time in seconds since the epoch
        if (line.rfind("btime ", 0) == 0) {
            try {
                return std::stoll(line.substr(6));
            } catch (const std::exception& e) {
                std::cerr << "Error parsing btime: " << e.what() << std::endl;
                return 0;
            }
        }
    }
    return 0; // btime not found
}

/**
 * @brief Gets the start time of a process given its PID.
 *
 * @param pid The process ID.
 * @return The start time as a time_t (seconds since epoch), or 0 if the
 * process is not found or an error occurs.
 */
time_t get_process_start_time(pid_t pid) {
    // 1. Get the system boot time
    time_t boot_time = get_system_boot_time();
    if (boot_time == 0) {
        return 0; // Failed to get boot time
    }

    // 2. Get the number of clock ticks per second
    long ticks_per_second = sysconf(_SC_CLK_TCK);
    if (ticks_per_second <= 0) {
        std::cerr << "Error: Could not get system clock ticks per second." << std::endl;
        return 0;
    }

    // 3. Read the process's stat file
    std::string stat_path = "/proc/" + std::to_string(pid) + "/stat";
    std::ifstream stat_file(stat_path);
    if (!stat_file.is_open()) {
        // This is not necessarily an error; the process might have just ended.
        // std::cerr << "Error: Could not open " << stat_path << std::endl;
        return 0;
    }

    std::string stat_content;
    std::getline(stat_file, stat_content);

    // The stat file is a single line with space-separated values. We need the 22nd value.
    std::vector<std::string> stat_values;
    size_t start = 0, end = 0;
    // Special handling for the second field (the command name) which can contain spaces
    start = stat_content.find('(') + 1;
    end = stat_content.rfind(')');
    stat_values.push_back(stat_content.substr(0, start-2)); // value 1
    stat_values.push_back(stat_content.substr(start, end-start)); // value 2 (command)
    
    std::string remaining = stat_content.substr(end + 2);
    std::istringstream iss(remaining);
    std::string val;
    while(iss >> val) {
        stat_values.push_back(val);
    }
    
    // According to proc(5) man page, starttime is the 22nd field (index 21).
    // Our parsing method is slightly different. After the command name, it's the 20th value.
    // The value at index 2 is the state, 3 is ppid, etc. So starttime is at index 21.
    if (stat_values.size() > 21) {
        try {
            long long starttime_ticks = std::stoll(stat_values[21]);
            long seconds_after_boot = starttime_ticks / ticks_per_second;
            return boot_time + seconds_after_boot;
        } catch (const std::exception& e) {
            std::cerr << "Error parsing starttime from stat file: " << e.what() << std::endl;
            return 0;
        }
    }

    return 0; // Could not find start time
}


// --- Example Usage ---
int main() {
    // Get the PID of the current process for a simple test
    pid_t my_pid = getpid();
    std::cout << "Checking start time for current process (PID: " << my_pid << ")" << std::endl;

    time_t start_time = get_process_start_time(my_pid);

    if (start_time != 0) {
        // ctime adds a newline character at the end, which we can remove
        char* time_str = ctime(&start_time);
        time_str[strlen(time_str) - 1] = '\0'; // Remove newline

        std::cout << "✅ Process started at: " << time_str << std::endl;
        std::cout << "(Epoch time: " << start_time << ")" << std::endl;
    } else {
        std::cout << "❌ Could not retrieve the process start time." << std::endl;
    }

    return 0;
}