// 風景: 夕暮れの水たまりに傾いて立つ、古いスピーカー
#pragma once
#include <vector>
#include "Palette.h"
#include "Raster.h"
#include "dsp/Common.h"

namespace myr
{

class Scene
{
public:
    static constexpr int kWidth = 450, kHeight = 182, kHorizon = 112;

    Scene() : base (kWidth, kHeight) { drawBackground(); }

    // time: 秒, level: 出ている音の大きさ(0〜1), echo: こだまの量, fade: 傷み
    void draw (Raster& r, float time, float level, float echo, float fade) const
    {
        for (int i = 0; i < kWidth * kHeight; ++i) r.px[static_cast<size_t> (i)] = base.px[static_cast<size_t> (i)];

        // 波紋(こだまの量が多いほど、はっきり)
        const int rings = 1 + static_cast<int> (echo * 3.9f);
        for (int i = 0; i < rings; ++i)
        {
            const float t = wrap01 (time * 0.12f + static_cast<float> (i) / static_cast<float> (rings));
            const float radius = 44.0f + t * 110.0f + level * 14.0f;
            r.ellipse (196.0f, 156.0f, radius, radius * 0.17f, t < 0.7f ? colour::wave : colour::hillNear);
        }

        drawSpeaker (r, level);

        // ただよう粒
        Random rng;
        for (int i = 0; i < 70; ++i)
        {
            const float x = rng.next01() * kWidth, y = 20.0f + rng.next01() * 150.0f, s = rng.next01();
            r.set (static_cast<int> (wrap01 ((x + time * (1.5f + 4.0f * s)) / kWidth) * kWidth),
                   static_cast<int> (y + 3.0f * std::sin (time * 0.7f + s * 9.0f)), colour::mote);
        }

        // FADE: 画面の一部が横にずれる
        if (fade > 0.3f)
        {
            Random glitch;
            glitch.state = 0x9e3779b9u + static_cast<std::uint32_t> (time * 6.0f) * 2654435761u;
            for (int i = 0; i < static_cast<int> ((fade - 0.3f) * 10.0f); ++i)
            {
                const int y = static_cast<int> (glitch.next01() * (kHeight - 2));
                const int shift = 1 + static_cast<int> (glitch.next01() * 6.0f * fade);
                for (int x = kWidth - 1; x >= shift; --x)
                    r.px[static_cast<size_t> (y * kWidth + x)] = r.px[static_cast<size_t> (y * kWidth + x - shift)];
            }
        }
    }

private:
    void drawBackground()
    {
        Raster& r = base;
        const int bayer[2][2] = { { 0, 2 }, { 3, 1 } };
        for (int y = 0; y < kHorizon; ++y)
        {
            const float t = static_cast<float> (y) / kHorizon * 4.0f;
            const int i = std::min (static_cast<int> (t), 3);
            for (int x = 0; x < kWidth; ++x)
                r.set (x, y, t - i > (bayer[y % 2][x % 2] + 0.5f) / 4.0f ? colour::sky[i + 1] : colour::sky[i]);
        }
        Point sun[16];
        for (int i = 0; i < 16; ++i) sun[i] = { 335.0f + 17.0f * std::cos (i * 0.3927f), 79.0f + 17.0f * std::sin (i * 0.3927f) };
        r.poly (sun, 16, colour::sun);

        Random rng;
        auto ridge = [&r, &rng] (float y, float height, std::uint32_t c, int step)
        {
            std::vector<Point> p { { 0.0f, static_cast<float> (kHorizon) } };
            for (int x = 0; x <= kWidth + step; x += step) p.push_back ({ static_cast<float> (x), y - rng.next01() * height });
            p.push_back ({ static_cast<float> (kWidth), static_cast<float> (kHorizon) });
            r.poly (p.data(), static_cast<int> (p.size()), c);
        };
        ridge (104.0f, 22.0f, colour::hillFar, 45);
        ridge (111.0f, 12.0f, colour::hillNear, 30);
        r.rect (0, kHorizon, kWidth, kHeight - kHorizon, colour::water);
        for (int i = 0; i < 120; ++i)
        {
            const int y = kHorizon + 1 + static_cast<int> (rng.next01() * (kHeight - kHorizon - 2));
            const int x = static_cast<int> (rng.next01() * kWidth);
            const int len = 4 + static_cast<int> (rng.next01() * (4 + (y - kHorizon) / 3));
            r.rect (x, y, len, 1, rng.next01() < 0.7f ? colour::wave : colour::hillNear);
        }
        for (int y = kHorizon + 2; y < kHeight - 20; y += 4)
        {
            const int half = 18 - (y - kHorizon) / 5;
            r.rect (335 - half, y, half * 2, 1, colour::sunPath);
        }
        // 看板
        r.line (76, 60, 82, 150, colour::cable, 2);
        r.poly ({ { 55, 56 }, { 108, 51 }, { 110, 77 }, { 57, 83 } }, colour::sign);
        r.text (83, 63, "MOYARI", colour::signInk, 0);
    }

    static void drawSpeaker (Raster& r, float level)
    {
        r.poly ({ { 160, 72 }, { 226, 80 }, { 220, 160 }, { 154, 154 } }, colour::cabFront);
        r.poly ({ { 226, 80 }, { 248, 68 }, { 242, 146 }, { 220, 160 } }, colour::cabSide);
        r.poly ({ { 160, 72 }, { 184, 61 }, { 248, 68 }, { 226, 80 } }, colour::cabTop);
        r.poly ({ { 166, 80 }, { 219, 86 }, { 214, 152 }, { 161, 147 } }, colour::grill);
        const float push = std::min (1.0f, level * 2.0f) * 3.0f;
        r.octagon (190, 126, 23 + push * 0.5f, colour::cone);
        r.octagon (190, 126, 14 + push, colour::cabSide);
        r.octagon (190, 126, 6 + push * 0.7f, colour::cabTop);
        r.octagon (191, 93, 8, colour::cone);
        r.octagon (191, 93, 3, colour::grill);
        r.poly ({ { 150, 153 }, { 222, 159 }, { 248, 147 }, { 252, 155 }, { 222, 168 }, { 148, 162 } }, colour::water);
        const Point c[] = { { 240, 138 }, { 262, 150 }, { 276, 166 }, { 300, 160 }, { 322, 170 }, { 360, 164 }, { 392, 181 } };
        for (int i = 0; i + 1 < 7; ++i) r.line (c[i].x, c[i].y, c[i + 1].x, c[i + 1].y, colour::cable);
    }

    Raster base;
};

} // namespace myr
