// 画面の色の一覧。色を変えたいときは、このファイルだけを直してください(0xRRGGBB)
#pragma once
#include <cstdint>

namespace myr::colour
{
// 空(上から下へ)
inline constexpr std::uint32_t sky[5]   = { 0x4a4670, 0x7a6084, 0xb07a86, 0xd69e8a, 0xe8c4a0 };
inline constexpr std::uint32_t sun      = 0xf4d6b0;
inline constexpr std::uint32_t sunPath  = 0xd69e8a;
inline constexpr std::uint32_t hillFar  = 0x6c5674;
inline constexpr std::uint32_t hillNear = 0x56486c;
inline constexpr std::uint32_t water    = 0x605878;
inline constexpr std::uint32_t wave     = 0x967684;
// スピーカーと看板
inline constexpr std::uint32_t cabFront = 0x806c60;
inline constexpr std::uint32_t cabSide  = 0x5a4c4c;
inline constexpr std::uint32_t cabTop   = 0xa08e7a;
inline constexpr std::uint32_t grill    = 0x38323e;
inline constexpr std::uint32_t cone     = 0x645a64;
inline constexpr std::uint32_t cable    = 0x342e3e;
inline constexpr std::uint32_t sign     = 0xbaa096;
inline constexpr std::uint32_t signInk  = 0x846a78;
inline constexpr std::uint32_t title    = 0xf4e6d4;
inline constexpr std::uint32_t mote     = 0xecd4bc;
// 本体とつまみ
inline constexpr std::uint32_t body     = 0xc4bcb0;
inline constexpr std::uint32_t panel    = 0xcec6ba;
inline constexpr std::uint32_t edge     = 0x787074;
inline constexpr std::uint32_t ink      = 0x342e3e;
inline constexpr std::uint32_t dim      = 0x625a68;
inline constexpr std::uint32_t knob     = 0x707a8c;
inline constexpr std::uint32_t knobLit  = 0x96a0b0;
inline constexpr std::uint32_t knobDark = 0x485062;
inline constexpr std::uint32_t pointer  = 0xf0e8dc;
inline constexpr std::uint32_t lcd      = 0x2c2436;
inline constexpr std::uint32_t lcdText  = 0xe8a88c;
inline constexpr std::uint32_t lampOn   = 0xe88064;
inline constexpr std::uint32_t lampOff  = 0x786e70;
inline constexpr std::uint32_t capOn    = 0xd6d2cc;
inline constexpr std::uint32_t capOff   = 0xaaa4a0;
inline constexpr std::uint32_t meterOff = 0xa8a098;
} // namespace myr::colour
