# TraceNest

TraceNest 是一个基于 ETW（Event Tracing for Windows）的 Windows C++ 桌面文件活动监控工具。

> 当前状态：早期 v1.0 原型。项目仍在持续开发中，ETW 事件解析、文件归属分类和权限模型还没有达到生产级完整度。

## 功能特性

- 原生 Win32 桌面应用。
- 基于 ETW 的 Windows 文件活动监控。
- 通过内嵌 UAC manifest 请求管理员权限。
- 以“应用 -> 进程 -> 线程”的树状结构展示文件使用情况。
- 支持中文和英文界面切换。
- 支持生成便携版 Release 输出文件夹。

## 项目结构

- `src/ui`：原生 Win32 桌面界面。
- `src/etw`：实时 ETW 会话与事件消费逻辑。
- `src/core`：内存中的文件活动聚合统计。
- `src/platform`：Windows 进程、权限和路径辅助函数。
- `include/tracenest`：项目头文件。
- `scripts/build.ps1`：配置、构建并安装到本地输出目录。
- `scripts/run-dev.ps1`：构建并启动开发版本。
- `scripts/package.ps1`：构建 Release 并生成便携版输出文件夹。

## 环境要求

- Windows 10 或更高版本。
- Visual Studio，并安装 `Desktop development with C++` 工作负载。
- CMake，可位于 `PATH` 中，也可以使用 Visual Studio 自带版本。
- 管理员权限。程序会通过内嵌 UAC manifest 请求提权，因为内核 ETW 文件监控需要管理员权限。

## 构建

```powershell
.\scripts\build.ps1 -Configuration Release
```

构建后的可执行文件会安装到：

```text
out\install\windows-x64-release\TraceNest.exe
```

## 开发运行

```powershell
.\scripts\run-dev.ps1 -Configuration Debug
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

启动时 Windows 会弹出 UAC 授权提示。如果没有管理员权限，ETW 内核文件监控会被禁用。

Release 构建默认静态链接 MSVC 运行库，方便便携分发。

## 本地开发签名

正式发布应使用可信 CA 或云签名服务。开发阶段可以使用本机自签名证书给 `TraceNest.exe` 做 Authenticode 签名：

```powershell
.\scripts\create-dev-cert.ps1
.\scripts\package-dev.ps1
```

这会在当前 Windows 用户的证书存储中创建 `TraceNest Local Development` 代码签名证书，并将它加入当前用户的受信任根证书和受信任发布者。该证书只适合本机开发测试，不适合发给其他用户。

如果 Smart App Control 仍然拦截自签名开发版本，请使用专门的开发测试机或虚拟机进行高权限 ETW 测试。不要在程序里绕过或关闭 Windows 安全功能。

## GitHub Actions

仓库包含 Windows CI 工作流：

```text
.github/workflows/windows.yml
```

每次推送到 `main` 或提交 Pull Request 时，GitHub Actions 会在 `windows-latest` 上构建 Release 版本，并上传便携版输出文件夹作为 artifact。

## 安全说明

TraceNest 会请求管理员权限，因为内核 ETW 文件监控需要较高权限。运行开发版本前，请认真检查代码改动，尤其是涉及 ETW 会话控制、权限、进程访问和后续签名发布流程的部分。

项目原则：

- 不绕过 Windows 安全机制。
- 不在程序中关闭 Smart App Control、SmartScreen、Defender 或 UAC。
- 不静默停止其他工具创建的 ETW 会话。
- 不在未明确告知用户的情况下采集或传输文件活动数据。

## 许可证

本项目使用 MIT License。详见 `LICENSE`。
