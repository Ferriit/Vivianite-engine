
#pragma once

#include <string>
#include <vector>
#include <functional>
#include <cstdio>

#ifdef _WIN32
    #define NOMINMAX
    #include <windows.h>
#else
    #include <unistd.h>
    #include <sys/wait.h>
    #include <cerrno>
#endif

namespace Process {
    using OutputCallback = std::function<void(const std::string&)>;

    inline int execute(
        const std::string& executable,
        const std::vector<std::string>& arguments = {},
        OutputCallback on_output = nullptr
    ) {
#ifdef _WIN32
        SECURITY_ATTRIBUTES sa{};
        sa.nLength = sizeof(sa);
        sa.bInheritHandle = TRUE;

        HANDLE read_pipe, write_pipe;

        if (!CreatePipe(&read_pipe, &write_pipe, &sa, 0))
            return -1;

        SetHandleInformation(read_pipe, HANDLE_FLAG_INHERIT, 0);

        std::string command = "\"" + executable + "\"";

        for (const auto& arg : arguments)
            command += " \"" + arg + "\"";

        STARTUPINFOA si{};
        si.cb = sizeof(si);
        si.dwFlags = STARTF_USESTDHANDLES;
        si.hStdOutput = write_pipe;
        si.hStdError = write_pipe;
        si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);

        PROCESS_INFORMATION pi{};

        BOOL success = CreateProcessA(
            nullptr,
            command.data(),
            nullptr,
            nullptr,
            TRUE,
            0,
            nullptr,
            nullptr,
            &si,
            &pi
        );

        CloseHandle(write_pipe);

        if (!success) {
            CloseHandle(read_pipe);
            return -1;
        }

        char buffer[4096];
        DWORD bytes;

        while (ReadFile(read_pipe, buffer, sizeof(buffer), &bytes, nullptr)
               && bytes > 0) {
            if (on_output)
                on_output(std::string(buffer, bytes));
        }

        CloseHandle(read_pipe);

        WaitForSingleObject(pi.hProcess, INFINITE);

        DWORD exit_code;
        GetExitCodeProcess(pi.hProcess, &exit_code);

        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);

        return static_cast<int>(exit_code);
#else
        int pipe_fd[2];

        if (pipe(pipe_fd) == -1)
            return -1;

        pid_t pid = fork();

        if (pid == -1) {
            close(pipe_fd[0]);
            close(pipe_fd[1]);
            return -1;
        }

        if (pid == 0) {
            close(pipe_fd[0]);

            dup2(pipe_fd[1], STDOUT_FILENO);
            dup2(pipe_fd[1], STDERR_FILENO);

            close(pipe_fd[1]);

            std::vector<char*> argv;
            argv.push_back(const_cast<char*>(executable.c_str()));

            for (const auto& arg : arguments)
                argv.push_back(const_cast<char*>(arg.c_str()));

            argv.push_back(nullptr);

            execvp(executable.c_str(), argv.data());

            _exit(127);
        }

        close(pipe_fd[1]);

        char buffer[4096];
        ssize_t bytes;

        while ((bytes = read(pipe_fd[0], buffer, sizeof(buffer))) > 0) {
            if (on_output)
                on_output(std::string(buffer, bytes));
        }

        close(pipe_fd[0]);

        int status;
        waitpid(pid, &status, 0);

        if (WIFEXITED(status))
            return WEXITSTATUS(status);

        return -1;
#endif
    }
}

