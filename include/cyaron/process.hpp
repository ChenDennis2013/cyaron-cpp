#pragma once

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string>

#ifdef _WIN32
#include <mutex>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <cerrno>
#include <csignal>
#include <fcntl.h>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>
#endif

namespace cyaron {

struct ProcessResult {
    int exit_code = -1;
    bool timed_out = false;
};

namespace detail {

inline ProcessResult run_process(const std::string& command,
                                 const std::filesystem::path& input,
                                 const std::filesystem::path& output,
                                 std::optional<std::chrono::milliseconds> timeout = std::nullopt) {
#ifdef _WIN32
    // Only one launch may expose inheritable redirect handles at a time.
    static std::mutex launch_mutex;
    std::unique_lock launch_lock(launch_mutex);
    const HANDLE input_handle = CreateFileW(input.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                                             OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (input_handle == INVALID_HANDLE_VALUE) throw std::runtime_error("cannot open process input file");
    const HANDLE output_handle = CreateFileW(output.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr,
                                              CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (output_handle == INVALID_HANDLE_VALUE) {
        CloseHandle(input_handle);
        throw std::runtime_error("cannot open process output file");
    }
    SetHandleInformation(input_handle, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);
    SetHandleInformation(output_handle, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);

    STARTUPINFOA startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdInput = input_handle;
    startup.hStdOutput = output_handle;
    startup.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    PROCESS_INFORMATION process{};
    std::string command_line = "cmd.exe /D /S /C \"" + command + "\"";

    const HANDLE job = CreateJobObjectW(nullptr, nullptr);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if (job) SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof(limits));

    const BOOL created = CreateProcessA(nullptr, command_line.data(), nullptr, nullptr, TRUE,
                                        CREATE_NO_WINDOW | CREATE_SUSPENDED, nullptr, nullptr,
                                        &startup, &process);
    const auto creation_error = created ? ERROR_SUCCESS : GetLastError();
    CloseHandle(input_handle);
    CloseHandle(output_handle);
    launch_lock.unlock();
    if (!created) {
        if (job) CloseHandle(job);
        throw std::runtime_error("cannot start process, Windows error " + std::to_string(creation_error));
    }
    const bool assigned = job && AssignProcessToJobObject(job, process.hProcess);
    ResumeThread(process.hThread);

    const DWORD wait_time = timeout
        ? static_cast<DWORD>(std::clamp<long long>(timeout->count(), 0, INFINITE - 1LL))
        : INFINITE;
    const DWORD wait_result = WaitForSingleObject(process.hProcess, wait_time);
    ProcessResult result;
    if (wait_result == WAIT_TIMEOUT) {
        result.timed_out = true;
        if (assigned) TerminateJobObject(job, 1);
        else TerminateProcess(process.hProcess, 1);
        WaitForSingleObject(process.hProcess, INFINITE);
    }
    DWORD exit_code = 1;
    GetExitCodeProcess(process.hProcess, &exit_code);
    result.exit_code = static_cast<int>(exit_code);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    if (job) CloseHandle(job);
    return result;
#else
    const pid_t pid = fork();
    if (pid < 0) throw std::runtime_error("cannot fork process");
    if (pid == 0) {
        setpgid(0, 0);
        const int input_fd = open(input.c_str(), O_RDONLY);
        const int output_fd = open(output.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0666);
        if (input_fd < 0 || output_fd < 0) _exit(127);
        dup2(input_fd, STDIN_FILENO);
        dup2(output_fd, STDOUT_FILENO);
        close(input_fd);
        close(output_fd);
        execl("/bin/sh", "sh", "-c", command.c_str(), static_cast<char*>(nullptr));
        _exit(127);
    }
    const auto deadline = timeout ? std::chrono::steady_clock::now() + *timeout
                                  : std::chrono::steady_clock::time_point::max();
    int status = 0;
    for (;;) {
        const auto waited = waitpid(pid, &status, WNOHANG);
        if (waited == pid) break;
        if (waited < 0) {
            if (errno == EINTR) continue;
            throw std::runtime_error("cannot wait for process");
        }
        if (std::chrono::steady_clock::now() >= deadline) {
            if (kill(-pid, SIGKILL) != 0) kill(pid, SIGKILL);
            while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {}
            return {.exit_code = -1, .timed_out = true};
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    return {.exit_code = WIFEXITED(status) ? WEXITSTATUS(status) : -1, .timed_out = false};
#endif
}

}  // namespace detail
}  // namespace cyaron
