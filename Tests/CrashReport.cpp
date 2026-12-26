// Says where a test fell over on Windows, where nothing else does.
#include <cstdio>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <dbghelp.h>
#pragma comment(lib, "dbghelp.lib")
static LONG WINAPI fell (EXCEPTION_POINTERS* e)
{
    auto c = e->ExceptionRecord->ExceptionCode; if (c != 0xC0000005 && c != 0xC00000FD && c != 0xC0000374 && c != 0xC0000409 && c != 0xC000001D && c != 0xC0000094) return EXCEPTION_CONTINUE_SEARCH;
    std::printf ("CRASH code %lx at %p touching %p\n", c, e->ExceptionRecord->ExceptionAddress, e->ExceptionRecord->NumberParameters > 1 ? (void*) e->ExceptionRecord->ExceptionInformation[1] : nullptr);
    HANDLE p = GetCurrentProcess(); SymSetOptions (SYMOPT_LOAD_LINES | SYMOPT_UNDNAME); SymInitialize (p, nullptr, TRUE); CONTEXT x = *e->ContextRecord; STACKFRAME64 f {}; f.AddrPC.Offset = x.Rip; f.AddrFrame.Offset = x.Rbp; f.AddrStack.Offset = x.Rsp; f.AddrPC.Mode = f.AddrFrame.Mode = f.AddrStack.Mode = AddrModeFlat;
    for (int i = 0; i < 25 && StackWalk64 (IMAGE_FILE_MACHINE_AMD64, p, GetCurrentThread(), &f, &x, nullptr, SymFunctionTableAccess64, SymGetModuleBase64, nullptr); ++i) { char b[600] {}; auto* s = (SYMBOL_INFO*) b; s->SizeOfStruct = sizeof (SYMBOL_INFO); s->MaxNameLen = 500; DWORD64 d = 0; DWORD l = 0; IMAGEHLP_LINE64 n { sizeof (n) }; const bool named = SymFromAddr (p, f.AddrPC.Offset, &d, s); const bool lined = SymGetLineFromAddr64 (p, f.AddrPC.Offset, &l, &n); std::printf ("  #%d %s  %s:%d\n", i, named ? s->Name : "?", lined ? n.FileName : "", lined ? (int) n.LineNumber : 0); }
    fflush (stdout); TerminateProcess (p, 9); return 0;
}
void reportCrashes() { AddVectoredExceptionHandler (1, fell); }
#else
void reportCrashes() {}
#endif
