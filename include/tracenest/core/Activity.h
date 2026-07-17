#pragma once

#include <chrono>
#include <cstdint>
#include <string>
#include <vector>

namespace tracenest::core {

enum class FileCategory {
    Application,
    System,
    UserData,
    Temporary,
    Unknown
};

struct FileActivity {
    std::chrono::system_clock::time_point timestamp{};
    std::uint32_t processId{};
    std::uint32_t threadId{};
    std::wstring processName;
    std::wstring processPath;
    std::wstring filePath;
    std::wstring operation;
    FileCategory category{FileCategory::Unknown};
};

struct FileUsageRow {
    std::wstring application;
    std::wstring category;
    std::wstring operation;
    std::wstring filePath;
    std::uint64_t accessCount{};
    std::chrono::system_clock::time_point lastAccess{};
};

struct ThreadUsageNode {
    std::uint32_t threadId{};
    std::wstring category;
    std::wstring operation;
    std::wstring filePath;
    std::uint64_t accessCount{};
    std::chrono::system_clock::time_point lastAccess{};
};

struct ProcessUsageNode {
    std::uint32_t processId{};
    std::wstring processPath;
    std::uint64_t accessCount{};
    std::chrono::system_clock::time_point lastAccess{};
    std::vector<ThreadUsageNode> threads;
};

struct ApplicationUsageNode {
    std::wstring application;
    std::uint64_t accessCount{};
    std::chrono::system_clock::time_point lastAccess{};
    std::vector<ProcessUsageNode> processes;
};

} // namespace tracenest::core
