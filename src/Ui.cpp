#include "Ui.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace fp::ui {
namespace {

// Constructing an sf::Text shapes the string with HarfBuzz. The interface
// redraws many labels every frame, so cache shaped text objects and only mutate
// their transform and colors when drawing. This keeps the UI responsive.
struct CachedText {
    std::unique_ptr<sf::Text> text;
    std::uint64_t lastUsed{0};
};

struct TextCache {
    std::unordered_map<std::string, CachedText> entries;
    std::uint64_t generation{1};
};

TextCache& textCache() {
    static thread_local TextCache cache;
    return cache;
}

sf::Text& cachedText(const sf::Font& font,
                     const std::string& text,
                     unsigned int size,
                     std::uint32_t style) {
    TextCache& cache = textCache();

    std::string key;
    key.reserve(text.size() + 24);
    key += std::to_string(reinterpret_cast<std::uintptr_t>(&font));
    key.push_back('|');
    key += std::to_string(size);
    key.push_back('|');
    key += std::to_string(style);
    key.push_back('|');
    key += text;

    auto found = cache.entries.find(key);
    if (found != cache.entries.end()) {
        found->second.lastUsed = cache.generation;
        return *found->second.text;
    }

    // Dynamic strings such as the cursor coordinate readout would otherwise
    // grow the cache forever. Once it grows, discard only entries that have not
    // been used for two frames, preserving all stationary labels.
    if (cache.entries.size() > 1200) {
        for (auto it = cache.entries.begin(); it != cache.entries.end();) {
            if (it->second.lastUsed + 2 < cache.generation) {
                it = cache.entries.erase(it);
            } else {
                ++it;
            }
        }
    }

    auto created = std::make_unique<sf::Text>(font, utf8(text), size);
    created->setStyle(style);
    CachedText value{std::move(created), cache.generation};
    auto inserted = cache.entries.emplace(std::move(key), std::move(value));
    return *inserted.first->second.text;
}

std::vector<std::string> splitUtf8(const std::string& text) {
    std::vector<std::string> result;
    result.reserve(text.size());
    for (std::size_t i = 0; i < text.size();) {
        const auto lead = static_cast<unsigned char>(text[i]);
        std::size_t length = 1;
        if ((lead & 0xE0) == 0xC0) {
            length = 2;
        } else if ((lead & 0xF0) == 0xE0) {
            length = 3;
        } else if ((lead & 0xF8) == 0xF0) {
            length = 4;
        }
        length = std::min(length, text.size() - i);
        result.push_back(text.substr(i, length));
        i += length;
    }
    return result;
}

void appendQuad(sf::VertexArray& array,
                sf::Vector2f from,
                sf::Vector2f to,
                float thickness,
                sf::Color color) {
    sf::Vector2f delta = to - from;
    const float length = std::sqrt(delta.x * delta.x + delta.y * delta.y);
    if (length < 0.0001f) {
        return;
    }
    const sf::Vector2f normal{-delta.y / length * thickness * 0.5f,
                              delta.x / length * thickness * 0.5f};
    const sf::Vector2f a = from + normal;
    const sf::Vector2f b = from - normal;
    const sf::Vector2f c = to + normal;
    const sf::Vector2f d = to - normal;

    array.append(sf::Vertex{a, color, {}});
    array.append(sf::Vertex{b, color, {}});
    array.append(sf::Vertex{c, color, {}});
    array.append(sf::Vertex{b, color, {}});
    array.append(sf::Vertex{d, color, {}});
    array.append(sf::Vertex{c, color, {}});
}

} // namespace

void beginTextFrame() {
    ++textCache().generation;
}

sf::String utf8(const std::string& text) {
    return sf::String::fromUtf8(text.begin(), text.end());
}

sf::Text makeText(const sf::Font& font,
                  const std::string& text,
                  unsigned int size,
                  sf::Color color,
                  std::uint32_t style) {
    sf::Text result = cachedText(font, text, size, style);
    result.setFillColor(color);
    return result;
}

sf::FloatRect textBounds(const sf::Font& font,
                         const std::string& text,
                         unsigned int size,
                         std::uint32_t style) {
    sf::Text& drawable = cachedText(font, text, size, style);
    drawable.setOutlineThickness(0.0f);
    return drawable.getLocalBounds();
}

float textWidth(const sf::Font& font,
                const std::string& text,
                unsigned int size,
                std::uint32_t style) {
    return textBounds(font, text, size, style).size.x;
}

void drawText(sf::RenderTarget& target,
              const sf::Font& font,
              const std::string& text,
              unsigned int size,
              sf::Vector2f position,
              sf::Color color,
              HAlign horizontal,
              VAlign vertical,
              std::uint32_t style,
              float outlineThickness,
              sf::Color outlineColor) {
    if (text.empty()) {
        return;
    }

    sf::Text& drawable = cachedText(font, text, size, style);
    drawable.setOutlineThickness(0.0f);
    const sf::FloatRect bounds = drawable.getLocalBounds();
    drawable.setFillColor(color);
    drawable.setOutlineThickness(outlineThickness);
    drawable.setOutlineColor(outlineThickness > 0.0f ? outlineColor
                                                     : sf::Color::Transparent);
    float x = position.x - bounds.position.x;
    float y = position.y - bounds.position.y;

    if (horizontal == HAlign::Center) {
        x -= bounds.size.x * 0.5f;
    } else if (horizontal == HAlign::Right) {
        x -= bounds.size.x;
    }

    if (vertical == VAlign::Middle) {
        y -= bounds.size.y * 0.5f;
    } else if (vertical == VAlign::Bottom) {
        y -= bounds.size.y;
    }

    drawable.setPosition({x, y});
    target.draw(drawable);
}

sf::ConvexShape roundedRectShape(const sf::FloatRect& rect, float radius, int cornerSegments) {
    const float w = std::max(0.0f, rect.size.x);
    const float h = std::max(0.0f, rect.size.y);
    const float r = std::clamp(radius, 0.0f, std::min(w, h) * 0.5f);
    cornerSegments = std::max(1, cornerSegments);

    std::vector<sf::Vector2f> points;
    points.reserve(static_cast<std::size_t>(4 * (cornerSegments + 1)));

    if (r <= 0.1f) {
        points.push_back({rect.position.x, rect.position.y});
        points.push_back({rect.position.x + w, rect.position.y});
        points.push_back({rect.position.x + w, rect.position.y + h});
        points.push_back({rect.position.x, rect.position.y + h});
    } else {
        struct Corner {
            sf::Vector2f center;
            float startDegrees;
        };
        const std::array<Corner, 4> corners{{
            {{rect.position.x + r, rect.position.y + r}, 180.0f},
            {{rect.position.x + w - r, rect.position.y + r}, 270.0f},
            {{rect.position.x + w - r, rect.position.y + h - r}, 0.0f},
            {{rect.position.x + r, rect.position.y + h - r}, 90.0f},
        }};

        constexpr float pi = 3.14159265358979323846f;
        for (const auto& corner : corners) {
            for (int step = 0; step <= cornerSegments; ++step) {
                const float t = static_cast<float>(step) /
                                static_cast<float>(cornerSegments);
                const float angle = (corner.startDegrees + 90.0f * t) * pi / 180.0f;
                points.push_back({corner.center.x + std::cos(angle) * r,
                                  corner.center.y + std::sin(angle) * r});
            }
        }
    }

    sf::ConvexShape shape(points.size());
    for (std::size_t i = 0; i < points.size(); ++i) {
        shape.setPoint(i, points[i]);
    }
    return shape;
}

void drawRoundedRect(sf::RenderTarget& target,
                     const sf::FloatRect& rect,
                     float radius,
                     sf::Color fill,
                     sf::Color border,
                     float borderThickness) {
    if (rect.size.x <= 0.0f || rect.size.y <= 0.0f) {
        return;
    }

    if (borderThickness > 0.0f && border.a > 0) {
        sf::ConvexShape outer = roundedRectShape(rect, radius);
        outer.setFillColor(border);
        target.draw(outer);

        const sf::FloatRect innerRect = inset(rect, borderThickness);
        const float innerRadius = std::max(0.0f, radius - borderThickness);
        if (innerRect.size.x > 0.0f && innerRect.size.y > 0.0f) {
            sf::ConvexShape inner = roundedRectShape(innerRect, innerRadius);
            inner.setFillColor(fill);
            target.draw(inner);
        }
    } else {
        sf::ConvexShape shape = roundedRectShape(rect, radius);
        shape.setFillColor(fill);
        target.draw(shape);
    }
}

void drawShadow(sf::RenderTarget& target,
                const sf::FloatRect& rect,
                float radius,
                sf::Color shadowColor,
                sf::Vector2f offset) {
    if (shadowColor.a == 0) {
        return;
    }
    constexpr int layers = 4;
    for (int i = layers; i >= 1; --i) {
        const float spread = static_cast<float>(i) * 1.6f;
        const sf::FloatRect layerRect{
            {rect.position.x - spread + offset.x, rect.position.y - spread + offset.y},
            {rect.size.x + spread * 2.0f, rect.size.y + spread * 2.0f}};
        sf::Color color = shadowColor;
        color.a = static_cast<std::uint8_t>(
            std::max(1, static_cast<int>(shadowColor.a) / (i + 2)));
        sf::ConvexShape shape = roundedRectShape(layerRect, radius + spread);
        shape.setFillColor(color);
        target.draw(shape);
    }
}

void drawCircle(sf::RenderTarget& target,
                sf::Vector2f center,
                float radius,
                sf::Color fill,
                sf::Color outline,
                float outlineThickness) {
    sf::CircleShape circle(radius, 32);
    circle.setOrigin({radius, radius});
    circle.setPosition(center);
    circle.setFillColor(fill);
    if (outlineThickness > 0.0f) {
        circle.setOutlineThickness(outlineThickness);
        circle.setOutlineColor(outline);
    }
    target.draw(circle);
}

void drawDashedLine(sf::RenderTarget& target,
                    sf::Vector2f from,
                    sf::Vector2f to,
                    sf::Color color,
                    float thickness,
                    float dashLength,
                    float gapLength) {
    dashLength = std::max(0.5f, dashLength);
    gapLength = std::max(0.5f, gapLength);
    const sf::Vector2f delta = to - from;
    const float length = std::sqrt(delta.x * delta.x + delta.y * delta.y);
    if (length < 0.001f) {
        return;
    }

    const sf::Vector2f direction = delta / length;
    sf::VertexArray array(sf::PrimitiveType::Triangles);
    for (float position = 0.0f; position < length; position += dashLength + gapLength) {
        const float dashEnd = std::min(position + dashLength, length);
        appendQuad(array, from + direction * position, from + direction * dashEnd,
                   thickness, color);
    }
    target.draw(array);
}

void drawPolyline(sf::RenderTarget& target,
                  const std::vector<sf::Vector2f>& points,
                  sf::Color color,
                  float thickness) {
    if (points.size() < 2) {
        return;
    }
    sf::VertexArray array(sf::PrimitiveType::Triangles);
    for (std::size_t i = 1; i < points.size(); ++i) {
        appendQuad(array, points[i - 1], points[i], thickness, color);
    }
    target.draw(array);
}

bool contains(const sf::FloatRect& rect, sf::Vector2f point) {
    return point.x >= rect.position.x && point.y >= rect.position.y &&
           point.x <= rect.position.x + rect.size.x &&
           point.y <= rect.position.y + rect.size.y;
}

sf::FloatRect inset(const sf::FloatRect& rect, float amount) {
    return {{rect.position.x + amount, rect.position.y + amount},
            {std::max(0.0f, rect.size.x - amount * 2.0f),
             std::max(0.0f, rect.size.y - amount * 2.0f)}};
}

sf::FloatRect moved(const sf::FloatRect& rect, sf::Vector2f offset) {
    return {{rect.position.x + offset.x, rect.position.y + offset.y}, rect.size};
}

sf::Vector2f centerOf(const sf::FloatRect& rect) {
    return {rect.position.x + rect.size.x * 0.5f,
            rect.position.y + rect.size.y * 0.5f};
}

float clamp01(float value) {
    return std::clamp(value, 0.0f, 1.0f);
}

std::string ellipsize(const sf::Font& font,
                      const std::string& text,
                      unsigned int size,
                      float maxWidth,
                      std::uint32_t style) {
    if (maxWidth <= 0.0f || text.empty()) {
        return {};
    }
    if (textWidth(font, text, size, style) <= maxWidth) {
        return text;
    }

    const std::vector<std::string> characters = splitUtf8(text);
    std::string result;
    for (const std::string& character : characters) {
        const std::string candidate = result + character + "…";
        if (textWidth(font, candidate, size, style) > maxWidth) {
            break;
        }
        result += character;
    }
    return result + "…";
}

std::string tailWithEllipsis(const sf::Font& font,
                             const std::string& text,
                             unsigned int size,
                             float maxWidth,
                             std::uint32_t style) {
    if (maxWidth <= 0.0f || text.empty()) {
        return {};
    }
    if (textWidth(font, text, size, style) <= maxWidth) {
        return text;
    }

    const std::vector<std::string> characters = splitUtf8(text);
    std::string result;
    for (auto it = characters.rbegin(); it != characters.rend(); ++it) {
        const std::string candidate = "…" + *it + result;
        if (textWidth(font, candidate, size, style) > maxWidth) {
            break;
        }
        result = *it + result;
    }
    return "…" + result;
}

} // namespace fp::ui
