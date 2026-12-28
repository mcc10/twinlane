// When Twinlane falls over on Windows, it writes down where: %AppData%/Twinlane/crash.txt. Addresses only, no names of songs or files.
#include <string>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dbghelp.h>
#include <csignal>
#include <cstdio>
static wchar_t place[1024] {}; static char version[32] {};
static void name (char* b, size_t n, void* at) // module + how far into it
{
    HMODULE m = nullptr; char f[MAX_PATH] {}; if (! GetModuleHandleExA (GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR) at, &m)) { std::snprintf (b, n, "%p", at); return; }
    GetModuleFileNameA (m, f, MAX_PATH - 1); const char* s = f; for (const char* p = f; *p; ++p) if (*p == '\\') s = p + 1; std::snprintf (b, n, "%s+0x%llx", s, (unsigned long long) ((char*) at - (char*) m));
}
struct Fall { EXCEPTION_POINTERS* e; HANDLE thread; DWORD id; };
static DWORD WINAPI write (void* v) // on a thread of its own: the one that fell may have no stack left
{
    auto& x = *(Fall*) v; FILE* f = _wfopen (place, L"w"); if (! f) return 0; SYSTEMTIME t; GetLocalTime (&t); const auto& r = *x.e->ExceptionRecord; char b[400]; name (b, sizeof b, r.ExceptionAddress);
    std::fprintf (f, "Twinlane %s\n%04d-%02d-%02d %02d:%02d:%02d\ncode %lx at %s touching %p\n", version, t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, r.ExceptionCode, b, r.NumberParameters > 1 ? (void*) r.ExceptionInformation[1] : nullptr);
    MEMORYSTATUSEX m {}; m.dwLength = sizeof m; if (GlobalMemoryStatusEx (&m)) std::fprintf (f, "memory: %llu of %llu MB free, %llu MB more may be asked for\n", m.ullAvailPhys >> 20, m.ullTotalPhys >> 20, m.ullAvailPageFile >> 20); std::fflush (f);
    using Desc = HRESULT (WINAPI*) (HANDLE, PWSTR*); if (auto d = (Desc) (void*) GetProcAddress (GetModuleHandleW (L"kernel32.dll"), "GetThreadDescription")) { PWSTR w = nullptr; if (SUCCEEDED (d (x.thread, &w)) && w) std::fprintf (f, "thread: %ls\n", w); }
    if (const auto lib = LoadLibraryW (L"dbghelp.dll"))
    {
        auto init = (decltype (&SymInitialize)) (void*) GetProcAddress (lib, "SymInitialize"); auto walk = (decltype (&StackWalk64)) (void*) GetProcAddress (lib, "StackWalk64"); auto table = (PFUNCTION_TABLE_ACCESS_ROUTINE64) (void*) GetProcAddress (lib, "SymFunctionTableAccess64"); auto base = (PGET_MODULE_BASE_ROUTINE64) (void*) GetProcAddress (lib, "SymGetModuleBase64");
        if (init && walk && table && base)
        {
            const auto p = GetCurrentProcess(); init (p, nullptr, TRUE); CONTEXT c = *x.e->ContextRecord; STACKFRAME64 s {}; s.AddrPC.Offset = c.Rip; s.AddrFrame.Offset = c.Rbp; s.AddrStack.Offset = c.Rsp; s.AddrPC.Mode = s.AddrFrame.Mode = s.AddrStack.Mode = AddrModeFlat;
            for (int i = 0; i < 48 && walk (IMAGE_FILE_MACHINE_AMD64, p, x.thread, &s, &c, nullptr, table, base, nullptr) && s.AddrPC.Offset != 0; ++i) { name (b, sizeof b, (void*) s.AddrPC.Offset); std::fprintf (f, "  %s\n", b); std::fflush (f); }
        }
    }
    std::fclose (f); return 0;
}
static LONG WINAPI fell (EXCEPTION_POINTERS* e)
{
    static LONG once = 0; if (InterlockedExchange (&once, 1) != 0) { Sleep (4000); return EXCEPTION_CONTINUE_SEARCH; } Fall x { e, nullptr, GetCurrentThreadId() }; const auto p = GetCurrentProcess(); DuplicateHandle (p, GetCurrentThread(), p, &x.thread, 0, FALSE, DUPLICATE_SAME_ACCESS);
    if (const auto t = CreateThread (nullptr, 1 << 20, write, &x, 0, nullptr)) WaitForSingleObject (t, 8000); return EXCEPTION_CONTINUE_SEARCH;
}
void writeCrashesTo (const wchar_t* file, const char* v) { wcsncpy_s (place, file, _TRUNCATE); strncpy_s (version, v, _TRUNCATE); SetUnhandledExceptionFilter (fell); ULONG keep = 65536; SetThreadStackGuarantee (&keep); std::signal (SIGABRT, [] (int) { RaiseException (0xE0000001, 0, 0, nullptr); }); }
#else
void writeCrashesTo (const wchar_t*, const char*) {}
#endif
