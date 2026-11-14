#pragma once

#include <SFML/Graphics.hpp>

#include "Expression.hpp"
#include "Theme.hpp"

#include <string>
#include <vector>

namespace fp {

struct Camera {
    sf::Vector2f origin{640.0f, 350.0f};
    float scale{88.0f};
    sf::FloatRect canvas{{0.0f, 0.0f}, {1280.0f, 700.0f}};

    [[nodiscard]] sf::Vector2f toScreen(double worldX, double worldY) const;
    [[nodiscard]] sf::Vector2<double> toWorld(sf::Vector2f screen) const;
    void zoomAt(sf::Vector2f screenPoint, float factor);
    void reset();
};

struct PlotItem {
    Expression expression;
    bool equation{false};
    std::string label;
    sf::Color color{0x2F, 0x6B, 0xFF};
    float lineWidth{2.4f};
    float reveal{1.0f};
    float animationTime{-1.0f};
    float animationDuration{0.0f};
};

struct SnapResult {
    bool valid{false};
    sf::Vector2f screen{};
    sf::Vector2<double> world{};
    sf::Color color{};
};

struct Tick {
    double value{0.0};
    float position{0.0f};
    std::string label;
};

struct AxisInfo {
    double majorStep{1.0};
    double minorStep{0.2};
    bool showXAxis{true};
    bool showYAxis{true};
    float xAxisY{0.0f};
    float yAxisX{0.0f};
    std::vector<Tick> xTicks;
    std::vector<Tick> yTicks;
};

struct GraphOptions {
    bool showGrid{true};
    bool showTickLabels{true};
    bool showCrosshair{false};
    sf::Vector2f mousePosition{};
    bool mouseInside{false};
};

class GraphRenderer {
public:
    void draw(sf::RenderTarget& target,
              const Camera& camera,
              const std::vector<PlotItem>& plots,
              const Theme& theme,
              const GraphOptions& options,
              const sf::Font& font) const;

    [[nodiscard]] AxisInfo axisInfo(const Camera& camera) const;
    [[nodiscard]] SnapResult findSnapPoint(const Camera& camera,
                                           const std::vector<PlotItem>& plots,
                                           sf::Vector2f mousePosition,
                                           float snapRadius) const;

private:
    void drawBackground(sf::RenderTarget& target, const Theme& theme) const;
    void drawGrid(sf::RenderTarget& target,
                  const Camera& camera,
                  const AxisInfo& axes,
                  const Theme& theme) const;
    void drawAxes(sf::RenderTarget& target,
                  const Camera& camera,
                  const AxisInfo& axes,
                  const Theme& theme) const;
    void drawTickLabels(sf::RenderTarget& target,
                        const Camera& camera,
                        const AxisInfo& axes,
                        const Theme& theme,
                        const sf::Font& font,
                        bool showNumbers) const;
    void drawCrosshair(sf::RenderTarget& target,
                       const Camera& camera,
                       const Theme& theme,
                       const GraphOptions& options) const;
    void drawFunction(sf::RenderTarget& target,
                      const Camera& camera,
                      const PlotItem& plot) const;
    void drawImplicit(sf::RenderTarget& target,
                      const Camera& camera,
                      const PlotItem& plot) const;
};

[[nodiscard]] std::string formatTickValue(double value, double step);
[[nodiscard]] std::string formatCoordinate(double value, float pixelsPerUnit);

} // namespace fp
