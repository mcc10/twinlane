#include "Desk.h"
namespace tv
{
Desk::Desk() : juce::Thread ("mixer") { out = std::make_shared<Strip>(); out->id = "mix"; out->name = "Mix"; startThread (juce::Thread::Priority::high); }
Desk::StripPtr Desk::strip (const String& id, const String& name)
{
    const std::lock_guard<std::mutex> l (lock); for (auto& s : all) if (s->id == id) { if (name.isNotEmpty()) s->name = name; return s; } auto s = std::make_shared<Strip>(); s->id = id; s->name = name; all.push_back (s); return s;
}
void Desk::remove (const String& id) { const std::lock_guard<std::mutex> l (lock); all.erase (std::remove_if (all.begin(), all.end(), [&] (auto& s) { return s->id == id; }), all.end()); }
std::vector<Desk::StripPtr> Desk::strips() const { const std::lock_guard<std::mutex> l (lock); return all; }
std::shared_ptr<SoundTap> Desk::listen() { auto t = std::make_shared<SoundTap>(); const std::lock_guard<std::mutex> l (lock); ears.push_back (t); return t; }
void Desk::run()
{
    constexpr int n = 480, prime = 2880; float a[n], b[n], x[n], y[n]; double t0 = juce::Time::getMillisecondCounterHiRes(); juce::int64 done = 0;
    auto meter = [] (Strip& s, float p) { const float was = s.level * 0.965f; s.level = p > was ? p : was < 1.0e-5f ? 0 : was; if (p > 1.0f) s.over = true; };
    while (! threadShouldExit())
    {
        const auto due = (juce::int64) ((juce::Time::getMillisecondCounterHiRes() - t0) / 10); if (due - done > 100) { t0 = juce::Time::getMillisecondCounterHiRes(); done = 0; continue; } if (done >= due) { wait (5); continue; } ++done;
        const auto now = strips(); std::fill_n (x, n, 0.0f); std::fill_n (y, n, 0.0f); bool whole = false; for (auto& s : now) whole |= s->id == "computer" && ! s->mute && s->tap() != nullptr; // the computer's sound has this program's in it already
        for (auto& s : now)
        {
            std::fill_n (a, n, 0.0f); std::fill_n (b, n, 0.0f); int got = 0; if (const auto t = s->tap())
            {
                const std::lock_guard<std::mutex> l (s->lock); const int have = t->ready(); if (! s->primed && have >= prime) s->primed = true; if (have > prime + 9600) t->skip (have - prime); // two clocks are never quite the same
                if (s->primed && (got = t->take (a, b, n)) < n) s->primed = false;
            }
            s->quiet = got > 0 ? 0 : std::min (1000, s->quiet + 1); s->here = s->quiet < 50; const float g = s->gain, to = s->mute || (whole && s->id == "internal") ? 0 : g; float raw = 0; for (int i = 0; i < n; ++i) raw = std::max ({ raw, std::abs (a[i]), std::abs (b[i]) }); if (! std::isfinite (raw)) continue; if (raw > s->most) s->most = raw; meter (*s, raw * g);
            for (int i = 0; i < n; ++i) { const float k = s->last + (to - s->last) * (float) (i + 1) / n; x[i] += a[i] * k; y[i] += b[i] * k; } s->last = to;
        }
        const float to = out->mute ? 0.0f : out->gain.load(); float p = 0; for (int i = 0; i < n; ++i) { const float k = out->last + (to - out->last) * (float) (i + 1) / n; x[i] *= k; y[i] *= k; p = std::max ({ p, std::abs (x[i]), std::abs (y[i]) }); x[i] = juce::jlimit (-1.0f, 1.0f, x[i]); y[i] = juce::jlimit (-1.0f, 1.0f, y[i]); } out->last = to; meter (*out, p);
        std::vector<std::shared_ptr<SoundTap>> to2; { const std::lock_guard<std::mutex> l (lock); for (auto i = ears.begin(); i != ears.end();) if (auto e = i->lock()) { to2.push_back (std::move (e)); ++i; } else i = ears.erase (i); } for (auto& e : to2) e->put (x, y, n, 48000);
    }
}
String soundScript (const String& address, int ch)
{
    return "let ac=null,at=0;window.heard=0;async function hear(){try{ac=ac||new AudioContext({sampleRate:48000,latencyHint:'interactive'});if(ac.state!='running')ac.resume();const r=await fetch('" + address + "');if(!r.ok)throw 0;const g=r.body.getReader(),C=" + String (ch) + ";let left=new Uint8Array(0);for(;;){const{done,value}=await g.read();if(done)break;const u=new Uint8Array(left.length+value.length);u.set(left);u.set(value,left.length);const n=Math.floor(u.length/2/C);left=u.slice(n*2*C);if(n<1)continue;const v=new DataView(u.buffer),b=ac.createBuffer(C,n,48000);for(let c=0;c<C;c++){const d=b.getChannelData(c);for(let i=0;i<n;i++){d[i]=v.getInt16((i*C+c)*2,true)/32768;if(d[i]>window.heard)window.heard=d[i]}}const t=ac.currentTime;if(at>t+0.6)continue;if(at<t+0.01)at=t+0.09;const s=ac.createBufferSource();s.buffer=b;s.connect(ac.destination);s.start(at);at+=n/48000}}catch(e){}setTimeout(hear,2000)}hear();";
}
} // namespace tv
