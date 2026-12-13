// 音の通り道: 入力 → RUST → TAPE → SWAY → HAZE → 出力
// (JUCE を使わないので、単体でテストできます)
#pragma once
#include "Effects.h"
#include "../Params.h"

namespace myr
{

class Engine
{
public:
    void prepare (double sampleRate)
    {
        sr = static_cast<float> (sampleRate);
        rust.prepare (sr); tape.prepare (sr); sway.prepare (sr); haze.prepare (sr); crumble.reset();
        for (auto& s : smooth) s.setTime (0.015f, sr);
        snapToParams();
    }

    void setParams (const Params& newParams)
    {
        params = newParams;
        for (int i = 0; i < kNumParams; ++i) smooth[i].target = params.*(kParams[i].field);
        haze.time.target = params.time;
    }

    void snapToParams()
    {
        for (int i = 0; i < kNumParams; ++i) smooth[i].snap (params.*(kParams[i].field));
        haze.time.snap (params.time);
    }

    // 音をすぐ止める(余韻も消す)
    void reset() { rust.reset(); tape.reset(); sway.reset(); haze.reset(); crumble.reset(); }

    float getInputPeak() const  { return inPeak; }
    float getOutputPeak() const { return outPeak; }

    // inL/inR と outL/outR は同じ場所でもかまいません
    void process (const float* inL, const float* inR, float* outL, float* outR, int count)
    {
        inPeak = outPeak = 0.0f;
        const bool vibe = params.swayMode > 0.5f;
        const int source = static_cast<int> (params.inSource + 0.5f);

        for (int n = 0; n < count; ++n)
        {
            float v[kNumParams];
            for (int i = 0; i < kNumParams; ++i) v[i] = smooth[i].next();

            float l = inL[n], r = inR != nullptr ? inR[n] : inL[n];
            if (source == 0) r = l;
            else if (source == 1) l = r;
            if (! std::isfinite (l)) l = 0.0f;
            if (! std::isfinite (r)) r = 0.0f;

            const float inGain = std::pow (10.0f, v[p_input] / 20.0f);
            l *= inGain; r *= inGain;
            inPeak = std::max (inPeak, std::max (std::fabs (l), std::fabs (r)));

            // RUST
            {
                float wl = l, wr = r;
                rust.process (wl, wr, v[p_drive], v[p_tone], v[p_level], sr);
                l = lerp (l, wl, v[p_rustOn]);
                r = lerp (r, wr, v[p_rustOn]);
            }

            const float fade = v[p_fade];

            // TAPE(FADE を上げると、TAPE が OFF でも傷みが混ざる)
            {
                const float on = v[p_tapeOn];
                const float amount = std::max (on, clampf (fade * 100.0f, 0.0f, 1.0f));   // 中途半端に原音と重ねない
                float wl = l, wr = r;
                tape.process (wl, wr,
                              clampf (v[p_wobble] * on + fade * 0.55f, 0.0f, 1.0f),
                              clampf (v[p_rot] * on + fade * 0.6f, 0.0f, 1.0f),
                              clampf (v[p_muffle] * on + fade * 0.25f, 0.0f, 1.0f),
                              v[p_hiss] * on, sr);
                l = lerp (l, wl, amount);
                r = lerp (r, wr, amount);
            }

            crumble.process (l, r, fade * fade * 0.8f, sr);

            // SWAY
            {
                float wl = l, wr = r;
                sway.process (wl, wr, vibe, v[p_rate], v[p_depth], v[p_swayMix], sr);
                l = lerp (l, wl, v[p_swayOn]);
                r = lerp (r, wr, v[p_swayOn]);
            }

            // HAZE(OFF にしても余韻は残る)
            haze.process (l, r, v[p_hazeOn], v[p_repeat], v[p_space], v[p_hazeMix], sr);

            const float outGain = std::pow (10.0f, v[p_output] / 20.0f);
            l = ceiling (l * outGain);
            r = ceiling (r * outGain);
            outPeak = std::max (outPeak, std::max (std::fabs (l), std::fabs (r)));
            outL[n] = l;
            if (outR != nullptr) outR[n] = r;
        }
    }

private:
    // 0.9 までは素通し。それより大きい音だけをなめらかに抑える(必ず 1 未満)
    static float ceiling (float x)
    {
        const float a = std::fabs (x);
        if (a <= 0.9f) return x;
        const float y = 0.9f + 0.099f * std::tanh ((a - 0.9f) / 0.099f);
        return x < 0.0f ? -y : y;
    }

    float sr = 44100.0f, inPeak = 0.0f, outPeak = 0.0f;
    Params params;
    Smooth smooth[kNumParams];
    Rust rust;
    Tape tape;
    Sway sway;
    Haze haze;
    Crumble crumble;
};

} // namespace myr
