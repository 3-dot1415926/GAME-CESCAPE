#ifndef GETHWND_H
#define GETHWND_H

#include <windows.h>
#include <tlhelp32.h>
#include <string>

// 内部函数：检查系统中是否存在指定名称的进程（宽字符）
static bool IsProcessExist(const std::wstring& processName) {
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnapshot == INVALID_HANDLE_VALUE)
        return false;

    PROCESSENTRY32W pe = { sizeof(pe) };
    bool found = false;

    for (BOOL ok = Process32FirstW(hSnapshot, &pe); ok; ok = Process32NextW(hSnapshot, &pe)) {
        if (_wcsicmp(pe.szExeFile, processName.c_str()) == 0) {
            found = true;
            break;
        }
    }

    CloseHandle(hSnapshot);
    return found;
}

// 内部函数：通过枚举窗口获取 Windows Terminal 的真实句柄
static HWND GetTerminalWindowByEnum(const std::wstring& expectedTitle) {
    // 获取 Windows Terminal 进程的 PID
    DWORD targetPid = 0;
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnapshot != INVALID_HANDLE_VALUE) {
        PROCESSENTRY32W pe = { sizeof(pe) };
        for (BOOL ok = Process32FirstW(hSnapshot, &pe); ok; ok = Process32NextW(hSnapshot, &pe)) {
            if (_wcsicmp(pe.szExeFile, L"WindowsTerminal.exe") == 0) {
                targetPid = pe.th32ProcessID;
                break;
            }
        }
        CloseHandle(hSnapshot);
    }

    if (targetPid == 0)
        return nullptr;

    // 枚举顶层窗口，查找属于该进程且标题匹配的窗口
    struct EnumContext {
        DWORD targetPid;
        const std::wstring& expectedTitle;
        HWND foundHwnd;
    } context = { targetPid, expectedTitle, nullptr };

    EnumWindows([](HWND hwnd, LPARAM lParam) -> BOOL {
        auto* ctx = reinterpret_cast<EnumContext*>(lParam);
        DWORD pid;
        GetWindowThreadProcessId(hwnd, &pid);
        if (pid == ctx->targetPid) {
            wchar_t windowTitle[256] = { 0 };
            GetWindowTextW(hwnd, windowTitle, 256);
            if (ctx->expectedTitle.empty() || wcsstr(windowTitle, ctx->expectedTitle.c_str()) != nullptr) {
                ctx->foundHwnd = hwnd;
                return FALSE;   // 找到后停止枚举
            }
        }
        return TRUE;
    }, reinterpret_cast<LPARAM>(&context));

    return context.foundHwnd;
}

// 公共函数：获取真实控制台窗口句柄（兼容传统控制台与 Windows Terminal）
// 参数 expectedTitle 可指定期望的窗口标题（用于精确定位），为空时仅依赖进程匹配
inline HWND get_real_hwnd(int &environment, const std::wstring& expectedTitle = L"") {
    // 检测是否为 Windows Terminal 环境
    if (IsProcessExist(L"WindowsTerminal.exe")) {
        environment = 1;// for temper test
        HWND hwnd = GetTerminalWindowByEnum(expectedTitle);
        if (hwnd)
            return hwnd;
    }else{
        environment = 0;
    }

    // 传统控制台环境或 Windows Terminal 匹配失败时，回退到 GetConsoleWindow
    HWND hwnd = GetConsoleWindow();
    if (hwnd && IsWindow(hwnd))
        return hwnd;

    // 最终保底（但尽量不增加额外回退，此处仅作最后尝试）
    return GetForegroundWindow();
}

#endif