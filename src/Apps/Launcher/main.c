#include <windows.h>
#include <stdio.h>
#include <wchar.h>




/* 把 prependDir 插到子进程 PATH 最前面，返回新环境块（wchar_t* 双 \0 结尾）
   调用方用 free() 释放即可，CreateProcessW 会自己拷贝一份 */
static wchar_t* BuildEnvWithPath(const wchar_t* prependDir)
{
    /* 1. 取当前环境块 */
    LPWCH curEnv = GetEnvironmentStringsW();
    if (!curEnv) return NULL;

    /* 2. 先算总长度（copy 时再用），同时找 PATH */
    size_t totalLen = 0;
    wchar_t* p = curEnv;
    const wchar_t* oldPath = NULL;
    size_t oldPathLen = 0;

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
    size_t preLen   = wcslen(prependDir);
    size_t newPathLen = preLen + (oldPath ? (1 + oldPathLen) : 0);

    /* 3. 分配：原块 + 新 PATH 项 + 结尾双 \0（去掉旧 PATH 项省下的空间够用，直接多分点也行） */
    size_t allocLen = totalLen + newPathLen + 6 /*"PATH="*/ + 2;
    wchar_t* newEnv = (wchar_t*)malloc(allocLen * sizeof(wchar_t));
    if (!newEnv) {
        FreeEnvironmentStringsW(curEnv);
        return NULL;
    }

    /* 4. 逐项拷贝，跳过旧 PATH */
    wchar_t* dst = newEnv;
    p = curEnv;
//    while (*p) {
//        size_t len = wcslen(p);
//        if (_wcsnicmp(p, L"PATH=", 5) != 0) {
//            memcpy(dst, p, len * sizeof(wchar_t));
//            dst += len;
//            *dst++ = L'\0';
//        }
//        p += len + 1;
//    }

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

// 获取启动器所在目录（bin目录）
BOOL GetBinDir(WCHAR* binDir, DWORD bufSize)
{
    WCHAR modulePath[MAX_PATH] = { 0 };
    if (!GetModuleFileNameW(NULL, modulePath, MAX_PATH))
        return FALSE;
    WCHAR* p = wcsrchr(modulePath, L'\\');
    if (!p) return FALSE;
    *p = 0;
    wcsncpy_s(binDir, bufSize, modulePath, _TRUNCATE);
    return TRUE;
}

/**
 * @brief 读取config.ini，获取运行模式、待启动程序路径、工作目录
 * @param binDir        传入：当前bin目录（config.ini所在目录）
 * @param outMode       输出：模式 debug/release
 * @param modeBufSize   outMode缓冲区字符数
 * @param outAppPath    输出：要启动的APP完整路径
 * @param appPathBufSize outAppPath缓冲区字符数
 * @param outWorkingDir 输出：APP启动的工作目录
 * @param workDirBufSize outWorkingDir缓冲区字符数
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

    // ========== 1. 读取Mode，默认debug（原有逻辑不变） ==========
    GetPrivateProfileStringW(L"Run", L"Mode", L"debug", outMode, modeBufSize, iniPath);
    _wcslwr_s(outMode, modeBufSize);

    // ========== 2. 读取AppPath，缺省值：binDir\\App.exe ==========
    // binDir 已包含 win\\<mode>\\（由 Launcher 输出目录决定），无需再拼一层
    WCHAR defaultAppPath[MAX_PATH] = { 0 };
    WCHAR defaultDLLpat[MAX_PATH] = {0};
    swprintf_s(defaultAppPath, MAX_PATH, L"%s\\win\\%s\\App.exe", binDir,outMode);
    swprintf_s(defaultDLLpat, MAX_PATH, L"%s", binDir);
    // =====这里改你原来默认APP路径生成逻辑=====
    // 示例：默认 binDir\target.exe，你改成你之前的规则
    GetPrivateProfileStringW(L"Run", L"AppPath", defaultAppPath, outAppPath, appPathBufSize, iniPath);

    // ==========3. 读取工作目录 WorkingDir，缺省 binDir ==========
    GetPrivateProfileStringW(L"Run", L"WorkingDir", defaultDLLpat, dllWorkingDir, dllDirBufSize, iniPath);

    // 简单校验：检查输出缓冲区是否截断（GetPrivateProfile返回长度等于buf-1代表截断）
    DWORD ret;
    ret = GetPrivateProfileStringW(L"Run", L"Mode", L"", NULL, 0, iniPath);
    if (ret >= modeBufSize) return FALSE;

    ret = GetPrivateProfileStringW(L"Run", L"AppPath", L"", NULL, 0, iniPath);
    if (ret >= appPathBufSize) return FALSE;

    ret = GetPrivateProfileStringW(L"Run",L"WorkingDir", L"", NULL, 0, iniPath);
    if (ret >= dllDirBufSize) return FALSE;

    return TRUE;
}
// 启动APP
BOOL StartApp(const WCHAR* binDir, const WCHAR* appPath ,const WCHAR *workDir)
{

    STARTUPINFOW si = {0};
    PROCESS_INFORMATION pi = {0};
    si.cb = sizeof(si);
    BOOL ok = CreateProcessW(
        appPath,
        NULL,
        NULL,
        NULL,
        FALSE,
        0,
        NULL,
        workDir,   // 子进程工作目录用 config.ini 的 WorkingDir
        &si,
        &pi
        );

    if (!ok)
    {
        wprintf(L"CreateProcess failed, err=%lu\n", GetLastError());
        return FALSE;
    }
    wprintf(L"Started: %s\n", appPath);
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

    BOOL bOk = ReadConfig(binDir,
        mode, ARRAYSIZE(mode),
        appPath, ARRAYSIZE(appPath),
        workDir, ARRAYSIZE(workDir));
    if(bOk)
    {
        wprintf(L"binDir: %s\n", binDir);
        wprintf(L"AppPath: %s\n", appPath);
        wprintf(L"WorkDir: %s\n", workDir);
    }


    if (!StartApp(binDir, appPath,workDir))
    {
        return 1;
    }
    return 0;
}
