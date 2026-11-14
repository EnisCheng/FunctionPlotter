#pragma once

#include <SFML/Graphics/Color.hpp>

namespace fp {

struct Theme {
    bool dark{false};

    sf::Color bgTop;
    sf::Color bgBottom;
    sf::Color card;
    sf::Color cardBorder;
    sf::Color bar;
    sf::Color barBorder;
    sf::Color text;
    sf::Color subtext;
    sf::Color muted;
    sf::Color accent;
    sf::Color accentHover;
    sf::Color accentSoft;
    sf::Color inputBg;
    sf::Color inputBorder;
    sf::Color inputFocusBorder;
    sf::Color toggleOff;
    sf::Color gridMajor;
    sf::Color gridMinor;
    sf::Color axis;
    sf::Color axisStrong;
    sf::Color tickText;
    sf::Color tickHalo;
    sf::Color crosshair;
    sf::Color shadow;
    sf::Color hover;
    sf::Color danger;
    sf::Color success;
    sf::Color emptyHint;
    sf::Color tooltipBg;
    sf::Color tooltipText;
    sf::Color divider;
    sf::Color overlay;
    sf::Color white;
};

[[nodiscard]] Theme themeFor(bool darkMode, sf::Color accentColor);

[[nodiscard]] sf::Color withAlpha(sf::Color color, int alpha);
[[nodiscard]] sf::Color mix(sf::Color a, sf::Color b, float t);

} // namespace fp
