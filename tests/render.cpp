// 音の部分の自動テスト(JUCE なし)。引数にフォルダーを渡すと、試聴用の WAV も書き出します
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "../Source/dsp/Engine.h"
#include "../Source/Presets.h"

using namespace myr;

static int failures = 0;
static void check (bool ok, const std::string& what)
{
    if (! ok) { ++failures; std::printf ("FAIL: %s\n", what.c_str()); }
}

// ギター風の弦の音(計算で作る)
static std::vector<float> guitar (double sr, double seconds)
{
    std::vector<float> out (static_cast<size_t> (sr * seconds), 0.0f);
    const float notes[] = { 164.81f, 246.94f, 329.63f, 415.30f, 493.88f, 329.63f, 220.0f, 277.18f };
    Random rng;
    const size_t step = static_cast<size_t> (sr * 0.35);
    for (size_t k = 0; k * step < out.size() * 2 / 3; ++k)
    {
        const size_t period = static_cast<size_t> (sr / notes[k % 8]);
        std::vector<float> s (period);
        for (auto& x : s) x = rng.nextBipolar() * 0.35f;
        size_t p = 0;
        for (size_t i = k * step; i < out.size() && i < k * step + static_cast<size_t> (sr * 1.4); ++i)
        {
            out[i] += s[p];
            const size_t q = (p + 1) % period;
            s[p] = (s[p] + s[q]) * 0.4985f;
            p = q;
        }
    }
    return out;
}

struct Stereo { std::vector<float> l, r; };

static Stereo run (const Params& p, const std::vector<float>& in, double sr)
{
    Engine e;
    e.setParams (p);
    e.prepare (sr);
    Stereo o { std::vector<float> (in.size()), std::vector<float> (in.size()) };
    for (size_t at = 0; at < in.size(); at += 256)
    {
        const int n = static_cast<int> (std::min<size_t> (256, in.size() - at));
        e.process (in.data() + at, in.data() + at, o.l.data() + at, o.r.data() + at, n);
    }
    return o;
}

static float peak (const std::vector<float>& v, size_t from = 0)
{
    float m = 0; for (size_t i = from; i < v.size(); ++i) m = std::max (m, std::fabs (v[i])); return m;
}
static float rms (const std::vector<float>& v)
{
    double s = 0; for (float x : v) s += double (x) * x; return float (std::sqrt (s / double (v.size())));
}
static bool finite (const Stereo& s)
{
    for (float x : s.l) if (! std::isfinite (x)) return false;
    for (float x : s.r) if (! std::isfinite (x)) return false;
    return true;
}
static float difference (const Stereo& o, const std::vector<float>& in)
{
    std::vector<float> d (in.size());
    for (size_t i = 0; i < in.size(); ++i) d[i] = o.l[i] - in[i];
    return rms (d);
}
static Params allOff() { Params p; p.rustOn = p.tapeOn = p.swayOn = p.hazeOn = 0; p.fade = 0; return p; }
static Params fromPreset (int i)
{
    Params p;
    for (int k = 0; k < kNumPresetParams; ++k) p.*(kParams[k].field) = kPresets[i].values[k];
    return p;
}

static void writeWav (const std::string& path, const Stereo& s, int sr)
{
    FILE* f = std::fopen (path.c_str(), "wb");
    if (f == nullptr) return;
    const std::uint32_t bytes = static_cast<std::uint32_t> (s.l.size() * 4);
    auto u32 = [f] (std::uint32_t v) { std::fwrite (&v, 4, 1, f); };
    auto u16 = [f] (std::uint16_t v) { std::fwrite (&v, 2, 1, f); };
    std::fwrite ("RIFF", 1, 4, f); u32 (36 + bytes); std::fwrite ("WAVEfmt ", 1, 8, f);
    u32 (16); u16 (1); u16 (2); u32 (std::uint32_t (sr)); u32 (std::uint32_t (sr * 4)); u16 (4); u16 (16);
    std::fwrite ("data", 1, 4, f); u32 (bytes);
    for (size_t i = 0; i < s.l.size(); ++i)
    {
        u16 (std::uint16_t (std::int16_t (clampf (s.l[i], -1, 1) * 32767)));
        u16 (std::uint16_t (std::int16_t (clampf (s.r[i], -1, 1) * 32767)));
    }
    std::fclose (f);
}

int main (int argc, char** argv)
{
    const double sr = 48000.0;
    const auto in = guitar (sr, 6.0);

    // 全部 OFF なら、そのまま通る
    {
        const auto o = run (allOff(), in, sr);
        float worst = 0;
        for (size_t i = 0; i < in.size(); ++i) worst = std::max (worst, std::fabs (o.l[i] - in[i]));
        check (worst < 1.0e-6f, "all off should pass the guitar through unchanged");
        std::printf ("bypass max error  %g\n", worst);
    }

    // それぞれの効果が、実際に音を変える
    {
        float Params::* switches[] = { &Params::rustOn, &Params::tapeOn, &Params::swayOn, &Params::hazeOn };
        const char* names[] = { "RUST", "TAPE", "SWAY", "HAZE" };
        for (int i = 0; i < 4; ++i)
        {
            auto p = allOff(); p.*switches[i] = 1;
            const auto o = run (p, in, sr);
            const float d = difference (o, in);
            std::printf ("%s  change %.4f  level %.4f (dry %.4f)\n", names[i], d, rms (o.l), rms (in));
            check (finite (o) && d > 0.003f && peak (o.l) < 1.0f, std::string (names[i]) + " changes the sound and stays in range");
        }
        auto p = allOff(); p.fade = 1;
        check (difference (run (p, in, sr), in) > 0.01f, "FADE works with every section off");
        p = allOff(); p.swayOn = 1; p.swayMode = 1; p.swayMix = 1;
        check (difference (run (p, in, sr), in) > 0.01f, "VIBE mode changes the sound");
    }

    // 無音を入れたとき: HISS が 0 なら無音のまま
    {
        const std::vector<float> silence (static_cast<size_t> (sr * 2), 0.0f);
        Params p; p.rustOn = 1; p.drive = 1; p.hiss = 0; p.fade = 1;
        const auto o = run (p, silence, sr);
        check (peak (o.l) < 1.0e-4f && peak (o.r) < 1.0e-4f, "silence stays silent when HISS is 0");
        p.hiss = 1;
        check (peak (run (p, silence, sr).l) > 0.001f, "HISS makes noise");
        p.tapeOn = 0; p.fade = 0;
        check (peak (run (p, silence, sr).l) < 1.0e-4f, "no hiss while TAPE is off");
    }

    // 全部最大でも壊れない(いろいろなサンプリングレート)
    for (double rate : { 22050.0, 44100.0, 48000.0, 96000.0, 192000.0 })
    {
        Params p;
        for (int k = 0; k < kNumParams; ++k) p.*(kParams[k].field) = kParams[k].max;
        std::vector<float> loud = guitar (rate, 3.0);
        for (auto& x : loud) x *= 4.0f;
        for (float mode : { 0.0f, 1.0f })
        {
            p.swayMode = mode; p.inSource = 2;
            const auto o = run (p, loud, rate);
            check (finite (o) && peak (o.l) < 1.0f && peak (o.r) < 1.0f, "extreme settings at " + std::to_string (int (rate)));
        }
        for (int k = 0; k < kNumParams; ++k) p.*(kParams[k].field) = kParams[k].min;
        check (finite (run (p, loud, rate)), "minimum settings at " + std::to_string (int (rate)));
    }

    // HAZE を弾いた後に切っても、余韻は残ってから消える
    {
        Engine e; Params p = allOff(); p.hazeOn = 1;
        e.setParams (p); e.prepare (sr);
        std::vector<float> l = in, r = in;
        l.resize (static_cast<size_t> (sr)); r.resize (l.size());
        e.process (l.data(), r.data(), l.data(), r.data(), int (l.size()));
        p.hazeOn = 0; e.setParams (p);
        std::vector<float> z (static_cast<size_t> (sr), 0.0f), a = z, b = z;
        e.process (z.data(), z.data(), a.data(), b.data(), int (z.size()));
        check (rms (a) > 0.002f, "HAZE tail keeps ringing after switching off");
        for (int i = 0; i < 40; ++i) e.process (z.data(), z.data(), a.data(), b.data(), int (z.size()));
        check (peak (a) < 1.0e-3f, "HAZE tail eventually dies away");
        e.reset();
        e.process (z.data(), z.data(), a.data(), b.data(), int (z.size()));
        check (peak (a) == 0.0f, "reset() clears every tail");
    }

    // スイッチの切り替えで、プチッと鳴らない
    {
        std::vector<float> sine (static_cast<size_t> (sr), 0.0f);
        for (size_t i = 0; i < sine.size(); ++i) sine[i] = 0.3f * std::sin (kTwoPi * 220.0f * float (i) / float (sr));
        Engine e; Params p = allOff(); e.setParams (p); e.prepare (sr);
        std::vector<float> o (sine.size()), o2 (sine.size());
        int block = 0;
        for (size_t at = 0; at < sine.size(); at += 480, ++block)
        {
            p.swayOn = float ((block / 7) % 2); p.tapeOn = float ((block / 11) % 2); e.setParams (p);
            e.process (sine.data() + at, sine.data() + at, o.data() + at, o2.data() + at, 480);
        }
        float jump = 0; for (size_t i = 1; i < o.size(); ++i) jump = std::max (jump, std::fabs (o[i] - o[i - 1]));
        std::printf ("largest step while switching %.4f (plain sine %.4f)\n", jump, 0.3f * kTwoPi * 220.0f / float (sr));
        check (jump < 0.04f, "no click when switching sections");
    }

    // 入力の選び方
    {
        Params p = allOff();
        std::vector<float> l (100, 0.25f), r (100, -0.5f), ol (100), orr (100);
        for (int source = 0; source < 3; ++source)
        {
            p.inSource = float (source);
            Engine e; e.setParams (p); e.prepare (sr);
            e.process (l.data(), r.data(), ol.data(), orr.data(), 100);
            const float wantL = source == 1 ? -0.5f : 0.25f, wantR = source == 0 ? 0.25f : -0.5f;
            check (std::fabs (ol[50] - wantL) < 1e-5f && std::fabs (orr[50] - wantR) < 1e-5f, "IN SOURCE routing");
        }
    }

    // プリセット
    float quietest = 10, loudest = 0;
    for (int i = 0; i < kNumPresets; ++i)
    {
        const auto p = fromPreset (i);
        for (int k = 0; k < kNumPresetParams; ++k)
            check (kPresets[i].values[k] >= kParams[k].min && kPresets[i].values[k] <= kParams[k].max,
                   std::string (kPresets[i].name) + " value out of range: " + kParams[k].id);
        const auto o = run (p, in, sr);
        const float ratio = rms (o.l) / rms (in);
        std::printf ("  %-14s level x%.2f  peak %.2f\n", kPresets[i].name, ratio, peak (o.l));
        quietest = std::min (quietest, ratio); loudest = std::max (loudest, ratio);
        check (finite (o) && peak (o.l) < 1.0f && ratio > 0.4f && ratio < 2.2f, std::string (kPresets[i].name) + " level");
        if (argc > 1 && (i % kPresetsPerCategory) == 0)
            writeWav (std::string (argv[1]) + "/" + kCategoryNames[i / kPresetsPerCategory] + ".wav", o, int (sr));
    }
    std::printf ("preset level range x%.2f .. x%.2f\n", quietest, loudest);

    std::printf (failures == 0 ? "ALL SOUND TESTS PASSED\n" : "%d FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
