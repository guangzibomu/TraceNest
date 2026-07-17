#include "tracenest/etw/EtwMonitor.h"

#include "tracenest/platform/ProcessInfo.h"

#include <array>
#include <chrono>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include <evntcons.h>
#include <tdh.h>

namespace tracenest::etw {

namespace {

constexpr wchar_t kSessionName[] = KERNEL_LOGGER_NAMEW;
constexpr GUID kSystemTraceControlGuid{
    0x9e814aad,
    0x3204,
    0x11d2,
    {0x9a, 0x82, 0x00, 0x60, 0x08, 0xa8, 0x69, 0x39}
};

std::wstring systemMessage(DWORD error)
{
    wchar_t* buffer = nullptr;
    const DWORD size = FormatMessageW(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr,
        error,
        0,
        reinterpret_cast<LPWSTR>(&buffer),
        0,
        nullptr
    );

    std::wstring message = size == 0 ? L"error " + std::to_wstring(error) : std::wstring(buffer, size);
    if (buffer != nullptr) {
        LocalFree(buffer);
    }
    while (!message.empty() &&
           (message.back() == L'\r' || message.back() == L'\n' || message.back() == L'.' ||
            message.back() == L'\u3002' || message.back() == L' ')) {
        message.pop_back();
    }
    return message;
}

std::unique_ptr<EVENT_TRACE_PROPERTIES, void (*)(EVENT_TRACE_PROPERTIES*)> makeProperties(const std::wstring& sessionName)
{
    const std::size_t bufferSize = sizeof(EVENT_TRACE_PROPERTIES) + ((sessionName.size() + 1) * sizeof(wchar_t));
    auto* raw = reinterpret_cast<EVENT_TRACE_PROPERTIES*>(new unsigned char[bufferSize] {});

    raw->Wnode.BufferSize = static_cast<ULONG>(bufferSize);
    raw->Wnode.Guid = kSystemTraceControlGuid;
    raw->Wnode.ClientContext = 1;
    raw->Wnode.Flags = WNODE_FLAG_TRACED_GUID;
    raw->LogFileMode = EVENT_TRACE_REAL_TIME_MODE;
    raw->LoggerNameOffset = sizeof(EVENT_TRACE_PROPERTIES);
    raw->BufferSize = 64;
    raw->MinimumBuffers = 8;
    raw->MaximumBuffers = 64;
    raw->EnableFlags = EVENT_TRACE_FLAG_FILE_IO | EVENT_TRACE_FLAG_FILE_IO_INIT | EVENT_TRACE_FLAG_PROCESS;

    auto* name = reinterpret_cast<wchar_t*>(reinterpret_cast<unsigned char*>(raw) + raw->LoggerNameOffset);
    wcscpy_s(name, sessionName.size() + 1, sessionName.c_str());

    return {raw, [](EVENT_TRACE_PROPERTIES* value) {
        delete[] reinterpret_cast<unsigned char*>(value);
    }};
}

std::optional<std::vector<unsigned char>> propertyBytes(EVENT_RECORD* eventRecord, const wchar_t* propertyName)
{
    PROPERTY_DATA_DESCRIPTOR descriptor{};
    descriptor.PropertyName = reinterpret_cast<ULONGLONG>(propertyName);
    descriptor.ArrayIndex = ULONG_MAX;

    ULONG size = 0;
    ULONG status = TdhGetPropertySize(eventRecord, 0, nullptr, 1, &descriptor, &size);
    if (status != ERROR_SUCCESS || size == 0) {
        return std::nullopt;
    }

    std::vector<unsigned char> data(size);
    status = TdhGetProperty(eventRecord, 0, nullptr, 1, &descriptor, size, data.data());
    if (status != ERROR_SUCCESS) {
        return std::nullopt;
    }

    return data;
}

std::optional<std::uint64_t> unsignedProperty(EVENT_RECORD* eventRecord, const wchar_t* propertyName)
{
    const auto data = propertyBytes(eventRecord, propertyName);
    if (!data.has_value()) {
        return std::nullopt;
    }

    if (data->size() == sizeof(std::uint64_t)) {
        return *reinterpret_cast<const std::uint64_t*>(data->data());
    }
    if (data->size() == sizeof(std::uint32_t)) {
        return *reinterpret_cast<const std::uint32_t*>(data->data());
    }
    if (data->size() == sizeof(std::uint16_t)) {
        return *reinterpret_cast<const std::uint16_t*>(data->data());
    }
    if (data->size() == sizeof(std::uint8_t)) {
        return *reinterpret_cast<const std::uint8_t*>(data->data());
    }

    return std::nullopt;
}

std::optional<std::wstring> stringProperty(EVENT_RECORD* eventRecord, const wchar_t* propertyName)
{
    const auto data = propertyBytes(eventRecord, propertyName);
    if (!data.has_value() || data->empty()) {
        return std::nullopt;
    }

    if ((data->size() % sizeof(wchar_t)) == 0) {
        std::wstring value(reinterpret_cast<const wchar_t*>(data->data()), data->size() / sizeof(wchar_t));
        while (!value.empty() && value.back() == L'\0') {
            value.pop_back();
        }
        if (!value.empty()) {
            return value;
        }
    }

    std::string narrow(reinterpret_cast<const char*>(data->data()), data->size());
    while (!narrow.empty() && narrow.back() == '\0') {
        narrow.pop_back();
    }
    if (narrow.empty()) {
        return std::nullopt;
    }

    const int needed = MultiByteToWideChar(CP_ACP, 0, narrow.c_str(), static_cast<int>(narrow.size()), nullptr, 0);
    if (needed <= 0) {
        return std::nullopt;
    }

    std::wstring value(static_cast<std::size_t>(needed), L'\0');
    MultiByteToWideChar(CP_ACP, 0, narrow.c_str(), static_cast<int>(narrow.size()), value.data(), needed);
    return value;
}

std::wstring operationName(UCHAR opcode)
{
    switch (opcode) {
    case EVENT_TRACE_TYPE_START:
        return L"Start";
    case EVENT_TRACE_TYPE_END:
        return L"End";
    case EVENT_TRACE_TYPE_IO_READ:
        return L"Read";
    case EVENT_TRACE_TYPE_IO_WRITE:
        return L"Write";
    case EVENT_TRACE_TYPE_IO_READ_INIT:
        return L"Read init";
    case EVENT_TRACE_TYPE_IO_WRITE_INIT:
        return L"Write init";
    case EVENT_TRACE_TYPE_IO_FLUSH:
    case EVENT_TRACE_TYPE_IO_FLUSH_INIT:
        return L"Flush";
    default:
        return L"File I/O";
    }
}

std::chrono::system_clock::time_point now()
{
    return std::chrono::system_clock::now();
}

} // namespace

EtwMonitor::EtwMonitor(ActivityCallback activityCallback, StatusCallback statusCallback)
    : activityCallback_(std::move(activityCallback)),
      statusCallback_(std::move(statusCallback)),
      sessionName_(kSessionName)
{
}

EtwMonitor::~EtwMonitor()
{
    stop();
}

bool EtwMonitor::start()
{
    if (running_.exchange(true)) {
        return true;
    }

    const bool profilePrivilegeEnabled = platform::enablePrivilege(SE_SYSTEM_PROFILE_NAME);

    auto properties = makeProperties(sessionName_);
    ULONG status = StartTraceW(&sessionHandle_, sessionName_.c_str(), properties.get());
    if (status == ERROR_ALREADY_EXISTS) {
        running_ = false;
        statusCallback_(L"ETW failed to start: NT Kernel Logger is already running. Close the conflicting trace session and try again.");
        return false;
    }

    if (status != ERROR_SUCCESS) {
        running_ = false;
        statusCallback_(L"ETW failed to start: " + systemMessage(status) + L". Try running as administrator.");
        return false;
    }

    EVENT_TRACE_LOGFILEW logFile{};
    logFile.LoggerName = const_cast<LPWSTR>(sessionName_.c_str());
    logFile.ProcessTraceMode = PROCESS_TRACE_MODE_REAL_TIME | PROCESS_TRACE_MODE_EVENT_RECORD;
    logFile.EventRecordCallback = &EtwMonitor::onEvent;
    logFile.Context = this;

    traceHandle_ = OpenTraceW(&logFile);
    if (traceHandle_ == INVALID_PROCESSTRACE_HANDLE) {
        const DWORD error = GetLastError();
        ControlTraceW(sessionHandle_, sessionName_.c_str(), properties.get(), EVENT_TRACE_CONTROL_STOP);
        running_ = false;
        statusCallback_(L"ETW consumer failed to open: " + systemMessage(error));
        return false;
    }

    if (profilePrivilegeEnabled) {
        statusCallback_(L"ETW monitor is running with administrator rights and SeSystemProfilePrivilege enabled.");
    } else {
        statusCallback_(L"ETW monitor is running as administrator, but SeSystemProfilePrivilege was not enabled.");
    }

    worker_ = std::thread([this] {
        const ULONG status = ProcessTrace(&traceHandle_, 1, nullptr, nullptr);
        if (running_ && status != ERROR_SUCCESS) {
            statusCallback_(L"ETW processing stopped: " + systemMessage(status));
        }
    });

    return true;
}

void EtwMonitor::stop()
{
    if (!running_.exchange(false)) {
        return;
    }

    auto properties = makeProperties(sessionName_);
    ControlTraceW(sessionHandle_, sessionName_.c_str(), properties.get(), EVENT_TRACE_CONTROL_STOP);

    if (traceHandle_ != INVALID_PROCESSTRACE_HANDLE) {
        CloseTrace(traceHandle_);
        traceHandle_ = INVALID_PROCESSTRACE_HANDLE;
    }

    if (worker_.joinable()) {
        worker_.join();
    }

    sessionHandle_ = 0;
}

void WINAPI EtwMonitor::onEvent(EVENT_RECORD* eventRecord)
{
    auto* self = static_cast<EtwMonitor*>(eventRecord->UserContext);
    if (self != nullptr) {
        self->handleEvent(eventRecord);
    }
}

void EtwMonitor::handleEvent(EVENT_RECORD* eventRecord)
{
    if (!running_) {
        return;
    }

    std::wstring filePath;
    for (const wchar_t* name : {L"FileName", L"FilePath", L"OpenPath", L"Path"}) {
        if (auto value = stringProperty(eventRecord, name); value.has_value() && !value->empty()) {
            filePath = *value;
            break;
        }
    }

    const auto pidProperty = unsignedProperty(eventRecord, L"ProcessId");
    const std::uint32_t processId = pidProperty.has_value()
        ? static_cast<std::uint32_t>(*pidProperty)
        : eventRecord->EventHeader.ProcessId;

    if (filePath.empty()) {
        const UCHAR opcode = eventRecord->EventHeader.EventDescriptor.Opcode;
        if (opcode != EVENT_TRACE_TYPE_IO_READ &&
            opcode != EVENT_TRACE_TYPE_IO_WRITE &&
            opcode != EVENT_TRACE_TYPE_IO_READ_INIT &&
            opcode != EVENT_TRACE_TYPE_IO_WRITE_INIT &&
            opcode != EVENT_TRACE_TYPE_IO_FLUSH &&
            opcode != EVENT_TRACE_TYPE_IO_FLUSH_INIT) {
            return;
        }

        if (auto fileObject = unsignedProperty(eventRecord, L"FileObject"); fileObject.has_value()) {
            filePath = L"FileObject 0x" + std::to_wstring(*fileObject);
        } else {
            filePath = L"(file path not supplied by this ETW event)";
        }
    }

    const auto details = platform::queryProcessDetails(processId);

    core::FileActivity activity;
    activity.timestamp = now();
    activity.processId = processId;
    activity.threadId = eventRecord->EventHeader.ThreadId;
    activity.processName = details.name;
    activity.processPath = details.path;
    activity.filePath = filePath;
    activity.operation = operationName(eventRecord->EventHeader.EventDescriptor.Opcode);
    activity.category = platform::classifyPath(filePath);

    activityCallback_(std::move(activity));
}

} // namespace tracenest::etw
