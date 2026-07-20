#pragma once

#include "tracenest/core/StatisticsStore.h"
#include "tracenest/etw/EtwMonitor.h"

#include <memory>
#include <string>

#include <windows.h>

namespace tracenest::ui {

enum class Language {
    English,
    Chinese
};

class MainWindow {
public:
    MainWindow() = default;
    ~MainWindow();

    bool create(HINSTANCE instance, int showCommand);
    int runMessageLoop() const;

private:
    static LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
    LRESULT handleMessage(UINT message, WPARAM wParam, LPARAM lParam);
    void paint();
    void createLanguageSelector();
    void updateLanguageSelector();
    void seedDevelopmentData();
    [[nodiscard]] std::wstring text(const wchar_t* english, const wchar_t* chinese) const;
    [[nodiscard]] std::wstring localizedStatus(const std::wstring& status) const;
    [[nodiscard]] std::wstring localizedCategory(const std::wstring& category) const;
    [[nodiscard]] std::wstring localizedOperation(const std::wstring& operation) const;

    HWND window_{nullptr};
    HWND languageCombo_{nullptr};
    Language language_{Language::Chinese};
    core::StatisticsStore statistics_;
    std::unique_ptr<etw::EtwMonitor> monitor_;
};

} // namespace tracenest::ui
