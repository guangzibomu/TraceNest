#pragma once

#include "tracenest/core/Activity.h"

#include <cstdint>
#include <string>

namespace tracenest::platform {

struct ProcessDetails {
    std::wstring name;
    std::wstring path;
};

[[nodiscard]] ProcessDetails queryProcessDetails(std::uint32_t processId);
[[nodiscard]] tracenest::core::FileCategory classifyPath(const std::wstring& path);
[[nodiscard]] std::wstring lastPathComponent(const std::wstring& path);
[[nodiscard]] bool enablePrivilege(const wchar_t* privilegeName);
[[nodiscard]] bool isRunningAsAdministrator();

} // namespace tracenest::platform
