#pragma once

#include "tracenest/core/Activity.h"

#include <cstdint>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace tracenest::core {

struct StatisticsSnapshot {
    std::uint64_t totalEvents{};
    std::uint64_t trackedFiles{};
    std::uint64_t trackedApplications{};
    std::wstring status;
    std::vector<FileUsageRow> rows;
    std::vector<ApplicationUsageNode> applications;
};

class StatisticsStore {
public:
    void setStatus(std::wstring status);
    void record(FileActivity activity);

    [[nodiscard]] StatisticsSnapshot snapshot(std::size_t maxRows) const;

private:
    struct ThreadEntry {
        ThreadUsageNode node;
    };

    struct ProcessEntry {
        ProcessUsageNode node;
        std::unordered_map<std::uint32_t, ThreadEntry> threads;
    };

    struct ApplicationEntry {
        ApplicationUsageNode node;
        std::unordered_map<std::uint32_t, ProcessEntry> processes;
    };

    mutable std::mutex mutex_;
    std::uint64_t totalEvents_{};
    std::wstring status_{L"Starting ETW monitor..."};
    std::unordered_map<std::wstring, ApplicationEntry> applications_;
    std::unordered_set<std::wstring> trackedFiles_;
};

[[nodiscard]] std::wstring categoryToText(FileCategory category);

} // namespace tracenest::core
