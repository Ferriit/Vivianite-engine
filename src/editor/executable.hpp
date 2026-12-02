#pragma once

#include <filesystem>
#include <string>

#ifdef _WIN32
    #define NOMINMAX
    #include <windows.h>
#else
    #include <unistd.h>
#endif

namespace Process {
    inline std::filesystem::path get_executable_path() {
#ifdef _WIN32
        std::wstring buffer(32768, L'\0');

        DWORD length = GetModuleFileNameW(
            nullptr,
            buffer.data(),
            static_cast<DWORD>(buffer.size())
        );

        if (length == 0 || length >= buffer.size())
            return {};

        buffer.resize(length);
        return std::filesystem::path(buffer);
#else
        return std::filesystem::read_symlink("/proc/self/exe");
#endif
    }

    inline std::filesystem::path get_executable_directory() {
        return get_executable_path().parent_path();
    }

    inline std::filesystem::path get_runtime_path() {
#ifdef _WIN32
        constexpr auto runtime_name = "VivianiteRuntime.exe";
#else
        constexpr auto runtime_name = "VivianiteRuntime";
#endif
        return get_executable_directory() / runtime_name;
    }
}

