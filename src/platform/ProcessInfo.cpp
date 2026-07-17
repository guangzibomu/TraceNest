#include "tracenest/platform/ProcessInfo.h"

#include <algorithm>
#include <cwctype>
#include <vector>

#include <windows.h>
#include <securitybaseapi.h>

namespace tracenest::platform {

namespace {

std::wstring toLower(std::wstring value)
{
    std::transform(value.begin(), value.end(), value.begin(), [](wchar_t ch) {
        return static_cast<wchar_t>(std::towlower(ch));
    });
    return value;
}

bool startsWith(const std::wstring& value, const std::wstring& prefix)
{
    return value.size() >= prefix.size() && value.compare(0, prefix.size(), prefix) == 0;
}

} // namespace

ProcessDetails queryProcessDetails(std::uint32_t processId)
{
    if (processId == 0) {
        return {L"System Idle Process", L""};
    }

    if (processId == 4) {
        return {L"System", L""};
    }

    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, processId);
    if (process == nullptr) {
        return {L"PID " + std::to_wstring(processId), L""};
    }

    std::vector<wchar_t> buffer(32768);
    DWORD size = static_cast<DWORD>(buffer.size());
    std::wstring path;
    if (QueryFullProcessImageNameW(process, 0, buffer.data(), &size) != FALSE) {
        path.assign(buffer.data(), size);
    }

    CloseHandle(process);

    std::wstring name = lastPathComponent(path);
    if (name.empty()) {
        name = L"PID " + std::to_wstring(processId);
    }

    return {name, path};
}

tracenest::core::FileCategory classifyPath(const std::wstring& path)
{
    const std::wstring lower = toLower(path);

    if (lower.empty()) {
        return tracenest::core::FileCategory::Unknown;
    }

    if (startsWith(lower, L"c:\\windows\\") || startsWith(lower, L"\\windows\\") ||
        lower.find(L"\\windows\\system32\\") != std::wstring::npos) {
        return tracenest::core::FileCategory::System;
    }

    if (lower.find(L"\\appdata\\local\\temp\\") != std::wstring::npos ||
        lower.find(L"\\windows\\temp\\") != std::wstring::npos ||
        lower.find(L"\\temp\\") != std::wstring::npos) {
        return tracenest::core::FileCategory::Temporary;
    }

    if (startsWith(lower, L"c:\\program files\\") ||
        startsWith(lower, L"c:\\program files (x86)\\") ||
        startsWith(lower, L"\\program files\\") ||
        startsWith(lower, L"\\program files (x86)\\")) {
        return tracenest::core::FileCategory::Application;
    }

    if (startsWith(lower, L"c:\\users\\") || startsWith(lower, L"\\users\\")) {
        return tracenest::core::FileCategory::UserData;
    }

    return tracenest::core::FileCategory::Unknown;
}

std::wstring lastPathComponent(const std::wstring& path)
{
    const auto position = path.find_last_of(L"\\/");
    if (position == std::wstring::npos) {
        return path;
    }
    return path.substr(position + 1);
}

bool enablePrivilege(const wchar_t* privilegeName)
{
    HANDLE token = nullptr;
    if (OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &token) == FALSE) {
        return false;
    }

    TOKEN_PRIVILEGES privileges{};
    if (LookupPrivilegeValueW(nullptr, privilegeName, &privileges.Privileges[0].Luid) == FALSE) {
        CloseHandle(token);
        return false;
    }

    privileges.PrivilegeCount = 1;
    privileges.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;

    const BOOL adjusted = AdjustTokenPrivileges(token, FALSE, &privileges, sizeof(privileges), nullptr, nullptr);
    const DWORD error = GetLastError();
    CloseHandle(token);

    return adjusted != FALSE && error == ERROR_SUCCESS;
}

bool isRunningAsAdministrator()
{
    BOOL isAdmin = FALSE;
    PSID administratorsGroup = nullptr;
    SID_IDENTIFIER_AUTHORITY ntAuthority = SECURITY_NT_AUTHORITY;

    if (AllocateAndInitializeSid(
            &ntAuthority,
            2,
            SECURITY_BUILTIN_DOMAIN_RID,
            DOMAIN_ALIAS_RID_ADMINS,
            0,
            0,
            0,
            0,
            0,
            0,
            &administratorsGroup) == FALSE) {
        return false;
    }

    const BOOL checked = CheckTokenMembership(nullptr, administratorsGroup, &isAdmin);
    FreeSid(administratorsGroup);

    return checked != FALSE && isAdmin != FALSE;
}

} // namespace tracenest::platform
