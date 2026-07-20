# TraceNest

TraceNest 是一个基于 ETW（Event Tracing for Windows）的 Windows C++ 桌面文件活动监控工具。

> 当前状态：早期 v1.0 原型。项目仍在持续开发中，ETW 事件解析、文件归属分类和权限模型还没有达到生产级完整度。

## 功能特性

- 原生 Win32 桌面应用。
- 基于 ETW 的 Windows 文件活动监控。
- 以“应用 -> 进程 -> 线程”的树状结构展示文件使用情况。
- 支持中文和英文界面切换。
- Debug 构建使用本地开发模式，不请求管理员权限，不启动 ETW，便于本机调试 UI 和数据结构。
- Release 构建保留真实 ETW 监控路径，会通过 UAC 请求管理员权限。

## 项目结构

- `src/ui`：原生 Win32 桌面界面。
- `src/etw`：实时 ETW 会话与事件消费逻辑。
- `src/core`：内存中的文件活动聚合统计。
- `src/platform`：Windows 进程、权限和路径辅助函数。
- `include/tracenest`：项目头文件。
- `scripts/build.ps1`：配置、构建并安装到本地输出目录。
- `scripts/run-dev.ps1`：构建、开发签名并启动 Debug 本地调试版本。
- `scripts/package.ps1`：构建 Release 并生成便携版输出文件夹。

## 环境要求

- Windows 10 或更高版本。
- Visual Studio，并安装 `Desktop development with C++` 工作负载。
- CMake，可位于 `PATH` 中，也可以使用 Visual Studio 自带版本。

## 本地调试

本地开发优先使用 Debug 模式：

```powershell
.\scripts\run-dev.ps1
```

这个脚本会：

- 构建 Debug 版本。
- 使用 `TraceNest Local Development` 本机开发证书签名 Debug exe。
- 启动 Debug exe。

Debug 模式不会请求管理员权限，也不会启动 ETW。界面会使用本地模拟数据，方便调试树状结构、语言切换和 UI 布局。

Debug 输出路径：

```text
out\install\windows-x64-debug\TraceNest.exe
```

也可以生成一个 Debug 开发包：

```powershell
.\scripts\package-dev.ps1
```

输出目录：

```text
dist\TraceNest-dev
```

## 构建 Release

```powershell
.\scripts\build.ps1 -Configuration Release
```

Release 可执行文件会安装到：

```text
out\install\windows-x64-release\TraceNest.exe
```

## 生成便携版文件夹

```powershell
.\scripts\package.ps1
```

输出目录：

```text
dist\TraceNest
```

复制该文件夹到其他 Windows x64 电脑后，运行：

```text
TraceNest.exe
```

Release 启动时 Windows 会弹出 UAC 授权提示。如果没有管理员权限，ETW 内核文件监控会被禁用。

## 本地开发签名

正式发布应使用可信 CA 或云签名服务。开发阶段可以使用本机自签名证书给 Debug exe 做 Authenticode 签名：

```powershell
.\scripts\create-dev-cert.ps1
.\scripts\sign-dev.ps1 -Path .\out\install\windows-x64-debug\TraceNest.exe
```

该证书只适合本机开发测试，不适合发给其他用户。

如果 Smart App Control 仍然拦截 Release 或高权限版本，请使用 Debug 本地开发模式、专门测试机或虚拟机进行开发测试。不要在程序里绕过或关闭 Windows 安全功能。

## GitHub Actions

仓库包含 Windows CI 工作流：

```text
.github/workflows/windows.yml
```

每次推送到 `main` 或提交 Pull Request 时，GitHub Actions 会在 `windows-latest` 上构建 Release 版本，并上传便携版输出文件夹作为 artifact。

## 安全说明

TraceNest 的真实监控模式需要管理员权限，因为内核 ETW 文件监控需要较高权限。运行真实监控版本前，请认真检查代码改动，尤其是涉及 ETW 会话控制、权限、进程访问和后续签名发布流程的部分。

项目原则：

- 不绕过 Windows 安全机制。
- 不在程序中关闭 Smart App Control、SmartScreen、Defender 或 UAC。
- 不静默停止其他工具创建的 ETW 会话。
- 不在未明确告知用户的情况下采集或传输文件活动数据。

## 许可证

本项目使用 MIT License。详见 `LICENSE`。
