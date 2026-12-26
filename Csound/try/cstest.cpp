#include <cstdio>
#include <string>
#include <fstream>
#include <sstream>
#include <vector>
#include <cmath>
#include <filesystem>
#include <algorithm>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <dbghelp.h>
#pragma comment(lib, "dbghelp.lib")
static LONG WINAPI fell (EXCEPTION_POINTERS* e)
{
    auto c = e->ExceptionRecord->ExceptionCode; if (c != 0xC0000005 && c != 0xC00000FD && c != 0xC0000374 && c != 0xC0000409 && c != 0xC000001D && c != 0xC0000094) return EXCEPTION_CONTINUE_SEARCH;
    printf ("CRASH code %lx at %p touching %p\n", c, e->ExceptionRecord->ExceptionAddress, e->ExceptionRecord->NumberParameters > 1 ? (void*) e->ExceptionRecord->ExceptionInformation[1] : nullptr);
    HANDLE p = GetCurrentProcess(); SymSetOptions (SYMOPT_LOAD_LINES | SYMOPT_UNDNAME); SymInitialize (p, nullptr, TRUE); CONTEXT x = *e->ContextRecord; STACKFRAME64 f {}; f.AddrPC.Offset = x.Rip; f.AddrFrame.Offset = x.Rbp; f.AddrStack.Offset = x.Rsp; f.AddrPC.Mode = f.AddrFrame.Mode = f.AddrStack.Mode = AddrModeFlat;
    for (int i = 0; i < 25 && StackWalk64 (IMAGE_FILE_MACHINE_AMD64, p, GetCurrentThread(), &f, &x, nullptr, SymFunctionTableAccess64, SymGetModuleBase64, nullptr); ++i) { char b[600] {}; auto* s = (SYMBOL_INFO*) b; s->SizeOfStruct = sizeof (SYMBOL_INFO); s->MaxNameLen = 500; DWORD64 d = 0; DWORD l = 0; IMAGEHLP_LINE64 n { sizeof (n) }; const bool named = SymFromAddr (p, f.AddrPC.Offset, &d, s); const bool lined = SymGetLineFromAddr64 (p, f.AddrPC.Offset, &l, &n); printf ("  #%d %s  %s:%d\n", i, named ? s->Name : "?", lined ? n.FileName : "", lined ? (int) n.LineNumber : 0); }
    fflush (stdout); TerminateProcess (p, 9); return 0;
}
#endif
#include "csound.h"
static int32_t opened (CSOUND*, void** d, const char*) { *d = nullptr; return 0; } static int32_t closed (CSOUND*, void*) { return 0; } static std::vector<unsigned char> keys;
static int32_t readKeys (CSOUND*, void*, unsigned char* b, int32_t n) { int m = std::min<int> (n, (int) keys.size()); std::copy_n (keys.begin(), m, b); keys.erase (keys.begin(), keys.begin() + m); return m; }
static void said (CSOUND*, int32_t, const char* f, va_list a) { char b[2000]; vsnprintf (b, sizeof b, f, a); if (std::string (b).find ("rror") != std::string::npos) printf ("    %s\n", b); }
int main (int n, char** v)
{
    setvbuf (stdout, nullptr, _IONBF, 0);
   #ifdef _WIN32
    AddVectoredExceptionHandler (1, fell);
   #endif
    printf ("init %d\n", csoundInitialize (CSOUNDINIT_NO_SIGNAL_HANDLER | CSOUNDINIT_NO_ATEXIT));
    std::vector<std::filesystem::path> all; for (auto& f : std::filesystem::directory_iterator (v[1])) all.push_back (f.path()); std::sort (all.begin(), all.end());
    for (auto& f : all)
    {
        std::ifstream in (f, std::ios::binary); std::stringstream t; t << in.rdbuf(); printf ("%s: ", f.filename().string().c_str()); auto* c = csoundCreate (nullptr, ""); printf ("made "); csoundSetMessageCallback (c, said); csoundSetHostAudioIO (c); csoundSetHostMIDIIO (c); csoundSetExternalMidiInOpenCallback (c, opened); csoundSetExternalMidiReadCallback (c, readKeys); csoundSetExternalMidiInCloseCallback (c, closed);
        for (auto* o : { "-n", "-d", "-m0", "-M0", "--sample-rate=48000", "--ksmps=32", "--nchnls=2", "--nchnls_i=2", "--0dbfs=1" }) csoundSetOption (c, o); printf ("set "); int r = csoundCompileCSD (c, t.str().c_str(), 1, 0); printf ("read %d ", r); if (r == 0) { r = csoundStart (c); printf ("start %d ", r); keys = { 0x90, 48, 100 }; double top = 0; for (int i = 0; i < 1500 * 2; ++i) { if (i == 1500) keys = { 0x80, 48, 0 }; if (csoundPerformKsmps (c)) break; auto* o = csoundGetSpout (c); for (int k = 0; k < 64; ++k) top = std::max (top, (double) std::abs (o[k])); } printf ("peak %.3f ", top); } csoundDestroy (c); printf ("gone\n");
    }
    printf ("ALL DONE\n"); return 0;
}
