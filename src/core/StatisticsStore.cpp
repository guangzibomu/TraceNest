#include "tracenest/core/StatisticsStore.h"

#include <algorithm>
#include <utility>

namespace tracenest::core {

namespace {

template <typename Node>
bool usageOrder(const Node& left, const Node& right)
{
    if (left.accessCount != right.accessCount) {
        return left.accessCount > right.accessCount;
    }
    return left.lastAccess > right.lastAccess;
}

} // namespace

void StatisticsStore::setStatus(std::wstring status)
{
    std::lock_guard lock(mutex_);
    status_ = std::move(status);
}

void StatisticsStore::record(FileActivity activity)
{
    if (activity.filePath.empty()) {
        activity.filePath = L"(unresolved file path)";
    }

    if (activity.processName.empty()) {
        activity.processName = L"PID " + std::to_wstring(activity.processId);
    }

    std::lock_guard lock(mutex_);
    ++totalEvents_;
    trackedFiles_.insert(activity.filePath);

    auto& appEntry = applications_[activity.processName];
    if (appEntry.node.application.empty()) {
        appEntry.node.application = activity.processName;
    }
    ++appEntry.node.accessCount;
    appEntry.node.lastAccess = activity.timestamp;

    auto& processEntry = appEntry.processes[activity.processId];
    if (processEntry.node.processId == 0) {
        processEntry.node.processId = activity.processId;
        processEntry.node.processPath = activity.processPath;
    }
    ++processEntry.node.accessCount;
    processEntry.node.lastAccess = activity.timestamp;

    auto& threadEntry = processEntry.threads[activity.threadId];
    if (threadEntry.node.threadId == 0) {
        threadEntry.node.threadId = activity.threadId;
    }
    threadEntry.node.category = categoryToText(activity.category);
    threadEntry.node.operation = activity.operation;
    threadEntry.node.filePath = activity.filePath;
    threadEntry.node.lastAccess = activity.timestamp;
    ++threadEntry.node.accessCount;
}

StatisticsSnapshot StatisticsStore::snapshot(std::size_t maxRows) const
{
    std::lock_guard lock(mutex_);

    StatisticsSnapshot result;
    result.totalEvents = totalEvents_;
    result.trackedFiles = trackedFiles_.size();
    result.trackedApplications = applications_.size();
    result.status = status_;

    result.applications.reserve(applications_.size());
    for (const auto& [appKey, appEntry] : applications_) {
        (void)appKey;

        ApplicationUsageNode appNode = appEntry.node;
        appNode.processes.reserve(appEntry.processes.size());

        for (const auto& [processId, processEntry] : appEntry.processes) {
            (void)processId;

            ProcessUsageNode processNode = processEntry.node;
            processNode.threads.reserve(processEntry.threads.size());

            for (const auto& [threadId, threadEntry] : processEntry.threads) {
                (void)threadId;
                processNode.threads.push_back(threadEntry.node);
            }

            std::sort(processNode.threads.begin(), processNode.threads.end(), usageOrder<ThreadUsageNode>);
            appNode.processes.push_back(std::move(processNode));
        }

        std::sort(appNode.processes.begin(), appNode.processes.end(), usageOrder<ProcessUsageNode>);
        result.applications.push_back(std::move(appNode));
    }

    std::sort(result.applications.begin(), result.applications.end(), usageOrder<ApplicationUsageNode>);

    std::size_t emittedRows = 0;
    for (auto& app : result.applications) {
        ++emittedRows;
        for (auto& process : app.processes) {
            ++emittedRows;
            if (emittedRows >= maxRows) {
                process.threads.clear();
                continue;
            }

            if (process.threads.size() + emittedRows > maxRows) {
                process.threads.resize(maxRows - emittedRows);
            }
            emittedRows += process.threads.size();
        }
    }

    return result;
}

std::wstring categoryToText(FileCategory category)
{
    switch (category) {
    case FileCategory::Application:
        return L"Application";
    case FileCategory::System:
        return L"System";
    case FileCategory::UserData:
        return L"User data";
    case FileCategory::Temporary:
        return L"Temporary";
    default:
        return L"Unknown";
    }
}

} // namespace tracenest::core
