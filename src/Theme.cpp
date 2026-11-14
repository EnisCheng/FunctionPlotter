#include "Theme.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace fp {
namespace {

Theme makeLightBase() {
    Theme t;
    t.dark = false;
    t.bgTop = sf::Color(0xEA, 0xF4, 0xFF);
    t.bgBottom = sf::Color(0xFA, 0xFD, 0xFF);
    t.card = sf::Color(0xFF, 0xFF, 0xFF);
    t.cardBorder = sf::Color(0xDC, 0xEA, 0xFA);
    t.bar = sf::Color(0xFF, 0xFF, 0xFF);
    t.barBorder = sf::Color(0xDE, 0xEB, 0xFA);
    t.text = sf::Color(0x10, 0x24, 0x3E);
    t.subtext = sf::Color(0x64, 0x80, 0xA2);
    t.muted = sf::Color(0x98, 0xAF, 0xCA);
    t.accent = sf::Color(0x2F, 0x6B, 0xFF);
    t.accentHover = sf::Color(0x1E, 0x57, 0xE8);
    t.accentSoft = sf::Color(0xE8, 0xF1, 0xFF);
    t.inputBg = sf::Color(0xF7, 0xFB, 0xFF);
    t.inputBorder = sf::Color(0xD6, 0xE5, 0xF9);
    t.inputFocusBorder = sf::Color(0x2F, 0x6B, 0xFF);
    t.toggleOff = sf::Color(0xD8, 0xE6, 0xF6);
    t.gridMajor = sf::Color(0xD6, 0xE5, 0xF5);
    t.gridMinor = sf::Color(0xE9, 0xF2, 0xFC);
    t.axis = sf::Color(0x9F, 0xBA, 0xD6);
    t.axisStrong = sf::Color(0x62, 0x86, 0xAE);
    t.tickText = sf::Color(0x5D, 0x7D, 0xA2);
    t.tickHalo = sf::Color(0xF7, 0xFB, 0xFF);
    t.crosshair = sf::Color(0x2F, 0x6B, 0xFF, 80);
    t.shadow = sf::Color(0x25, 0x4A, 0x78, 38);
    t.hover = sf::Color(0xEF, 0xF6, 0xFF);
    t.danger = sf::Color(0xE2, 0x45, 0x4E);
    t.success = sf::Color(0x0E, 0x9F, 0x6E);
    t.emptyHint = sf::Color(0x9A, 0xB4, 0xD0);
    t.tooltipBg = sf::Color(0x10, 0x24, 0x3E, 244);
    t.tooltipText = sf::Color(0xF7, 0xFB, 0xFF);
    t.divider = sf::Color(0xE6, 0xEF, 0xFA);
    t.overlay = sf::Color(0x0B, 0x1A, 0x2D, 55);
    t.white = sf::Color(0xFF, 0xFF, 0xFF);
    return t;
}

Theme makeDarkBase() {
    Theme t;
    t.dark = true;
    t.bgTop = sf::Color(0x07, 0x11, 0x1F);
    t.bgBottom = sf::Color(0x0E, 0x1B, 0x2D);
    t.card = sf::Color(0x14, 0x22, 0x3A);
    t.cardBorder = sf::Color(0x24, 0x3B, 0x59);
    t.bar = sf::Color(0x0F, 0x1B, 0x2E);
    t.barBorder = sf::Color(0x1D, 0x31, 0x4C);
    t.text = sf::Color(0xE9, 0xF2, 0xFF);
    t.subtext = sf::Color(0x8C, 0xA9, 0xC9);
    t.muted = sf::Color(0x5F, 0x7D, 0xA0);
    t.accent = sf::Color(0x63, 0xA4, 0xFF);
    t.accentHover = sf::Color(0x83, 0xB9, 0xFF);
    t.accentSoft = sf::Color(0x1A, 0x33, 0x55);
    t.inputBg = sf::Color(0x0B, 0x17, 0x28);
    t.inputBorder = sf::Color(0x26, 0x3D, 0x5D);
    t.inputFocusBorder = sf::Color(0x63, 0xA4, 0xFF);
    t.toggleOff = sf::Color(0x2A, 0x40, 0x5D);
    t.gridMajor = sf::Color(0x1A, 0x33, 0x50);
    t.gridMinor = sf::Color(0x12, 0x25, 0x3C);
    t.axis = sf::Color(0x45, 0x69, 0x8E);
    t.axisStrong = sf::Color(0x73, 0x9A, 0xC0);
    t.tickText = sf::Color(0x88, 0xA8, 0xCA);
    t.tickHalo = sf::Color(0x0B, 0x17, 0x27);
    t.crosshair = sf::Color(0x63, 0xA4, 0xFF, 90);
    t.shadow = sf::Color(0x00, 0x00, 0x00, 85);
    t.hover = sf::Color(0x1A, 0x2C, 0x46);
    t.danger = sf::Color(0xFF, 0x6B, 0x6B);
    t.success = sf::Color(0x3D, 0xDC, 0x97);
    t.emptyHint = sf::Color(0x58, 0x75, 0x96);
    t.tooltipBg = sf::Color(0xEA, 0xF3, 0xFF, 246);
    t.tooltipText = sf::Color(0x0B, 0x17, 0x27);
    t.divider = sf::Color(0x22, 0x36, 0x51);
    t.overlay = sf::Color(0x00, 0x00, 0x00, 70);
    t.white = sf::Color(0xFF, 0xFF, 0xFF);
    return t;
}

float luminance(sf::Color color) {
    return (0.2126f * static_cast<float>(color.r) +
            0.7152f * static_cast<float>(color.g) +
            0.0722f * static_cast<float>(color.b)) /
           255.0f;
}

sf::Color readableAccent(sf::Color accent, bool dark) {
    accent.a = 255;
    const float lum = luminance(accent);
    if (dark) {
        if (lum < 0.30f) {
            return mix(accent, sf::Color::White, 0.32f);
        }
        return accent;
    }
    if (lum > 0.72f) {
        return mix(accent, sf::Color(0x10, 0x24, 0x3E), 0.36f);
    }
    if (lum < 0.12f) {
        return mix(accent, sf::Color::White, 0.16f);
    }
    return accent;
}

} // namespace

Theme themeFor(bool darkMode, sf::Color accentColor) {
    Theme t = darkMode ? makeDarkBase() : makeLightBase();
    const sf::Color accent = readableAccent(accentColor, darkMode);
    const sf::Color dark = sf::Color(0x07, 0x11, 0x1F);

    t.accent = accent;
    t.accentHover = darkMode ? mix(accent, sf::Color::White, 0.16f)
                             : mix(accent, sf::Color::Black, 0.16f);
    t.accentSoft = darkMode ? mix(t.card, accent, 0.24f)
                            : mix(sf::Color::White, accent, 0.14f);

    t.bgTop = mix(t.bgTop, accent, darkMode ? 0.10f : 0.075f);
    t.bgBottom = mix(t.bgBottom, accent, darkMode ? 0.06f : 0.02f);
    t.card = mix(t.card, accent, darkMode ? 0.05f : 0.012f);
    t.bar = mix(t.bar, accent, darkMode ? 0.06f : 0.012f);
    t.cardBorder = mix(t.cardBorder, accent, darkMode ? 0.28f : 0.17f);
    t.barBorder = mix(t.barBorder, accent, darkMode ? 0.20f : 0.13f);
    t.inputBg = mix(t.inputBg, accent, darkMode ? 0.05f : 0.018f);
    t.inputBorder = mix(t.inputBorder, accent, darkMode ? 0.26f : 0.17f);
    t.inputFocusBorder = accent;
    t.toggleOff = mix(t.toggleOff, accent, darkMode ? 0.22f : 0.14f);
    t.gridMajor = mix(t.gridMajor, accent, darkMode ? 0.28f : 0.16f);
    t.gridMinor = mix(t.gridMinor, accent, darkMode ? 0.17f : 0.08f);
    t.axis = mix(t.axis, accent, darkMode ? 0.30f : 0.24f);
    t.axisStrong = mix(t.axisStrong, accent, 0.26f);
    t.tickText = mix(t.tickText, accent, darkMode ? 0.20f : 0.14f);
    t.tickHalo = mix(t.tickHalo, accent, darkMode ? 0.025f : 0.015f);
    t.crosshair = withAlpha(accent, darkMode ? 120 : 95);
    t.hover = mix(t.hover, accent, darkMode ? 0.16f : 0.09f);
    t.emptyHint = mix(t.emptyHint, accent, 0.10f);
    t.divider = mix(t.divider, accent, 0.08f);
    t.shadow = darkMode ? withAlpha(sf::Color::Black, 90)
                        : withAlpha(mix(dark, accent, 0.24f), 42);
    return t;
}

sf::Color withAlpha(sf::Color color, int alpha) {
    color.a = static_cast<std::uint8_t>(std::clamp(alpha, 0, 255));
    return color;
}

sf::Color mix(sf::Color a, sf::Color b, float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    const auto blend = [t](std::uint8_t lhs, std::uint8_t rhs) {
        return static_cast<std::uint8_t>(static_cast<float>(lhs) +
                                         (static_cast<float>(rhs) - static_cast<float>(lhs)) * t);
    };
    return sf::Color(blend(a.r, b.r), blend(a.g, b.g), blend(a.b, b.b), blend(a.a, b.a));
}

} // namespace fp
