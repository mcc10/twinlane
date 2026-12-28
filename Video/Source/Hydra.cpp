#include "Hydra.h"
#include <juce_javascript/juce_javascript.h>
#include "HydraData.h"
#if JUCE_WINDOWS
 #define WIN32_LEAN_AND_MEAN
 #define NOMINMAX
 #include <windows.h>
 #include <GL/gl.h>
#else
 #include <GL/gl.h>
 #include <dlfcn.h>
#endif
#ifndef APIENTRY
 #define APIENTRY
#endif
namespace tv
{
// ---------------------------------------------------------------- the graphics card
// OpenGL is looked for when it is first needed, so that a computer without it can still run everything else.
#define TV_GL(X) X (void, BindTexture, (unsigned, unsigned)) X (void, GenTextures, (int, unsigned*)) X (void, DeleteTextures, (int, const unsigned*)) X (void, TexImage2D, (unsigned, int, int, int, int, int, unsigned, unsigned, const void*)) X (void, TexParameteri, (unsigned, unsigned, int)) \
    X (void, Viewport, (int, int, int, int)) X (void, ClearColor, (float, float, float, float)) X (void, Clear, (unsigned)) X (void, Disable, (unsigned)) X (void, DrawArrays, (unsigned, int, int)) X (void, ReadPixels, (int, int, int, int, unsigned, unsigned, void*)) X (void, PixelStorei, (unsigned, int)) X (const unsigned char*, GetString, (unsigned)) X (void, Finish, (void)) X (unsigned, GetError, (void)) \
    X (void, ActiveTexture, (unsigned)) X (unsigned, CreateShader, (unsigned)) X (void, ShaderSource, (unsigned, int, const char* const*, const int*)) X (void, CompileShader, (unsigned)) X (void, GetShaderiv, (unsigned, unsigned, int*)) X (void, GetShaderInfoLog, (unsigned, int, int*, char*)) X (void, DeleteShader, (unsigned)) \
    X (unsigned, CreateProgram, (void)) X (void, AttachShader, (unsigned, unsigned)) X (void, LinkProgram, (unsigned)) X (void, GetProgramiv, (unsigned, unsigned, int*)) X (void, GetProgramInfoLog, (unsigned, int, int*, char*)) X (void, DeleteProgram, (unsigned)) X (void, UseProgram, (unsigned)) X (int, GetUniformLocation, (unsigned, const char*)) X (void, Uniform1f, (int, float)) X (void, Uniform2f, (int, float, float)) X (void, Uniform1i, (int, int)) \
    X (void, GenFramebuffers, (int, unsigned*)) X (void, BindFramebuffer, (unsigned, unsigned)) X (void, FramebufferTexture2D, (unsigned, unsigned, unsigned, unsigned, int)) X (unsigned, CheckFramebufferStatus, (unsigned)) X (void, DeleteFramebuffers, (int, const unsigned*))
struct GL {
   #define X(R, N, A) R (APIENTRY* N) A = nullptr;
    TV_GL (X)
   #undef X
};
static GL gl; // only the Gpu's thread uses it
enum : unsigned { kTex2D = 0x0DE1, kRGBA = 0x1908, kBGRA = 0x80E1, kRGBA8 = 0x8058, kBytes = 0x1401, kMin = 0x2801, kMag = 0x2800, kWrapS = 0x2802, kWrapT = 0x2803, kNearest = 0x2600, kLinear = 0x2601, kClamp = 0x812F, kTexture0 = 0x84C0, kFragment = 0x8B30, kVertex = 0x8B31, kCompiled = 0x8B81, kLinked = 0x8B82, kFbo = 0x8D40, kColour0 = 0x8CE0, kComplete = 0x8CD5, kTriangles = 4, kColourBit = 0x4000 };

struct Gpu::Context
{
   #if JUCE_WINDOWS
    HMODULE lib = nullptr; HWND win = nullptr; HDC dc = nullptr; HGLRC rc = nullptr; using Get = PROC (WINAPI*) (LPCSTR); Get get = nullptr;
    template <typename F> F fn (const char* n) { return (F) (void*) GetProcAddress (lib, n); }
    String open()
    {
        lib = LoadLibraryW (L"opengl32.dll"); if (! lib) return "This computer has no OpenGL"; get = fn<Get> ("wglGetProcAddress"); auto create = fn<HGLRC (WINAPI*) (HDC)> ("wglCreateContext"); auto make = fn<BOOL (WINAPI*) (HDC, HGLRC)> ("wglMakeCurrent"); if (! get || ! create || ! make) return "This computer has no OpenGL";
        WNDCLASSW c {}; c.style = CS_OWNDC; c.lpfnWndProc = DefWindowProcW; c.hInstance = GetModuleHandleW (nullptr); c.lpszClassName = L"TwinlaneVideoGpu"; RegisterClassW (&c); win = CreateWindowExW (0, c.lpszClassName, L"", WS_POPUP, 0, 0, 16, 16, nullptr, nullptr, c.hInstance, nullptr); if (! win) return "The graphics card could not be opened"; dc = GetDC (win);
        PIXELFORMATDESCRIPTOR f {}; f.nSize = sizeof f; f.nVersion = 1; f.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER; f.iPixelType = PFD_TYPE_RGBA; f.cColorBits = 32; const int k = ChoosePixelFormat (dc, &f); if (k == 0 || ! SetPixelFormat (dc, k, &f)) return "The graphics card could not be opened"; rc = create (dc); if (! rc || ! make (dc, rc)) return "The graphics card could not be opened"; return {};
    }
    void* find (const char* n) { auto* p = (void*) get (n); if (p == nullptr || p == (void*) 1 || p == (void*) 2 || p == (void*) 3 || p == (void*) -1) p = (void*) GetProcAddress (lib, n); return p; }
    void idle() { MSG m; while (PeekMessageW (&m, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage (&m); DispatchMessageW (&m); } } // Windows sends every window messages, seen or not
    ~Context() { if (rc) { if (auto make = fn<BOOL (WINAPI*) (HDC, HGLRC)> ("wglMakeCurrent")) make (nullptr, nullptr); if (auto drop = fn<BOOL (WINAPI*) (HGLRC)> ("wglDeleteContext")) drop (rc); } if (win) { if (dc) ReleaseDC (win, dc); DestroyWindow (win); } } // the library stays: some drivers do not survive being unloaded
   #else
    void* lib = nullptr; void* display = nullptr; void* rc = nullptr; using Get = void* (*) (const char*); Get get = nullptr; template <typename F> F fn (const char* n) { return (F) dlsym (lib, n); }
    String open()
    {
        lib = dlopen ("libEGL.so.1", RTLD_NOW | RTLD_GLOBAL); if (! lib) return "This computer has no OpenGL"; get = fn<Get> ("eglGetProcAddress"); auto platform = (void* (*) (unsigned, void*, const int*)) get ("eglGetPlatformDisplayEXT"); if (platform) display = platform (0x31DD, nullptr, nullptr); if (! display) display = fn<void* (*) (void*)> ("eglGetDisplay") (nullptr); int a = 0, b = 0; if (! display || ! fn<unsigned (*) (void*, int*, int*)> ("eglInitialize") (display, &a, &b)) return "The graphics card could not be opened";
        fn<unsigned (*) (unsigned)> ("eglBindAPI") (0x30A2); const int want[] = { 0x3033, 0, 0x3040, 8, 0x3038 }; void* config = nullptr; int n = 0; fn<unsigned (*) (void*, const int*, void**, int, int*)> ("eglChooseConfig") (display, want, &config, 1, &n); const int none[] = { 0x3038 }; rc = fn<void* (*) (void*, void*, void*, const int*)> ("eglCreateContext") (display, config, nullptr, none); if (! rc || ! fn<unsigned (*) (void*, void*, void*, void*)> ("eglMakeCurrent") (display, nullptr, nullptr, rc)) return "The graphics card could not be opened"; return {};
    }
    void* find (const char* n) { return get (n); } void idle() {}
    ~Context() { if (rc) { fn<unsigned (*) (void*, void*, void*, void*)> ("eglMakeCurrent") (display, nullptr, nullptr, nullptr); fn<unsigned (*) (void*, void*)> ("eglDestroyContext") (display, rc); } }
   #endif
};
Gpu::Gpu() : juce::Thread ("graphics", 8 << 20) { startThread(); }
Gpu::~Gpu() { { const std::lock_guard<std::mutex> l (lock); quit = true; } wake.notify_all(); stopThread (15000); }
void Gpu::call (const std::function<void()>& f)
{
    if (juce::Thread::getCurrentThreadId() == getThreadId()) { f(); return; } std::unique_lock<std::mutex> l (lock); jobs.push_back (&f); wake.notify_all(); finished.wait (l, [&] { return std::find (jobs.begin(), jobs.end(), &f) == jobs.end(); });
}
void Gpu::run()
{
    bool tried = false; std::unique_lock<std::mutex> l (lock); while (! quit || ! jobs.empty()) { if (jobs.empty()) { wake.wait_for (l, std::chrono::milliseconds (100)); if (context) { l.unlock(); context->idle(); l.lock(); } continue; } auto* f = jobs.front(); l.unlock(); if (! std::exchange (tried, true)) open(); (*f)(); if (context) context->idle(); l.lock(); jobs.pop_front(); finished.notify_all(); } l.unlock(); context.reset();
}
bool Gpu::open()
{
    context = std::make_unique<Context>(); error = context->open(); if (error.isEmpty())
    {
       #define X(R, N, A) gl.N = (decltype (gl.N)) context->find ("gl" #N); if (gl.N == nullptr) error = "This graphics card is too old for Hydra: it has no gl" #N;
        TV_GL (X)
       #undef X
        if (error.isEmpty()) { const auto v = String ((const char*) gl.GetString (0x1F02)); if (v.getIntValue() < 3) error = "Hydra needs OpenGL 3, and this graphics card has " + v.upToFirstOccurrenceOf (" ", false, false) + ". A newer driver may help"; }
    } if (error.isNotEmpty()) error << ". Clips with Hydra stay empty on this computer"; return error.isEmpty();
}

// ---------------------------------------------------------------- one piece of code
static const char* const vertex = "#version 130\nvarying vec2 uv;\nvoid main () { vec2 p = gl_VertexID == 0 ? vec2 (-2.0, 0.0) : gl_VertexID == 1 ? vec2 (0.0, -2.0) : vec2 (2.0, 2.0); uv = p; gl_Position = vec4 (2.0 * p - 1.0, 0.0, 1.0); }\n";
static const char* const four = "varying vec2 uv; uniform sampler2D t0, t1, t2, t3; uniform vec2 resolution;\nvoid main () { vec2 s = gl_FragCoord.xy / resolution * 2.0; bool r = s.x >= 1.0, u = s.y >= 1.0; s = fract (s); gl_FragColor = u ? (r ? texture2D (t3, s) : texture2D (t1, s)) : (r ? texture2D (t2, s) : texture2D (t0, s)); }\n"; // o0 o2 over o1 o3, as in Hydra
static unsigned link (const String& frag, String& error)
{
    auto part = [&error] (unsigned kind, const String& text) { const unsigned s = gl.CreateShader (kind); const auto t = text.toStdString(); const char* c = t.c_str(); gl.ShaderSource (s, 1, &c, nullptr); gl.CompileShader (s); int ok = 0; gl.GetShaderiv (s, kCompiled, &ok); if (! ok) { char log[2000] {}; int n = 0; gl.GetShaderInfoLog (s, (int) sizeof log - 1, &n, log); error = String::fromUTF8 (log).trim(); } return s; };
    const unsigned v = part (kVertex, vertex), f = part (kFragment, "#version 130\n" + frag), p = gl.CreateProgram(); gl.AttachShader (p, v); gl.AttachShader (p, f); gl.LinkProgram (p); gl.DeleteShader (v); gl.DeleteShader (f); int ok = 0; gl.GetProgramiv (p, kLinked, &ok); if (! ok) { if (error.isEmpty()) { char log[2000] {}; int n = 0; gl.GetProgramInfoLog (p, (int) sizeof log - 1, &n, log); error = String::fromUTF8 (log).trim(); } gl.DeleteProgram (p); return 0; } return p;
}
struct Script // the JavaScript side. It lives and dies on the Gpu's thread
{
    std::unique_ptr<juce::JavascriptEngine> js; String error; int line = 0; bool dead = false;
    struct Out { int out = 0; unsigned program = 0; int time = -1, size = -1, prev = -1; bool usesPrev = false; struct U { int where; bool picture; }; std::vector<U> u; }; std::vector<Out> outs; bool feedback = false, below = false; int shown = 0; size_t values = 0;
    static String call (juce::JavascriptEngine& e, const char* f, std::vector<juce::var> a, String* wrong = nullptr) { auto r = juce::Result::ok(); const auto v = e.callFunction (f, { juce::var(), a.data(), (int) a.size() }, &r); if (r.failed() && wrong) *wrong = r.getErrorMessage().upToFirstOccurrenceOf ("\n", false, false); return v.toString(); }
    static std::unique_ptr<juce::JavascriptEngine> start (String& error) { auto e = std::make_unique<juce::JavascriptEngine>(); e->maximumExecutionTime = juce::RelativeTime::seconds (1); const auto r = e->execute (String::fromUTF8 (HydraData::hydra_js, HydraData::hydra_jsSize)); if (r.failed()) error = r.getErrorMessage(); return e; }
    bool load (const String& code, double bpm, bool draw)
    {
        js = start (error); if (error.isNotEmpty()) return false; call (*js, "__begin", { bpm }); String wrong; const auto said = call (*js, "__run", { code }, &wrong); if (wrong.isNotEmpty()) { error = wrong.containsIgnoreCase ("interrupted") ? String ("It never ends: is there a loop that goes on for ever?") : wrong; return false; }
        const auto v = juce::JSON::parse (said); error = v["error"].toString(); line = v["line"]; if (error.isNotEmpty()) return false; shown = v["shown"]; if (! draw) return true;
        if (auto* list = v["outs"].getArray()) for (auto& o : *list)
        {
            Out x; x.out = o["out"]; const auto frag = o["frag"].toString(); x.program = link (frag, error); if (x.program == 0) { error = "The graphics card does not take this: " + error.upToFirstOccurrenceOf ("\n", false, false); return false; }
            x.time = gl.GetUniformLocation (x.program, "time"); x.size = gl.GetUniformLocation (x.program, "resolution"); x.prev = gl.GetUniformLocation (x.program, "prevBuffer"); x.usesPrev = x.prev >= 0; feedback |= x.usesPrev || (bool) o["last"]; if (auto* us = o["uniforms"].getArray()) for (auto& u : *us) x.u.push_back ({ gl.GetUniformLocation (x.program, u[0].toString().toRawUTF8()), u[1].toString() == "sampler2D" }); values += x.u.size(); outs.push_back (std::move (x));
        }
        below = Hydra::usesBelow (code); feedback |= code.contains ("update"); return true;
    }
    ~Script() { for (auto& o : outs) if (o.program) gl.DeleteProgram (o.program); }
};
struct Hydra::Program
{
    std::unique_ptr<Script> now; String code; bool fresh = false; int w = 0, h = 0; unsigned tex[4][2] {}, fbo[4][2] {}, under = 0, last = 0, lastFbo = 0, quad = 0; int turn[4] {}; juce::int64 step = -1; FramePtr done; double beat = -1; std::array<float, 32> bands {};
    void drop() { for (auto& t : tex) gl.DeleteTextures (2, t); for (auto& f : fbo) gl.DeleteFramebuffers (2, f); gl.DeleteTextures (1, &under); gl.DeleteTextures (1, &last); gl.DeleteFramebuffers (1, &lastFbo); }
    static void dress (unsigned t, bool smooth) { gl.BindTexture (kTex2D, t); gl.TexParameteri (kTex2D, kMin, smooth ? kLinear : kNearest); gl.TexParameteri (kTex2D, kMag, smooth ? kLinear : kNearest); gl.TexParameteri (kTex2D, kWrapS, kClamp); gl.TexParameteri (kTex2D, kWrapT, kClamp); }
    static void hold (unsigned f, unsigned t, int w, int h) { dress (t, false); gl.TexImage2D (kTex2D, 0, kRGBA8, w, h, 0, kRGBA, kBytes, nullptr); gl.BindFramebuffer (kFbo, f); gl.FramebufferTexture2D (kFbo, kColour0, kTex2D, t, 0); gl.ClearColor (0, 0, 0, 0); gl.Clear (kColourBit); }
    void size (int nw, int nh)
    {
        if (w == nw && h == nh) return; if (w > 0) drop(); w = nw; h = nh; for (int o = 0; o < 4; ++o) { gl.GenTextures (2, tex[o]); gl.GenFramebuffers (2, fbo[o]); for (int k = 0; k < 2; ++k) hold (fbo[o][k], tex[o][k], w, h); } gl.GenTextures (1, &last); gl.GenFramebuffers (1, &lastFbo); hold (lastFbo, last, w, h);
        gl.GenTextures (1, &under); dress (under, true); const juce::uint32 none = 0; gl.TexImage2D (kTex2D, 0, kRGBA8, 1, 1, 0, kBGRA, kBytes, &none); step = -1; done = nullptr;
    }
    void clear() { for (auto& f : fbo) for (unsigned k : f) { gl.BindFramebuffer (kFbo, k); gl.ClearColor (0, 0, 0, 0); gl.Clear (kColourBit); } }
    unsigned pictureOf (int id) const { return id >= 0 && id < 4 ? tex[id][1 - turn[id]] : id == 4 ? under : 0; } // an output, as it was one picture ago, the way Hydra does it
    void draw (Script& s, double t, double beat2, double dt, const String& nums)
    {
        String wrong; const auto said = Script::call (*s.js, "__tick", { t, beat2, dt, w, h, nums }, &wrong); if (wrong.isNotEmpty()) { s.dead = true; s.error = wrong.containsIgnoreCase ("interrupted") ? String ("It takes too long: is there a loop that goes on for ever?") : wrong; return; }
        const auto v = juce::StringArray::fromTokens (said, ",", ""); int k = 0; gl.Viewport (0, 0, w, h); for (auto& o : s.outs)
        {
            gl.UseProgram (o.program); if (o.time >= 0) gl.Uniform1f (o.time, (float) t); if (o.size >= 0) gl.Uniform2f (o.size, (float) w, (float) h); int unit = 0; auto put = [&] (int where, unsigned p) { gl.ActiveTexture (kTexture0 + (unsigned) unit); gl.BindTexture (kTex2D, p); if (where >= 0) gl.Uniform1i (where, unit); if (unit < 15) ++unit; };
            for (auto& u : o.u) { const auto x = v[k++]; if (u.picture) put (u.where, pictureOf (x.getIntValue())); else if (u.where >= 0) gl.Uniform1f (u.where, x.getFloatValue()); } if (o.usesPrev) put (o.prev, tex[o.out][turn[o.out]]); turn[o.out] = 1 - turn[o.out]; gl.BindFramebuffer (kFbo, fbo[o.out][turn[o.out]]); gl.DrawArrays (kTriangles, 0, 3);
        }
    }
    FramePtr read (int shown)
    {
        unsigned f = shown >= 0 && shown < 4 ? fbo[shown][turn[shown]] : lastFbo; if (shown < 0) { if (quad == 0) { String e; quad = link (four, e); } gl.UseProgram (quad); for (int i = 0; i < 4; ++i) { gl.ActiveTexture (kTexture0 + (unsigned) i); gl.BindTexture (kTex2D, tex[i][turn[i]]); const char* const n[] = { "t0", "t1", "t2", "t3" }; gl.Uniform1i (gl.GetUniformLocation (quad, n[i]), i); } gl.Uniform2f (gl.GetUniformLocation (quad, "resolution"), (float) w, (float) h); gl.BindFramebuffer (kFbo, lastFbo); gl.Viewport (0, 0, w, h); gl.DrawArrays (kTriangles, 0, 3); }
        gl.BindFramebuffer (kFbo, f); gl.PixelStorei (0x0D05, 4); std::vector<juce::uint8> q ((size_t) w * (size_t) h * 4); gl.ReadPixels (0, 0, w, h, kBGRA, kBytes, q.data()); auto o = std::make_shared<Frame> (w, h); for (int y = 0; y < h; ++y) { auto* d = o->row (y); std::memcpy (d, q.data() + (size_t) y * (size_t) w * 4, (size_t) w * 4); for (int x = 0; x < w; ++x, d += 4) d[3] = std::max ({ d[0], d[1], d[2], d[3] }); } return o; // Hydra shows its pictures with the first row on top, as ours are. What is dark and see-through lets the layers behind it show
    }
    ~Program() { if (w > 0) drop(); if (quad) gl.DeleteProgram (quad); now.reset(); }
};
static void bandsOf (const std::array<float, 512>& wave, std::array<float, 32>& out) // how much of the sound there is in 32 places, from low to high
{
    static thread_local std::array<float, 512> re, im; for (size_t i = 0; i < 512; ++i) { size_t r = 0; for (int b = 0; b < 9; ++b) r |= ((i >> b) & 1u) << (8 - b); re[r] = wave[i] * (0.5f - 0.5f * std::cos ((float) i * 0.012295868f)); im[r] = 0; }
    for (size_t n = 2; n <= 512; n *= 2) { const float a = -6.2831853f / (float) n; for (size_t k = 0; k < n / 2; ++k) { const float c = std::cos (a * (float) k), s = std::sin (a * (float) k); for (size_t i = k; i < 512; i += n) { const size_t j = i + n / 2; const float x = re[j] * c - im[j] * s, y = re[j] * s + im[j] * c; re[j] = re[i] - x; im[j] = im[i] - y; re[i] += x; im[i] += y; } } }
    for (int b = 0; b < 32; ++b) { const int from = std::max (1, (int) std::pow (256.0, b / 32.0)), to = std::max (from + 1, (int) std::pow (256.0, (b + 1) / 32.0)); float m = 0; for (int i = from; i < std::min (256, to); ++i) m = std::max (m, std::hypot (re[(size_t) i], im[(size_t) i]) / 128); out[(size_t) b] = juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (m, -60.0f) + 54) / 48); }
}

Hydra::Hydra() = default;
Hydra::~Hydra() { if (! all.empty()) gpu->call ([this] { all.clear(); }); }
bool Hydra::usesBelow (const String& code) { for (int i = code.indexOf ("s0"); i >= 0; i = code.indexOf (i + 2, "s0")) { const juce::juce_wchar a = i > 0 ? code[i - 1] : ' ', b = code[i + 2]; if (! juce::CharacterFunctions::isLetterOrDigit (a) && a != '_' && a != '.' && ! juce::CharacterFunctions::isLetterOrDigit (b) && b != '_') return true; } return false; }
String Hydra::problem (int id) const { const std::lock_guard<std::mutex> l (lock); const auto i = troubles.find (id); return i == troubles.end() ? String() : i->second.text; }
int Hydra::problemLine (int id) const { const std::lock_guard<std::mutex> l (lock); const auto i = troubles.find (id); return i == troubles.end() ? 0 : i->second.line; }
void Hydra::forget (const std::function<bool (int)>& there)
{
    std::vector<std::shared_ptr<Program>> gone; { const std::lock_guard<std::mutex> l (lock); for (auto i = all.begin(); i != all.end();) if (! there (i->first)) { gone.push_back (i->second); troubles.erase (i->first); i = all.erase (i); } else ++i; } if (! gone.empty()) gpu->call ([&] { gone.clear(); });
}
FramePtr Hydra::picture (int id, const String& code, int w, int h, const HydraIn& in)
{
    FramePtr r; gpu->call ([&]
    {
        auto say = [&] (const String& t, int line = 0) { const std::lock_guard<std::mutex> l (lock); if (t.isEmpty()) troubles.erase (id); else troubles[id] = { t, line }; }; if (gpu->error.isNotEmpty()) { say (gpu->error); return; }
        std::shared_ptr<Program> p; { const std::lock_guard<std::mutex> l (lock); auto& q = all[id]; if (! q) q = std::make_shared<Program>(); p = q; } gl.Disable (0x0BE2); gl.Disable (0x0B71); gl.Disable (0x0C11);
        if (p->code != code || (! p->now && ! p->fresh)) { p->code = code; p->fresh = true; auto s = std::make_unique<Script>(); if (code.trim().isEmpty()) { p->now.reset(); p->done = nullptr; say ({}); } else if (s->load (code, in.bpm, true)) { p->now = std::move (s); p->step = std::min<juce::int64> (p->step, -1); p->done = nullptr; say ({}); } else say (s->error, s->line); } // with a mistake in it, what played goes on
        if (! p->now) return; auto& s = *p->now; if (s.dead) { r = p->done; return; } const bool resized = p->w != w || p->h != h; p->size (w, h); double speed = 1; speed = Script::call (*s.js, "__speed", {}).getDoubleValue();
        const auto to = (juce::int64) std::floor (in.seconds * 60 + 1.0e-4); if (s.feedback && to == p->step && p->done && ! resized) { r = p->done; return; }
        if (s.below && in.below) { const auto& b = *in.below; gl.ActiveTexture (kTexture0); gl.BindTexture (kTex2D, p->under); gl.PixelStorei (0x0CF5, 4); gl.TexImage2D (kTex2D, 0, kRGBA8, b.w, b.h, 0, kBGRA, kBytes, b.px.data()); }
        if (in.wave) bandsOf (*in.wave, p->bands); String nums; for (float k : in.knob) nums << k << ","; nums << in.loud; for (float b : p->bands) nums << "," << b;
        if (! s.feedback) { p->draw (s, in.seconds * speed, in.beat, p->beat < 0 ? 0.0 : 1000 / 60.0, nums); p->step = to; }
        else // what it drew before is in the picture, so it goes on in even steps, 60 a second
        {
            juce::int64 from = p->step + 1; if (p->step < 0 || to < p->step || to - p->step > (in.exact ? 240 : 6)) { if (in.exact) { p->clear(); from = std::max<juce::int64> (0, to - 120); } else from = to; } // live, a jump goes on with what is there; an export starts clean, two seconds earlier
            for (auto n = from; n <= to && ! s.dead; ++n) { const double t = (double) n / 60; p->draw (s, t * speed, in.beat - (in.seconds - t) * in.bpm / 60, 1000 / 60.0, nums); } p->step = to;
        }
        if (s.dead) { say (s.error); r = p->done; return; } if (const auto t = Script::call (*s.js, "__said", {}); t.isNotEmpty()) say (t); p->beat = in.beat; p->done = r = p->read (Script::call (*s.js, "__shown", {}).getIntValue());
    }); return r;
}
String Hydra::check (const String& code, int* line) { String e; juce::SharedResourcePointer<Gpu> g; g->call ([&] { Script s; s.load (code, 120, false); e = s.error; if (line) *line = s.line; }); return e; }
const std::vector<Hydra::Function>& Hydra::functions()
{
    static const auto all2 = [] { std::vector<Function> v; juce::SharedResourcePointer<Gpu> g; g->call ([&v] { String e; auto js = Script::start (e); const auto list = juce::JSON::parse (Script::call (*js, "__names", {})); if (auto* a = list.getArray()) for (auto& f : *a) { Function x; x.name = f["name"].toString(); x.type = f["type"].toString(); if (auto* in = f["in"].getArray()) for (auto& i : *in) x.in.push_back ({ i[0].toString(), i[1].isVoid() || i[1].isUndefined() ? String() : i[1].toString() }); v.push_back (std::move (x)); } }); return v; }(); return all2;
}
const std::vector<HydraExample>& hydraExamples()
{
    static const std::vector<HydraExample> v {
        { "Ribbons", "// Waves of colour, bent by noise. Change a number and press Ctrl+Enter\nosc(12, 0.08, 1.2)\n  .rotate(0.4)\n  .modulate(noise(2.5, 0.15), 0.25)\n  .out()\n" },
        { "Stained glass", "voronoi(9, 0.3, 0.4)\n  .color(0.9, 0.4, 1.2)\n  .modulateRotate(osc(3, 0.05), 0.6)\n  .kaleid(6)\n  .saturate(1.6)\n  .out()\n" },
        { "Feedback tunnel", "// src(o0) is the last picture: each one is made from the one before\nsrc(o0)\n  .scale(1.02)\n  .rotate(0.004)\n  .hue(0.004)\n  .blend(shape(5, 0.32, 0.02).color(0.2, 0.7, 1).rotate(0, 0.3), 0.12)\n  .out()\n" },
        { "The layers below, bent", "// s0 is everything below this clip: videos, cameras, text.\n// The clip's Opacity mixes the plain picture back in\nsrc(s0)\n  .modulate(noise(3, 0.2), 0.08)\n  .out()\n" },
        { "The layers below, mirrored", "src(s0)\n  .kaleid(5)\n  .rotate(0, 0.05)\n  .out()\n" },
        { "The layers below, melting", "src(o0)\n  .modulate(noise(2, 0.1), 0.01)\n  .blend(src(s0), 0.08)\n  .out()\n" },
        { "Knobs", "// k1 to k4 are the four knobs at the right.\n// Automate them, or give them an LFO or a channel of your song\nosc(() => 4 + k1 * 60, 0.05, () => k2 * 3)\n  .kaleid(() => 2 + Math.floor(k3 * 10))\n  .scale(() => 0.5 + k4 * 2)\n  .out()\n" },
        { "Listens to the music", "// a.fft[0] is the bass, a.fft[3] the treble, from 0 to 1\na.setSmooth(0.7)\nshape(4, () => 0.15 + a.fft[0] * 0.5, 0.3)\n  .color(1, () => a.fft[1], () => a.fft[3])\n  .repeat(3, 2)\n  .modulateScale(osc(6, 0.1), () => a.fft[0] * 0.6)\n  .out()\n" },
        { "Steps on the beat", "// A list goes one step on with every beat\nshape([3, 4, 5, 6], 0.4, 0.01)\n  .color([1, 0.2, 0.4], 0.5, [0.2, 1].smooth())\n  .rotate([0, 0.4, 0.8, 1.2].ease('easeInOutCubic'))\n  .repeat([1, 2, 4].fast(0.5), 2)\n  .out()\n" },
        { "Four pictures at once", "osc(20, 0.1, 1).out(o0)\nnoise(4, 0.2).color(1, 0.4, 0.2).out(o1)\nvoronoi(8).out(o2)\nsrc(o0).diff(o1).modulate(o2, 0.2).out(o3)\nrender()  // render(o3) shows only that one\n" } };
    return v;
}
} // namespace tv
