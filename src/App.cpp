#include "App.hpp"

#include "Ui.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <iomanip>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace fp {
namespace {

constexpr float kBottomBarHeight = 100.0f;
constexpr float kMinimumWidth = 860.0f;
constexpr float kMinimumHeight = 700.0f;
constexpr float kBaseScale = 88.0f;

const std::array<sf::Color, 8>& presetColors() {
    static const std::array<sf::Color, 8> colors{
        sf::Color(0x2F, 0x6B, 0xFF), sf::Color(0x00, 0xB8, 0xD9),
        sf::Color(0x10, 0xB9, 0x81), sf::Color(0xF5, 0x9E, 0x0B),
        sf::Color(0xF4, 0x3F, 0x5E), sf::Color(0xA8, 0x55, 0xF7),
        sf::Color(0xFF, 0x7A, 0x45), sf::Color(0x5E, 0x7A, 0x9A)};
    return colors;
}

sf::ContextSettings makeContextSettings() {
    sf::ContextSettings settings;
    settings.antiAliasingLevel = 8;
    return settings;
}

sf::Color alpha(sf::Color color, float opacity) {
    color.a = static_cast<std::uint8_t>(
        std::clamp(static_cast<int>(std::round(opacity * 255.0f)), 0, 255));
    return color;
}

bool isMovementKey(sf::Keyboard::Key key) {
    switch (key) {
    case sf::Keyboard::Key::W:
    case sf::Keyboard::Key::A:
    case sf::Keyboard::Key::S:
    case sf::Keyboard::Key::D:
    case sf::Keyboard::Key::Left:
    case sf::Keyboard::Key::Right:
    case sf::Keyboard::Key::Up:
    case sf::Keyboard::Key::Down:
        return true;
    default:
        return false;
    }
}

bool isMovementScancode(sf::Keyboard::Scancode scancode) {
    switch (scancode) {
    case sf::Keyboard::Scan::W:
    case sf::Keyboard::Scan::A:
    case sf::Keyboard::Scan::S:
    case sf::Keyboard::Scan::D:
    case sf::Keyboard::Scan::Left:
    case sf::Keyboard::Scan::Right:
    case sf::Keyboard::Scan::Up:
    case sf::Keyboard::Scan::Down:
        return true;
    default:
        return false;
    }
}

bool isModifierKey(sf::Keyboard::Key key) {
    switch (key) {
    case sf::Keyboard::Key::LShift:
    case sf::Keyboard::Key::RShift:
    case sf::Keyboard::Key::LControl:
    case sf::Keyboard::Key::RControl:
    case sf::Keyboard::Key::LAlt:
    case sf::Keyboard::Key::RAlt:
    case sf::Keyboard::Key::LSystem:
    case sf::Keyboard::Key::RSystem:
        return true;
    default:
        return false;
    }
}

sf::FloatRect expanded(sf::FloatRect rect, float amount) {
    return {{rect.position.x - amount, rect.position.y - amount},
            {rect.size.x + amount * 2.0f, rect.size.y + amount * 2.0f}};
}

std::string colorToHex(sf::Color color) {
    std::ostringstream stream;
    stream << '#' << std::uppercase << std::hex << std::setfill('0') << std::setw(2)
           << static_cast<int>(color.r) << std::setw(2) << static_cast<int>(color.g)
           << std::setw(2) << static_cast<int>(color.b);
    return stream.str();
}

int channelValue(sf::Color color, int channel) {
    switch (channel) {
    case 0:
        return color.r;
    case 1:
        return color.g;
    default:
        return color.b;
    }
}

sf::Color withChannel(sf::Color color, int channel, int value) {
    value = std::clamp(value, 0, 255);
    switch (channel) {
    case 0:
        color.r = static_cast<std::uint8_t>(value);
        break;
    case 1:
        color.g = static_cast<std::uint8_t>(value);
        break;
    default:
        color.b = static_cast<std::uint8_t>(value);
        break;
    }
    color.a = 255;
    return color;
}

sf::Color channelColor(int channel) {
    switch (channel) {
    case 0:
        return sf::Color(0xEF, 0x44, 0x44);
    case 1:
        return sf::Color(0x10, 0xB9, 0x81);
    default:
        return sf::Color(0x2F, 0x6B, 0xFF);
    }
}

std::string zoomLabel(float scale) {
    const float percent = scale / kBaseScale * 100.0f;
    std::ostringstream stream;
    if (percent >= 1000.0f) {
        stream << std::fixed << std::setprecision(0) << percent << '%';
    } else if (percent >= 10.0f) {
        stream << std::fixed << std::setprecision(0) << percent << '%';
    } else {
        stream << std::fixed << std::setprecision(1) << percent << '%';
    }
    return stream.str();
}

} // namespace

App::App()
    : window_(sf::VideoMode({1280, 800}), "Function Plotter",
              sf::Style::Default, sf::State::Windowed, makeContextSettings()) {
    window_.setVerticalSyncEnabled(true);
    window_.setFramerateLimit(60);
    window_.setKeyRepeatEnabled(false);
    window_.setMinimumSize(sf::Vector2u{static_cast<unsigned int>(kMinimumWidth),
                                        static_cast<unsigned int>(kMinimumHeight)});
    updateWindowTitle();

    loadWindowIcon();
    loadFont();

    lastWindowSize_ = window_.getSize();
    camera_.canvas = {{0.0f, 0.0f},
                      {static_cast<float>(lastWindowSize_.x),
                       static_cast<float>(lastWindowSize_.y) - kBottomBarHeight}};
    camera_.reset();
    mouse_ = sf::Vector2f(sf::Mouse::getPosition(window_));
    lastMouse_ = mouse_;
    computeLayout();
}

void App::loadFont() {
    std::vector<std::filesystem::path> candidates;
    const std::filesystem::path cwd = std::filesystem::current_path();

    candidates.push_back(cwd / "assets" / "fonts" / "NotoSansSC-Regular.ttf");
    candidates.push_back(cwd / "assets" / "NotoSansSC-Regular.ttf");
    candidates.push_back("C:/Windows/Fonts/msyh.ttc");
    candidates.push_back("C:/Windows/Fonts/msyhbd.ttc");
    candidates.push_back("C:/Windows/Fonts/simhei.ttf");
    candidates.push_back("C:/Windows/Fonts/Deng.ttf");
    candidates.push_back("C:/Windows/Fonts/segoeui.ttf");
    candidates.push_back("/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc");
    candidates.push_back("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf");

    for (const auto& path : candidates) {
        std::error_code error;
        if (!std::filesystem::exists(path, error) || error) {
            continue;
        }
        if (font_.openFromFile(path)) {
            return;
        }
    }
    throw std::runtime_error(
        "找不到可用字体 / No usable font found。请放置 assets/fonts/"
        "NotoSansSC-Regular.ttf，或安装微软雅黑等字体。");
}

const char* App::tr(const char* chinese, const char* english) const {
    return settings_.language == Language::English ? english : chinese;
}

void App::updateWindowTitle() {
    const char* title = settings_.language == Language::English
                            ? "Function Plotter"
                            : "函数绘图 · Function Plotter";
    const std::string value(title);
    window_.setTitle(sf::String::fromUtf8(value.begin(), value.end()));
}

void App::loadWindowIcon() {
    const std::filesystem::path cwd = std::filesystem::current_path();
    const std::array<std::filesystem::path, 4> candidates{
        cwd / "assets" / "icon.png",
        cwd / "icon.png",
        cwd / ".." / "assets" / "icon.png",
        cwd / ".." / ".." / "assets" / "icon.png",
    };

    sf::Image icon;
    for (const auto& path : candidates) {
        std::error_code error;
        if (!std::filesystem::exists(path, error) || error) {
            continue;
        }
        if (icon.loadFromFile(path)) {
            window_.setIcon(icon.getSize(), icon.getPixelsPtr());
            return;
        }
    }
}

int App::run() {
    while (window_.isOpen()) {
        const float deltaSeconds = std::min(frameClock_.restart().asSeconds(), 0.05f);
        ui::beginTextFrame();

        while (const std::optional event = window_.pollEvent()) {
            handleEvent(*event);
        }
        if (!window_.isOpen()) {
            break;
        }

        mouse_ = sf::Vector2f(sf::Mouse::getPosition(window_));
        computeLayout();
        update(deltaSeconds);
        render();
    }
    return 0;
}

void App::handleEvent(const sf::Event& event) {
    if (event.is<sf::Event::Closed>()) {
        window_.setMouseCursorVisible(true);
        window_.close();
        return;
    }

    if (const auto* resized = event.getIf<sf::Event::Resized>()) {
        const sf::Vector2u newSize = resized->size;
        if (lastWindowSize_.x > 0 && lastWindowSize_.y > 0) {
            camera_.origin.x +=
                (static_cast<float>(newSize.x) - static_cast<float>(lastWindowSize_.x)) *
                0.5f;
            camera_.origin.y +=
                (static_cast<float>(newSize.y) - static_cast<float>(lastWindowSize_.y)) *
                0.5f;
        }
        lastWindowSize_ = newSize;
        camera_.canvas = {{0.0f, 0.0f},
                          {static_cast<float>(newSize.x),
                           static_cast<float>(newSize.y) - kBottomBarHeight}};
        computeLayout();
        return;
    }

    if (event.is<sf::Event::FocusLost>()) {
        draggingView_ = false;
        dragTarget_ = DragTarget::None;
        window_.setMouseCursorVisible(true);
        customCursorHidden_ = false;
        return;
    }

    if (const auto* text = event.getIf<sf::Event::TextEntered>()) {
        hasInteracted_ = true;
        handleTextEntered(text->unicode);
        return;
    }

    if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
        hasInteracted_ = true;
        handleKeyPressed(*key);
        return;
    }

    if (const auto* wheel = event.getIf<sf::Event::MouseWheelScrolled>()) {
        hasInteracted_ = true;
        if (wheel->wheel == sf::Mouse::Wheel::Vertical) {
            handleWheel(wheel->delta, sf::Vector2f(wheel->position));
        }
        return;
    }

    if (const auto* button = event.getIf<sf::Event::MouseButtonPressed>()) {
        hasInteracted_ = true;
        mouse_ = sf::Vector2f(button->position);
        if (button->button == sf::Mouse::Button::Left) {
            handleMousePressed(mouse_);
        }
        return;
    }

    if (const auto* button = event.getIf<sf::Event::MouseButtonReleased>()) {
        mouse_ = sf::Vector2f(button->position);
        if (button->button == sf::Mouse::Button::Left) {
            handleMouseReleased();
        }
        return;
    }

    if (const auto* moved = event.getIf<sf::Event::MouseMoved>()) {
        mouse_ = sf::Vector2f(moved->position);
        handleMouseMoved(mouse_);
        return;
    }

    if (event.is<sf::Event::MouseLeft>()) {
        draggingView_ = false;
        dragTarget_ = DragTarget::None;
        window_.setMouseCursorVisible(true);
        customCursorHidden_ = false;
    }
}

void App::handleKeyPressed(const sf::Event::KeyPressed& key) {
    if (key.code == sf::Keyboard::Key::Escape) {
        if (settingsOpen_) {
            settingsOpen_ = false;
            return;
        }
        if (dropdownOpen_) {
            dropdownOpen_ = false;
            return;
        }
        if (inputFocused_) {
            clearInputAndFocus();
            return;
        }
        clearInputAndFocus();
        clearPlots(true);
        showToast(tr("已清除，可继续输入", "Cleared. Ready for new input"),
                  ToastKind::Info, 1.5f);
        return;
    }

    if (settingsOpen_ || dropdownOpen_) {
        return;
    }

    if (inputFocused_) {
        if (key.code == sf::Keyboard::Key::Enter) {
            submitExpression();
        } else if (key.code == sf::Keyboard::Key::Backspace) {
            if (cursorByte_ > 0) {
                const std::size_t previous =
                    previousUtf8Boundary(input_, cursorByte_);
                input_.erase(previous, cursorByte_ - previous);
                cursorByte_ = previous;
            }
            inputError_ = false;
            cursorClock_ = 0.0f;
        } else if (key.code == sf::Keyboard::Key::Delete) {
            if (cursorByte_ < input_.size()) {
                const std::size_t next = nextUtf8Boundary(input_, cursorByte_);
                input_.erase(cursorByte_, next - cursorByte_);
            }
            inputError_ = false;
            cursorClock_ = 0.0f;
        } else if (key.code == sf::Keyboard::Key::Left) {
            cursorByte_ = previousUtf8Boundary(input_, cursorByte_);
            cursorClock_ = 0.0f;
        } else if (key.code == sf::Keyboard::Key::Right) {
            cursorByte_ = nextUtf8Boundary(input_, cursorByte_);
            cursorClock_ = 0.0f;
        } else if (key.code == sf::Keyboard::Key::Home) {
            cursorByte_ = 0;
            cursorClock_ = 0.0f;
        } else if (key.code == sf::Keyboard::Key::End) {
            cursorByte_ = input_.size();
            cursorClock_ = 0.0f;
        }
        return;
    }

    if (key.code == sf::Keyboard::Key::Enter) {
        inputFocused_ = true;
        cursorByte_ = input_.size();
        cursorClock_ = 0.0f;
        return;
    }

    if (key.code == sf::Keyboard::Key::Backspace) {
        clearInputAndFocus();
        clearPlots(true);
        showToast(tr("已清除，可继续输入", "Cleared. Ready for new input"),
                  ToastKind::Info, 1.5f);
        return;
    }

    if (isMovementKey(key.code) || isMovementScancode(key.scancode) ||
        isModifierKey(key.code) || key.code == sf::Keyboard::Key::Unknown) {
        return;
    }

    // "Press any key to clear" remains available for quick dismissal of the
    // graph. Movement and editing keys keep their dedicated behavior.
    if (!plots_.empty()) {
        clearPlots();
    }
}

void App::handleTextEntered(char32_t unicode) {
    if (!inputFocused_) {
        return;
    }
    if (unicode < 32 || unicode == 127 || unicode == '\n' || unicode == '\r' ||
        unicode == '\t') {
        return;
    }
    if (input_.size() >= 220) {
        return;
    }

    cursorByte_ = std::min(cursorByte_, input_.size());
    std::string inserted;
    inserted = appendUtf8(std::move(inserted), unicode);
    input_.insert(cursorByte_, inserted);
    cursorByte_ += inserted.size();
    inputError_ = false;
    cursorClock_ = 0.0f;
}

void App::handleMousePressed(sf::Vector2f position) {
    lastMouse_ = position;

    if (ui::contains(layout_.settingsButton, position)) {
        settingsOpen_ = !settingsOpen_;
        if (settingsOpen_) {
            inputFocused_ = false;
            dropdownOpen_ = false;
        }
        return;
    }

    if (settingsOpen_) {
        if (!ui::contains(layout_.settingsPanel, position)) {
            settingsOpen_ = false;
            return;
        }

        if (ui::contains(layout_.settingsClose, position)) {
            settingsOpen_ = false;
            return;
        }
        if (ui::contains(layout_.languageZh, position)) {
            setLanguage(Language::Chinese);
            return;
        }
        if (ui::contains(layout_.languageEn, position)) {
            setLanguage(Language::English);
            return;
        }
        if (ui::contains(layout_.tabAppearance, position)) {
            settingsTab_ = SettingsTab::Appearance;
            return;
        }
        if (ui::contains(layout_.tabDrawing, position)) {
            settingsTab_ = SettingsTab::Drawing;
            return;
        }
        if (ui::contains(layout_.resetButton, position)) {
            resetAll();
            return;
        }

        if (settingsTab_ == SettingsTab::Appearance) {
            if (ui::contains(layout_.themeLight, position)) {
                settings_.darkMode = false;
                return;
            }
            if (ui::contains(layout_.themeDark, position)) {
                settings_.darkMode = true;
                return;
            }
            for (std::size_t i = 0; i < layout_.swatches.size(); ++i) {
                if (ui::contains(expanded(layout_.swatches[i], 3.0f), position)) {
                    setLineColor(presetColors()[i]);
                    return;
                }
            }
            for (std::size_t i = 0; i < layout_.rgbSliders.size(); ++i) {
                if (ui::contains(expanded(layout_.rgbSliders[i], 10.0f), position)) {
                    dragTarget_ = static_cast<DragTarget>(
                        static_cast<int>(DragTarget::ColorRed) + static_cast<int>(i));
                    updateColorFromMouse(position.x);
                    return;
                }
            }
            if (ui::contains(expanded(layout_.lineWidthSlider, 10.0f), position)) {
                dragTarget_ = DragTarget::LineWidth;
                updateLineWidthFromMouse(position.x);
                return;
            }
        } else {
            if (ui::contains(layout_.autoClearRow, position)) {
                settings_.autoClear = !settings_.autoClear;
                showToast(settings_.autoClear
                              ? tr("已开启自动清除旧图像", "Auto clear enabled")
                              : tr("已关闭自动清除，可叠加多条曲线",
                                   "Auto clear disabled; curves can stack"),
                          ToastKind::Info, 2.0f);
                return;
            }
            if (ui::contains(layout_.animationRow, position)) {
                settings_.animatePlot = !settings_.animatePlot;
                if (!settings_.animatePlot) {
                    finishRunningAnimations();
                }
                showToast(settings_.animatePlot
                              ? tr("已开启从左到右绘制动画",
                                   "Left-to-right animation enabled")
                              : tr("已关闭绘制动画", "Draw animation disabled"),
                          ToastKind::Info, 2.0f);
                return;
            }
            if (settings_.animatePlot &&
                ui::contains(expanded(layout_.animationDurationSlider, 10.0f),
                             position)) {
                dragTarget_ = DragTarget::AnimationDuration;
                updateAnimationDurationFromMouse(position.x);
                return;
            }
            if (ui::contains(layout_.zoomModeMouse, position)) {
                setZoomMode(ZoomMode::Mouse);
                return;
            }
            if (ui::contains(layout_.zoomModeOrigin, position)) {
                setZoomMode(ZoomMode::Origin);
                return;
            }
            if (ui::contains(layout_.zoomModeWindow, position)) {
                setZoomMode(ZoomMode::WindowCenter);
                return;
            }
            if (ui::contains(layout_.featureTiles[0], position)) {
                settings_.showGrid = !settings_.showGrid;
                return;
            }
            if (ui::contains(layout_.featureTiles[1], position)) {
                settings_.showTickLabels = !settings_.showTickLabels;
                return;
            }
            if (ui::contains(layout_.featureTiles[2], position)) {
                settings_.showCrosshair = !settings_.showCrosshair;
                return;
            }
        }
        return;
    }

    if (dropdownOpen_) {
        if (ui::contains(layout_.functionOption, position)) {
            setMode(ExpressionMode::Function);
            dropdownOpen_ = false;
            return;
        }
        if (ui::contains(layout_.equationOption, position)) {
            setMode(ExpressionMode::Equation);
            dropdownOpen_ = false;
            return;
        }
        if (ui::contains(layout_.selector, position)) {
            dropdownOpen_ = false;
            return;
        }
        dropdownOpen_ = false;
        // Fall through so a click outside the popup can still focus the input,
        // press a button, or start panning the canvas.
    }

    if (ui::contains(layout_.selector, position)) {
        dropdownOpen_ = true;
        inputFocused_ = false;
        return;
    }

    if (ui::contains(layout_.inputField, position)) {
        inputFocused_ = true;
        cursorByte_ = input_.size();
        cursorClock_ = 0.0f;
        return;
    }

    if (ui::contains(layout_.plotButton, position)) {
        submitExpression();
        return;
    }

    if (ui::contains(layout_.clearButton, position)) {
        clearInputAndFocus();
        clearPlots(true);
        showToast(tr("已清除输入与图像", "Input and graph cleared"),
                  ToastKind::Info, 1.6f);
        return;
    }

    if (ui::contains(layout_.zoomIn, position)) {
        const sf::Vector2f anchor =
            settings_.zoomMode == ZoomMode::Mouse ? ui::centerOf(camera_.canvas)
                                                  : zoomAnchor(mouse_);
        camera_.zoomAt(anchor, 1.25f);
        return;
    }
    if (ui::contains(layout_.zoomOut, position)) {
        const sf::Vector2f anchor =
            settings_.zoomMode == ZoomMode::Mouse ? ui::centerOf(camera_.canvas)
                                                  : zoomAnchor(mouse_);
        camera_.zoomAt(anchor, 0.8f);
        return;
    }
    if (ui::contains(layout_.zoomReset, position)) {
        camera_.reset();
        showToast(tr("视图已复位", "View reset"), ToastKind::Info, 1.8f);
        return;
    }

    for (const LegendHit& legend : layout_.legends) {
        if (ui::contains(legend.closeButton, position)) {
            if (legend.index < plots_.size()) {
                plots_.erase(plots_.begin() + static_cast<std::ptrdiff_t>(legend.index));
                layout_.legends.clear();
                showToast(tr("已移除这条曲线", "Curve removed"), ToastKind::Info, 1.8f);
            }
            return;
        }
    }

    if (ui::contains(camera_.canvas, position)) {
        inputFocused_ = false;
        draggingView_ = true;
        lastMouse_ = position;
        return;
    }

    inputFocused_ = false;
}

void App::handleMouseMoved(sf::Vector2f position) {
    if (draggingView_) {
        const sf::Vector2f delta = position - lastMouse_;
        camera_.origin += delta;
    } else if (dragTarget_ != DragTarget::None) {
        updateSliderFromMouse(position.x);
    }
    lastMouse_ = position;
}

void App::handleMouseReleased() {
    draggingView_ = false;
    dragTarget_ = DragTarget::None;
}

void App::handleWheel(float delta, sf::Vector2f position) {
    if (delta == 0.0f || settingsOpen_ || dropdownOpen_) {
        return;
    }
    if (!isMouseOverCanvas(position)) {
        return;
    }
    const float factor = std::pow(1.16f, delta);
    camera_.zoomAt(zoomAnchor(position), factor);
}

void App::update(float deltaSeconds) {
    mouseOverCanvas_ = isMouseOverCanvas(mouse_);
    cursorClock_ += deltaSeconds;
    if (toast_.remaining > 0.0f) {
        toast_.remaining = std::max(0.0f, toast_.remaining - deltaSeconds);
    }

    for (PlotItem& plot : plots_) {
        if (plot.animationTime < 0.0f) {
            continue;
        }
        if (!settings_.animatePlot) {
            plot.animationTime = -1.0f;
            plot.reveal = 1.0f;
            continue;
        }
        plot.animationTime += deltaSeconds;
        if (plot.animationDuration <= 0.0f) {
            plot.reveal = 1.0f;
        } else {
            plot.reveal =
                std::clamp(plot.animationTime / plot.animationDuration, 0.0f, 1.0f);
        }
        if (plot.reveal >= 1.0f) {
            plot.reveal = 1.0f;
            plot.animationTime = -1.0f;
        }
    }

    updateSnapPoint();
    updateCustomCursorVisibility();

    if (!inputFocused_ && !settingsOpen_ && !dropdownOpen_) {
        float horizontal = 0.0f;
        float vertical = 0.0f;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W) ||
            sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up)) {
            vertical += 1.0f;
        }
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S) ||
            sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down)) {
            vertical -= 1.0f;
        }
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A) ||
            sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left)) {
            horizontal += 1.0f;
        }
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D) ||
            sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right)) {
            horizontal -= 1.0f;
        }

        if (horizontal != 0.0f || vertical != 0.0f) {
            const float length = std::sqrt(horizontal * horizontal + vertical * vertical);
            horizontal /= length;
            vertical /= length;
            const bool fast = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift) ||
                              sf::Keyboard::isKeyPressed(sf::Keyboard::Key::RShift);
            const float speed = fast ? 1100.0f : 540.0f;
            camera_.origin.x += horizontal * speed * deltaSeconds;
            camera_.origin.y += vertical * speed * deltaSeconds;
        }
    }
}

void App::render() {
    const Theme theme = themeFor(settings_.darkMode, settings_.lineColor);

    // The UI is drawn directly in pixel coordinates. Recreate a 1:1 view every
    // frame so that resizing never leaves a stale scaled default view behind.
    const sf::Vector2u targetSize = window_.getSize();
    window_.setView(sf::View(sf::FloatRect(
        {0.0f, 0.0f},
        {static_cast<float>(targetSize.x), static_cast<float>(targetSize.y)})));

    GraphOptions options;
    options.showGrid = settings_.showGrid;
    options.showTickLabels = settings_.showTickLabels;
    options.showCrosshair = settings_.showCrosshair && !snap_.valid;
    options.mousePosition = mouse_;
    options.mouseInside = isMouseOverCanvas(mouse_) && !settingsOpen_ && !dropdownOpen_;

    window_.clear(theme.bgBottom);
    graph_.draw(window_, camera_, plots_, theme, options, font_);
    drawSnapPoint(theme);

    drawEmptyState(theme);
    drawLegends(theme);
    drawStatus(theme);
    if (!settingsOpen_) {
        drawZoomControls(theme);
    }
    drawBrand(theme);
    drawSettingsButton(theme);
    drawBottomBar(theme);

    if (dropdownOpen_) {
        drawDropdown(theme);
    }
    if (settingsOpen_) {
        drawSettingsPanel(theme);
    }
    drawToast(theme);

    window_.display();
}

void App::computeLayout() {
    layout_ = Layout{};
    const sf::Vector2f size(static_cast<float>(lastWindowSize_.x),
                            static_cast<float>(lastWindowSize_.y));
    const float canvasHeight = size.y - kBottomBarHeight;

    layout_.canvas = {{0.0f, 0.0f}, {size.x, canvasHeight}};
    layout_.bottomBar = {{0.0f, canvasHeight}, {size.x, kBottomBarHeight}};
    layout_.brandLogo = {{24.0f, 18.0f}, {40.0f, 40.0f}};

    const float settingsWidth = 112.0f;
    layout_.settingsButton = {{size.x - 24.0f - settingsWidth, 18.0f},
                              {settingsWidth, 40.0f}};

    const float contentWidth = std::min(980.0f, size.x - 48.0f);
    const float selectorWidth = size.x < 1000.0f ? 108.0f : 120.0f;
    const float plotWidth = size.x < 1000.0f ? 84.0f : 98.0f;
    const float clearWidth = size.x < 1000.0f ? 64.0f : 76.0f;
    const float gap = 10.0f;
    const float inputWidth =
        contentWidth - selectorWidth - plotWidth - clearWidth - gap * 3.0f;
    const float startX = (size.x - contentWidth) * 0.5f;
    const float inputHeight = 56.0f;
    const float inputY = size.y - kBottomBarHeight + (kBottomBarHeight - inputHeight) * 0.5f;

    layout_.selector = {{startX, inputY}, {selectorWidth, inputHeight}};
    layout_.inputField = {{startX + selectorWidth + gap, inputY},
                          {std::max(120.0f, inputWidth), inputHeight}};
    layout_.plotButton = {{layout_.inputField.position.x + layout_.inputField.size.x + gap,
                           inputY},
                          {plotWidth, inputHeight}};
    layout_.clearButton = {{layout_.plotButton.position.x + plotWidth + gap, inputY},
                           {clearWidth, inputHeight}};

    layout_.infoPill = {{20.0f, canvasHeight - 46.0f}, {236.0f, 30.0f}};
    layout_.zoomIn = {{size.x - 56.0f, canvasHeight - 136.0f}, {36.0f, 36.0f}};
    layout_.zoomOut = {{size.x - 56.0f, canvasHeight - 92.0f}, {36.0f, 36.0f}};
    layout_.zoomReset = {{size.x - 56.0f, canvasHeight - 48.0f}, {36.0f, 36.0f}};

    layout_.dropdown = {{layout_.selector.position.x,
                         layout_.selector.position.y - 116.0f},
                        {210.0f, 108.0f}};
    layout_.functionOption = {{layout_.dropdown.position.x + 6.0f,
                               layout_.dropdown.position.y + 6.0f},
                              {layout_.dropdown.size.x - 12.0f, 46.0f}};
    layout_.equationOption = {{layout_.dropdown.position.x + 6.0f,
                               layout_.dropdown.position.y + 56.0f},
                              {layout_.dropdown.size.x - 12.0f, 46.0f}};

    const float panelWidth = 360.0f;
    const float panelHeight = 512.0f;
    layout_.settingsPanel = {{size.x - 20.0f - panelWidth, 70.0f},
                             {panelWidth, panelHeight}};
    const sf::Vector2f panel = layout_.settingsPanel.position;

    layout_.settingsClose = {{panel.x + panelWidth - 44.0f, panel.y + 12.0f},
                             {30.0f, 30.0f}};
    layout_.languageZh = {{panel.x + 204.0f, panel.y + 14.0f}, {44.0f, 27.0f}};
    layout_.languageEn = {{panel.x + 250.0f, panel.y + 14.0f}, {44.0f, 27.0f}};

    layout_.tabAppearance = {{panel.x + 20.0f, panel.y + 60.0f}, {152.0f, 32.0f}};
    layout_.tabDrawing = {{panel.x + 172.0f, panel.y + 60.0f}, {168.0f, 32.0f}};

    layout_.themeLight = {{panel.x + 20.0f, panel.y + 136.0f}, {160.0f, 36.0f}};
    layout_.themeDark = {{panel.x + 180.0f, panel.y + 136.0f}, {160.0f, 36.0f}};

    const float swatchStart = panel.x + 32.0f;
    const float swatchStep = 296.0f / 7.0f;
    for (std::size_t i = 0; i < layout_.swatches.size(); ++i) {
        const float cx = swatchStart + swatchStep * static_cast<float>(i);
        layout_.swatches[i] = {{cx - 12.0f, panel.y + 206.0f}, {24.0f, 24.0f}};
    }

    for (std::size_t i = 0; i < layout_.rgbSliders.size(); ++i) {
        layout_.rgbSliders[i] = {{panel.x + 20.0f + 110.0f * static_cast<float>(i),
                                  panel.y + 272.0f},
                                 {100.0f, 6.0f}};
    }
    layout_.lineWidthSlider = {{panel.x + 126.0f, panel.y + 330.0f}, {160.0f, 6.0f}};

    layout_.autoClearRow = {{panel.x + 20.0f, panel.y + 118.0f}, {320.0f, 40.0f}};
    layout_.autoClearToggle = {{panel.x + 298.0f, panel.y + 126.0f}, {42.0f, 24.0f}};
    layout_.animationRow = {{panel.x + 20.0f, panel.y + 166.0f}, {320.0f, 40.0f}};
    layout_.animationToggle = {{panel.x + 298.0f, panel.y + 174.0f}, {42.0f, 24.0f}};
    layout_.animationDurationSlider = {{panel.x + 126.0f, panel.y + 218.0f},
                                       {150.0f, 6.0f}};
    layout_.zoomModeMouse = {{panel.x + 20.0f, panel.y + 268.0f}, {104.0f, 34.0f}};
    layout_.zoomModeOrigin = {{panel.x + 128.0f, panel.y + 268.0f}, {104.0f, 34.0f}};
    layout_.zoomModeWindow = {{panel.x + 236.0f, panel.y + 268.0f}, {104.0f, 34.0f}};

    const float tileWidth = 101.0f;
    layout_.featureTiles[0] = {{panel.x + 20.0f, panel.y + 318.0f}, {tileWidth, 54.0f}};
    layout_.featureTiles[1] = {{panel.x + 129.0f, panel.y + 318.0f}, {tileWidth, 54.0f}};
    layout_.featureTiles[2] = {{panel.x + 238.0f, panel.y + 318.0f}, {tileWidth, 54.0f}};

    layout_.resetButton = {{panel.x + 20.0f, panel.y + 452.0f}, {320.0f, 40.0f}};

    layout_.legends.clear();
    float legendX = 24.0f;
    float legendY = 72.0f;
    for (std::size_t i = 0; i < plots_.size(); ++i) {
        const std::string label = ui::ellipsize(font_, plots_[i].label, 11, 214.0f);
        const float chipWidth = std::min(280.0f,
                                         ui::textWidth(font_, label, 11) + 46.0f);
        if (legendX > 24.0f && legendX + chipWidth > size.x - 28.0f) {
            legendX = 24.0f;
            legendY += 38.0f;
        }
        LegendHit hit;
        hit.chip = {{legendX, legendY}, {chipWidth, 30.0f}};
        hit.closeButton = {{legendX + chipWidth - 28.0f, legendY}, {28.0f, 30.0f}};
        hit.index = i;
        hit.label = label;
        layout_.legends.push_back(std::move(hit));
        legendX += chipWidth + 8.0f;
    }
}

void App::drawBrand(const Theme& theme) {
    if (!ui::contains(layout_.brandLogo, mouse_)) {
        ui::drawShadow(window_, layout_.brandLogo, 12.0f, theme.shadow, {0.0f, 4.0f});
    }
    ui::drawRoundedRect(window_, layout_.brandLogo, 12.0f, theme.accent);
    ui::drawText(window_, font_, "f", 27,
                 {layout_.brandLogo.position.x + layout_.brandLogo.size.x * 0.5f,
                  layout_.brandLogo.position.y + layout_.brandLogo.size.y * 0.5f + 1.0f},
                 theme.white, ui::HAlign::Center, ui::VAlign::Middle,
                 sf::Text::Bold | sf::Text::Italic);

    ui::drawText(window_, font_, tr("函数绘图", "Function Plotter"), 17,
                 {layout_.brandLogo.position.x + layout_.brandLogo.size.x + 12.0f,
                  27.0f},
                 theme.text, ui::HAlign::Left, ui::VAlign::Middle, sf::Text::Bold);
    ui::drawText(window_, font_,
                 tr("FUNCTION PLOTTER", "FUNCTIONS & EQUATIONS"), 9,
                 {layout_.brandLogo.position.x + layout_.brandLogo.size.x + 13.0f,
                  47.0f},
                 theme.muted, ui::HAlign::Left, ui::VAlign::Middle);
}

void App::drawLegends(const Theme& theme) {
    for (const LegendHit& legend : layout_.legends) {
        const bool hovered = ui::contains(legend.chip, mouse_);
        const bool closeHovered = ui::contains(legend.closeButton, mouse_);
        ui::drawRoundedRect(window_, legend.chip, 9.0f,
                            hovered ? theme.hover : alpha(theme.card, 0.92f),
                            theme.cardBorder, 1.0f);
        const sf::Vector2f dot{legend.chip.position.x + 14.0f,
                               legend.chip.position.y + legend.chip.size.y * 0.5f};
        const sf::Color plotColor = legend.index < plots_.size()
                                        ? plots_[legend.index].color
                                        : theme.accent;
        ui::drawCircle(window_, dot, 7.0f, alpha(plotColor, 0.14f));
        ui::drawCircle(window_, dot, 4.5f, plotColor);

        ui::drawText(window_, font_, legend.label, 11,
                     {legend.chip.position.x + 26.0f,
                      legend.chip.position.y + legend.chip.size.y * 0.5f},
                     theme.subtext, ui::HAlign::Left, ui::VAlign::Middle);
        if (closeHovered) {
            ui::drawCircle(window_, ui::centerOf(legend.closeButton), 10.0f,
                           alpha(theme.danger, 0.12f));
        }
        const sf::Vector2f cross{
            legend.closeButton.position.x + legend.closeButton.size.x * 0.5f,
            legend.closeButton.position.y + legend.closeButton.size.y * 0.5f};
        ui::drawPolyline(window_,
                         {{cross.x - 3.5f, cross.y - 3.5f}, {cross.x + 3.5f, cross.y + 3.5f}},
                         closeHovered ? theme.danger : theme.muted, 1.3f);
        ui::drawPolyline(window_,
                         {{cross.x + 3.5f, cross.y - 3.5f}, {cross.x - 3.5f, cross.y + 3.5f}},
                         closeHovered ? theme.danger : theme.muted, 1.3f);
    }
}

void App::drawEmptyState(const Theme& theme) {
    if (!plots_.empty() || inputFocused_ || hasInteracted_) {
        return;
    }
    const float centerX = layout_.canvas.size.x * 0.5f;
    const float centerY = layout_.canvas.position.y + layout_.canvas.size.y * 0.44f;
    const sf::FloatRect iconRect{{centerX - 22.0f, centerY - 82.0f}, {44.0f, 44.0f}};
    ui::drawRoundedRect(window_, iconRect, 13.0f, alpha(theme.accentSoft, 0.9f),
                       alpha(theme.accent, 0.22f), 1.0f);
    ui::drawPolyline(window_,
                     {{centerX - 10.0f, centerY - 60.0f}, {centerX + 10.0f, centerY - 60.0f}},
                     theme.accent, 1.6f);
    ui::drawPolyline(window_,
                     {{centerX, centerY - 70.0f}, {centerX, centerY - 50.0f}},
                     theme.accent, 1.6f);

    ui::drawText(window_, font_, tr("开始绘制", "Start plotting"), 18,
                 {centerX, centerY - 20.0f}, theme.text, ui::HAlign::Center,
                 ui::VAlign::Middle, sf::Text::Bold);
    ui::drawText(window_, font_,
                 tr("在下方输入函数或方程，按 Enter 绘制",
                    "Enter a function or equation below, then press Enter"),
                 12, {centerX, centerY + 8.0f}, theme.subtext, ui::HAlign::Center,
                 ui::VAlign::Middle);
    const std::string examples =
        mode_ == ExpressionMode::Function
            ? tr("试试  f(x) = sin(x)   ·   x^2 - 4   ·   1 / x",
                 "Try  f(x) = sin(x)   ·   x^2 - 4   ·   1 / x")
            : tr("试试  x^2 + y^2 = 4   ·   y = x^2   ·   |x| + |y| = 2",
                 "Try  x^2 + y^2 = 4   ·   y = x^2   ·   |x| + |y| = 2");
    ui::drawText(window_, font_, examples, 11, {centerX, centerY + 32.0f},
                 alpha(theme.accent, 0.78f), ui::HAlign::Center, ui::VAlign::Middle);
}

void App::drawStatus(const Theme& theme) {
    const float canvasBottom = layout_.canvas.position.y + layout_.canvas.size.y;
    ui::drawRoundedRect(window_, layout_.infoPill, 15.0f,
                        alpha(theme.card, 0.96f), theme.cardBorder, 1.0f);
    ui::drawCircle(window_,
                   {layout_.infoPill.position.x + 15.0f,
                    layout_.infoPill.position.y + layout_.infoPill.size.y * 0.5f},
                   3.2f, theme.accent);

    std::string coordinates;
    sf::Color coordinateColor = theme.subtext;
    if (snap_.valid) {
        coordinates = "x " + formatCoordinate(snap_.world.x, camera_.scale) +
                      "   y " + formatCoordinate(snap_.world.y, camera_.scale);
        coordinateColor = theme.accent;
    } else if (mouseOverCanvas_) {
        const sf::Vector2<double> world = camera_.toWorld(mouse_);
        coordinates = "x " + formatCoordinate(world.x, camera_.scale) + "   y " +
                      formatCoordinate(world.y, camera_.scale);
    } else {
        coordinates = "x —   y —";
    }
    ui::drawText(window_, font_, coordinates, 11,
                 {layout_.infoPill.position.x + 25.0f,
                  layout_.infoPill.position.y + layout_.infoPill.size.y * 0.5f},
                 coordinateColor, ui::HAlign::Left, ui::VAlign::Middle);

    if (layout_.canvas.size.x >= 1040.0f) {
        const std::string hint =
            tr("滚轮缩放   ·   WASD 平移   ·   失焦后任意键清除   ·   ",
               "Wheel: zoom   ·   WASD: pan   ·   Any key clears   ·   ") +
            zoomLabel(camera_.scale);
        ui::drawText(window_, font_, hint, 10,
                     {layout_.canvas.size.x * 0.5f, canvasBottom - 31.0f},
                     alpha(theme.subtext, 0.82f), ui::HAlign::Center,
                     ui::VAlign::Middle);
    } else if (layout_.canvas.size.x >= 900.0f) {
        ui::drawText(window_, font_,
                     tr("滚轮缩放  ·  WASD 平移  ·  任意键清除",
                        "Wheel zoom  ·  WASD pan  ·  Any key clears"),
                     10, {layout_.canvas.size.x * 0.5f, canvasBottom - 31.0f},
                     alpha(theme.subtext, 0.82f), ui::HAlign::Center,
                     ui::VAlign::Middle);
    }
}

void App::drawZoomControls(const Theme& theme) {
    const auto drawButton = [&](const sf::FloatRect& rect, bool hovered) {
        ui::drawShadow(window_, rect, 10.0f, theme.shadow, {0.0f, 3.0f});
        ui::drawRoundedRect(window_, rect, 10.0f,
                            hovered ? theme.accentSoft : alpha(theme.card, 0.94f),
                            hovered ? alpha(theme.accent, 0.5f) : theme.cardBorder,
                            1.0f);
    };

    drawButton(layout_.zoomIn, ui::contains(layout_.zoomIn, mouse_));
    drawButton(layout_.zoomOut, ui::contains(layout_.zoomOut, mouse_));
    drawButton(layout_.zoomReset, ui::contains(layout_.zoomReset, mouse_));

    const sf::Vector2f plus = ui::centerOf(layout_.zoomIn);
    ui::drawPolyline(window_, {{plus.x - 7.0f, plus.y}, {plus.x + 7.0f, plus.y}},
                     theme.subtext, 1.5f);
    ui::drawPolyline(window_, {{plus.x, plus.y - 7.0f}, {plus.x, plus.y + 7.0f}},
                     theme.subtext, 1.5f);

    const sf::Vector2f minus = ui::centerOf(layout_.zoomOut);
    ui::drawPolyline(window_, {{minus.x - 7.0f, minus.y}, {minus.x + 7.0f, minus.y}},
                     theme.subtext, 1.5f);

    const sf::Vector2f reset = ui::centerOf(layout_.zoomReset);
    ui::drawCircle(window_, reset, 6.5f, sf::Color::Transparent, theme.subtext, 1.3f);
    ui::drawCircle(window_, reset, 1.6f, theme.subtext);
    for (int i = 0; i < 4; ++i) {
        const float angle = static_cast<float>(i) * 1.5707963f;
        const sf::Vector2f inner{reset.x + std::cos(angle) * 8.5f,
                                 reset.y + std::sin(angle) * 8.5f};
        const sf::Vector2f outer{reset.x + std::cos(angle) * 11.0f,
                                 reset.y + std::sin(angle) * 11.0f};
        ui::drawPolyline(window_, {inner, outer}, theme.subtext, 1.2f);
    }
}

void App::drawSettingsButton(const Theme& theme) {
    const bool hovered = ui::contains(layout_.settingsButton, mouse_);
    const sf::Color fill = settingsOpen_ ? theme.accentSoft
                                         : (hovered ? theme.hover : theme.card);
    const sf::Color border = settingsOpen_ ? alpha(theme.accent, 0.55f)
                                            : theme.cardBorder;
    ui::drawShadow(window_, layout_.settingsButton, 12.0f, theme.shadow, {0.0f, 3.0f});
    ui::drawRoundedRect(window_, layout_.settingsButton, 12.0f, fill, border, 1.0f);

    const float iconX = layout_.settingsButton.position.x + 16.0f;
    const float iconY = layout_.settingsButton.position.y + 20.0f;
    const std::array<float, 3> knobX{iconX + 3.0f, iconX + 9.0f, iconX + 5.0f};
    for (int i = 0; i < 3; ++i) {
        const float y = iconY + static_cast<float>(i - 1) * 6.0f;
        ui::drawPolyline(window_, {{iconX, y}, {iconX + 17.0f, y}},
                         settingsOpen_ ? theme.accent : theme.subtext, 1.2f);
        ui::drawCircle(window_, {knobX[i], y}, 2.1f,
                       settingsOpen_ ? theme.accent : theme.text);
    }
    ui::drawText(window_, font_, tr("设置", "Settings"), 13,
                 {layout_.settingsButton.position.x + 44.0f, iconY}, theme.text,
                 ui::HAlign::Left, ui::VAlign::Middle, sf::Text::Bold);
}

void App::drawBottomBar(const Theme& theme) {
    sf::VertexArray shadow(sf::PrimitiveType::Triangles, 6);
    const sf::FloatRect bar = layout_.bottomBar;
    const auto set = [&](std::size_t index, sf::Vector2f point, sf::Color color) {
        shadow[index] = sf::Vertex{point, color, {}};
    };
    const sf::Color clear = alpha(theme.shadow, 0.0f);
    const sf::Color deep = alpha(theme.shadow, 0.9f);
    set(0, {0.0f, bar.position.y - 10.0f}, clear);
    set(1, {bar.size.x, bar.position.y - 10.0f}, clear);
    set(2, {bar.size.x, bar.position.y}, deep);
    set(3, {0.0f, bar.position.y - 10.0f}, clear);
    set(4, {bar.size.x, bar.position.y}, deep);
    set(5, {0.0f, bar.position.y}, deep);
    window_.draw(shadow);

    sf::RectangleShape barShape({bar.size.x, bar.size.y});
    barShape.setPosition(bar.position);
    barShape.setFillColor(theme.bar);
    window_.draw(barShape);

    sf::RectangleShape topLine({bar.size.x, 1.0f});
    topLine.setPosition({0.0f, bar.position.y});
    topLine.setFillColor(theme.barBorder);
    window_.draw(topLine);

    const bool selectorHovered = ui::contains(layout_.selector, mouse_);
    ui::drawRoundedRect(window_, layout_.selector, 12.0f,
                        selectorHovered || dropdownOpen_ ? theme.hover : theme.inputBg,
                        dropdownOpen_ ? alpha(theme.accent, 0.65f)
                                      : theme.inputBorder,
                        dropdownOpen_ ? 1.5f : 1.0f);
    ui::drawText(window_, font_,
                 mode_ == ExpressionMode::Function ? tr("函数", "Function")
                                                   : tr("方程", "Equation"),
                 14,
                 {layout_.selector.position.x + 17.0f,
                  layout_.selector.position.y + layout_.selector.size.y * 0.5f},
                 theme.text, ui::HAlign::Left, ui::VAlign::Middle, sf::Text::Bold);
    const sf::Vector2f chevron{
        layout_.selector.position.x + layout_.selector.size.x - 17.0f,
        layout_.selector.position.y + layout_.selector.size.y * 0.5f};
    ui::drawPolyline(window_,
                     {{chevron.x - 4.0f, chevron.y - 2.0f}, {chevron.x, chevron.y + 3.0f},
                      {chevron.x + 4.0f, chevron.y - 2.0f}},
                     theme.subtext, 1.5f);

    const bool fieldHovered = ui::contains(layout_.inputField, mouse_);
    sf::Color fieldBorder = theme.inputBorder;
    if (inputError_) {
        fieldBorder = theme.danger;
    } else if (inputFocused_) {
        fieldBorder = theme.inputFocusBorder;
    } else if (fieldHovered) {
        fieldBorder = alpha(theme.accent, 0.55f);
    }
    if (inputFocused_) {
        ui::drawRoundedRect(window_, expanded(layout_.inputField, 2.5f), 15.0f,
                            alpha(inputError_ ? theme.danger : theme.accent, 0.12f));
    }
    ui::drawRoundedRect(window_, layout_.inputField, 12.0f, theme.inputBg, fieldBorder,
                        inputFocused_ ? 1.7f : 1.0f);

    const sf::Vector2f field = layout_.inputField.position;
    const sf::Vector2f fieldSize = layout_.inputField.size;
    float textX = field.x + 17.0f;
    if (mode_ == ExpressionMode::Function) {
        const std::string prefix = "f(x) =";
        ui::drawText(window_, font_, prefix, 15,
                     {textX, field.y + fieldSize.y * 0.5f}, theme.accent,
                     ui::HAlign::Left, ui::VAlign::Middle, sf::Text::Bold);
        textX += ui::textWidth(font_, prefix, 15, sf::Text::Bold) + 10.0f;
    }

    cursorByte_ = std::min(cursorByte_, input_.size());
    const float textRight = field.x + fieldSize.x - 14.0f;
    const float available = std::max(20.0f, textRight - textX);
    const float fullTextWidth = ui::textWidth(font_, input_, 15);
    const std::string prefixText = input_.substr(0, cursorByte_);
    const float caretTextX = ui::textWidth(font_, prefixText, 15);
    const float maxScroll = std::max(0.0f, fullTextWidth - available);

    if (inputFocused_ && !input_.empty()) {
        if (caretTextX - inputScroll_ < 4.0f) {
            inputScroll_ = std::max(0.0f, caretTextX - 4.0f);
        } else if (caretTextX - inputScroll_ > available - 16.0f) {
            inputScroll_ = caretTextX - available + 16.0f;
        }
        inputScroll_ = std::clamp(inputScroll_, 0.0f, maxScroll);
    } else if (!inputFocused_) {
        inputScroll_ = 0.0f;
    }
    if (input_.empty()) {
        inputScroll_ = 0.0f;
    }

    if (input_.empty() && !inputFocused_) {
        const std::string placeholder =
            mode_ == ExpressionMode::Function
                ? tr("输入函数，例如 x^2 - 4 或 sin(x)",
                     "Enter a function, e.g. x^2 - 4 or sin(x)")
                : tr("输入方程，例如 x^2 + y^2 = 4",
                     "Enter an equation, e.g. x^2 + y^2 = 4");
        ui::drawText(window_, font_, ui::ellipsize(font_, placeholder, 13, available),
                     13, {textX, field.y + fieldSize.y * 0.5f}, theme.muted,
                     ui::HAlign::Left, ui::VAlign::Middle);
    } else if (!input_.empty()) {
        const sf::Vector2u targetSize = window_.getSize();
        sf::View screenView = window_.getView();
        sf::View textView = screenView;
        textView.setScissor(
            sf::FloatRect({(textX - 2.0f) / static_cast<float>(targetSize.x),
                           (field.y + 5.0f) / static_cast<float>(targetSize.y)},
                          {(textRight - textX + 4.0f) /
                               static_cast<float>(targetSize.x),
                           (fieldSize.y - 10.0f) /
                               static_cast<float>(targetSize.y)}));
        window_.setView(textView);
        ui::drawText(window_, font_, input_, 15,
                     {textX - inputScroll_, field.y + fieldSize.y * 0.5f},
                     theme.text, ui::HAlign::Left, ui::VAlign::Middle);
        window_.setView(screenView);
    }

    if (inputFocused_ && std::fmod(cursorClock_, 1.1f) < 0.65f) {
        const float cursorX = std::clamp(textX + caretTextX - inputScroll_,
                                         textX, textRight);
        sf::RectangleShape cursor({1.7f, 19.0f});
        cursor.setPosition({cursorX, field.y + fieldSize.y * 0.5f - 9.5f});
        cursor.setFillColor(theme.accent);
        window_.draw(cursor);
    }

    const bool plotHovered = ui::contains(layout_.plotButton, mouse_);
    ui::drawShadow(window_, layout_.plotButton, 12.0f, alpha(theme.accent, 0.26f),
                   {0.0f, 4.0f});
    ui::drawRoundedRect(window_, layout_.plotButton, 12.0f,
                        plotHovered ? theme.accentHover : theme.accent);
    ui::drawText(window_, font_, tr("绘制", "Plot"), 14,
                 {layout_.plotButton.position.x + layout_.plotButton.size.x * 0.5f,
                  layout_.plotButton.position.y + layout_.plotButton.size.y * 0.5f},
                 theme.white, ui::HAlign::Center, ui::VAlign::Middle, sf::Text::Bold);

    const bool canClear = !plots_.empty() || !input_.empty();
    const bool clearHovered = ui::contains(layout_.clearButton, mouse_) && canClear;
    ui::drawRoundedRect(window_, layout_.clearButton, 12.0f,
                        clearHovered ? alpha(theme.danger, 0.09f) : theme.inputBg,
                        clearHovered ? alpha(theme.danger, 0.55f) : theme.inputBorder,
                        1.0f);
    ui::drawText(window_, font_, tr("清除", "Clear"), 13,
                 {layout_.clearButton.position.x + layout_.clearButton.size.x * 0.5f,
                  layout_.clearButton.position.y + layout_.clearButton.size.y * 0.5f},
                 canClear ? (clearHovered ? theme.danger : theme.subtext) : theme.muted,
                 ui::HAlign::Center, ui::VAlign::Middle);
}

void App::drawDropdown(const Theme& theme) {
    ui::drawShadow(window_, layout_.dropdown, 14.0f, theme.shadow, {0.0f, 8.0f});
    ui::drawRoundedRect(window_, layout_.dropdown, 14.0f, theme.card, theme.cardBorder,
                        1.0f);

    const auto drawOption = [&](const sf::FloatRect& rect, const std::string& title,
                                const std::string& detail, bool selected) {
        const bool hovered = ui::contains(rect, mouse_);
        if (hovered || selected) {
            ui::drawRoundedRect(window_, rect, 10.0f,
                                selected ? theme.accentSoft : theme.hover);
        }
        ui::drawText(window_, font_, title, 13,
                     {rect.position.x + 15.0f,
                      rect.position.y + rect.size.y * 0.5f - 7.0f},
                     selected ? theme.accent : theme.text, ui::HAlign::Left,
                     ui::VAlign::Middle, sf::Text::Bold);
        ui::drawText(window_, font_, detail, 10,
                     {rect.position.x + 15.0f,
                      rect.position.y + rect.size.y * 0.5f + 10.0f},
                     theme.subtext, ui::HAlign::Left, ui::VAlign::Middle);
        if (selected) {
            ui::drawCircle(window_,
                           {rect.position.x + rect.size.x - 17.0f,
                            rect.position.y + rect.size.y * 0.5f},
                           4.0f, theme.accent);
        }
    };

    drawOption(layout_.functionOption, tr("函数", "Function"), "f(x) = …",
               mode_ == ExpressionMode::Function);
    drawOption(layout_.equationOption, tr("方程", "Equation"), "F(x, y) = 0",
               mode_ == ExpressionMode::Equation);
}

void App::drawSettingsPanel(const Theme& theme) {
    const sf::FloatRect& panel = layout_.settingsPanel;
    ui::drawShadow(window_, panel, 20.0f, theme.shadow, {0.0f, 12.0f});
    ui::drawRoundedRect(window_, panel, 20.0f, theme.card, theme.cardBorder, 1.0f);

    const std::string panelTitle = tr("设置", "Settings");
    ui::drawText(window_, font_, panelTitle, 18,
                 {panel.position.x + 22.0f, panel.position.y + 27.0f}, theme.text,
                 ui::HAlign::Left, ui::VAlign::Middle, sf::Text::Bold);
    const float subtitleX =
        panel.position.x + 22.0f +
        ui::textWidth(font_, panelTitle, 18, sf::Text::Bold) + 8.0f;
    ui::drawText(window_, font_, tr("实时生效", "Live preview"), 9,
                 {subtitleX, panel.position.y + 29.0f}, alpha(theme.subtext, 0.8f),
                 ui::HAlign::Left, ui::VAlign::Middle);

    const auto drawSmallSegment = [&](const sf::FloatRect& rect, const std::string& text,
                                      bool active) {
        const bool hovered = ui::contains(rect, mouse_);
        const sf::FloatRect inner = {{rect.position.x + 3.0f, rect.position.y + 3.0f},
                                     {rect.size.x - 6.0f, rect.size.y - 6.0f}};
        if (active) {
            ui::drawRoundedRect(window_, inner, 7.0f, theme.accent);
        } else if (hovered) {
            ui::drawRoundedRect(window_, inner, 7.0f, theme.hover);
        }
        ui::drawText(window_, font_, text, 10,
                     {rect.position.x + rect.size.x * 0.5f,
                      rect.position.y + rect.size.y * 0.5f},
                     active ? theme.white : theme.subtext, ui::HAlign::Center,
                     ui::VAlign::Middle, active ? sf::Text::Bold : sf::Text::Regular);
    };

    ui::drawRoundedRect(window_, {{panel.position.x + 200.0f, panel.position.y + 12.0f},
                                  {94.0f, 30.0f}},
                        8.0f, theme.inputBg, theme.inputBorder, 1.0f);
    drawSmallSegment(layout_.languageZh, "中", settings_.language == Language::Chinese);
    drawSmallSegment(layout_.languageEn, "EN", settings_.language == Language::English);

    const bool closeHovered = ui::contains(layout_.settingsClose, mouse_);
    if (closeHovered) {
        ui::drawCircle(window_, ui::centerOf(layout_.settingsClose), 13.0f, theme.hover);
    }
    const sf::Vector2f close = ui::centerOf(layout_.settingsClose);
    ui::drawPolyline(window_, {{close.x - 4.0f, close.y - 4.0f},
                               {close.x + 4.0f, close.y + 4.0f}},
                     closeHovered ? theme.danger : theme.subtext, 1.5f);
    ui::drawPolyline(window_, {{close.x + 4.0f, close.y - 4.0f},
                               {close.x - 4.0f, close.y + 4.0f}},
                     closeHovered ? theme.danger : theme.subtext, 1.5f);

    ui::drawRoundedRect(window_, {{panel.position.x + 20.0f, panel.position.y + 58.0f},
                                  {320.0f, 36.0f}},
                        10.0f, theme.inputBg, theme.inputBorder, 1.0f);
    const auto drawTab = [&](const sf::FloatRect& rect, const std::string& text,
                             bool active) {
        const bool hovered = ui::contains(rect, mouse_);
        const sf::FloatRect inner = {{rect.position.x + 3.0f, rect.position.y + 3.0f},
                                     {rect.size.x - 6.0f, rect.size.y - 6.0f}};
        if (active) {
            ui::drawRoundedRect(window_, inner, 7.0f, theme.accentSoft);
        } else if (hovered) {
            ui::drawRoundedRect(window_, inner, 7.0f, theme.hover);
        }
        ui::drawText(window_, font_, text, 11,
                     {rect.position.x + rect.size.x * 0.5f,
                      rect.position.y + rect.size.y * 0.5f},
                     active ? theme.accent : theme.subtext, ui::HAlign::Center,
                     ui::VAlign::Middle, active ? sf::Text::Bold : sf::Text::Regular);
    };
    drawTab(layout_.tabAppearance, tr("外观", "Appearance"),
            settingsTab_ == SettingsTab::Appearance);
    drawTab(layout_.tabDrawing, tr("绘图", "Drawing"),
            settingsTab_ == SettingsTab::Drawing);

    sf::RectangleShape divider({panel.size.x - 40.0f, 1.0f});
    divider.setPosition({panel.position.x + 20.0f, panel.position.y + 102.0f});
    divider.setFillColor(theme.divider);
    window_.draw(divider);

    const auto section = [&](const std::string& text, float y) {
        ui::drawText(window_, font_, text, 10, {panel.position.x + 22.0f, y},
                     alpha(theme.subtext, 0.86f), ui::HAlign::Left,
                     ui::VAlign::Middle, sf::Text::Bold);
    };
    const auto drawToggle = [&](const sf::FloatRect& rect, bool on) {
        ui::drawRoundedRect(window_, rect, rect.size.y * 0.5f,
                            on ? theme.accent : theme.toggleOff);
        const float knobRadius = rect.size.y * 0.5f - 3.0f;
        const float knobX = on ? rect.position.x + rect.size.x - rect.size.y * 0.5f
                               : rect.position.x + rect.size.y * 0.5f;
        ui::drawCircle(window_, {knobX, rect.position.y + rect.size.y * 0.5f},
                       knobRadius, theme.white);
    };

    if (settingsTab_ == SettingsTab::Appearance) {
        section(tr("主题模式", "Theme mode"), panel.position.y + 122.0f);
        ui::drawRoundedRect(window_, {{panel.position.x + 20.0f, panel.position.y + 132.0f},
                                      {320.0f, 44.0f}},
                            10.0f, theme.inputBg, theme.inputBorder, 1.0f);
        const auto drawThemeHalf = [&](const sf::FloatRect& rect,
                                       const std::string& text, bool active) {
            const sf::FloatRect inner = {{rect.position.x + 4.0f, rect.position.y + 4.0f},
                                         {rect.size.x - 8.0f, rect.size.y - 8.0f}};
            const bool hovered = ui::contains(rect, mouse_);
            if (active) {
                ui::drawRoundedRect(window_, inner, 7.0f, theme.accent);
            } else if (hovered) {
                ui::drawRoundedRect(window_, inner, 7.0f, theme.hover);
            }
            ui::drawText(window_, font_, text, 11,
                         {rect.position.x + rect.size.x * 0.5f,
                          rect.position.y + rect.size.y * 0.5f},
                         active ? theme.white : theme.subtext, ui::HAlign::Center,
                         ui::VAlign::Middle,
                         active ? sf::Text::Bold : sf::Text::Regular);
        };
        drawThemeHalf(layout_.themeLight, tr("浅色", "Light"), !settings_.darkMode);
        drawThemeHalf(layout_.themeDark, tr("深色", "Dark"), settings_.darkMode);

        section(tr("主题配色", "Theme color"), panel.position.y + 190.0f);
        ui::drawText(window_, font_, lineColorHex(), 10,
                     {panel.position.x + 340.0f, panel.position.y + 190.0f},
                     theme.subtext, ui::HAlign::Right, ui::VAlign::Middle);

        for (std::size_t i = 0; i < layout_.swatches.size(); ++i) {
            const sf::Vector2f center = ui::centerOf(layout_.swatches[i]);
            const bool selected = presetColors()[i].r == settings_.lineColor.r &&
                                  presetColors()[i].g == settings_.lineColor.g &&
                                  presetColors()[i].b == settings_.lineColor.b;
            const bool hovered = ui::contains(expanded(layout_.swatches[i], 3.0f), mouse_);
            if (selected) {
                ui::drawCircle(window_, center, 13.5f, sf::Color::Transparent,
                               theme.accent, 2.0f);
            } else if (hovered) {
                ui::drawCircle(window_, center, 13.5f, sf::Color::Transparent,
                               alpha(theme.muted, 0.8f), 1.2f);
            }
            ui::drawCircle(window_, center, 10.0f, presetColors()[i]);
            if (selected) {
                ui::drawCircle(window_, center, 1.8f, theme.white);
            }
        }

        const std::array<std::string, 3> channelLabels{"R", "G", "B"};
        for (std::size_t i = 0; i < layout_.rgbSliders.size(); ++i) {
            const sf::FloatRect& track = layout_.rgbSliders[i];
            const int value = channelValue(settings_.lineColor, static_cast<int>(i));
            const float ratio = static_cast<float>(value) / 255.0f;
            ui::drawText(window_, font_, channelLabels[i], 10,
                         {track.position.x, panel.position.y + 254.0f},
                         channelColor(static_cast<int>(i)), ui::HAlign::Left,
                         ui::VAlign::Middle, sf::Text::Bold);
            ui::drawText(window_, font_, std::to_string(value), 9,
                         {track.position.x + track.size.x, panel.position.y + 254.0f},
                         theme.subtext, ui::HAlign::Right, ui::VAlign::Middle);
            ui::drawRoundedRect(window_, track, 3.0f, theme.toggleOff);
            ui::drawRoundedRect(window_,
                                {{track.position.x, track.position.y},
                                 {track.size.x * ratio, track.size.y}},
                                3.0f, channelColor(static_cast<int>(i)));
            ui::drawCircle(window_,
                           {track.position.x + track.size.x * ratio,
                            track.position.y + track.size.y * 0.5f},
                           5.0f, theme.white, channelColor(static_cast<int>(i)), 1.5f);
        }

        ui::drawText(window_, font_, tr("线条粗细", "Line width"), 12,
                     {panel.position.x + 24.0f, panel.position.y + 318.0f}, theme.text,
                     ui::HAlign::Left, ui::VAlign::Middle);
        const sf::FloatRect& widthTrack = layout_.lineWidthSlider;
        const float widthRatio = (settings_.lineWidth - 1.0f) / 5.0f;
        ui::drawRoundedRect(window_, widthTrack, widthTrack.size.y * 0.5f,
                            theme.toggleOff);
        ui::drawRoundedRect(window_,
                            {{widthTrack.position.x, widthTrack.position.y},
                             {widthTrack.size.x * widthRatio, widthTrack.size.y}},
                            widthTrack.size.y * 0.5f, theme.accent);
        const sf::Vector2f widthKnob{widthTrack.position.x + widthTrack.size.x * widthRatio,
                                     widthTrack.position.y + widthTrack.size.y * 0.5f};
        ui::drawCircle(window_, widthKnob, 7.5f, theme.white, theme.accent, 2.0f);
        ui::drawText(window_, font_, formatCoordinate(settings_.lineWidth, 10.0f), 10,
                     {panel.position.x + 340.0f, panel.position.y + 318.0f},
                     theme.subtext, ui::HAlign::Right, ui::VAlign::Middle);
        ui::drawText(window_, font_,
                     tr("选择颜色会同步改变窗口、图标与曲线",
                        "Recolors the window, icon and curves"),
                     9, {panel.position.x + 24.0f, panel.position.y + 360.0f},
                     alpha(theme.subtext, 0.68f), ui::HAlign::Left, ui::VAlign::Middle);
    } else {
        const bool autoHovered = ui::contains(layout_.autoClearRow, mouse_);
        if (autoHovered) {
            ui::drawRoundedRect(window_, layout_.autoClearRow, 9.0f,
                                alpha(theme.hover, 0.7f));
        }
        ui::drawText(window_, font_, tr("自动清除旧图像", "Auto clear old plots"), 12,
                     {panel.position.x + 24.0f, panel.position.y + 132.0f}, theme.text,
                     ui::HAlign::Left, ui::VAlign::Middle);
        ui::drawText(window_, font_,
                     tr("关闭后可将多条曲线叠加显示",
                        "Disable to keep multiple curves"),
                     9, {panel.position.x + 24.0f, panel.position.y + 147.0f},
                     alpha(theme.subtext, 0.72f), ui::HAlign::Left, ui::VAlign::Middle);
        drawToggle(layout_.autoClearToggle, settings_.autoClear);

        const bool animationHovered = ui::contains(layout_.animationRow, mouse_);
        if (animationHovered) {
            ui::drawRoundedRect(window_, layout_.animationRow, 9.0f,
                                alpha(theme.hover, 0.7f));
        }
        ui::drawText(window_, font_, tr("从左到右绘制动画", "Left-to-right animation"),
                     12, {panel.position.x + 24.0f, panel.position.y + 180.0f},
                     theme.text, ui::HAlign::Left, ui::VAlign::Middle);
        ui::drawText(window_, font_,
                     tr("新曲线按设置时长逐渐显示",
                        "New curves appear over the chosen duration"),
                     9, {panel.position.x + 24.0f, panel.position.y + 195.0f},
                     alpha(theme.subtext, 0.72f), ui::HAlign::Left,
                     ui::VAlign::Middle);
        drawToggle(layout_.animationToggle, settings_.animatePlot);

        const float durationRatio =
            (settings_.animationDuration - 0.2f) / 3.8f;
        const bool durationEnabled = settings_.animatePlot;
        ui::drawText(window_, font_, tr("完成时间", "Duration"), 11,
                     {panel.position.x + 24.0f, panel.position.y + 221.0f},
                     durationEnabled ? theme.text : theme.muted, ui::HAlign::Left,
                     ui::VAlign::Middle);
        const sf::FloatRect& durationTrack = layout_.animationDurationSlider;
        ui::drawRoundedRect(window_, durationTrack, durationTrack.size.y * 0.5f,
                            alpha(theme.toggleOff, durationEnabled ? 1.0f : 0.45f));
        ui::drawRoundedRect(window_,
                            {{durationTrack.position.x, durationTrack.position.y},
                             {durationTrack.size.x * durationRatio,
                              durationTrack.size.y}},
                            durationTrack.size.y * 0.5f,
                            alpha(theme.accent, durationEnabled ? 1.0f : 0.4f));
        ui::drawCircle(window_,
                       {durationTrack.position.x + durationTrack.size.x * durationRatio,
                        durationTrack.position.y + durationTrack.size.y * 0.5f},
                       5.0f, durationEnabled ? theme.white : alpha(theme.white, 0.5f),
                       alpha(theme.accent, durationEnabled ? 1.0f : 0.35f), 1.5f);
        std::ostringstream durationText;
        durationText << std::fixed << std::setprecision(1) << settings_.animationDuration
                     << "s";
        ui::drawText(window_, font_, durationText.str(), 9,
                     {panel.position.x + 340.0f, panel.position.y + 221.0f},
                     durationEnabled ? theme.subtext : theme.muted,
                     ui::HAlign::Right, ui::VAlign::Middle);

        section(tr("缩放模式", "Zoom mode"), panel.position.y + 249.0f);
        ui::drawRoundedRect(window_, {{panel.position.x + 20.0f, panel.position.y + 264.0f},
                                      {320.0f, 42.0f}},
                            10.0f, theme.inputBg, theme.inputBorder, 1.0f);
        const auto drawZoomOption = [&](const sf::FloatRect& rect,
                                        const std::string& text, bool active) {
            const sf::FloatRect inner = {{rect.position.x + 4.0f, rect.position.y + 4.0f},
                                         {rect.size.x - 8.0f, rect.size.y - 8.0f}};
            const bool hovered = ui::contains(rect, mouse_);
            if (active) {
                ui::drawRoundedRect(window_, inner, 7.0f, theme.accent);
            } else if (hovered) {
                ui::drawRoundedRect(window_, inner, 7.0f, theme.hover);
            }
            ui::drawText(window_, font_, text, 9,
                         {rect.position.x + rect.size.x * 0.5f,
                          rect.position.y + rect.size.y * 0.5f},
                         active ? theme.white : theme.subtext, ui::HAlign::Center,
                         ui::VAlign::Middle,
                         active ? sf::Text::Bold : sf::Text::Regular);
        };
        drawZoomOption(layout_.zoomModeMouse, tr("鼠标", "Mouse"),
                       settings_.zoomMode == ZoomMode::Mouse);
        drawZoomOption(layout_.zoomModeOrigin, tr("原点", "Origin"),
                       settings_.zoomMode == ZoomMode::Origin);
        drawZoomOption(layout_.zoomModeWindow, tr("窗口", "Window"),
                       settings_.zoomMode == ZoomMode::WindowCenter);

        const std::array<std::string, 3> tileLabels{
            tr("网格", "Grid"), tr("刻度数字", "Ticks"), tr("十字准星", "Crosshair")};
        const std::array<bool, 3> tileStates{
            settings_.showGrid, settings_.showTickLabels, settings_.showCrosshair};
        for (std::size_t i = 0; i < layout_.featureTiles.size(); ++i) {
            const sf::FloatRect& tile = layout_.featureTiles[i];
            const bool hovered = ui::contains(tile, mouse_);
            ui::drawRoundedRect(window_, tile, 10.0f,
                                tileStates[i] ? theme.accentSoft
                                              : (hovered ? theme.hover : theme.inputBg),
                                tileStates[i] ? alpha(theme.accent, 0.55f)
                                              : theme.inputBorder,
                                tileStates[i] ? 1.4f : 1.0f);
            if (tileStates[i]) {
                ui::drawCircle(window_, {tile.position.x + tile.size.x - 12.0f,
                                         tile.position.y + 11.0f},
                               3.0f, theme.accent);
            }
            ui::drawText(window_, font_, tileLabels[i], 11,
                         {tile.position.x + tile.size.x * 0.5f,
                          tile.position.y + tile.size.y * 0.5f + 2.0f},
                         tileStates[i] ? theme.accent : theme.subtext,
                         ui::HAlign::Center, ui::VAlign::Middle,
                         tileStates[i] ? sf::Text::Bold : sf::Text::Regular);
        }
        ui::drawText(window_, font_,
                     tr("将鼠标靠近曲线可吸附并显示坐标",
                        "Move close to a curve to snap and inspect coordinates"),
                     9, {panel.position.x + 24.0f, panel.position.y + 392.0f},
                     alpha(theme.subtext, 0.68f), ui::HAlign::Left,
                     ui::VAlign::Middle);
    }

    sf::RectangleShape bottomDivider({panel.size.x - 40.0f, 1.0f});
    bottomDivider.setPosition({panel.position.x + 20.0f, panel.position.y + 438.0f});
    bottomDivider.setFillColor(theme.divider);
    window_.draw(bottomDivider);

    const bool resetHovered = ui::contains(layout_.resetButton, mouse_);
    ui::drawRoundedRect(window_, layout_.resetButton, 10.0f,
                        resetHovered ? theme.accentSoft : theme.inputBg,
                        resetHovered ? alpha(theme.accent, 0.5f) : theme.inputBorder,
                        1.0f);
    ui::drawText(window_, font_, tr("恢复到初始状态", "Reset to defaults"), 12,
                 {ui::centerOf(layout_.resetButton).x,
                  ui::centerOf(layout_.resetButton).y},
                 resetHovered ? theme.accent : theme.text, ui::HAlign::Center,
                 ui::VAlign::Middle, sf::Text::Bold);
}

void App::updateSnapPoint() {
    SnapPoint next;
    if (!settingsOpen_ && !dropdownOpen_ && !draggingView_ &&
        dragTarget_ == DragTarget::None && window_.hasFocus() &&
        isMouseOverCanvas(mouse_) && !plots_.empty()) {
        const SnapResult result =
            graph_.findSnapPoint(camera_, plots_, mouse_, 18.0f);
        if (result.valid) {
            next.valid = true;
            next.screen = result.screen;
            next.world = result.world;
            next.color = result.color;
        }
    }
    snap_ = next;
}

void App::updateCustomCursorVisibility() {
    const bool shouldHide = snap_.valid && window_.hasFocus();
    if (shouldHide == customCursorHidden_) {
        return;
    }
    customCursorHidden_ = shouldHide;
    window_.setMouseCursorVisible(!shouldHide);
}

void App::drawSnapPoint(const Theme& theme) {
    if (!snap_.valid) {
        return;
    }

    const sf::Vector2f point = snap_.screen;
    const sf::Color accent = snap_.color;
    ui::drawCircle(window_, point, 10.0f, alpha(accent, 0.16f));
    ui::drawCircle(window_, point, 5.2f, accent, theme.white, 1.8f);
    ui::drawCircle(window_, point, 1.5f, theme.white);
    ui::drawPolyline(window_, {{point.x - 11.0f, point.y}, {point.x - 7.0f, point.y}},
                     accent, 1.4f);
    ui::drawPolyline(window_, {{point.x + 7.0f, point.y}, {point.x + 11.0f, point.y}},
                     accent, 1.4f);
    ui::drawPolyline(window_, {{point.x, point.y - 11.0f}, {point.x, point.y - 7.0f}},
                     accent, 1.4f);
    ui::drawPolyline(window_, {{point.x, point.y + 7.0f}, {point.x, point.y + 11.0f}},
                     accent, 1.4f);

    const std::string coordinates =
        "(" + formatCoordinate(snap_.world.x, camera_.scale) + ", " +
        formatCoordinate(snap_.world.y, camera_.scale) + ")";
    const float textWidth = ui::textWidth(font_, coordinates, 11);
    const float boxWidth = textWidth + 20.0f;
    const float boxHeight = 27.0f;
    float boxX = point.x + 15.0f;
    float boxY = point.y - boxHeight - 13.0f;

    if (boxX + boxWidth > camera_.canvas.position.x + camera_.canvas.size.x - 8.0f) {
        boxX = point.x - boxWidth - 15.0f;
    }
    if (boxY < camera_.canvas.position.y + 8.0f) {
        boxY = point.y + 15.0f;
    }
    boxX = std::clamp(boxX, camera_.canvas.position.x + 8.0f,
                      camera_.canvas.position.x + camera_.canvas.size.x - boxWidth - 8.0f);
    boxY = std::clamp(boxY, camera_.canvas.position.y + 8.0f,
                      camera_.canvas.position.y + camera_.canvas.size.y - boxHeight - 8.0f);

    const sf::FloatRect box{{boxX, boxY}, {boxWidth, boxHeight}};
    ui::drawShadow(window_, box, 9.0f, alpha(theme.shadow, 0.85f), {0.0f, 4.0f});
    ui::drawRoundedRect(window_, box, 8.0f, alpha(theme.tooltipBg, 0.97f),
                        alpha(accent, 0.6f), 1.0f);
    ui::drawText(window_, font_, coordinates, 11,
                 {box.position.x + 10.0f, box.position.y + box.size.y * 0.5f},
                 theme.tooltipText, ui::HAlign::Left, ui::VAlign::Middle,
                 sf::Text::Bold);
}

void App::drawToast(const Theme& theme) {
    if (toast_.remaining <= 0.0f || toast_.text.empty()) {
        return;
    }

    const float age = toast_.duration - toast_.remaining;
    const float fadeIn = ui::clamp01(age / 0.14f);
    const float fadeOut = ui::clamp01(toast_.remaining / 0.32f);
    const float opacity = fadeIn * fadeOut;
    if (opacity <= 0.001f) {
        return;
    }

    const float widthLimit = layout_.canvas.size.x - 80.0f;
    const std::string text = ui::ellipsize(font_, toast_.text, 12, widthLimit - 58.0f);
    const float width = std::min(widthLimit, ui::textWidth(font_, text, 12) + 58.0f);
    const float height = 38.0f;
    const sf::FloatRect box{
        {layout_.canvas.size.x * 0.5f - width * 0.5f,
         layout_.canvas.position.y + layout_.canvas.size.y - 66.0f +
             (1.0f - fadeIn) * 6.0f},
        {width, height}};

    sf::Color kindColor = theme.accent;
    if (toast_.kind == ToastKind::Success) {
        kindColor = theme.success;
    } else if (toast_.kind == ToastKind::Error) {
        kindColor = theme.danger;
    }

    sf::Color shadow = alpha(theme.shadow, opacity);
    sf::Color surface = alpha(theme.card, 0.98f * opacity);
    sf::Color border = alpha(kindColor, 0.35f * opacity);
    sf::Color textColor = alpha(theme.text, opacity);
    sf::Color iconColor = alpha(kindColor, opacity);

    ui::drawShadow(window_, box, 12.0f, shadow, {0.0f, 6.0f});
    ui::drawRoundedRect(window_, box, 12.0f, surface, border, 1.0f);
    const sf::Vector2f iconCenter{box.position.x + 22.0f,
                                  box.position.y + box.size.y * 0.5f};
    ui::drawCircle(window_, iconCenter, 9.0f, iconColor);

    if (toast_.kind == ToastKind::Success) {
        ui::drawPolyline(window_,
                         {{iconCenter.x - 4.0f, iconCenter.y},
                          {iconCenter.x - 1.0f, iconCenter.y + 3.0f},
                          {iconCenter.x + 4.5f, iconCenter.y - 3.5f}},
                         alpha(theme.white, opacity), 1.6f);
    } else if (toast_.kind == ToastKind::Error) {
        ui::drawPolyline(window_,
                         {{iconCenter.x - 3.5f, iconCenter.y - 3.5f},
                          {iconCenter.x + 3.5f, iconCenter.y + 3.5f}},
                         alpha(theme.white, opacity), 1.6f);
        ui::drawPolyline(window_,
                         {{iconCenter.x + 3.5f, iconCenter.y - 3.5f},
                          {iconCenter.x - 3.5f, iconCenter.y + 3.5f}},
                         alpha(theme.white, opacity), 1.6f);
    } else {
        ui::drawText(window_, font_, "i", 11, iconCenter, alpha(theme.white, opacity),
                     ui::HAlign::Center, ui::VAlign::Middle, sf::Text::Bold);
    }

    ui::drawText(window_, font_, text, 12,
                 {box.position.x + 39.0f, box.position.y + box.size.y * 0.5f},
                 textColor, ui::HAlign::Left, ui::VAlign::Middle);
}

void App::submitExpression() {
    if (input_.empty()) {
        inputError_ = true;
        inputFocused_ = true;
        cursorByte_ = 0;
        showToast(tr("请先输入一个函数或方程",
                     "Enter a function or equation first"),
                  ToastKind::Error, 3.2f);
        return;
    }

    ParseResult result = parse(input_, mode_, settings_.language == Language::English);
    if (!result.ok()) {
        inputError_ = true;
        inputFocused_ = true;
        cursorByte_ = std::min(cursorByte_, input_.size());
        showToast(result.error, ToastKind::Error, 4.0f);
        return;
    }

    PlotItem item;
    item.expression = *result.expression;
    item.equation = mode_ == ExpressionMode::Equation;
    item.color = settings_.lineColor;
    item.lineWidth = settings_.lineWidth;
    item.reveal = settings_.animatePlot ? 0.0f : 1.0f;
    item.animationTime = settings_.animatePlot ? 0.0f : -1.0f;
    item.animationDuration = settings_.animationDuration;

    std::string normalized = result.normalized;
    if (mode_ == ExpressionMode::Function) {
        const std::size_t equals = normalized.find('=');
        if (equals != std::string::npos) {
            normalized = normalized.substr(equals + 1);
        }
        item.label = "f(x) = " + prettyMath(normalized);
    } else {
        item.label = prettyMath(normalized);
    }

    if (settings_.autoClear) {
        plots_.clear();
        layout_.legends.clear();
    } else if (plots_.size() >= 6) {
        plots_.erase(plots_.begin());
        layout_.legends.clear();
    }
    plots_.push_back(std::move(item));

    inputFocused_ = false;
    inputError_ = false;
    cursorByte_ = input_.size();
    cursorClock_ = 0.0f;
    inputScroll_ = 0.0f;
    const std::string message =
        settings_.autoClear
            ? tr("已绘制 · 失焦时任意键可清除",
                 "Plotted. Press any key to clear")
            : (settings_.language == Language::English
                   ? "Curve added. Total: " + std::to_string(plots_.size())
                   : "已添加曲线 · 共 " + std::to_string(plots_.size()) + " 条");
    showToast(message, ToastKind::Success, 2.4f);
}

void App::clearPlots(bool silent) {
    plots_.clear();
    layout_.legends.clear();
    snap_ = SnapPoint{};
    updateCustomCursorVisibility();
    if (!silent) {
        showToast(tr("图像已清除", "Graph cleared"), ToastKind::Info, 1.8f);
    }
}

void App::clearInputAndFocus() {
    input_.clear();
    cursorByte_ = 0;
    inputScroll_ = 0.0f;
    inputError_ = false;
    inputFocused_ = true;
    cursorClock_ = 0.0f;
}

void App::resetAll() {
    settings_ = Settings{};
    mode_ = ExpressionMode::Function;
    input_.clear();
    cursorByte_ = 0;
    inputScroll_ = 0.0f;
    inputFocused_ = false;
    inputError_ = false;
    cursorClock_ = 0.0f;
    plots_.clear();
    layout_.legends.clear();
    snap_ = SnapPoint{};
    dropdownOpen_ = false;
    settingsOpen_ = false;
    settingsTab_ = SettingsTab::Appearance;
    draggingView_ = false;
    dragTarget_ = DragTarget::None;
    hasInteracted_ = true;
    camera_.reset();
    updateWindowTitle();
    window_.setMouseCursorVisible(true);
    customCursorHidden_ = false;
    showToast(tr("已恢复到初始状态", "Restored to defaults"),
              ToastKind::Success, 2.4f);
}

void App::setMode(ExpressionMode mode) {
    if (mode_ == mode) {
        return;
    }
    mode_ = mode;
    input_.clear();
    cursorByte_ = 0;
    inputScroll_ = 0.0f;
    inputFocused_ = true;
    inputError_ = false;
    cursorClock_ = 0.0f;
}

void App::setLanguage(Language language) {
    if (settings_.language == language) {
        return;
    }
    settings_.language = language;
    updateWindowTitle();
    showToast(language == Language::English ? "Language: English" : "语言：中文",
              ToastKind::Info, 1.8f);
}

void App::setZoomMode(ZoomMode mode) {
    settings_.zoomMode = mode;
    if (mode == ZoomMode::Mouse) {
        showToast(tr("缩放模式：以鼠标为中心", "Zoom mode: around mouse"),
                  ToastKind::Info, 1.8f);
    } else if (mode == ZoomMode::Origin) {
        showToast(tr("缩放模式：以原点为中心", "Zoom mode: around origin"),
                  ToastKind::Info, 1.8f);
    } else {
        showToast(tr("缩放模式：以窗口为中心", "Zoom mode: around window"),
                  ToastKind::Info, 1.8f);
    }
}

sf::Vector2f App::zoomAnchor(sf::Vector2f mousePosition) const {
    switch (settings_.zoomMode) {
    case ZoomMode::Mouse:
        return mousePosition;
    case ZoomMode::Origin:
        return camera_.origin;
    case ZoomMode::WindowCenter:
    default:
        return ui::centerOf(camera_.canvas);
    }
}

void App::finishRunningAnimations() {
    for (PlotItem& plot : plots_) {
        plot.reveal = 1.0f;
        plot.animationTime = -1.0f;
    }
}

void App::setLineColor(sf::Color color) {
    settings_.lineColor = color;
    applyLineColorToLatest();
}

void App::applyLineColorToLatest() {
    if (!plots_.empty()) {
        plots_.back().color = settings_.lineColor;
    }
}

void App::showToast(std::string text, ToastKind kind, float duration) {
    toast_.text = std::move(text);
    toast_.kind = kind;
    toast_.duration = duration;
    toast_.remaining = duration;
}

void App::updateLineWidthFromMouse(float mouseX) {
    const sf::FloatRect& track = layout_.lineWidthSlider;
    const float ratio = ui::clamp01((mouseX - track.position.x) / track.size.x);
    const float width = std::round((1.0f + ratio * 5.0f) * 10.0f) / 10.0f;
    settings_.lineWidth = width;
    if (!plots_.empty()) {
        plots_.back().lineWidth = width;
    }
}

void App::updateAnimationDurationFromMouse(float mouseX) {
    const sf::FloatRect& track = layout_.animationDurationSlider;
    const float ratio = ui::clamp01((mouseX - track.position.x) / track.size.x);
    const float duration =
        std::round((0.2f + ratio * 3.8f) * 10.0f) / 10.0f;
    settings_.animationDuration = duration;
}

void App::updateColorFromMouse(float mouseX) {
    int channel = 0;
    if (dragTarget_ == DragTarget::ColorGreen) {
        channel = 1;
    } else if (dragTarget_ == DragTarget::ColorBlue) {
        channel = 2;
    }
    const sf::FloatRect& track = layout_.rgbSliders[static_cast<std::size_t>(channel)];
    const float ratio = ui::clamp01((mouseX - track.position.x) / track.size.x);
    const int value = static_cast<int>(std::round(ratio * 255.0f));
    setLineColor(withChannel(settings_.lineColor, channel, value));
}

void App::updateSliderFromMouse(float mouseX) {
    if (dragTarget_ == DragTarget::LineWidth) {
        updateLineWidthFromMouse(mouseX);
    } else if (dragTarget_ == DragTarget::AnimationDuration) {
        updateAnimationDurationFromMouse(mouseX);
    } else if (dragTarget_ != DragTarget::None) {
        updateColorFromMouse(mouseX);
    }
}

std::string App::lineColorHex() const {
    return colorToHex(settings_.lineColor);
}

bool App::isMouseOverUi(sf::Vector2f point) const {
    if (ui::contains(layout_.bottomBar, point) ||
        ui::contains(layout_.brandLogo, point) ||
        ui::contains(layout_.settingsButton, point) ||
        ui::contains(layout_.zoomIn, point) ||
        ui::contains(layout_.zoomOut, point) ||
        ui::contains(layout_.zoomReset, point) ||
        ui::contains(layout_.infoPill, point)) {
        return true;
    }
    for (const LegendHit& legend : layout_.legends) {
        if (ui::contains(legend.chip, point)) {
            return true;
        }
    }
    if (settingsOpen_ && ui::contains(layout_.settingsPanel, point)) {
        return true;
    }
    if (dropdownOpen_ && ui::contains(layout_.dropdown, point)) {
        return true;
    }
    return false;
}

bool App::isMouseOverCanvas(sf::Vector2f point) const {
    return ui::contains(layout_.canvas, point) && !isMouseOverUi(point);
}

std::size_t App::previousUtf8Boundary(const std::string& text,
                                      std::size_t position) {
    if (position == 0 || text.empty()) {
        return 0;
    }
    std::size_t index = std::min(position, text.size()) - 1;
    while (index > 0 &&
           (static_cast<unsigned char>(text[index]) & 0xC0) == 0x80) {
        --index;
    }
    return index;
}

std::size_t App::nextUtf8Boundary(const std::string& text,
                                  std::size_t position) {
    if (position >= text.size()) {
        return text.size();
    }
    std::size_t index = position + 1;
    while (index < text.size() &&
           (static_cast<unsigned char>(text[index]) & 0xC0) == 0x80) {
        ++index;
    }
    return index;
}

std::string App::appendUtf8(std::string text, char32_t codepoint) {
    if (codepoint <= 0x7F) {
        text.push_back(static_cast<char>(codepoint));
    } else if (codepoint <= 0x7FF) {
        text.push_back(static_cast<char>(0xC0 | (codepoint >> 6)));
        text.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    } else if (codepoint <= 0xFFFF) {
        text.push_back(static_cast<char>(0xE0 | (codepoint >> 12)));
        text.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
        text.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    } else {
        text.push_back(static_cast<char>(0xF0 | (codepoint >> 18)));
        text.push_back(static_cast<char>(0x80 | ((codepoint >> 12) & 0x3F)));
        text.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
        text.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    }
    return text;
}

void App::popUtf8(std::string& text) {
    if (text.empty()) {
        return;
    }
    std::size_t index = text.size() - 1;
    while (index > 0 && (static_cast<unsigned char>(text[index]) & 0xC0) == 0x80) {
        --index;
    }
    text.erase(index);
}

} // namespace fp
