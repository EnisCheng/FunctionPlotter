#pragma once

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

namespace fp {

namespace detail {
struct Node;
}

enum class ExpressionMode {
    Function,
    Equation
};

class Expression;
struct ParseResult;

/// A parsed, immutable mathematical expression.
///
/// Function mode accepts a single variable x.
/// Equation mode accepts variables x and y and evaluates the implicit
/// relation lhs(x, y) - rhs(x, y) = 0.
class Expression {
public:
    Expression() = default;

    [[nodiscard]] double evaluate(double x, double y = 0.0) const;
    [[nodiscard]] bool usesX() const noexcept { return usesX_; }
    [[nodiscard]] bool usesY() const noexcept { return usesY_; }
    [[nodiscard]] bool valid() const noexcept { return root_ != nullptr; }

private:
    Expression(std::shared_ptr<const detail::Node> root, bool usesX, bool usesY);

    std::shared_ptr<const detail::Node> root_;
    bool usesX_{false};
    bool usesY_{false};

    friend ParseResult parse(std::string_view input, ExpressionMode mode, bool english);
};

struct ParseResult {
    std::optional<Expression> expression;
    std::string normalized;
    std::string error;
    std::size_t errorPosition{0};

    [[nodiscard]] bool ok() const noexcept { return expression.has_value(); }
};

/// Parse a user expression. Discard `expression` and show `error` when !ok().
[[nodiscard]] ParseResult parse(std::string_view input,
                                ExpressionMode mode,
                                bool english = false);

/// Convert caret powers and common ASCII spellings to compact Unicode labels.
[[nodiscard]] std::string prettyMath(const std::string& normalized);

} // namespace fp
