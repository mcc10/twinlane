#include "Render.h"
namespace tv
{
// ---------------------------------------------------------------- the video synth
static inline float sn (float x) { x -= (float) (int) x; x = x > 0.5f ? x - 1 : x < -0.5f ? x + 1 : x; const float y = 8 * x - 16 * x * std::abs (x); return 0.225f * (y * std::abs (y) - y) + y; } // a sine; one turn is 1
static inline float angle (float y, float x) // in turns, -0.5 to 0.5
{
    const float ax = std::abs (x), ay = std::abs (y), a = std::min (ax, ay) / (std::max (ax, ay) + 1.0e-9f), s = a * a; float r = ((-0.0464964749f * s + 0.15931422f) * s - 0.327622764f) * s * a + a; if (ay > ax) r = 1.57079637f - r; if (x < 0) r = 3.14159274f - r; return (y < 0 ? -r : r) * 0.159154943f;
}
static inline float speck (int x, int y) { unsigned h = (unsigned) x * 374761393u + (unsigned) y * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; return (float) ((h ^ (h >> 16)) & 0xffff) / 65535.0f; }
static inline float cloud (float x, float y)
{
    const float fx = std::floor (x), fy = std::floor (y); const int i = (int) fx, j = (int) fy; float u = x - fx, v = y - fy; u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v); const float a = speck (i, j), b = speck (i + 1, j), c = speck (i, j + 1), d = speck (i + 1, j + 1); return a + (b - a) * u + (c - a) * v + (a - b - c + d) * u * v;
}
SynthState synthOf (const Clip& c, double b, const Follow* f)
{
    SynthState s; s.shape = (float) c.shape; s.fx = c.at (pFreqX, b, f); s.fy = c.at (pFreqY, b, f); s.warp = c.at (pWarp, b, f); s.phase = (float) std::fmod (c.turns (b), 1000.0); s.hue = c.at (pSynHue, b, f); s.spread = c.at (pSpread, b, f); s.sat = c.at (pSynSat, b, f); s.fold = c.at (pFold, b, f); s.mirror = c.at (pMirror, b, f); s.pixel = c.at (pPixel, b, f); return s;
}
// A row at a time in simple loops, which the compiler turns into work on several dots at once.
static void field (int shape, const SynthState& s, float freq, const Hearing& hear, float wide, int n, const float* __restrict U, const float* __restrict V, float* __restrict Q, float* __restrict L)
{
    const float fx = s.fx * freq * 0.5f, fy = s.fy * freq * 0.5f, w = s.warp, p = s.phase, spokes = std::floor (fy * 2 + 0.5f); if (shape != sTunnel && shape != sScope) for (int x = 0; x < n; ++x) L[x] = 1;
    switch (shape)
    {
        case sBars: for (int x = 0; x < n; ++x) { const float u = U[x], v = V[x]; Q[x] = sn (u * fx + v * fy * 0.25f + p + w * 0.5f * sn (v * fy * 0.5f + p * 0.5f)); } break;
        case sRings: for (int x = 0; x < n; ++x) { const float u = U[x], v = V[x], r = std::sqrt (u * u + v * v); Q[x] = sn (r * fx * 1.5f - p + w * 0.4f * sn (angle (v, u) * spokes + p * 0.3f)); } break;
        case sPlasma: for (int x = 0; x < n; ++x) { const float u = U[x], v = V[x], a = u + w * 0.5f * sn (v * fy * 0.5f + p * 0.4f), b = v + w * 0.5f * sn (u * fx * 0.5f - p * 0.3f); Q[x] = 0.4f * (sn (a * fx * 0.6f + p) + sn (b * fy * 0.6f - p * 0.7f) + sn (std::sqrt (a * a + b * b + 0.05f) * (fx + fy) * 0.4f + p * 0.5f)); } break;
        case sTunnel: for (int x = 0; x < n; ++x) { const float u = U[x], v = V[x], r = std::sqrt (u * u + v * v) + 0.02f; Q[x] = sn (fx * 0.35f / r + p) * sn (angle (v, u) * spokes + w * 0.25f / r); L[x] = std::min (1.0f, r * 2.2f); } break;
        case sWeave: for (int x = 0; x < n; ++x) { const float u = U[x], v = V[x], a = sn (u * fx * 0.6f + w * 0.4f * sn (v * fy * 0.6f + p)), b = sn (v * fy * 0.6f + w * 0.4f * sn (u * fx * 0.6f - p * 0.8f) + p * 0.5f); Q[x] = a * b * 1.3f; } break;
        case sMoire: { const float ax = 0.5f * sn (p * 0.31f), ay = 0.4f * sn (p * 0.23f + 0.2f), bx = 0.5f * sn (p * 0.27f + 0.1f), by = 0.4f * sn (p * 0.19f), fz = std::max (1.0f, fy) * 3; for (int x = 0; x < n; ++x) { const float u = U[x], v = V[x], a = u + ax, b = v + ay, c = u - bx, d = v - by; Q[x] = sn (std::sqrt (a * a + b * b) * fx * 3 + w * 0.3f * sn (v * 2 + p)) * sn (std::sqrt (c * c + d * d) * fz); } break; }
        case sScope: for (int x = 0; x < n; ++x) { const float u = U[x], v = V[x], t = juce::jlimit (0.0f, 510.0f, (u / wide * 0.5f + 0.5f) * 511); const int i = (int) t; const float a = hear.wave[(size_t) i], line = (a + (hear.wave[(size_t) i + 1] - a) * (t - (float) i)) * (0.4f + s.fy * 0.3f) + w * 0.2f * sn (u * fx * 0.5f + p), d = std::abs (v + line); L[x] = 0.012f / (d * d * 6 + 0.012f); Q[x] = 1 - 2 * std::min (1.0f, d); } break;
        default: for (int x = 0; x < n; ++x) { const float u = U[x], v = V[x], a = u * fx * 0.8f + p * 0.5f, b = v * fy * 0.8f, k = cloud (a + 50, b + 50 + w * 2 * cloud (a * 0.7f + 9, b * 0.7f - p * 0.4f)) * 0.6f + 0.28f * cloud (a * 2.1f + 11, b * 2.1f + p * 0.2f) + 0.12f * cloud (a * 4.3f - p * 0.1f, b * 4.3f + 7); Q[x] = k * 2.4f - 1.2f; } break;
    }
}
void drawSynth (Frame& f, const SynthState& s, const Hearing& hear, Pool& pool)
{
    const int shape = juce::jlimit (0, kShapes - 1, juce::roundToInt (s.shape)), mirrors = juce::jlimit (1, 12, juce::roundToInt (s.mirror)), voices = juce::jlimit (0, 4, s.voices), n = f.w; const float inv = 2.0f / (float) f.h, wide = (float) f.w * inv / 2, block = s.pixel <= 0.001f ? 0 : 0.01f + 0.24f * s.pixel * s.pixel;
    pool.each ((f.h + 15) / 16, [&] (int band)
    {
        std::vector<float> keep ((size_t) n * 7); float *U = keep.data(), *V = U + n, *Q = V + n, *L = Q + n, *r = L + n, *g = r + n, *b = g + n;
        for (int y = band * 16; y < std::min (f.h, band * 16 + 16); ++y)
        {
            float v0 = ((float) y + 0.5f) * inv - 1; if (block > 0) v0 = (std::floor (v0 / block) + 0.5f) * block; for (int x = 0; x < n; ++x) { U[x] = ((float) x + 0.5f) * inv - wide; V[x] = v0; } if (block > 0) for (int x = 0; x < n; ++x) U[x] = (std::floor (U[x] / block) + 0.5f) * block;
            if (mirrors > 1) { const float m = (float) mirrors, im = 1 / m; for (int x = 0; x < n; ++x) { const float u = U[x], v = V[x], d = std::sqrt (u * u + v * v); float a = (angle (v, u) + 1) * m; a -= (float) (int) a; a = std::abs (a - 0.5f) * im; U[x] = d * sn (a + 0.25f); V[x] = d * sn (a); } }
            std::fill (r, r + n * 3, 0.0f);
            for (int k = 0; k < voices; ++k)
            {
                const auto& vo = s.voice[k]; if (vo.level <= 0.001f) continue; field (shape, s, vo.freq, hear, wide, n, U, V, Q, L); if (s.fold > 1.001f && shape != sScope) { const float q = s.fold * 0.25f; for (int x = 0; x < n; ++x) Q[x] = sn (Q[x] * q); }
                const float hue = s.hue + vo.hue, spread = s.spread * 0.5f, light = s.light, level = vo.level, sat = s.sat, grey = 1 - s.sat; const bool line = shape == sScope;
                for (int x = 0; x < n; ++x) { const float q = Q[x], h = hue + spread * q, l = std::min (1.0f, std::max (0.0f, (line ? L[x] : (0.5f + 0.5f * q) * L[x]) * light)) * level, a = std::min (1.0f, std::max (0.0f, 0.5f + 0.72f * sn (h + 0.25f))), c = std::min (1.0f, std::max (0.0f, 0.5f + 0.72f * sn (h + 0.9167f))), d = std::min (1.0f, std::max (0.0f, 0.5f + 0.72f * sn (h + 0.5833f))); r[x] += l * (grey + sat * a); g[x] += l * (grey + sat * c); b[x] += l * (grey + sat * d); }
            }
            auto* o = (juce::uint32*) f.row (y); for (int x = 0; x < n; ++x) o[x] = 0xff000000u | (juce::uint32) (int) (std::min (1.0f, r[x]) * 255 + 0.5f) << 16 | (juce::uint32) (int) (std::min (1.0f, g[x]) * 255 + 0.5f) << 8 | (juce::uint32) (int) (std::min (1.0f, b[x]) * 255 + 0.5f);
        }
    });
}

// ---------------------------------------------------------------- one layer onto another
static std::array<float, 12> times (const std::array<float, 12>& a, const std::array<float, 12>& b) // a after b
{
    std::array<float, 12> o {}; for (size_t r = 0; r < 3; ++r) { for (size_t c = 0; c < 4; ++c) for (size_t k = 0; k < 3; ++k) o[r * 4 + c] += a[r * 4 + k] * b[k * 4 + c]; o[r * 4 + 3] += a[r * 4 + 3]; } return o;
}
void colourMatrix (Paint& p, float hue, float sat, float light, float contrast, float tint, juce::uint32 tc) // red, green, blue, and what is added
{
    const float R = 0.2126f, G = 0.7152f, B = 0.0722f;
    if (std::abs (hue) > 0.01f) { const float a = hue * 0.0174532925f, c = std::cos (a), s = std::sin (a) * 0.57735027f, t = (1 - c) / 3; p.m = times ({ c + t, t - s, t + s, 0, t + s, c + t, t - s, 0, t - s, t + s, c + t, 0 }, p.m); p.plain = false; }
    if (std::abs (sat - 1) > 0.001f) { const float n = 1 - sat; p.m = times ({ n * R + sat, n * G, n * B, 0, n * R, n * G + sat, n * B, 0, n * R, n * G, n * B + sat, 0 }, p.m); p.plain = false; }
    if (tint > 0.001f) { const float n = 1 - tint, r = (float) ((tc >> 16) & 255) / 255 * tint * 1.3f, g = (float) ((tc >> 8) & 255) / 255 * tint * 1.3f, b = (float) (tc & 255) / 255 * tint * 1.3f; p.m = times ({ n + r * R, r * G, r * B, 0, g * R, n + g * G, g * B, 0, b * R, b * G, n + b * B, 0 }, p.m); p.plain = false; }
    if (std::abs (contrast - 1) > 0.001f || std::abs (light) > 0.001f) { const float o = 0.5f - 0.5f * contrast + light; p.m = times ({ contrast, 0, 0, o, 0, contrast, 0, o, 0, 0, contrast, o }, p.m); p.plain = false; }
}
template <int B> static inline float mix (float d, float s, float a, float o) // d is below, s and a are above, o its opacity
{
    if constexpr (B == bAdd) return d + s * o; if constexpr (B == bScreen) return d + s * o * (1 - d); if constexpr (B == bMultiply) return d * (1 - a * o + s * o);
    if constexpr (B == bDifference) return d * (1 - a * o) + o * std::abs (d * a - s); if constexpr (B == bLighten) return d * (1 - a * o) + o * std::max (d * a, s); return d * (1 - a * o) + s * o;
}
template <int B> static void drawAs (Frame& to, const Frame& src, const Frame* hole, const Paint& p, float scale, Pool& pool)
{
    const float c = std::cos (p.turn), s = std::sin (p.turn), k = 1 / scale, hw = (float) src.w * scale / 2, hh = (float) src.h * scale / 2, ex = std::abs (c) * hw + std::abs (s) * hh + 1, ey = std::abs (s) * hw + std::abs (c) * hh + 1;
    const int x0 = std::max (0, (int) std::floor (p.cx - ex)), x1 = std::min (to.w, (int) std::ceil (p.cx + ex)), y0 = std::max (0, (int) std::floor (p.cy - ey)), y1 = std::min (to.h, (int) std::ceil (p.cy + ey)); if (x0 >= x1 || y0 >= y1) return;
    const float kr = (float) ((p.keyColour >> 16) & 255) / 255, kg = (float) ((p.keyColour >> 8) & 255) / 255, kb = (float) (p.keyColour & 255) / 255; const auto m = p.m; const bool one = std::abs (scale - 1) < 1.0e-4f && std::abs (p.turn) < 1.0e-5f && src.w == to.w && src.h == to.h && std::abs (p.cx - (float) to.w / 2) < 0.01f && std::abs (p.cy - (float) to.h / 2) < 0.01f;
    pool.each ((y1 - y0 + 15) / 16, [&] (int band)
    {
        for (int y = y0 + band * 16; y < std::min (y1, y0 + band * 16 + 16); ++y)
        {
            auto* d = to.row (y) + x0 * 4; const float dy = (float) y + 0.5f - p.cy;
            for (int x = x0; x < x1; ++x, d += 4)
            {
                float b, g, r, a, mb = 0, mg = 0, mr = 0; constexpr float n = 1.0f / 255;
                if (one) { const auto* q = src.row (y) + x * 4; b = q[0] * n; g = q[1] * n; r = q[2] * n; a = q[3] * n; if (hole) { const auto* k2 = hole->row (y) + x * 4; mb = k2[0] * n; mg = k2[1] * n; mr = k2[2] * n; } }
                else
                {
                    const float dx = (float) x + 0.5f - p.cx, u = (dx * c + dy * s) * k + (float) src.w / 2 - 0.5f, v = (dy * c - dx * s) * k + (float) src.h / 2 - 0.5f; if (u <= -1 || v <= -1 || u >= (float) src.w || v >= (float) src.h) continue;
                    const float fu = std::floor (u), fv = std::floor (v); const int i = (int) fu, j = (int) fv; const float tu = u - fu, tv = v - fv; const int i0 = std::max (0, i), i1 = std::min (src.w - 1, i + 1), j0 = std::max (0, j), j1 = std::min (src.h - 1, j + 1);
                    const auto *A = src.row (j0) + i0 * 4, *C = src.row (j0) + i1 * 4, *D = src.row (j1) + i0 * 4, *E = src.row (j1) + i1 * 4; float edge = n; if (i < 0) edge *= tu; else if (i + 1 >= src.w) edge *= 1 - tu; if (j < 0) edge *= tv; else if (j + 1 >= src.h) edge *= 1 - tv; // smooth edges
                    const float wa = (1 - tu) * (1 - tv) * edge, wc = tu * (1 - tv) * edge, wd = (1 - tu) * tv * edge, we = tu * tv * edge; b = A[0] * wa + C[0] * wc + D[0] * wd + E[0] * we; g = A[1] * wa + C[1] * wc + D[1] * wd + E[1] * we; r = A[2] * wa + C[2] * wc + D[2] * wd + E[2] * we; a = A[3] * wa + C[3] * wc + D[3] * wd + E[3] * we; if (hole) { const auto *F = hole->row (j0) + i0 * 4, *G = hole->row (j0) + i1 * 4, *H = hole->row (j1) + i0 * 4, *I = hole->row (j1) + i1 * 4; mb = F[0] * wa + G[0] * wc + H[0] * wd + I[0] * we; mg = F[1] * wa + G[1] * wc + H[1] * wd + I[1] * we; mr = F[2] * wa + G[2] * wc + H[2] * wd + I[2] * we; }
                }
                if (p.key > 0.001f && a > 0.001f) { const float ia = 1 / a, e = std::abs (r * ia - kr) + std::abs (g * ia - kg) + std::abs (b * ia - kb), t = juce::jlimit (0.0f, 1.0f, (e - p.key * 1.6f) * 5); r *= t; g *= t; b *= t; a *= t; }
                if (! p.plain) { const float r2 = m[0] * r + m[1] * g + m[2] * b + m[3] * a, g2 = m[4] * r + m[5] * g + m[6] * b + m[7] * a, b2 = m[8] * r + m[9] * g + m[10] * b + m[11] * a; r = juce::jlimit (0.0f, a, r2); g = juce::jlimit (0.0f, a, g2); b = juce::jlimit (0.0f, a, b2); }
                auto put = [&] (int ch, float sv, float av) { d[ch] = (juce::uint8) (juce::jlimit (0.0f, 1.0f, mix<B> (d[ch] * n, sv, av, p.opacity)) * 255 + 0.5f); }; if (hole) { put (0, b, mb); put (1, g, mg); put (2, r, mr); } else { put (0, b, a); put (1, g, a); put (2, r, a); }
            }
        }
    });
}
void draw (Frame& to, const Frame& from, const Paint& p, Pool& pool)
{
    if (p.opacity <= 0.0005f || p.scale <= 1.0e-5f) return; const Frame *s = &from, *m = p.matte != nullptr && p.matte->w == from.w && p.matte->h == from.h ? p.matte : nullptr; float k = p.scale; std::vector<FramePtr> keep; std::vector<FramePtr> keep2; while (k < 0.55f && s->w > 2 && s->h > 2) { if (m) { keep2.push_back (m->half()); m = keep2.back().get(); } keep.push_back (s->half()); k *= (float) s->w / (float) keep.back()->w; s = keep.back().get(); }
    switch (p.blend) { case bAdd: drawAs<bAdd> (to, *s, m, p, k, pool); break; case bScreen: drawAs<bScreen> (to, *s, m, p, k, pool); break; case bMultiply: drawAs<bMultiply> (to, *s, m, p, k, pool); break; case bDifference: drawAs<bDifference> (to, *s, m, p, k, pool); break; case bLighten: drawAs<bLighten> (to, *s, m, p, k, pool); break; default: drawAs<bNormal> (to, *s, m, p, k, pool); }
}

// ---------------------------------------------------------------- the whole picture
std::shared_ptr<Renderer::Source> Renderer::open (const Clip& c)
{
    { const std::lock_guard<std::mutex> l (lock); auto& s = sources[c.id]; if (s && s->path == c.file) { s->used = count; return s; } s.reset(); }
    auto s = std::make_shared<Source>(); s->path = c.file; s->used = count; if (! File::isAbsolutePath (c.file) || ! File (c.file).existsAsFile()) s->error = "The file is not there any more"; else { s->reader = openVideo (File (c.file), s->error); if (c.matte.isNotEmpty()) { String e; s->matte = openVideo (File (c.matte), e); if (! s->matte) s->error = "Its second file is missing, so nothing shows through it: " + c.matte; } } const std::lock_guard<std::mutex> l (lock); return sources[c.id] = s;
}
String Renderer::problem (int id) const { const std::lock_guard<std::mutex> l (lock); const auto i = sources.find (id); return i == sources.end() || ! i->second ? hydra.problem (id) : i->second->error; }
FramePtr Renderer::code (const Project& p, const Clip& c, double beat, int w, int h, const Hearing& hear, const Live& live, const Frame* below)
{
    HydraIn in; in.seconds = c.in + p.secAt (beat) - p.secAt (c.start) + live.idle; in.beat = beat; in.bpm = p.bpm; for (int k = 0; k < 4; ++k) in.knob[(size_t) k] = c.at (pKnob1 + k, beat, &live.follow); in.loud = hear.band[0]; in.wave = &hear.wave; in.below = below; in.exact = live.exact; return hydra.picture (c.id, c.text, w, h, in);
}
FramePtr Renderer::text (const Clip& c, double beat, int w, int h, const Follow* fo)
{
    const float size = c.at (pTextSize, beat, fo) * (float) h, rim = c.at (pOutline, beat, fo); const int total = c.text.length(), seen = juce::roundToInt (juce::jlimit (0.0f, 1.0f, c.at (pReveal, beat, fo)) * (float) total); if (seen <= 0 || size < 1) return nullptr;
    String key; key << c.text << "|" << c.font << "|" << size << "|" << rim << "|" << seen << "|" << (int) c.bold << (int) c.italic << c.align << "|" << (int) c.colour << "|" << w << "x" << h; { const std::lock_guard<std::mutex> l (lock); auto& q = words[c.id]; if (q.key == key) return q.f; }
    juce::Image i (juce::Image::ARGB, w, h, true, juce::SoftwareImageType()); { juce::Graphics g (i); const auto font = juce::Font (juce::FontOptions (c.font.isEmpty() ? juce::Font::getDefaultSansSerifFontName() : c.font, size, (c.bold ? juce::Font::bold : 0) | (c.italic ? juce::Font::italic : 0)));
        // Set as a whole and then shown letter by letter, so that lines do not move while it types on.
        juce::GlyphArrangement a; a.addJustifiedText (font, c.text, 0, 0, (float) w * 0.94f, c.align == 0 ? juce::Justification::left : c.align == 2 ? juce::Justification::right : juce::Justification::horizontallyCentred); const auto box = a.getBoundingBox (0, -1, true); a.moveRangeOfGlyphs (0, -1, (float) w * 0.03f, ((float) h - box.getHeight()) / 2 - box.getY());
        const int show = juce::roundToInt ((float) a.getNumGlyphs() * (float) seen / (float) total); juce::Path path; for (int k = 0; k < show; ++k) { juce::Path q; a.getGlyph (k).createPath (q); path.addPath (q); }
        if (rim > 0.001f) { g.setColour (juce::Colours::black); g.strokePath (path, juce::PathStrokeType (rim * size * 0.25f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); } g.setColour (juce::Colour (c.colour)); g.fillPath (path); }
    auto f = fromImage (i); const std::lock_guard<std::mutex> l (lock); words[c.id] = { key, f }; return f;
}
FramePtr Renderer::source (const Project& p, const Clip& c, FramePtr& matte, double beat, int w, int h, const Hearing& hear, const Live& live)
{
    if (c.kind == kVideo) { const double t = p.source (c, beat); if (t < 0) return nullptr; const auto s = open (c); if (s->matte) matte = s->matte->at (t, h); return s->reader ? s->reader->at (t, h) : nullptr; }
    if (c.kind == kPicture) { { const std::lock_guard<std::mutex> l (lock); if (const auto i = pictures.find (c.file); i != pictures.end()) return i->second; } FramePtr f = File::isAbsolutePath (c.file) ? fromImage (juce::ImageFileFormat::loadFrom (File (c.file))) : nullptr; const std::lock_guard<std::mutex> l (lock); return pictures[c.file] = f; }
    if (c.kind == kCamera) return live.cameras ? phones->picture (c.file) : nullptr;
    if (c.kind == kText) return text (c, beat, w, h, &live.follow); if (c.kind == kColour) { auto f = std::make_shared<Frame> (w, h); const juce::uint8 q[4] = { (juce::uint8) c.colour, (juce::uint8) (c.colour >> 8), (juce::uint8) (c.colour >> 16), 255 }; for (size_t i = 0; i < f->px.size(); i += 4) std::memcpy (&f->px[i], q, 4); return f; }
    if (c.kind == kHydra) return Hydra::usesBelow (c.text) ? nullptr : code (p, c, beat, w, h, hear, live, nullptr);
    if (c.kind == kSynth)
    {
        SynthState s; if (c.source > 0) { const auto k = (size_t) c.source - 1; if (live.has[k]) s = live.synth[k]; else if (const auto* t = p.take ? p.take->find (c.source, beat) : nullptr) s = *t; else return nullptr; } else { s = synthOf (c, beat, &live.follow); s.warp += live.synthWarp; s.hue += live.synthHue; }
        s.warp += c.at (pPulseWarp, beat, &live.follow) * hear.band[(size_t) c.band] * 1.5f; auto f = std::make_shared<Frame> (w, h); drawSynth (*f, s, hear, *pool); return f;
    }
    return nullptr;
}
FramePtr Renderer::render (const Project& p, double beat, int w, int h, const Hearing& hear, const Live& live)
{
    ++count; auto out = std::make_shared<Frame> (w, h); if (live.ground) std::fill (out->px.begin(), out->px.end(), live.ground); for (size_t i = 3; i < out->px.size(); i += 4) out->px[i] = 255;
    struct Layer { const Clip* c; const Track* t; int n; FramePtr f, matte; }; std::vector<Layer> all; for (int i = (int) p.tracks.size(); --i >= 0;) { const auto& t = p.tracks[(size_t) i]; if (! p.shown (t) || t.opacityAt (beat, &live.follow) <= 0) continue; for (auto& c : t.clips) if (c.picture() && c.covers (beat)) all.push_back ({ &c, &t, i, nullptr, nullptr }); }
    pool->each ((int) all.size(), [&] (int i) { auto& l = all[(size_t) i]; l.f = source (p, *l.c, l.matte, beat, w, h, hear, live); });
    std::vector<Box> seen; for (auto& l : all)
    {
        if (! l.f && l.c->kind == kHydra && Hydra::usesBelow (l.c->text)) l.f = code (p, *l.c, beat, w, h, hear, live, out.get()); /* it wants what is below, which is ready now */ if (! l.f) continue; const auto& c = *l.c; const float pulse = hear.band[(size_t) c.band]; const bool canvas = c.kind == kText || c.kind == kSynth || c.kind == kColour || c.kind == kHydra; const float fx = (float) w / (float) l.f->w, fy = (float) h / (float) l.f->h; Paint q;
        q.scale = (canvas ? 1.0f : c.fill ? std::max (fx, fy) : std::min (fx, fy)) * c.at (pSize, beat, &live.follow) * (1 + c.at (pPulseSize, beat, &live.follow) * pulse); q.cx = (float) w * (0.5f + 0.5f * c.at (pX, beat, &live.follow)); q.cy = (float) h * (0.5f + 0.5f * c.at (pY, beat, &live.follow)); q.turn = c.at (pRotate, beat, &live.follow) * 0.0174532925f;
        q.opacity = c.at (pOpacity, beat, &live.follow) * c.fade (beat) * l.t->opacityAt (beat, &live.follow) * (l.n < 8 ? live.layer[(size_t) l.n] : 1.0f); q.blend = l.t->blend; q.key = c.has (pKey) ? c.at (pKey, beat, &live.follow) : 0; q.keyColour = c.key; q.matte = l.matte.get();
        { const float k = 1.0f / (float) h; seen.push_back ({ c.id, q.cx * k, q.cy * k, (float) l.f->w * q.scale * 0.5f * k, (float) l.f->h * q.scale * 0.5f * k, q.turn, canvas }); }
        colourMatrix (q, c.at (pHue, beat, &live.follow), c.at (pSat, beat, &live.follow), c.at (pLight, beat, &live.follow) + c.at (pPulseLight, beat, &live.follow) * pulse, c.at (pContrast, beat, &live.follow), c.at (pTint, beat, &live.follow), c.tint); colourMatrix (q, 0, 1, 0, 1, l.t->tintAt (beat, &live.follow), l.t->tint); draw (*out, *l.f, q, *pool);
    }
    { const std::lock_guard<std::mutex> l (lock); shown = std::move (seen); }
    if (live.fade > 0.001f || std::abs (live.hue) > 0.01f || std::abs (live.sat - 1) > 0.001f) { Paint q; colourMatrix (q, live.hue, live.sat, 0, 1, 0, 0); for (auto& m : q.m) m *= 1 - live.fade; q.plain = false; q.cx = (float) w / 2; q.cy = (float) h / 2; auto n = std::make_shared<Frame> (w, h); draw (*n, *out, q, *pool); for (size_t i = 3; i < n->px.size(); i += 4) n->px[i] = 255; out = n; }
    if (count % 64 == 0) hydra.forget ([&p] (int id) { const auto* c = p.find (id); return c && c->kind == kHydra; }); if (count % 64 == 0) { const std::lock_guard<std::mutex> l (lock); for (auto i = sources.begin(); i != sources.end();) if (! p.find (i->first) || (i->second && count - i->second->used > 600)) i = sources.erase (i); else ++i; for (auto i = words.begin(); i != words.end();) if (! p.find (i->first)) i = words.erase (i); else ++i; if (pictures.size() > 40) pictures.clear(); }
    return out;
}
void Renderer::prepare (const Project& p, double beat, int h) { for (auto& t : p.tracks) for (auto& c : t.clips) if (c.kind == kVideo && c.start > beat && c.start < beat + 4) { bool have = false; { const std::lock_guard<std::mutex> l (lock); const auto i = sources.find (c.id); have = i != sources.end() && i->second && i->second->path == c.file; } if (! have) { const auto s = open (c); if (s->reader) s->reader->at (p.source (c, c.start), h); return; } } }
} // namespace tv
