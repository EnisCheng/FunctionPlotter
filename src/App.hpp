#pragma once

#include <SFML/Graphics.hpp>

#include "Expression.hpp"
#include "Graph.hpp"
#include "Theme.hpp"

#include <array>
#include <cstddef>
#include <string>
#include <vector>

namespace fp {

class App {
public:
    App();
    int run();

private:
    enum class ToastKind {
        Info,
        Success,
        Error
    };

    enum class DragTarget {
        None,
        LineWidth,
        AnimationDuration,
        ColorRed,
        ColorGreen,
        ColorBlue
    };

    enum class Language {
        Chinese,
        English
    };

    enum class ZoomMode {
        Mouse,
        Origin,
        WindowCenter
    };

    enum class SettingsTab {
        Appearance,
        Drawing
    };

    struct Settings {
        bool darkMode{false};
        bool autoClear{true};
        bool showGrid{true};
        bool showTickLabels{true};
        bool showCrosshair{false};
        bool animatePlot{true};
        float animationDuration{0.9f};
        ZoomMode zoomMode{ZoomMode::Origin};
        Language language{Language::Chinese};
        float lineWidth{2.6f};
        sf::Color lineColor{0x2F, 0x6B, 0xFF};
    };

    struct Toast {
        std::string text;
        ToastKind kind{ToastKind::Info};
        float remaining{0.0f};
        float duration{0.0f};
    };

    struct LegendHit {
        sf::FloatRect chip;
        sf::FloatRect closeButton;
        std::size_t index{0};
        std::string label;
    };

    struct SnapPoint {
        bool valid{false};
        sf::Vector2f screen{};
        sf::Vector2<double> world{};
        sf::Color color{};
    };

    struct Layout {
        sf::FloatRect canvas;
        sf::FloatRect bottomBar;
        sf::FloatRect brandLogo;
        sf::FloatRect settingsButton;
        sf::FloatRect selector;
        sf::FloatRect inputField;
        sf::FloatRect plotButton;
        sf::FloatRect clearButton;
        sf::FloatRect infoPill;
        sf::FloatRect zoomIn;
        sf::FloatRect zoomOut;
        sf::FloatRect zoomReset;
        sf::FloatRect dropdown;
        sf::FloatRect functionOption;
        sf::FloatRect equationOption;

        sf::FloatRect settingsPanel;
        sf::FloatRect settingsClose;
        sf::FloatRect languageZh;
        sf::FloatRect languageEn;
        sf::FloatRect tabAppearance;
        sf::FloatRect tabDrawing;
        sf::FloatRect themeLight;
        sf::FloatRect themeDark;
        sf::FloatRect autoClearRow;
        sf::FloatRect autoClearToggle;
        sf::FloatRect animationRow;
        sf::FloatRect animationToggle;
        sf::FloatRect animationDurationSlider;
        sf::FloatRect zoomModeMouse;
        sf::FloatRect zoomModeOrigin;
        sf::FloatRect zoomModeWindow;
        std::array<sf::FloatRect, 3> featureTiles;
        sf::FloatRect lineWidthSlider;
        std::array<sf::FloatRect, 8> swatches;
        std::array<sf::FloatRect, 3> rgbSliders;
        sf::FloatRect resetButton;
        std::vector<LegendHit> legends;
    };

    void loadFont();
    void loadWindowIcon();
    void updateWindowTitle();
    void handleEvent(const sf::Event& event);
    void handleKeyPressed(const sf::Event::KeyPressed& key);
    void handleMousePressed(sf::Vector2f position);
    void handleMouseMoved(sf::Vector2f position);
    void handleMouseReleased();
    void handleWheel(float delta, sf::Vector2f position);
    void handleTextEntered(char32_t unicode);
    void update(float deltaSeconds);
    void render();

    void computeLayout();
    void drawBrand(const Theme& theme);
    void drawLegends(const Theme& theme);
    void drawEmptyState(const Theme& theme);
    void drawStatus(const Theme& theme);
    void drawZoomControls(const Theme& theme);
    void drawSettingsButton(const Theme& theme);
    void drawBottomBar(const Theme& theme);
    void drawDropdown(const Theme& theme);
    void drawSettingsPanel(const Theme& theme);
    void drawSnapPoint(const Theme& theme);
    void drawToast(const Theme& theme);

    void submitExpression();
    void clearPlots(bool silent = false);
    void clearInputAndFocus();
    void resetAll();
    void setMode(ExpressionMode mode);
    void setLineColor(sf::Color color);
    void applyLineColorToLatest();
    void setLanguage(Language language);
    void setZoomMode(ZoomMode mode);
    void showToast(std::string text, ToastKind kind, float duration = 2.6f);
    void updateSliderFromMouse(float mouseX);
    void updateLineWidthFromMouse(float mouseX);
    void updateAnimationDurationFromMouse(float mouseX);
    void updateColorFromMouse(float mouseX);
    void finishRunningAnimations();
    void updateSnapPoint();
    void updateCustomCursorVisibility();

    [[nodiscard]] bool isMouseOverUi(sf::Vector2f point) const;
    [[nodiscard]] bool isMouseOverCanvas(sf::Vector2f point) const;
    [[nodiscard]] std::string lineColorHex() const;
    [[nodiscard]] const char* tr(const char* chinese, const char* english) const;
    [[nodiscard]] sf::Vector2f zoomAnchor(sf::Vector2f mousePosition) const;

    static std::string appendUtf8(std::string text, char32_t codepoint);
    static void popUtf8(std::string& text);
    static std::size_t previousUtf8Boundary(const std::string& text, std::size_t position);
    static std::size_t nextUtf8Boundary(const std::string& text, std::size_t position);

    sf::RenderWindow window_;
    sf::Font font_;
    Camera camera_;
    GraphRenderer graph_;
    Layout layout_;
    Settings settings_;
    std::vector<PlotItem> plots_;

    ExpressionMode mode_{ExpressionMode::Function};
    std::string input_;
    std::size_t cursorByte_{0};
    float inputScroll_{0.0f};
    bool inputFocused_{false};
    bool inputError_{false};
    float cursorClock_{0.0f};

    bool dropdownOpen_{false};
    bool settingsOpen_{false};
    SettingsTab settingsTab_{SettingsTab::Appearance};
    bool draggingView_{false};
    bool hasInteracted_{false};
    bool mouseOverCanvas_{false};
    DragTarget dragTarget_{DragTarget::None};

    Toast toast_;
    SnapPoint snap_;
    bool customCursorHidden_{false};
    sf::Vector2f mouse_{};
    sf::Vector2f lastMouse_{};
    sf::Vector2u lastWindowSize_{};
    sf::Clock frameClock_;
};

} // namespace fp
