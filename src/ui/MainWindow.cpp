#include "tracenest/ui/MainWindow.h"

#include "tracenest/platform/ProcessInfo.h"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <string>
#include <utility>

namespace {

constexpr wchar_t kWindowClassName[] = L"TraceNest.MainWindow";
constexpr wchar_t kWindowTitle[] = L"TraceNest";
constexpr UINT_PTR kRefreshTimerId = 1;
constexpr int kLanguageComboId = 1001;

#ifndef TRACENEST_VERSION
#define TRACENEST_VERSION L"1.0"
#endif

std::wstring formatTime(std::chrono::system_clock::time_point value)
{
    if (value.time_since_epoch().count() == 0) {
        return L"-";
    }

    const std::time_t time = std::chrono::system_clock::to_time_t(value);
    std::tm localTime{};
    localtime_s(&localTime, &time);

    std::wstringstream stream;
    stream << std::put_time(&localTime, L"%H:%M:%S");
    return stream.str();
}

void drawText(HDC deviceContext, const std::wstring& text, RECT rect, UINT format)
{
    DrawTextW(deviceContext, text.c_str(), -1, &rect, format);
}

void fillRect(HDC deviceContext, RECT rect, COLORREF color)
{
    HBRUSH brush = CreateSolidBrush(color);
    FillRect(deviceContext, &rect, brush);
    DeleteObject(brush);
}

bool startsWith(const std::wstring& value, const std::wstring& prefix)
{
    return value.size() >= prefix.size() && value.compare(0, prefix.size(), prefix) == 0;
}

std::wstring afterPrefix(const std::wstring& value, const std::wstring& prefix)
{
    if (!startsWith(value, prefix)) {
        return {};
    }
    return value.substr(prefix.size());
}

} // namespace

namespace tracenest::ui {

MainWindow::~MainWindow()
{
    if (monitor_) {
        monitor_->stop();
    }
}

bool MainWindow::create(HINSTANCE instance, int showCommand)
{
    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.lpfnWndProc = MainWindow::WindowProc;
    windowClass.hInstance = instance;
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    windowClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    windowClass.lpszClassName = kWindowClassName;

    if (!RegisterClassExW(&windowClass)) {
        return false;
    }

    window_ = CreateWindowExW(
        0,
        kWindowClassName,
        kWindowTitle,
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        1120,
        720,
        nullptr,
        nullptr,
        instance,
        this
    );

    if (window_ == nullptr) {
        return false;
    }

    createLanguageSelector();
    ShowWindow(window_, showCommand);
    UpdateWindow(window_);
    SetTimer(window_, kRefreshTimerId, 1000, nullptr);

#if defined(TRACENEST_DEVELOPMENT_MODE)
    seedDevelopmentData();
    statistics_.setStatus(L"Development mode: ETW is disabled. UI is using local sample data.");
    return true;
#else
    if (!platform::isRunningAsAdministrator()) {
        statistics_.setStatus(L"Permission blocked: run as administrator to enable ETW kernel file monitoring.");
        return true;
    }

    monitor_ = std::make_unique<etw::EtwMonitor>(
        [this](core::FileActivity activity) {
            statistics_.record(std::move(activity));
        },
        [this](std::wstring status) {
            statistics_.setStatus(std::move(status));
        }
    );
    monitor_->start();

    return true;
#endif
}

int MainWindow::runMessageLoop() const
{
    MSG message{};
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }

    return static_cast<int>(message.wParam);
}

LRESULT CALLBACK MainWindow::WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    MainWindow* self = nullptr;

    if (message == WM_NCCREATE) {
        const auto* createStruct = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = static_cast<MainWindow*>(createStruct->lpCreateParams);
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->window_ = window;
    } else {
        self = reinterpret_cast<MainWindow*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    }

    if (self != nullptr) {
        return self->handleMessage(message, wParam, lParam);
    }

    return DefWindowProcW(window, message, wParam, lParam);
}

LRESULT MainWindow::handleMessage(UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_COMMAND:
        if (LOWORD(wParam) == kLanguageComboId && HIWORD(wParam) == CBN_SELCHANGE) {
            const LRESULT selected = SendMessageW(languageCombo_, CB_GETCURSEL, 0, 0);
            language_ = selected == 1 ? Language::English : Language::Chinese;
            InvalidateRect(window_, nullptr, TRUE);
        }
        return 0;
    case WM_SIZE:
        updateLanguageSelector();
        InvalidateRect(window_, nullptr, TRUE);
        return 0;
    case WM_TIMER:
        if (wParam == kRefreshTimerId) {
            InvalidateRect(window_, nullptr, FALSE);
        }
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
        paint();
        return 0;
    case WM_DESTROY:
        KillTimer(window_, kRefreshTimerId);
        if (monitor_) {
            monitor_->stop();
        }
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcW(window_, message, wParam, lParam);
    }
}

void MainWindow::paint()
{
    PAINTSTRUCT paintStruct{};
    HDC deviceContext = BeginPaint(window_, &paintStruct);

    RECT clientRect{};
    GetClientRect(window_, &clientRect);
    fillRect(deviceContext, clientRect, RGB(247, 249, 252));

    HFONT titleFont = CreateFontW(
        26,
        0,
        0,
        0,
        FW_SEMIBOLD,
        FALSE,
        FALSE,
        FALSE,
        DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_SWISS,
        L"Segoe UI"
    );

    HFONT bodyFont = CreateFontW(
        17,
        0,
        0,
        0,
        FW_NORMAL,
        FALSE,
        FALSE,
        FALSE,
        DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_SWISS,
        L"Segoe UI"
    );

    HFONT smallFont = CreateFontW(
        15,
        0,
        0,
        0,
        FW_NORMAL,
        FALSE,
        FALSE,
        FALSE,
        DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_SWISS,
        L"Segoe UI"
    );

    const auto oldFont = SelectObject(deviceContext, titleFont);
    SetBkMode(deviceContext, TRANSPARENT);
    SetTextColor(deviceContext, RGB(24, 30, 38));

    RECT titleRect{24, 20, clientRect.right - 240, 56};
    drawText(deviceContext, L"TraceNest v" TRACENEST_VERSION, titleRect, DT_LEFT | DT_SINGLELINE | DT_VCENTER);

    const auto snapshot = statistics_.snapshot(80);

    SelectObject(deviceContext, smallFont);
    SetTextColor(deviceContext, RGB(72, 81, 94));
    RECT languageLabelRect{clientRect.right - 260, 27, clientRect.right - 168, 51};
    drawText(deviceContext, text(L"Language", L"\u8bed\u8a00"), languageLabelRect, DT_RIGHT | DT_SINGLELINE | DT_VCENTER);

    SelectObject(deviceContext, bodyFont);
    SetTextColor(deviceContext, RGB(50, 58, 70));

    RECT statusRect{24, 62, clientRect.right - 24, 92};
    drawText(deviceContext, localizedStatus(snapshot.status), statusRect, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS | DT_VCENTER);

    RECT metricsRect{24, 98, clientRect.right - 24, 128};
    const std::wstring metrics =
        text(L"Events", L"\u4e8b\u4ef6") + L": " + std::to_wstring(snapshot.totalEvents) +
        L"    " + text(L"Applications", L"\u5e94\u7528") + L": " + std::to_wstring(snapshot.trackedApplications) +
        L"    " + text(L"Files", L"\u6587\u4ef6") + L": " + std::to_wstring(snapshot.trackedFiles) +
        L"    " + text(L"Permission", L"\u6743\u9650") + L": " +
        (platform::isRunningAsAdministrator() ? text(L"Administrator", L"\u7ba1\u7406\u5458") : text(L"Not elevated", L"\u672a\u63d0\u6743"));
    drawText(deviceContext, metrics, metricsRect, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS | DT_VCENTER);

    RECT panelRect{24, 142, clientRect.right - 24, clientRect.bottom - 24};
    fillRect(deviceContext, panelRect, RGB(255, 255, 255));
    FrameRect(deviceContext, &panelRect, reinterpret_cast<HBRUSH>(GetStockObject(LTGRAY_BRUSH)));

    RECT headerRect{24, 142, clientRect.right - 24, 178};
    fillRect(deviceContext, headerRect, RGB(235, 239, 245));
    SelectObject(deviceContext, smallFont);
    SetTextColor(deviceContext, RGB(38, 46, 60));

    const int left = 36;
    const int top = 151;
    drawText(deviceContext, text(L"Node", L"\u8282\u70b9"), RECT{left, top, left + 310, top + 22}, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
    drawText(deviceContext, text(L"Count", L"\u6b21\u6570"), RECT{left + 320, top, left + 390, top + 22}, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
    drawText(deviceContext, text(L"Last", L"\u6700\u8fd1"), RECT{left + 400, top, left + 480, top + 22}, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
    drawText(deviceContext, text(L"Category", L"\u5206\u7c7b"), RECT{left + 490, top, left + 590, top + 22}, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
    drawText(deviceContext, text(L"Op", L"\u64cd\u4f5c"), RECT{left + 600, top, left + 690, top + 22}, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
    drawText(deviceContext, text(L"File usage", L"\u6587\u4ef6\u4f7f\u7528\u60c5\u51b5"), RECT{left + 700, top, clientRect.right - 36, top + 22}, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);

    int rowTop = 184;
    int rowIndex = 0;
    SetTextColor(deviceContext, RGB(48, 55, 66));

    auto drawTreeRow = [&](int indent, const std::wstring& node, const std::wstring& count,
                           const std::wstring& last, const std::wstring& category,
                           const std::wstring& operation, const std::wstring& file,
                           COLORREF color, bool strong) {
        if (rowTop + 24 > clientRect.bottom - 34) {
            return false;
        }

        RECT rowRect{25, rowTop - 3, clientRect.right - 25, rowTop + 24};
        if ((rowIndex % 2) == 1) {
            fillRect(deviceContext, rowRect, RGB(249, 251, 254));
        }

        SetTextColor(deviceContext, color);
        const std::wstring prefix = indent == 0 ? L"\u25be " : (indent == 1 ? L"  \u2514 " : L"      \u2514 ");
        const std::wstring label = prefix + node;
        drawText(deviceContext, label, RECT{left + (indent * 18), rowTop, left + 310, rowTop + 22}, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);

        if (strong) {
            SetTextColor(deviceContext, RGB(32, 38, 48));
        }
        drawText(deviceContext, count, RECT{left + 320, rowTop, left + 390, rowTop + 22}, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
        drawText(deviceContext, last, RECT{left + 400, rowTop, left + 480, rowTop + 22}, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
        SetTextColor(deviceContext, color);
        drawText(deviceContext, category, RECT{left + 490, rowTop, left + 590, rowTop + 22}, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
        drawText(deviceContext, operation, RECT{left + 600, rowTop, left + 690, rowTop + 22}, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
        drawText(deviceContext, file, RECT{left + 700, rowTop, clientRect.right - 36, rowTop + 22}, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);

        rowTop += 28;
        ++rowIndex;
        return true;
    };

    for (const auto& app : snapshot.applications) {
        if (!drawTreeRow(
                0,
                app.application,
                std::to_wstring(app.accessCount),
                formatTime(app.lastAccess),
                L"",
                L"",
                text(L"Application root", L"\u5e94\u7528\u6839\u8282\u70b9"),
                RGB(24, 30, 38),
                true)) {
            break;
        }

        for (const auto& process : app.processes) {
            const std::wstring processText =
                text(L"Process", L"\u8fdb\u7a0b") + L" PID " + std::to_wstring(process.processId);
            const std::wstring processFile =
                process.processPath.empty() ? text(L"(process path unavailable)", L"\uff08\u65e0\u6cd5\u83b7\u53d6\u8fdb\u7a0b\u8def\u5f84\uff09") : process.processPath;

            if (!drawTreeRow(
                    1,
                    processText,
                    std::to_wstring(process.accessCount),
                    formatTime(process.lastAccess),
                    L"",
                    L"",
                    processFile,
                    RGB(52, 64, 82),
                    false)) {
                break;
            }

            for (const auto& thread : process.threads) {
                const std::wstring threadText =
                    text(L"Thread", L"\u7ebf\u7a0b") + L" TID " + std::to_wstring(thread.threadId);

                if (!drawTreeRow(
                        2,
                        threadText,
                        std::to_wstring(thread.accessCount),
                        formatTime(thread.lastAccess),
                        localizedCategory(thread.category),
                        localizedOperation(thread.operation),
                        thread.filePath,
                        RGB(76, 84, 98),
                        false)) {
                    break;
                }
            }

            if (rowTop + 24 > clientRect.bottom - 34) {
                break;
            }
        }

        if (rowTop + 24 > clientRect.bottom - 34) {
            break;
        }
    }

    if (snapshot.applications.empty()) {
        SetTextColor(deviceContext, RGB(96, 105, 120));
        RECT emptyRect{36, 190, clientRect.right - 36, 230};
        drawText(deviceContext, text(L"No file activity captured yet.", L"\u5c1a\u672a\u6355\u83b7\u6587\u4ef6\u6d3b\u52a8\u3002"), emptyRect, DT_LEFT | DT_SINGLELINE | DT_VCENTER);
    }

    SelectObject(deviceContext, oldFont);
    DeleteObject(titleFont);
    DeleteObject(bodyFont);
    DeleteObject(smallFont);
    EndPaint(window_, &paintStruct);
}

void MainWindow::createLanguageSelector()
{
    languageCombo_ = CreateWindowExW(
        0,
        L"ComboBox",
        nullptr,
        WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
        0,
        0,
        140,
        180,
        window_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kLanguageComboId)),
        GetModuleHandleW(nullptr),
        nullptr
    );

    SendMessageW(languageCombo_, WM_SETFONT, reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), TRUE);
    SendMessageW(languageCombo_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"\u4e2d\u6587"));
    SendMessageW(languageCombo_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"English"));
    SendMessageW(languageCombo_, CB_SETCURSEL, language_ == Language::English ? 1 : 0, 0);
    updateLanguageSelector();
}

void MainWindow::updateLanguageSelector()
{
    if (languageCombo_ == nullptr || window_ == nullptr) {
        return;
    }

    RECT clientRect{};
    GetClientRect(window_, &clientRect);
    MoveWindow(languageCombo_, clientRect.right - 158, 25, 134, 220, TRUE);
}

void MainWindow::seedDevelopmentData()
{
    const auto baseTime = std::chrono::system_clock::now();

    const struct Sample {
        std::uint32_t processId;
        std::uint32_t threadId;
        const wchar_t* processName;
        const wchar_t* processPath;
        const wchar_t* filePath;
        const wchar_t* operation;
        core::FileCategory category;
        int count;
    } samples[] = {
        {4212, 8116, L"Code.exe", L"C:\\Users\\ASUS\\AppData\\Local\\Programs\\Microsoft VS Code\\Code.exe", L"C:\\Users\\ASUS\\source\\repos\\TraceNest\\src\\ui\\MainWindow.cpp", L"Read", core::FileCategory::UserData, 7},
        {4212, 8116, L"Code.exe", L"C:\\Users\\ASUS\\AppData\\Local\\Programs\\Microsoft VS Code\\Code.exe", L"C:\\Users\\ASUS\\source\\repos\\TraceNest\\include\\tracenest\\ui\\MainWindow.h", L"Read", core::FileCategory::UserData, 3},
        {4212, 9024, L"Code.exe", L"C:\\Users\\ASUS\\AppData\\Local\\Programs\\Microsoft VS Code\\Code.exe", L"C:\\Users\\ASUS\\AppData\\Roaming\\Code\\User\\settings.json", L"Write", core::FileCategory::UserData, 2},
        {5320, 6444, L"cl.exe", L"C:\\Program Files\\Microsoft Visual Studio\\18\\Community\\VC\\Tools\\MSVC\\bin\\Hostx64\\x64\\cl.exe", L"C:\\Users\\ASUS\\source\\repos\\TraceNest\\out\\build\\windows-x64-debug\\TraceNest.obj", L"Write", core::FileCategory::Temporary, 4},
        {5320, 6444, L"cl.exe", L"C:\\Program Files\\Microsoft Visual Studio\\18\\Community\\VC\\Tools\\MSVC\\bin\\Hostx64\\x64\\cl.exe", L"C:\\Program Files\\Microsoft Visual Studio\\18\\Community\\VC\\Tools\\MSVC\\include\\vector", L"Read", core::FileCategory::Application, 5},
        {4, 128, L"System", L"", L"C:\\Windows\\System32\\ntdll.dll", L"Read", core::FileCategory::System, 2},
    };

    int offset = 0;
    for (const auto& sample : samples) {
        for (int index = 0; index < sample.count; ++index) {
            core::FileActivity activity;
            activity.timestamp = baseTime - std::chrono::seconds(offset++);
            activity.processId = sample.processId;
            activity.threadId = sample.threadId;
            activity.processName = sample.processName;
            activity.processPath = sample.processPath;
            activity.filePath = sample.filePath;
            activity.operation = sample.operation;
            activity.category = sample.category;
            statistics_.record(std::move(activity));
        }
    }
}

std::wstring MainWindow::text(const wchar_t* english, const wchar_t* chinese) const
{
    return language_ == Language::Chinese ? chinese : english;
}

std::wstring MainWindow::localizedStatus(const std::wstring& status) const
{
    if (language_ == Language::English) {
        return status;
    }

    if (status == L"Starting ETW monitor...") {
        return L"\u6b63\u5728\u542f\u52a8 ETW \u76d1\u63a7...";
    }

    if (status == L"Development mode: ETW is disabled. UI is using local sample data.") {
        return L"\u5f00\u53d1\u6a21\u5f0f\uff1aETW \u5df2\u7981\u7528\uff0c\u754c\u9762\u4f7f\u7528\u672c\u5730\u6a21\u62df\u6570\u636e\u3002";
    }

    if (startsWith(status, L"Permission blocked:")) {
        return L"\u6743\u9650\u53d7\u9650\uff1a\u8bf7\u4ee5\u7ba1\u7406\u5458\u8eab\u4efd\u8fd0\u884c\uff0c\u4ee5\u542f\u7528 ETW \u5185\u6838\u6587\u4ef6\u76d1\u63a7\u3002";
    }

    if (startsWith(status, L"ETW failed to start: ")) {
        if (status == L"ETW failed to start: NT Kernel Logger is already running. Close the conflicting trace session and try again.") {
            return L"ETW \u542f\u52a8\u5931\u8d25\uff1aNT Kernel Logger \u5df2\u5728\u8fd0\u884c\u3002\u8bf7\u5173\u95ed\u51b2\u7a81\u7684\u8ddf\u8e2a\u4f1a\u8bdd\u540e\u91cd\u8bd5\u3002";
        }

        std::wstring detail = afterPrefix(status, L"ETW failed to start: ");
        const std::wstring suffix = L". Try running as administrator.";
        if (detail.size() >= suffix.size() && detail.compare(detail.size() - suffix.size(), suffix.size(), suffix) == 0) {
            detail.resize(detail.size() - suffix.size());
        }
        return L"ETW \u542f\u52a8\u5931\u8d25\uff1a" + detail + L"\u3002\u8bf7\u786e\u8ba4\u5df2\u6388\u4e88\u7ba1\u7406\u5458\u6743\u9650\u3002";
    }

    if (startsWith(status, L"ETW consumer failed to open: ")) {
        return L"ETW \u6d88\u8d39\u8005\u6253\u5f00\u5931\u8d25\uff1a" + afterPrefix(status, L"ETW consumer failed to open: ");
    }

    if (status == L"ETW monitor is running with administrator rights and SeSystemProfilePrivilege enabled.") {
        return L"ETW \u76d1\u63a7\u6b63\u5728\u8fd0\u884c\uff1a\u5df2\u83b7\u5f97\u7ba1\u7406\u5458\u6743\u9650\uff0c\u5e76\u5df2\u542f\u7528 SeSystemProfilePrivilege\u3002";
    }

    if (status == L"ETW monitor is running as administrator, but SeSystemProfilePrivilege was not enabled.") {
        return L"ETW \u76d1\u63a7\u6b63\u5728\u8fd0\u884c\uff1a\u5df2\u662f\u7ba1\u7406\u5458\uff0c\u4f46\u672a\u80fd\u542f\u7528 SeSystemProfilePrivilege\u3002";
    }

    if (startsWith(status, L"ETW processing stopped: ")) {
        return L"ETW \u5904\u7406\u5df2\u505c\u6b62\uff1a" + afterPrefix(status, L"ETW processing stopped: ");
    }

    return status;
}

std::wstring MainWindow::localizedCategory(const std::wstring& category) const
{
    if (language_ == Language::English) {
        return category;
    }

    if (category == L"Application") {
        return L"\u5e94\u7528";
    }
    if (category == L"System") {
        return L"\u7cfb\u7edf";
    }
    if (category == L"User data") {
        return L"\u7528\u6237\u6570\u636e";
    }
    if (category == L"Temporary") {
        return L"\u4e34\u65f6";
    }
    return L"\u672a\u77e5";
}

std::wstring MainWindow::localizedOperation(const std::wstring& operation) const
{
    if (language_ == Language::English) {
        return operation;
    }

    if (operation == L"Start") {
        return L"\u5f00\u59cb";
    }
    if (operation == L"End") {
        return L"\u7ed3\u675f";
    }
    if (operation == L"Read") {
        return L"\u8bfb\u53d6";
    }
    if (operation == L"Write") {
        return L"\u5199\u5165";
    }
    if (operation == L"Read init") {
        return L"\u8bfb\u53d6\u521d\u59cb\u5316";
    }
    if (operation == L"Write init") {
        return L"\u5199\u5165\u521d\u59cb\u5316";
    }
    if (operation == L"Flush") {
        return L"\u5237\u65b0";
    }
    if (operation == L"File I/O") {
        return L"\u6587\u4ef6 I/O";
    }
    return operation;
}

} // namespace tracenest::ui
