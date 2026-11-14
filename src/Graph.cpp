#include "Graph.hpp"

#include "Ui.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <iomanip>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

namespace fp {
namespace {

constexpr float kInitialScale = 88.0f;
constexpr float kMinScale = 0.001f;
constexpr float kMaxScale = 200000.0f;

double niceStep(double raw) {
    if (!std::isfinite(raw) || raw <= 0.0) {
        return 1.0;
    }
    const double exponent = std::floor(std::log10(raw));
    const double fraction = raw / std::pow(10.0, exponent);
    double nice = 10.0;
    if (fraction <= 1.0) {
        nice = 1.0;
    } else if (fraction <= 2.0) {
        nice = 2.0;
    } else if (fraction <= 5.0) {
        nice = 5.0;
    }
    return nice * std::pow(10.0, exponent);
}

std::string trimZeros(std::string text) {
    if (text.find('.') != std::string::npos && text.find('e') == std::string::npos &&
        text.find('E') == std::string::npos) {
        while (!text.empty() && text.back() == '0') {
            text.pop_back();
        }
        if (!text.empty() && text.back() == '.') {
            text.pop_back();
        }
    }
    if (text == "-0" || text.empty()) {
        return "0";
    }
    return text;
}

bool finitePoint(sf::Vector2f point) {
    return std::isfinite(point.x) && std::isfinite(point.y);
}

class PlotGeometry {
public:
    PlotGeometry(sf::FloatRect clip, float width, sf::Color color)
        : clip_(clip), coreWidth_(std::max(0.8f, width)), coreColor_(color) {
        haloColor_ = color;
        haloColor_.a = 24;
        haloWidth_ = coreWidth_ + 4.0f;
    }

    void addSegment(sf::Vector2f from, sf::Vector2f to) {
        if (!finitePoint(from) || !finitePoint(to)) {
            return;
        }
        from.x = std::clamp(from.x, -1000000.0f, 1000000.0f);
        from.y = std::clamp(from.y, -1000000.0f, 1000000.0f);
        to.x = std::clamp(to.x, -1000000.0f, 1000000.0f);
        to.y = std::clamp(to.y, -1000000.0f, 1000000.0f);

        if (!clipSegment(from, to)) {
            return;
        }
        appendQuad(halo_, from, to, haloWidth_, haloColor_);
        appendQuad(core_, from, to, coreWidth_, coreColor_);
    }

    void addJoint(sf::Vector2f point) {
        if (!finitePoint(point) || !containsExpanded(point, coreWidth_)) {
            return;
        }
        appendDisc(core_, point, coreWidth_ * 0.5f, coreColor_, 8);
    }

    void draw(sf::RenderTarget& target) const {
        if (halo_.getVertexCount() > 0) {
            target.draw(halo_);
        }
        if (core_.getVertexCount() > 0) {
            target.draw(core_);
        }
    }

private:
    bool clipSegment(sf::Vector2f& from, sf::Vector2f& to) const {
        const sf::FloatRect rect{
            {clip_.position.x - 2.0f, clip_.position.y - 2.0f},
            {clip_.size.x + 4.0f, clip_.size.y + 4.0f}};
        double t0 = 0.0;
        double t1 = 1.0;
        const double dx = static_cast<double>(to.x) - from.x;
        const double dy = static_cast<double>(to.y) - from.y;

        auto clipTest = [&t0, &t1](double p, double q) {
            if (std::abs(p) < 1e-12) {
                return q >= 0.0;
            }
            const double r = q / p;
            if (p < 0.0) {
                if (r > t1) {
                    return false;
                }
                if (r > t0) {
                    t0 = r;
                }
            } else {
                if (r < t0) {
                    return false;
                }
                if (r < t1) {
                    t1 = r;
                }
            }
            return true;
        };

        if (!clipTest(-dx, from.x - rect.position.x) ||
            !clipTest(dx, rect.position.x + rect.size.x - from.x) ||
            !clipTest(-dy, from.y - rect.position.y) ||
            !clipTest(dy, rect.position.y + rect.size.y - from.y)) {
            return false;
        }

        const sf::Vector2f original = from;
        from = {static_cast<float>(original.x + dx * t0),
                static_cast<float>(original.y + dy * t0)};
        to = {static_cast<float>(original.x + dx * t1),
              static_cast<float>(original.y + dy * t1)};
        return t1 > t0;
    }

    bool containsExpanded(sf::Vector2f point, float margin) const {
        return point.x >= clip_.position.x - margin &&
               point.y >= clip_.position.y - margin &&
               point.x <= clip_.position.x + clip_.size.x + margin &&
               point.y <= clip_.position.y + clip_.size.y + margin;
    }

    static void appendQuad(sf::VertexArray& array,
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

    static void appendDisc(sf::VertexArray& array,
                           sf::Vector2f center,
                           float radius,
                           sf::Color color,
                           int segments) {
        if (radius <= 0.01f) {
            return;
        }
        for (int i = 0; i < segments; ++i) {
            const float a0 = static_cast<float>(i) / segments * 6.2831853f;
            const float a1 = static_cast<float>(i + 1) / segments * 6.2831853f;
            array.append(sf::Vertex{center, color, {}});
            array.append(sf::Vertex{
                {center.x + std::cos(a0) * radius, center.y + std::sin(a0) * radius},
                color, {}});
            array.append(sf::Vertex{
                {center.x + std::cos(a1) * radius, center.y + std::sin(a1) * radius},
                color, {}});
        }
    }

    sf::FloatRect clip_;
    float coreWidth_{2.0f};
    float haloWidth_{6.0f};
    sf::Color coreColor_;
    sf::Color haloColor_;
    sf::VertexArray core_{sf::PrimitiveType::Triangles};
    sf::VertexArray halo_{sf::PrimitiveType::Triangles};
};

void drawArrowHead(sf::RenderTarget& target,
                   std::array<sf::Vector2f, 3> points,
                   sf::Color color) {
    sf::ConvexShape shape(3);
    for (std::size_t i = 0; i < points.size(); ++i) {
        shape.setPoint(i, points[i]);
    }
    shape.setFillColor(color);
    target.draw(shape);
}

void drawGridVLine(sf::RenderTarget& target,
                   const Camera& camera,
                   float x,
                   sf::Color color) {
    if (x < camera.canvas.position.x || x > camera.canvas.position.x + camera.canvas.size.x) {
        return;
    }
    sf::RectangleShape line({1.0f, camera.canvas.size.y});
    line.setPosition({std::floor(x), camera.canvas.position.y});
    line.setFillColor(color);
    target.draw(line);
}

void drawGridHLine(sf::RenderTarget& target,
                   const Camera& camera,
                   float y,
                   sf::Color color) {
    if (y < camera.canvas.position.y || y > camera.canvas.position.y + camera.canvas.size.y) {
        return;
    }
    sf::RectangleShape line({camera.canvas.size.x, 1.0f});
    line.setPosition({camera.canvas.position.x, std::floor(y)});
    line.setFillColor(color);
    target.draw(line);
}

int decimalsForStep(double step) {
    if (!std::isfinite(step) || step <= 0.0) {
        return 0;
    }
    const int value = -static_cast<int>(std::floor(std::log10(step) + 1e-9));
    return std::clamp(value, 0, 8);
}

} // namespace

sf::Vector2f Camera::toScreen(double worldX, double worldY) const {
    return {origin.x + static_cast<float>(worldX * scale),
            origin.y - static_cast<float>(worldY * scale)};
}

sf::Vector2<double> Camera::toWorld(sf::Vector2f screen) const {
    return {(static_cast<double>(screen.x) - origin.x) / scale,
            (static_cast<double>(origin.y) - screen.y) / scale};
}

void Camera::zoomAt(sf::Vector2f screenPoint, float factor) {
    if (!(std::isfinite(factor) && factor > 0.0f)) {
        return;
    }
    const float oldScale = scale;
    const float newScale = std::clamp(scale * factor, kMinScale, kMaxScale);
    if (std::abs(newScale - oldScale) < 1e-9f) {
        return;
    }
    const sf::Vector2f worldOffset = screenPoint - origin;
    origin = screenPoint - worldOffset * (newScale / oldScale);
    scale = newScale;
}

void Camera::reset() {
    origin = {canvas.position.x + canvas.size.x * 0.5f,
              canvas.position.y + canvas.size.y * 0.5f};
    scale = kInitialScale;
}

std::string formatTickValue(double value, double step) {
    if (!std::isfinite(value)) {
        return {};
    }
    const double epsilon = std::max(std::abs(step) * 1e-7, 1e-12);
    if (std::abs(value) < epsilon) {
        return "0";
    }

    const double magnitude = std::abs(value);
    std::ostringstream stream;
    if (magnitude >= 1e6 || magnitude < 1e-4) {
        stream << std::defaultfloat << std::setprecision(3) << value;
    } else {
        stream << std::fixed << std::setprecision(decimalsForStep(step)) << value;
    }
    return trimZeros(stream.str());
}

std::string formatCoordinate(double value, float pixelsPerUnit) {
    if (!std::isfinite(value)) {
        return "—";
    }
    if (std::abs(value) < 1e-10) {
        return "0";
    }
    const double magnitude = std::abs(value);
    if (magnitude >= 1e6 || magnitude < 1e-5) {
        std::ostringstream stream;
        stream << std::defaultfloat << std::setprecision(3) << value;
        return trimZeros(stream.str());
    }

    const int decimals = std::clamp(
        static_cast<int>(std::ceil(std::log10(std::max(pixelsPerUnit, 0.001f)))) + 1,
        1, 6);
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(decimals) << value;
    return trimZeros(stream.str());
}

AxisInfo GraphRenderer::axisInfo(const Camera& camera) const {
    AxisInfo info;
    const float scale = std::max(camera.scale, 0.000001f);

    const double targetSpacing = 82.0;
    const double major = niceStep(targetSpacing / static_cast<double>(scale));
    const double exponent = std::floor(std::log10(major));
    const double normalized = major / std::pow(10.0, exponent);
    const double minor = major / (normalized > 1.5 && normalized < 2.5 ? 4.0 : 5.0);

    info.majorStep = major;
    info.minorStep = minor;
    info.xAxisY = camera.origin.y;
    info.yAxisX = camera.origin.x;
    info.showXAxis = camera.origin.y >= camera.canvas.position.y &&
                     camera.origin.y <= camera.canvas.position.y + camera.canvas.size.y;
    info.showYAxis = camera.origin.x >= camera.canvas.position.x &&
                     camera.origin.x <= camera.canvas.position.x + camera.canvas.size.x;

    const double worldLeft = (camera.canvas.position.x - camera.origin.x) / scale;
    const double worldRight =
        (camera.canvas.position.x + camera.canvas.size.x - camera.origin.x) / scale;
    const double worldBottom =
        (camera.origin.y - (camera.canvas.position.y + camera.canvas.size.y)) / scale;
    const double worldTop = (camera.origin.y - camera.canvas.position.y) / scale;

    auto generate = [&](double minValue, double maxValue, bool horizontal,
                        std::vector<Tick>& ticks) {
        const double first = std::ceil((minValue - major * 1e-9) / major) * major;
        const int limit = 1000;
        for (int i = 0; i < limit; ++i) {
            const double value = first + major * static_cast<double>(i);
            if (value > maxValue + major * 1e-8) {
                break;
            }
            Tick tick;
            tick.value = std::abs(value) < major * 1e-8 ? 0.0 : value;
            tick.position = horizontal
                                ? static_cast<float>(camera.origin.x + tick.value * scale)
                                : static_cast<float>(camera.origin.y - tick.value * scale);
            tick.label = formatTickValue(tick.value, major);
            ticks.push_back(std::move(tick));
        }
    };

    generate(worldLeft, worldRight, true, info.xTicks);
    generate(worldBottom, worldTop, false, info.yTicks);
    return info;
}

void GraphRenderer::draw(sf::RenderTarget& target,
                         const Camera& camera,
                         const std::vector<PlotItem>& plots,
                         const Theme& theme,
                         const GraphOptions& options,
                         const sf::Font& font) const {
    drawBackground(target, theme);
    const AxisInfo axes = axisInfo(camera);

    if (options.showGrid) {
        drawGrid(target, camera, axes, theme);
    }
    drawAxes(target, camera, axes, theme);

    for (const PlotItem& plot : plots) {
        if (!plot.expression.valid()) {
            continue;
        }
        if (plot.equation) {
            drawImplicit(target, camera, plot);
        } else {
            drawFunction(target, camera, plot);
        }
    }

    if (options.showCrosshair) {
        drawCrosshair(target, camera, theme, options);
    }
    drawTickLabels(target, camera, axes, theme, font, options.showTickLabels);
}

void GraphRenderer::drawBackground(sf::RenderTarget& target, const Theme& theme) const {
    const sf::Vector2u size = target.getSize();
    sf::VertexArray background(sf::PrimitiveType::Triangles, 6);
    const sf::FloatRect area({0.0f, 0.0f},
                             {static_cast<float>(size.x), static_cast<float>(size.y)});

    const auto set = [&](std::size_t index, sf::Vector2f position, sf::Color color) {
        background[index] = sf::Vertex{position, color, {}};
    };
    set(0, {area.position.x, area.position.y}, theme.bgTop);
    set(1, {area.position.x + area.size.x, area.position.y}, theme.bgTop);
    set(2, {area.position.x + area.size.x, area.position.y + area.size.y}, theme.bgBottom);
    set(3, {area.position.x, area.position.y}, theme.bgTop);
    set(4, {area.position.x + area.size.x, area.position.y + area.size.y}, theme.bgBottom);
    set(5, {area.position.x, area.position.y + area.size.y}, theme.bgBottom);
    target.draw(background);
}

void GraphRenderer::drawGrid(sf::RenderTarget& target,
                             const Camera& camera,
                             const AxisInfo& axes,
                             const Theme& theme) const {
    const float minorPixels = static_cast<float>(axes.minorStep * camera.scale);
    if (minorPixels >= 3.5f) {
        const double worldLeft = (camera.canvas.position.x - camera.origin.x) / camera.scale;
        const double worldRight =
            (camera.canvas.position.x + camera.canvas.size.x - camera.origin.x) / camera.scale;
        const double worldBottom =
            (camera.origin.y - (camera.canvas.position.y + camera.canvas.size.y)) /
            camera.scale;
        const double worldTop = (camera.origin.y - camera.canvas.position.y) / camera.scale;

        const double minor = axes.minorStep;
        const double firstX = std::ceil(worldLeft / minor) * minor;
        for (int i = 0; i < 4000; ++i) {
            const double value = firstX + minor * i;
            if (value > worldRight) {
                break;
            }
            const float x = camera.origin.x + static_cast<float>(value * camera.scale);
            drawGridVLine(target, camera, x, theme.gridMinor);
        }

        const double firstY = std::ceil(worldBottom / minor) * minor;
        for (int i = 0; i < 4000; ++i) {
            const double value = firstY + minor * i;
            if (value > worldTop) {
                break;
            }
            const float y = camera.origin.y - static_cast<float>(value * camera.scale);
            drawGridHLine(target, camera, y, theme.gridMinor);
        }
    }

    for (const Tick& tick : axes.xTicks) {
        drawGridVLine(target, camera, tick.position, theme.gridMajor);
    }
    for (const Tick& tick : axes.yTicks) {
        drawGridHLine(target, camera, tick.position, theme.gridMajor);
    }
}

void GraphRenderer::drawAxes(sf::RenderTarget& target,
                             const Camera& camera,
                             const AxisInfo& axes,
                             const Theme& theme) const {
    const sf::FloatRect& area = camera.canvas;
    const float right = area.position.x + area.size.x;
    const float bottom = area.position.y + area.size.y;

    if (axes.showXAxis) {
        const float y = axes.xAxisY;
        ui::drawPolyline(target,
                         {{area.position.x, y}, {right - 3.0f, y}},
                         theme.axisStrong, 1.5f);
        drawArrowHead(target,
                      {{{right - 3.0f, y}, {right - 18.0f, y - 5.5f},
                        {right - 18.0f, y + 5.5f}}},
                      theme.axisStrong);

        for (const Tick& tick : axes.xTicks) {
            ui::drawPolyline(target,
                             {{tick.position, y - 3.5f}, {tick.position, y + 3.5f}},
                             theme.axisStrong, 1.2f);
        }
    }

    if (axes.showYAxis) {
        const float x = axes.yAxisX;
        ui::drawPolyline(target,
                         {{x, bottom}, {x, area.position.y + 3.0f}},
                         theme.axisStrong, 1.5f);
        drawArrowHead(target,
                      {{{x, area.position.y + 3.0f}, {x - 5.5f, area.position.y + 18.0f},
                        {x + 5.5f, area.position.y + 18.0f}}},
                      theme.axisStrong);

        for (const Tick& tick : axes.yTicks) {
            ui::drawPolyline(target,
                             {{x - 3.5f, tick.position}, {x + 3.5f, tick.position}},
                             theme.axisStrong, 1.2f);
        }
    }
}

void GraphRenderer::drawTickLabels(sf::RenderTarget& target,
                                   const Camera& camera,
                                   const AxisInfo& axes,
                                   const Theme& theme,
                                   const sf::Font& font,
                                   bool showNumbers) const {
    if (!theme.tickText.a) {
        return;
    }

    const sf::FloatRect& area = camera.canvas;
    const float right = area.position.x + area.size.x;
    const float bottom = area.position.y + area.size.y;
    const int tickSize = std::clamp(
        static_cast<int>(std::round(area.size.y / 54.0f)), 11, 16);
    const float outline = 2.2f;

    if (showNumbers && axes.showXAxis) {
        const bool below = axes.xAxisY <= bottom - 28.0f;
        const float labelY = below ? axes.xAxisY + 9.0f : axes.xAxisY - 8.0f;
        for (const Tick& tick : axes.xTicks) {
            if (tick.value == 0.0) {
                continue;
            }
            if (tick.position < area.position.x + 8.0f || tick.position > right - 56.0f) {
                continue;
            }
            if (axes.showYAxis && std::abs(tick.position - axes.yAxisX) < 28.0f) {
                continue;
            }
            ui::drawText(target, font, tick.label, tickSize, {tick.position, labelY},
                         theme.tickText, ui::HAlign::Center,
                         below ? ui::VAlign::Top : ui::VAlign::Bottom,
                         sf::Text::Regular, outline, theme.tickHalo);
        }
    }

    if (showNumbers && axes.showYAxis) {
        const bool leftSide = axes.yAxisX >= area.position.x + 66.0f;
        const float labelX = leftSide ? axes.yAxisX - 9.0f : axes.yAxisX + 9.0f;
        for (const Tick& tick : axes.yTicks) {
            if (tick.value == 0.0) {
                continue;
            }
            if (tick.position < area.position.y + 52.0f || tick.position > bottom - 8.0f) {
                continue;
            }
            if (axes.showXAxis && std::abs(tick.position - axes.xAxisY) < 20.0f) {
                continue;
            }
            ui::drawText(target, font, tick.label, tickSize,
                         {labelX, tick.position}, theme.tickText,
                         leftSide ? ui::HAlign::Right : ui::HAlign::Left,
                         ui::VAlign::Middle, sf::Text::Regular, outline,
                         theme.tickHalo);
        }
    }

    if (showNumbers && axes.showXAxis && axes.showYAxis) {
        ui::drawText(target, font, "0", tickSize,
                     {axes.yAxisX + 8.0f, axes.xAxisY + 7.0f},
                     theme.tickText, ui::HAlign::Left, ui::VAlign::Top,
                     sf::Text::Regular, outline, theme.tickHalo);
    }

    const auto combinedStyle =
        static_cast<sf::Text::Style>(sf::Text::Bold | sf::Text::Italic);
    if (axes.showXAxis) {
        const bool above = axes.xAxisY > area.position.y + 42.0f;
        ui::drawText(target, font, "x", tickSize + 4,
                     {right - 10.0f, above ? axes.xAxisY - 12.0f : axes.xAxisY + 14.0f},
                     theme.accent, ui::HAlign::Right,
                     above ? ui::VAlign::Bottom : ui::VAlign::Top,
                     combinedStyle, 2.0f, theme.tickHalo);
    }
    if (axes.showYAxis) {
        const bool rightSide = axes.yAxisX < right - 34.0f;
        ui::drawText(target, font, "y", tickSize + 4,
                     {rightSide ? axes.yAxisX + 13.0f : axes.yAxisX - 13.0f,
                      area.position.y + 9.0f},
                     theme.accent,
                     rightSide ? ui::HAlign::Left : ui::HAlign::Right,
                     ui::VAlign::Top, combinedStyle, 2.0f, theme.tickHalo);
    }
}

void GraphRenderer::drawCrosshair(sf::RenderTarget& target,
                                  const Camera& camera,
                                  const Theme& theme,
                                  const GraphOptions& options) const {
    if (!options.mouseInside) {
        return;
    }
    const sf::FloatRect& area = camera.canvas;
    const sf::Vector2f mouse = options.mousePosition;
    if (!ui::contains(area, mouse)) {
        return;
    }

    ui::drawDashedLine(target, {mouse.x, area.position.y},
                       {mouse.x, area.position.y + area.size.y},
                       theme.crosshair, 1.0f, 4.0f, 5.0f);
    ui::drawDashedLine(target, {area.position.x, mouse.y},
                       {area.position.x + area.size.x, mouse.y},
                       theme.crosshair, 1.0f, 4.0f, 5.0f);
    ui::drawCircle(target, mouse, 3.0f, sf::Color::Transparent, theme.crosshair, 1.2f);
}

SnapResult GraphRenderer::findSnapPoint(const Camera& camera,
                                        const std::vector<PlotItem>& plots,
                                        sf::Vector2f mousePosition,
                                        float snapRadius) const {
    SnapResult best;
    float bestDistance = snapRadius;

    const sf::FloatRect& canvas = camera.canvas;
    const sf::Vector2f canvasEnd{canvas.position.x + canvas.size.x,
                                 canvas.position.y + canvas.size.y};

    const auto consider = [&](sf::Vector2f point, const PlotItem& plot) {
        if (!ui::contains(canvas, point)) {
            return;
        }
        const float distance = std::hypot(point.x - mousePosition.x,
                                          point.y - mousePosition.y);
        if (distance > bestDistance) {
            return;
        }
        bestDistance = distance;
        best.valid = true;
        best.screen = point;
        best.world = camera.toWorld(point);
        best.color = plot.color;
    };

    for (const PlotItem& plot : plots) {
        if (!plot.expression.valid() || plot.reveal <= 0.0001f) {
            continue;
        }
        const float revealRight =
            canvas.position.x + canvas.size.x * std::clamp(plot.reveal, 0.0f, 1.0f);

        if (!plot.equation) {
            for (float screenX = canvas.position.x; screenX <= canvasEnd.x; screenX += 2.0f) {
                if (screenX > revealRight) {
                    break;
                }
                const double worldX =
                    (static_cast<double>(screenX) - camera.origin.x) / camera.scale;
                const double worldY = plot.expression.evaluate(worldX);
                if (!std::isfinite(worldY)) {
                    continue;
                }
                const sf::Vector2f point = camera.toScreen(worldX, worldY);
                if (point.y < canvas.position.y - snapRadius ||
                    point.y > canvasEnd.y + snapRadius) {
                    continue;
                }
                consider(point, plot);
            }
            continue;
        }

        const float margin = std::max(snapRadius * 2.0f, 26.0f);
        const float left = std::max(canvas.position.x, mousePosition.x - margin);
        const float right = std::min(std::min(canvasEnd.x, revealRight),
                                     mousePosition.x + margin);
        const float top = std::max(canvas.position.y, mousePosition.y - margin);
        const float bottom = std::min(canvasEnd.y, mousePosition.y + margin);
        if (right - left < 2.0f || bottom - top < 2.0f) {
            continue;
        }

        const float cell = 3.0f;
        const int columns =
            std::max(1, static_cast<int>(std::ceil((right - left) / cell)));
        const int rows = std::max(1, static_cast<int>(std::ceil((bottom - top) / cell)));
        const float stepX = (right - left) / static_cast<float>(columns);
        const float stepY = (bottom - top) / static_cast<float>(rows);

        std::vector<double> values(static_cast<std::size_t>(columns + 1) *
                                   static_cast<std::size_t>(rows + 1),
                                   std::numeric_limits<double>::quiet_NaN());
        std::vector<sf::Vector2f> positions(values.size());
        const auto index = [columns](int x, int y) {
            return static_cast<std::size_t>(y) * static_cast<std::size_t>(columns + 1) +
                   static_cast<std::size_t>(x);
        };

        for (int y = 0; y <= rows; ++y) {
            for (int x = 0; x <= columns; ++x) {
                const sf::Vector2f screen{left + static_cast<float>(x) * stepX,
                                          top + static_cast<float>(y) * stepY};
                const sf::Vector2<double> world = camera.toWorld(screen);
                positions[index(x, y)] = screen;
                values[index(x, y)] = plot.expression.evaluate(world.x, world.y);
            }
        }

        const auto interpolate = [](sf::Vector2f a, sf::Vector2f b, double va,
                                    double vb) {
            const double denominator = va - vb;
            double t = std::abs(denominator) > 1e-14 ? va / denominator : 0.5;
            t = std::clamp(t, 0.0, 1.0);
            return sf::Vector2f{
                static_cast<float>(a.x + (b.x - a.x) * t),
                static_cast<float>(a.y + (b.y - a.y) * t)};
        };

        const auto considerSegment = [&](sf::Vector2f a, sf::Vector2f b) {
            const sf::Vector2f ab = b - a;
            const float lengthSquared = ab.x * ab.x + ab.y * ab.y;
            float t = 0.0f;
            if (lengthSquared > 0.0001f) {
                t = std::clamp(((mousePosition.x - a.x) * ab.x +
                                (mousePosition.y - a.y) * ab.y) /
                                   lengthSquared,
                               0.0f, 1.0f);
            }
            consider(a + ab * t, plot);
        };

        for (int y = 0; y < rows; ++y) {
            for (int x = 0; x < columns; ++x) {
                const double v0 = values[index(x, y)];
                const double v1 = values[index(x + 1, y)];
                const double v2 = values[index(x + 1, y + 1)];
                const double v3 = values[index(x, y + 1)];
                if (!std::isfinite(v0) || !std::isfinite(v1) || !std::isfinite(v2) ||
                    !std::isfinite(v3)) {
                    continue;
                }
                int bits = 0;
                if (v0 >= 0.0) bits |= 1;
                if (v1 >= 0.0) bits |= 2;
                if (v2 >= 0.0) bits |= 4;
                if (v3 >= 0.0) bits |= 8;
                if (bits == 0 || bits == 15) {
                    continue;
                }

                const sf::Vector2f p0 = positions[index(x, y)];
                const sf::Vector2f p1 = positions[index(x + 1, y)];
                const sf::Vector2f p2 = positions[index(x + 1, y + 1)];
                const sf::Vector2f p3 = positions[index(x, y + 1)];
                const auto edge = [&](int edgeIndex) {
                    switch (edgeIndex) {
                    case 0:
                        return interpolate(p0, p1, v0, v1);
                    case 1:
                        return interpolate(p1, p2, v1, v2);
                    case 2:
                        return interpolate(p2, p3, v2, v3);
                    default:
                        return interpolate(p3, p0, v3, v0);
                    }
                };

                switch (bits) {
                case 1:
                    considerSegment(edge(3), edge(0));
                    break;
                case 2:
                    considerSegment(edge(0), edge(1));
                    break;
                case 3:
                    considerSegment(edge(3), edge(1));
                    break;
                case 4:
                    considerSegment(edge(1), edge(2));
                    break;
                case 5: {
                    const double center = (v0 + v1 + v2 + v3) * 0.25;
                    if (center >= 0.0) {
                        considerSegment(edge(0), edge(1));
                        considerSegment(edge(2), edge(3));
                    } else {
                        considerSegment(edge(3), edge(0));
                        considerSegment(edge(1), edge(2));
                    }
                    break;
                }
                case 6:
                    considerSegment(edge(0), edge(2));
                    break;
                case 7:
                    considerSegment(edge(3), edge(2));
                    break;
                case 8:
                    considerSegment(edge(2), edge(3));
                    break;
                case 9:
                    considerSegment(edge(0), edge(2));
                    break;
                case 10: {
                    const double center = (v0 + v1 + v2 + v3) * 0.25;
                    if (center >= 0.0) {
                        considerSegment(edge(3), edge(0));
                        considerSegment(edge(1), edge(2));
                    } else {
                        considerSegment(edge(0), edge(1));
                        considerSegment(edge(2), edge(3));
                    }
                    break;
                }
                case 11:
                    considerSegment(edge(1), edge(2));
                    break;
                case 12:
                    considerSegment(edge(1), edge(3));
                    break;
                case 13:
                    considerSegment(edge(0), edge(1));
                    break;
                case 14:
                    considerSegment(edge(3), edge(0));
                    break;
                default:
                    break;
                }
            }
        }
    }

    return best;
}

void GraphRenderer::drawFunction(sf::RenderTarget& target,
                                 const Camera& camera,
                                 const PlotItem& plot) const {
    const float reveal = std::clamp(plot.reveal, 0.0f, 1.0f);
    if (reveal <= 0.0001f) {
        return;
    }
    sf::FloatRect visibleArea = camera.canvas;
    visibleArea.size.x *= reveal;
    PlotGeometry geometry(visibleArea, plot.lineWidth, plot.color);

    const float left = camera.canvas.position.x;
    const float right = camera.canvas.position.x + camera.canvas.size.x;
    const float maxJump = std::max(camera.canvas.size.y * 3.0f, 1400.0f);

    bool hasPrevious = false;
    sf::Vector2f previous{};

    for (float screenX = left - 1.0f; screenX <= right + 1.0f; screenX += 1.0f) {
        const double worldX =
            (static_cast<double>(screenX) - camera.origin.x) / camera.scale;
        const double worldY = plot.expression.evaluate(worldX);
        if (!std::isfinite(worldY)) {
            hasPrevious = false;
            continue;
        }

        const double screenY =
            static_cast<double>(camera.origin.y) - worldY * camera.scale;
        if (!std::isfinite(screenY)) {
            hasPrevious = false;
            continue;
        }
        const sf::Vector2f point{
            screenX,
            static_cast<float>(std::clamp(screenY, -10000000.0, 10000000.0))};

        if (hasPrevious) {
            const float jumpX = std::abs(point.x - previous.x);
            const float jumpY = std::abs(point.y - previous.y);
            if (jumpX <= maxJump && jumpY <= maxJump) {
                geometry.addSegment(previous, point);
            }
        }
        previous = point;
        hasPrevious = true;
    }

    geometry.draw(target);
    if (reveal < 0.999f) {
        sf::Color edge = plot.color;
        edge.a = 46;
        ui::drawPolyline(target,
                         {{visibleArea.position.x + visibleArea.size.x,
                           camera.canvas.position.y},
                          {visibleArea.position.x + visibleArea.size.x,
                           camera.canvas.position.y + camera.canvas.size.y}},
                         edge, 1.4f);
    }
}

void GraphRenderer::drawImplicit(sf::RenderTarget& target,
                                 const Camera& camera,
                                 const PlotItem& plot) const {
    const float reveal = std::clamp(plot.reveal, 0.0f, 1.0f);
    if (reveal <= 0.0001f) {
        return;
    }
    sf::FloatRect area = camera.canvas;
    area.size.x *= reveal;
    if (area.size.x < 2.0f || area.size.y < 2.0f) {
        return;
    }

    const float desiredCell = std::clamp(
        std::sqrt(area.size.x * area.size.y / 90000.0f), 4.0f, 8.0f);
    const int columns = std::max(1, static_cast<int>(std::ceil(area.size.x / desiredCell)));
    const int rows = std::max(1, static_cast<int>(std::ceil(area.size.y / desiredCell)));
    const float stepX = area.size.x / static_cast<float>(columns);
    const float stepY = area.size.y / static_cast<float>(rows);

    std::vector<double> values(static_cast<std::size_t>(columns + 1) *
                                   static_cast<std::size_t>(rows + 1),
                               std::numeric_limits<double>::quiet_NaN());
    std::vector<sf::Vector2f> positions(static_cast<std::size_t>(columns + 1) *
                                        static_cast<std::size_t>(rows + 1));

    const auto index = [columns](int x, int y) {
        return static_cast<std::size_t>(y) * static_cast<std::size_t>(columns + 1) +
               static_cast<std::size_t>(x);
    };

    for (int y = 0; y <= rows; ++y) {
        const float screenY = area.position.y + static_cast<float>(y) * stepY;
        for (int x = 0; x <= columns; ++x) {
            const float screenX = area.position.x + static_cast<float>(x) * stepX;
            const sf::Vector2<double> world = camera.toWorld({screenX, screenY});
            positions[index(x, y)] = {screenX, screenY};
            values[index(x, y)] = plot.expression.evaluate(world.x, world.y);
        }
    }

    PlotGeometry geometry(area, plot.lineWidth, plot.color);

    const auto interpolate = [](sf::Vector2f a, sf::Vector2f b, double va, double vb) {
        const double denominator = va - vb;
        double t = 0.5;
        if (std::abs(denominator) > 1e-14) {
            t = va / denominator;
        }
        t = std::clamp(t, 0.0, 1.0);
        return sf::Vector2f{
            static_cast<float>(a.x + (b.x - a.x) * t),
            static_cast<float>(a.y + (b.y - a.y) * t)};
    };

    for (int y = 0; y < rows; ++y) {
        for (int x = 0; x < columns; ++x) {
            const double v0 = values[index(x, y)];
            const double v1 = values[index(x + 1, y)];
            const double v2 = values[index(x + 1, y + 1)];
            const double v3 = values[index(x, y + 1)];
            if (!std::isfinite(v0) || !std::isfinite(v1) || !std::isfinite(v2) ||
                !std::isfinite(v3)) {
                continue;
            }

            int bits = 0;
            if (v0 >= 0.0) bits |= 1;
            if (v1 >= 0.0) bits |= 2;
            if (v2 >= 0.0) bits |= 4;
            if (v3 >= 0.0) bits |= 8;
            if (bits == 0 || bits == 15) {
                continue;
            }

            const sf::Vector2f p0 = positions[index(x, y)];
            const sf::Vector2f p1 = positions[index(x + 1, y)];
            const sf::Vector2f p2 = positions[index(x + 1, y + 1)];
            const sf::Vector2f p3 = positions[index(x, y + 1)];

            const auto edge = [&](int edgeIndex) {
                switch (edgeIndex) {
                case 0:
                    return interpolate(p0, p1, v0, v1);
                case 1:
                    return interpolate(p1, p2, v1, v2);
                case 2:
                    return interpolate(p2, p3, v2, v3);
                default:
                    return interpolate(p3, p0, v3, v0);
                }
            };

            auto add = [&](int first, int second) {
                const sf::Vector2f a = edge(first);
                const sf::Vector2f b = edge(second);
                geometry.addSegment(a, b);
                geometry.addJoint(a);
                geometry.addJoint(b);
            };

            switch (bits) {
            case 1:
                add(3, 0);
                break;
            case 2:
                add(0, 1);
                break;
            case 3:
                add(3, 1);
                break;
            case 4:
                add(1, 2);
                break;
            case 5: {
                const double center = (v0 + v1 + v2 + v3) * 0.25;
                if (center >= 0.0) {
                    add(0, 1);
                    add(2, 3);
                } else {
                    add(3, 0);
                    add(1, 2);
                }
                break;
            }
            case 6:
                add(0, 2);
                break;
            case 7:
                add(3, 2);
                break;
            case 8:
                add(2, 3);
                break;
            case 9:
                add(0, 2);
                break;
            case 10: {
                const double center = (v0 + v1 + v2 + v3) * 0.25;
                if (center >= 0.0) {
                    add(3, 0);
                    add(1, 2);
                } else {
                    add(0, 1);
                    add(2, 3);
                }
                break;
            }
            case 11:
                add(1, 2);
                break;
            case 12:
                add(1, 3);
                break;
            case 13:
                add(0, 1);
                break;
            case 14:
                add(3, 0);
                break;
            default:
                break;
            }
        }
    }

    geometry.draw(target);
    if (reveal < 0.999f) {
        sf::Color edge = plot.color;
        edge.a = 46;
        ui::drawPolyline(target,
                         {{area.position.x + area.size.x, camera.canvas.position.y},
                          {area.position.x + area.size.x,
                           camera.canvas.position.y + camera.canvas.size.y}},
                         edge, 1.4f);
    }
}

} // namespace fp
