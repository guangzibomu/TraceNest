#pragma once

#include "tracenest/core/Activity.h"

#include <atomic>
#include <cstdint>
#include <functional>
#include <string>
#include <thread>

#include <windows.h>
#include <evntrace.h>

namespace tracenest::etw {

class EtwMonitor {
public:
    using ActivityCallback = std::function<void(core::FileActivity)>;
    using StatusCallback = std::function<void(std::wstring)>;

    EtwMonitor(ActivityCallback activityCallback, StatusCallback statusCallback);
    ~EtwMonitor();

    EtwMonitor(const EtwMonitor&) = delete;
    EtwMonitor& operator=(const EtwMonitor&) = delete;

    bool start();
    void stop();

private:
    static void WINAPI onEvent(EVENT_RECORD* eventRecord);
    void handleEvent(EVENT_RECORD* eventRecord);

    ActivityCallback activityCallback_;
    StatusCallback statusCallback_;
    std::atomic_bool running_{false};
    TRACEHANDLE sessionHandle_{0};
    TRACEHANDLE traceHandle_{INVALID_PROCESSTRACE_HANDLE};
    std::thread worker_;
    std::wstring sessionName_;
};

} // namespace tracenest::etw
