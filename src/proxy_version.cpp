// Makes the fix load itself as version.dll (no ASI Loader needed).
// Every version.dll export jumps to the real one in the system folder.
#include <windows.h>

#define VERSION_EXPORTS(X) \
    X(GetFileVersionInfoA) X(GetFileVersionInfoByHandle) X(GetFileVersionInfoExA) X(GetFileVersionInfoExW) \
    X(GetFileVersionInfoSizeA) X(GetFileVersionInfoSizeExA) X(GetFileVersionInfoSizeExW) X(GetFileVersionInfoSizeW) \
    X(GetFileVersionInfoW) X(VerFindFileA) X(VerFindFileW) X(VerInstallFileA) X(VerInstallFileW) \
    X(VerLanguageNameA) X(VerLanguageNameW) X(VerQueryValueA) X(VerQueryValueW)

extern "C" {
#define DECL(n) void* p_##n;
VERSION_EXPORTS(DECL)
}

#define STUB(n) \
    asm(".globl proxy_" #n "\n" "proxy_" #n ":\n" "  jmp *p_" #n "(%rip)\n");
VERSION_EXPORTS(STUB)

bool LoadRealVersion()
{
    char path[MAX_PATH];
    UINT n = GetSystemDirectoryA(path, MAX_PATH);
    if (!n || n > MAX_PATH - 16) return false;
    lstrcatA(path, "\\version.dll");
    HMODULE real = LoadLibraryA(path);
    if (!real) return false;
#define RESOLVE(n) p_##n = (void*)GetProcAddress(real, #n);
    VERSION_EXPORTS(RESOLVE)
    return true;
}
