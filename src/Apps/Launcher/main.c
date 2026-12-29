#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

/* 取完整路径所在目录 */
static BOOL PathDirOf(const WCHAR* fullPath, WCHAR* outDir, DWORD bufSize)
{
    if (!fullPath || !outDir || bufSize == 0)
        return FALSE;
    const WCHAR* slash = wcsrchr(fullPath, L'\\');
    const WCHAR* alt   = wcsrchr(fullPath, L'/');
    if (alt && (!slash || alt > slash))
        slash = alt;
    if (!slash)
        return FALSE;
    size_t n = (size_t)(slash - fullPath);
    if (n >= bufSize)
        return FALSE;
    wmemcpy(outDir, fullPath, n);
    outDir[n] = L'\0';
    return TRUE;
}

/* 把 prependDir（允许用 ';' 分隔多个目录）插到子进程 PATH 最前面，
   保留原环境块的所有其它变量，返回新环境块（wchar_t* 双 \0 结尾）；
   调用方用 free() 释放即可，CreateProcessW 会自己拷贝一份 */
static wchar_t* BuildEnvWithPath(const wchar_t* prependDir)
{
    /* 1. 取当前环境块 */
    LPWCH curEnv = GetEnvironmentStringsW();
    if (!curEnv)
        return NULL;

    /* 2. 先算总长度（copy 时再用），同时找 PATH */
    size_t totalLen = 0;
    const wchar_t* oldPath = NULL;
    size_t oldPathLen = 0;

    wchar_t* p = curEnv;
    while (*p) {
        size_t len = wcslen(p);
        if (_wcsnicmp(p, L"PATH=", 5) == 0) {
            oldPath    = p + 5;
            oldPathLen = len - 5;
        }
        totalLen += len + 1;   /* 每项含结尾 \0 */
        p += len + 1;
    }

    /* 新 PATH = prependDir + ';' + oldPath */
    size_t preLen     = wcslen(prependDir);
    size_t newPathLen = preLen + (oldPath ? (1 + oldPathLen) : 0);

    /* 3. 分配：原块（去掉旧 PATH 项后仍富余）+ 新 PATH 项 + 结尾双 \0 */
    size_t allocLen = totalLen + newPathLen + 6 /*"PATH="*/ + 2;
    wchar_t* newEnv = (wchar_t*)malloc(allocLen * sizeof(wchar_t));
    if (!newEnv) {
        FreeEnvironmentStringsW(curEnv);
        return NULL;
    }

    /* 4. 逐项拷贝全部非 PATH 环境变量 */
    wchar_t* dst = newEnv;
    p = curEnv;
    while (*p) {
        size_t len = wcslen(p);
        if (_wcsnicmp(p, L"PATH=", 5) != 0) {
            memcpy(dst, p, (len + 1) * sizeof(wchar_t));
            dst += len + 1;
        }
        p += len + 1;
    }

    /* 5. 写入新的 PATH 项 */
    memcpy(dst, L"PATH=", 5 * sizeof(wchar_t));
    dst += 5;
    memcpy(dst, prependDir, preLen * sizeof(wchar_t));
    dst += preLen;
    if (oldPath) {
        *dst++ = L';';
        memcpy(dst, oldPath, oldPathLen * sizeof(wchar_t));
        dst += oldPathLen;
    }
    *dst++ = L'\0';   /* PATH 项结尾 */
    *dst++ = L'\0';   /* 环境块总结尾（双 \0） */

    FreeEnvironmentStringsW(curEnv);
    return newEnv;
}

/* 获取启动器所在目录（bin目录） */
BOOL GetBinDir(WCHAR* binDir, DWORD bufSize)
{
    WCHAR modulePath[MAX_PATH] = { 0 };
    if (!GetModuleFileNameW(NULL, modulePath, MAX_PATH))
        return FALSE;
    return PathDirOf(modulePath, binDir, bufSize);
}

/* 相对路径按 baseDir 解析成绝对路径 */
static void ResolveAgainstBase(const WCHAR* baseDir, const WCHAR* path,
                               WCHAR* outPath, DWORD outSize)
{
    BOOL relative = path[0] != L'\0'
                 && path[0] != L'\\'
                 && path[0] != L'/'
                 && !(path[0] != L'\0' && path[1] == L':');
    if (relative) {
        swprintf_s(outPath, outSize, L"%s\\%s", baseDir, path);
    } else {
        wcsncpy_s(outPath, outSize, path, _TRUNCATE);
    }
}

/**
 * @brief 读取config.ini，获取运行模式、待启动程序路径、工作目录
 * @param binDir        传入：当前bin目录（config.ini所在目录）
 * @param outMode       输出：模式 debug/release
 * @param modeBufSize   outMode缓冲区字符数
 * @param outAppPath    输出：要启动的APP完整路径
 * @param appPathBufSize outAppPath缓冲区字符数
 * @param dllWorkingDir 输出：APP启动的工作目录
 * @param dllDirBufSize outWorkingDir缓冲区字符数
 * @return TRUE成功，FALSE失败（缓冲区不足/ini读取异常）
 * @note ini [Run]
 * Mode=debug/release
 * AppPath=xxx.exe  缺省：按原有规则拼接
 * WorkingDir=xxx   缺省：binDir
 */
BOOL ReadConfig(WCHAR* binDir,
    WCHAR* outMode, DWORD modeBufSize,
    WCHAR* outAppPath, DWORD appPathBufSize,
    WCHAR* dllWorkingDir, DWORD dllDirBufSize)
{
    WCHAR iniPath[MAX_PATH] = { 0 };
    if (swprintf_s(iniPath, MAX_PATH, L"%s\\config.ini", binDir) < 0)
    {
        return FALSE;
    }

    /* ========== 1. 读取Mode，默认debug（原有逻辑不变） ========== */
    GetPrivateProfileStringW(L"Run", L"Mode", L"debug", outMode, modeBufSize, iniPath);
    _wcslwr_s(outMode, modeBufSize);

    /* ========== 2. 读取AppPath，缺省 binDir\win\<mode>\App.exe ==========
       binDir 是 Launcher.exe 所在目录（即 bin），App 输出在 bin\win\<mode>\ */
    WCHAR defaultAppPath[MAX_PATH] = { 0 };
    swprintf_s(defaultAppPath, MAX_PATH, L"%s\\win\\%s\\App.exe", binDir, outMode);
    GetPrivateProfileStringW(L"Run", L"AppPath", defaultAppPath, outAppPath, appPathBufSize, iniPath);

    /* ========== 3. 读取工作目录 WorkingDir，缺省 binDir ========== */
    GetPrivateProfileStringW(L"Run", L"WorkingDir", binDir, dllWorkingDir, dllDirBufSize, iniPath);

    /* 简单校验：检查输出缓冲区是否截断（GetPrivateProfile返回长度达到 bufSize-1 代表截断） */
    if (GetPrivateProfileStringW(L"Run", L"Mode", L"", NULL, 0, iniPath) >= modeBufSize - 1)
        return FALSE;
    if (GetPrivateProfileStringW(L"Run", L"AppPath", L"", NULL, 0, iniPath) >= appPathBufSize - 1)
        return FALSE;
    if (GetPrivateProfileStringW(L"Run", L"WorkingDir", L"", NULL, 0, iniPath) >= dllDirBufSize - 1)
        return FALSE;

    return TRUE;
}

/* 启动APP */
BOOL StartApp(const WCHAR* binDir, const WCHAR* appPath, const WCHAR* workDir)
{
    WCHAR resolvedApp[MAX_PATH] = { 0 };
    WCHAR resolvedWork[MAX_PATH] = { 0 };
    WCHAR appDir[MAX_PATH] = { 0 };

    ResolveAgainstBase(binDir, appPath, resolvedApp, ARRAYSIZE(resolvedApp));
    ResolveAgainstBase(binDir, workDir, resolvedWork, ARRAYSIZE(resolvedWork));
    if (!PathDirOf(resolvedApp, appDir, ARRAYSIZE(appDir)))
    {
        wprintf(L"Invalid AppPath: %s\n", resolvedApp);
        return FALSE;
    }
    if (GetFileAttributesW(resolvedApp) == INVALID_FILE_ATTRIBUTES)
    {
        wprintf(L"App not found: %s (err=%lu)\n", resolvedApp, GetLastError());
        return FALSE;
    }

    /* 把 App 所在目录与 bin 目录置于 PATH 最前，保证 Qt 运行库与插件可被解析 */
    WCHAR prepend[MAX_PATH * 2 + 2] = { 0 };
    swprintf_s(prepend, ARRAYSIZE(prepend), L"%s;%s", appDir, binDir);
    wchar_t* env = BuildEnvWithPath(prepend);

    STARTUPINFOW si = {0};
    PROCESS_INFORMATION pi = {0};
    si.cb = sizeof(si);
    BOOL ok = CreateProcessW(
        resolvedApp,
        NULL,
        NULL,
        NULL,
        FALSE,
        env ? CREATE_UNICODE_ENVIRONMENT : 0,
        env,
        resolvedWork,   /* 子进程工作目录用 config.ini 的 WorkingDir */
        &si,
        &pi
        );
    free(env);

    if (!ok)
    {
        wprintf(L"CreateProcess failed, err=%lu\n", GetLastError());
        return FALSE;
    }
    wprintf(L"Started: %s\n", resolvedApp);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return TRUE;
}

int wmain(int argc, wchar_t* argv[])
{
    WCHAR binDir[MAX_PATH] = {0};
    if (!GetBinDir(binDir, MAX_PATH))
    {
        wprintf(L"Failed get bin dir\n");
        return 1;
    }
    WCHAR mode[32] = {0};
    WCHAR appPath[MAX_PATH] = {0};
    WCHAR workDir[MAX_PATH] = {0};

    if (!ReadConfig(binDir,
        mode, ARRAYSIZE(mode),
        appPath, ARRAYSIZE(appPath),
        workDir, ARRAYSIZE(workDir)))
    {
        wprintf(L"Failed read config.ini (buffer truncated or invalid)\n");
        return 1;
    }
    wprintf(L"binDir: %s\n", binDir);
    wprintf(L"Mode: %s\n", mode);
    wprintf(L"AppPath: %s\n", appPath);
    wprintf(L"WorkDir: %s\n", workDir);

    if (!StartApp(binDir, appPath, workDir))
    {
        return 1;
    }
    return 0;
}
