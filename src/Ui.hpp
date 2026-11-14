#pragma once

#include <SFML/Graphics.hpp>

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace fp::ui {

enum class HAlign {
    Left,
    Center,
    Right
};

enum class VAlign {
    Top,
    Middle,
    Bottom
};

void beginTextFrame();
[[nodiscard]] sf::String utf8(const std::string& text);
[[nodiscard]] sf::Text makeText(const sf::Font& font,
                                const std::string& text,
                                unsigned int size,
                                sf::Color color,
                                std::uint32_t style = sf::Text::Regular);
[[nodiscard]] sf::FloatRect textBounds(const sf::Font& font,
                                       const std::string& text,
                                       unsigned int size,
                                       std::uint32_t style = sf::Text::Regular);
[[nodiscard]] float textWidth(const sf::Font& font,
                              const std::string& text,
                              unsigned int size,
                              std::uint32_t style = sf::Text::Regular);

void drawText(sf::RenderTarget& target,
              const sf::Font& font,
              const std::string& text,
              unsigned int size,
              sf::Vector2f position,
              sf::Color color,
              HAlign horizontal = HAlign::Left,
              VAlign vertical = VAlign::Middle,
              std::uint32_t style = sf::Text::Regular,
              float outlineThickness = 0.0f,
              sf::Color outlineColor = sf::Color::Transparent);

[[nodiscard]] sf::ConvexShape roundedRectShape(const sf::FloatRect& rect,
                                               float radius,
                                               int cornerSegments = 8);
void drawRoundedRect(sf::RenderTarget& target,
                     const sf::FloatRect& rect,
                     float radius,
                     sf::Color fill,
                     sf::Color border = sf::Color::Transparent,
                     float borderThickness = 0.0f);
void drawShadow(sf::RenderTarget& target,
                const sf::FloatRect& rect,
                float radius,
                sf::Color shadowColor,
                sf::Vector2f offset = {0.0f, 5.0f});

void drawCircle(sf::RenderTarget& target,
                sf::Vector2f center,
                float radius,
                sf::Color fill,
                sf::Color outline = sf::Color::Transparent,
                float outlineThickness = 0.0f);
void drawDashedLine(sf::RenderTarget& target,
                    sf::Vector2f from,
                    sf::Vector2f to,
                    sf::Color color,
                    float thickness = 1.0f,
                    float dashLength = 5.0f,
                    float gapLength = 5.0f);
void drawPolyline(sf::RenderTarget& target,
                  const std::vector<sf::Vector2f>& points,
                  sf::Color color,
                  float thickness = 1.5f);

[[nodiscard]] bool contains(const sf::FloatRect& rect, sf::Vector2f point);
[[nodiscard]] sf::FloatRect inset(const sf::FloatRect& rect, float amount);
[[nodiscard]] sf::FloatRect moved(const sf::FloatRect& rect, sf::Vector2f offset);
[[nodiscard]] sf::Vector2f centerOf(const sf::FloatRect& rect);
[[nodiscard]] float clamp01(float value);

[[nodiscard]] std::string ellipsize(const sf::Font& font,
                                    const std::string& text,
                                    unsigned int size,
                                    float maxWidth,
                                    std::uint32_t style = sf::Text::Regular);
[[nodiscard]] std::string tailWithEllipsis(const sf::Font& font,
                                           const std::string& text,
                                           unsigned int size,
                                           float maxWidth,
                                           std::uint32_t style = sf::Text::Regular);

} // namespace fp::ui
