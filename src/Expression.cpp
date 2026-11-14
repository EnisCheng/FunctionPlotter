#include "Expression.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace fp {
namespace {

const char* tr(bool english, const char* chinese, const char* englishText) {
    return english ? englishText : chinese;
}

struct ParseError {
    std::string message;
    std::size_t position;
};

void appendUtf8(std::string& out, char32_t cp) {
    if (cp <= 0x7F) {
        out.push_back(static_cast<char>(cp));
    } else if (cp <= 0x7FF) {
        out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp <= 0xFFFF) {
        out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
}

char32_t decodeUtf8(std::string_view text, std::size_t& index) {
    const auto first = static_cast<unsigned char>(text[index]);
    if (first < 0x80) {
        ++index;
        return first;
    }

    int extra = 0;
    char32_t value = 0;
    if ((first & 0xE0) == 0xC0) {
        extra = 1;
        value = first & 0x1F;
    } else if ((first & 0xF0) == 0xE0) {
        extra = 2;
        value = first & 0x0F;
    } else if ((first & 0xF8) == 0xF0) {
        extra = 3;
        value = first & 0x07;
    } else {
        ++index;
        return 0xFFFD;
    }

    ++index;
    for (int i = 0; i < extra; ++i) {
        if (index >= text.size()) {
            return 0xFFFD;
        }
        const auto next = static_cast<unsigned char>(text[index]);
        if ((next & 0xC0) != 0x80) {
            return 0xFFFD;
        }
        value = (value << 6) | (next & 0x3F);
        ++index;
    }
    return value;
}

bool isSpace(char32_t cp) {
    return cp == U' ' || cp == U'\t' || cp == U'\r' || cp == U'\n' || cp == 0x3000;
}

std::string normalizeInput(std::string_view input) {
    std::string out;
    out.reserve(input.size() + 8);
    std::size_t i = 0;

    while (i < input.size()) {
        char32_t cp = decodeUtf8(input, i);

        // Full-width ASCII -> ASCII.
        if (cp >= 0xFF01 && cp <= 0xFF5E) {
            cp = cp - 0xFF01 + 0x21;
        }
        if (cp == 0x3000) {
            continue;
        }

        switch (cp) {
        case U'×':
        case U'·':
        case U'⋅':
            out.push_back('*');
            break;
        case U'÷':
            out.push_back('/');
            break;
        case U'−':
        case U'–':
        case U'—':
            out.push_back('-');
            break;
        case U'π':
            out += "pi";
            break;
        case U'τ':
            out += "tau";
            break;
        case U'√':
            out += "sqrt";
            break;
        case U'∛':
            out += "cbrt";
            break;
        case U'²':
            out += "^2";
            break;
        case U'³':
            out += "^3";
            break;
        case U'¹':
            out += "^1";
            break;
        case U'⁰':
            out += "^0";
            break;
        case U'⁴':
            out += "^4";
            break;
        case U'⁵':
            out += "^5";
            break;
        case U'⁶':
            out += "^6";
            break;
        case U'⁷':
            out += "^7";
            break;
        case U'⁸':
            out += "^8";
            break;
        case U'⁹':
            out += "^9";
            break;
        case U'（':
            out.push_back('(');
            break;
        case U'）':
            out.push_back(')');
            break;
        case U'＝':
            out.push_back('=');
            break;
        case U'＋':
            out.push_back('+');
            break;
        case U'－':
            out.push_back('-');
            break;
        default:
            if (isSpace(cp)) {
                break;
            }
            if (cp < 0x80) {
                out.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(cp))));
            } else {
                appendUtf8(out, cp);
            }
            break;
        }
    }
    return out;
}

enum class TokenKind {
    Number,
    Identifier,
    Plus,
    Minus,
    Star,
    Slash,
    Caret,
    LParen,
    RParen,
    Pipe,
    End
};

struct Token {
    TokenKind kind{TokenKind::End};
    std::string text;
    double number{0.0};
    std::size_t position{0};
};

bool isIdentifierStart(char c) {
    return std::isalpha(static_cast<unsigned char>(c)) || c == '_';
}

bool isIdentifierChar(char c) {
    return std::isalnum(static_cast<unsigned char>(c)) || c == '_';
}

bool isKnownWord(std::string_view word) {
    static constexpr std::array<std::string_view, 37> words{
        "x",      "y",      "e",      "pi",     "tau",    "sin",    "cos",
        "tan",    "asin",   "acos",   "atan",   "arcsin", "arccos", "arctan",
        "sinh",   "cosh",   "tanh",   "sqrt",   "cbrt",   "abs",    "exp",
        "ln",     "log",    "log10",  "lg",     "log2",   "floor",  "ceil",
        "round",  "sign",   "sgn",    "pow",    "min",    "max",    "mod",
        "rad",    "deg"};
    return std::find(words.begin(), words.end(), word) != words.end();
}

std::vector<Token> lex(std::string_view text, std::size_t baseOffset, bool english) {
    std::vector<Token> tokens;
    tokens.reserve(text.size() / 2 + 4);
    std::size_t i = 0;

    while (i < text.size()) {
        const char c = text[i];
        const std::size_t start = i;

        if (isSpace(static_cast<unsigned char>(c))) {
            ++i;
            continue;
        }

        auto simple = [&](TokenKind kind, std::size_t length = 1) {
            Token token;
            token.kind = kind;
            token.position = baseOffset + start;
            token.text = std::string(text.substr(start, length));
            tokens.push_back(std::move(token));
            i += length;
        };

        switch (c) {
        case '+':
            simple(TokenKind::Plus);
            continue;
        case '-':
            simple(TokenKind::Minus);
            continue;
        case '*':
            simple(TokenKind::Star);
            continue;
        case '/':
            simple(TokenKind::Slash);
            continue;
        case '^':
            simple(TokenKind::Caret);
            continue;
        case '(':
            simple(TokenKind::LParen);
            continue;
        case ')':
            simple(TokenKind::RParen);
            continue;
        case '|':
            simple(TokenKind::Pipe);
            continue;
        default:
            break;
        }

        if (std::isdigit(static_cast<unsigned char>(c)) || c == '.') {
            bool sawDigit = false;
            while (i < text.size() && std::isdigit(static_cast<unsigned char>(text[i]))) {
                sawDigit = true;
                ++i;
            }
            if (i < text.size() && text[i] == '.') {
                ++i;
                while (i < text.size() && std::isdigit(static_cast<unsigned char>(text[i]))) {
                    sawDigit = true;
                    ++i;
                }
            }
            if (!sawDigit) {
                throw ParseError{tr(english, "无法识别小数点", "Invalid decimal point"),
                                 baseOffset + start};
            }
            if (i < text.size() && (text[i] == 'e' || text[i] == 'E')) {
                std::size_t exponentStart = i;
                ++i;
                if (i < text.size() && (text[i] == '+' || text[i] == '-')) {
                    ++i;
                }
                bool exponentDigit = false;
                while (i < text.size() && std::isdigit(static_cast<unsigned char>(text[i]))) {
                    exponentDigit = true;
                    ++i;
                }
                if (!exponentDigit) {
                    i = exponentStart;
                }
            }

            const std::string literal(text.substr(start, i - start));
            char* end = nullptr;
            const double value = std::strtod(literal.c_str(), &end);
            if (end == literal.c_str() || *end != '\0') {
                throw ParseError{tr(english, "数字格式不正确", "Invalid number"),
                                 baseOffset + start};
            }

            Token token;
            token.kind = TokenKind::Number;
            token.text = literal;
            token.number = value;
            token.position = baseOffset + start;
            tokens.push_back(std::move(token));
            continue;
        }

        if (isIdentifierStart(c)) {
            ++i;
            while (i < text.size() && isIdentifierChar(text[i])) {
                ++i;
            }
            const std::string word(text.substr(start, i - start));

            // "xy" is a very common shorthand. Split only when every character
            // is a variable, so real words still produce a useful error.
            const bool splittable = !isKnownWord(word) && word.size() > 1 &&
                                    std::all_of(word.begin(), word.end(), [](char ch) {
                                        return ch == 'x' || ch == 'y';
                                    });
            if (splittable) {
                for (std::size_t k = 0; k < word.size(); ++k) {
                    Token token;
                    token.kind = TokenKind::Identifier;
                    token.text = std::string(1, word[k]);
                    token.position = baseOffset + start + k;
                    tokens.push_back(std::move(token));
                }
            } else {
                Token token;
                token.kind = TokenKind::Identifier;
                token.text = word;
                token.position = baseOffset + start;
                tokens.push_back(std::move(token));
            }
            continue;
        }

        std::string character;
        if (c >= 0 && static_cast<unsigned char>(c) < 0x80) {
            character.push_back(c);
        } else {
            std::size_t j = i;
            appendUtf8(character, decodeUtf8(text, j));
        }
        throw ParseError{std::string(tr(english, "无法识别字符“", "Unrecognized character “")) +
                             character + "”",
                         baseOffset + start};
    }

    Token end;
    end.kind = TokenKind::End;
    end.position = baseOffset + text.size();
    tokens.push_back(std::move(end));
    return tokens;
}

enum class Function {
    Sin,
    Cos,
    Tan,
    Asin,
    Acos,
    Atan,
    Sinh,
    Cosh,
    Tanh,
    Sqrt,
    Cbrt,
    Abs,
    Exp,
    Log,
    Log10,
    Log2,
    Floor,
    Ceil,
    Round,
    Sign
};

std::optional<Function> functionFromName(std::string_view name) {
    if (name == "sin") return Function::Sin;
    if (name == "cos") return Function::Cos;
    if (name == "tan") return Function::Tan;
    if (name == "asin" || name == "arcsin") return Function::Asin;
    if (name == "acos" || name == "arccos") return Function::Acos;
    if (name == "atan" || name == "arctan") return Function::Atan;
    if (name == "sinh") return Function::Sinh;
    if (name == "cosh") return Function::Cosh;
    if (name == "tanh") return Function::Tanh;
    if (name == "sqrt") return Function::Sqrt;
    if (name == "cbrt") return Function::Cbrt;
    if (name == "abs") return Function::Abs;
    if (name == "exp") return Function::Exp;
    if (name == "ln" || name == "log") return Function::Log;
    if (name == "log10" || name == "lg") return Function::Log10;
    if (name == "log2") return Function::Log2;
    if (name == "floor") return Function::Floor;
    if (name == "ceil") return Function::Ceil;
    if (name == "round") return Function::Round;
    if (name == "sign" || name == "sgn") return Function::Sign;
    return std::nullopt;
}

} // namespace

struct detail::Node {
    enum class Kind {
        Number,
        Variable,
        Add,
        Subtract,
        Multiply,
        Divide,
        Power,
        Negate,
        Function
    };

    Kind kind{Kind::Number};
    double number{0.0};
    char variable{};
    Function function{Function::Sin};
    std::shared_ptr<const Node> left;
    std::shared_ptr<const Node> right;
    bool usesX{false};
    bool usesY{false};
};

using Node = detail::Node;

namespace {

using NodePtr = std::shared_ptr<const Node>;

NodePtr numberNode(double value) {
    auto node = std::make_shared<detail::Node>();
    node->kind = detail::Node::Kind::Number;
    node->number = value;
    return node;
}

NodePtr variableNode(char variable) {
    auto node = std::make_shared<detail::Node>();
    node->kind = detail::Node::Kind::Variable;
    node->variable = variable;
    node->usesX = variable == 'x';
    node->usesY = variable == 'y';
    return node;
}

NodePtr unaryNode(detail::Node::Kind kind, NodePtr operand) {
    auto node = std::make_shared<detail::Node>();
    node->kind = kind;
    node->left = std::move(operand);
    node->usesX = node->left->usesX;
    node->usesY = node->left->usesY;
    return node;
}

NodePtr binaryNode(detail::Node::Kind kind, NodePtr left, NodePtr right) {
    auto node = std::make_shared<detail::Node>();
    node->kind = kind;
    node->left = std::move(left);
    node->right = std::move(right);
    node->usesX = node->left->usesX || node->right->usesX;
    node->usesY = node->left->usesY || node->right->usesY;
    return node;
}

NodePtr functionNode(Function function, NodePtr argument) {
    auto node = std::make_shared<detail::Node>();
    node->kind = detail::Node::Kind::Function;
    node->function = function;
    node->left = std::move(argument);
    node->usesX = node->left->usesX;
    node->usesY = node->left->usesY;
    return node;
}

class Parser {
public:
    Parser(std::string_view text, std::size_t baseOffset, bool allowY, bool english)
        : tokens_(lex(text, baseOffset, english)), allowY_(allowY), english_(english) {}

    NodePtr parse() {
        NodePtr root = parseSum();
        if (peek().kind != TokenKind::End) {
            fail(tr(english_, "表达式结尾有多余内容",
                    "Unexpected trailing content"),
                 peek().position);
        }
        return root;
    }

private:
    const Token& peek(std::size_t ahead = 0) const {
        const std::size_t index = std::min(cursor_ + ahead, tokens_.size() - 1);
        return tokens_[index];
    }

    const Token& advance() {
        const Token& token = tokens_[cursor_];
        if (cursor_ + 1 < tokens_.size()) {
            ++cursor_;
        }
        return token;
    }

    [[noreturn]] void fail(const std::string& message, std::size_t position) const {
        throw ParseError{message, position};
    }

    bool match(TokenKind kind) {
        if (peek().kind == kind) {
            advance();
            return true;
        }
        return false;
    }

    NodePtr parseSum() {
        NodePtr left = parseProduct();
        while (peek().kind == TokenKind::Plus || peek().kind == TokenKind::Minus) {
            const TokenKind op = advance().kind;
            NodePtr right = parseProduct();
            left = binaryNode(op == TokenKind::Plus ? detail::Node::Kind::Add
                                                    : detail::Node::Kind::Subtract,
                              std::move(left), std::move(right));
        }
        return left;
    }

    bool startsFactor(TokenKind kind) const {
        return kind == TokenKind::Number || kind == TokenKind::Identifier ||
               kind == TokenKind::LParen ||
               (kind == TokenKind::Pipe && pipeDepth_ == 0);
    }

    NodePtr parseProduct() {
        NodePtr left = parseUnary();
        while (true) {
            if (peek().kind == TokenKind::Star || peek().kind == TokenKind::Slash) {
                const bool divide = peek().kind == TokenKind::Slash;
                advance();
                NodePtr right = parseUnary();
                left = binaryNode(divide ? detail::Node::Kind::Divide
                                         : detail::Node::Kind::Multiply,
                                  std::move(left), std::move(right));
                continue;
            }

            // Implicit multiplication: 2x, 3sin(x), (x+1)(x-1), 2pi ...
            if (startsFactor(peek().kind)) {
                NodePtr right = parseUnary();
                left = binaryNode(detail::Node::Kind::Multiply, std::move(left),
                                  std::move(right));
                continue;
            }
            break;
        }
        return left;
    }

    NodePtr parseUnary() {
        if (match(TokenKind::Plus)) {
            return parseUnary();
        }
        if (match(TokenKind::Minus)) {
            NodePtr operand = parseUnary();
            return unaryNode(detail::Node::Kind::Negate, std::move(operand));
        }
        return parsePower();
    }

    NodePtr parsePower() {
        NodePtr base = parsePrimary();
        if (match(TokenKind::Caret)) {
            NodePtr exponent = parseUnary();
            return binaryNode(detail::Node::Kind::Power, std::move(base),
                              std::move(exponent));
        }
        return base;
    }

    NodePtr parsePrimary() {
        const Token& token = peek();
        switch (token.kind) {
        case TokenKind::Number:
            advance();
            return numberNode(token.number);

        case TokenKind::Identifier:
            return parseIdentifier();

        case TokenKind::LParen: {
            advance();
            NodePtr expression = parseSum();
            if (!match(TokenKind::RParen)) {
                fail(tr(english_, "缺少右括号 )", "Missing closing parenthesis )"),
                     peek().position);
            }
            return expression;
        }

        case TokenKind::Pipe: {
            advance();
            ++pipeDepth_;
            NodePtr expression = parseSum();
            --pipeDepth_;
            if (!match(TokenKind::Pipe)) {
                fail(tr(english_, "缺少配对的竖线 |",
                        "Missing matching vertical bar |"),
                     peek().position);
            }
            return functionNode(Function::Abs, std::move(expression));
        }

        case TokenKind::End:
            fail(tr(english_, "表达式不完整", "Incomplete expression"),
                 token.position);

        default:
            fail(tr(english_, "这里需要一个数字、变量或括号",
                    "Expected a number, variable or parenthesis"),
                 token.position);
        }
    }

    NodePtr parseIdentifier() {
        const Token token = advance();
        const std::string& name = token.text;

        if (name == "x") {
            return variableNode('x');
        }
        if (name == "y") {
            if (!allowY_) {
                fail(tr(english_,
                        "函数模式只支持变量 x；方程模式可使用 x 和 y",
                        "Function mode supports only x; equation mode supports x and y"),
                     token.position);
            }
            return variableNode('y');
        }
        if (name == "pi") {
            return numberNode(3.141592653589793238462643383279502884);
        }
        if (name == "tau") {
            return numberNode(6.283185307179586476925286766559005768);
        }
        if (name == "e") {
            return numberNode(2.718281828459045235360287471352662498);
        }

        if (const auto function = functionFromName(name)) {
            if (!match(TokenKind::LParen)) {
                fail(english_ ? "Function " + name + " requires parentheses, e.g. " +
                                    name + "(x)"
                              : "函数 " + name + " 需要括号，例如 " + name + "(x)",
                     token.position);
            }
            NodePtr argument = parseSum();
            if (!match(TokenKind::RParen)) {
                fail(english_ ? "Function " + name + " is missing )"
                              : "函数 " + name + " 缺少右括号 )",
                     peek().position);
            }
            return functionNode(*function, std::move(argument));
        }

        if (name.size() == 1) {
            if (name == "r") {
                fail(tr(english_,
                        "未知变量 r；请把半径写成数字，例如 x^2+y^2=4",
                        "Unknown variable r; write the radius as a number, e.g. x^2+y^2=4"),
                     token.position);
            }
            fail(english_ ? "Unknown variable " + name +
                                "; supported variables are x, y, pi, e"
                          : "未知变量 " + name + "；只支持 x、y、pi、e",
                 token.position);
        }
        fail(english_ ? "Unknown identifier " + name
                      : "未知标识符 " + name,
             token.position);
    }

    std::vector<Token> tokens_;
    std::size_t cursor_{0};
    bool allowY_{false};
    bool english_{false};
    int pipeDepth_{0};
};

NodePtr parseSide(const std::string& text,
                  std::size_t baseOffset,
                  bool allowY,
                  bool english) {
    if (text.empty()) {
        throw ParseError{tr(english, "等号两侧都需要表达式",
                            "Both sides of the equals sign need an expression"),
                         baseOffset};
    }
    Parser parser(text, baseOffset, allowY, english);
    return parser.parse();
}

double evaluateFunction(Function function, double value) {
    switch (function) {
    case Function::Sin:
        return std::sin(value);
    case Function::Cos:
        return std::cos(value);
    case Function::Tan:
        return std::tan(value);
    case Function::Asin:
        return (value >= -1.0 && value <= 1.0) ? std::asin(value)
                                               : std::numeric_limits<double>::quiet_NaN();
    case Function::Acos:
        return (value >= -1.0 && value <= 1.0) ? std::acos(value)
                                               : std::numeric_limits<double>::quiet_NaN();
    case Function::Atan:
        return std::atan(value);
    case Function::Sinh:
        return std::sinh(value);
    case Function::Cosh:
        return std::cosh(value);
    case Function::Tanh:
        return std::tanh(value);
    case Function::Sqrt:
        return value >= 0.0 ? std::sqrt(value)
                            : std::numeric_limits<double>::quiet_NaN();
    case Function::Cbrt:
        return std::cbrt(value);
    case Function::Abs:
        return std::abs(value);
    case Function::Exp:
        return std::exp(value);
    case Function::Log:
        return value > 0.0 ? std::log(value)
                           : std::numeric_limits<double>::quiet_NaN();
    case Function::Log10:
        return value > 0.0 ? std::log10(value)
                           : std::numeric_limits<double>::quiet_NaN();
    case Function::Log2:
        return value > 0.0 ? std::log2(value)
                           : std::numeric_limits<double>::quiet_NaN();
    case Function::Floor:
        return std::floor(value);
    case Function::Ceil:
        return std::ceil(value);
    case Function::Round:
        return std::round(value);
    case Function::Sign:
        return (value > 0.0) - (value < 0.0);
    }
    return std::numeric_limits<double>::quiet_NaN();
}

double evaluateNode(const Node& node, double x, double y) {
    switch (node.kind) {
    case Node::Kind::Number:
        return node.number;
    case Node::Kind::Variable:
        return node.variable == 'x' ? x : y;
    case Node::Kind::Add:
        return evaluateNode(*node.left, x, y) + evaluateNode(*node.right, x, y);
    case Node::Kind::Subtract:
        return evaluateNode(*node.left, x, y) - evaluateNode(*node.right, x, y);
    case Node::Kind::Multiply:
        return evaluateNode(*node.left, x, y) * evaluateNode(*node.right, x, y);
    case Node::Kind::Divide: {
        const double denominator = evaluateNode(*node.right, x, y);
        if (denominator == 0.0) {
            return std::numeric_limits<double>::quiet_NaN();
        }
        return evaluateNode(*node.left, x, y) / denominator;
    }
    case Node::Kind::Power:
        return std::pow(evaluateNode(*node.left, x, y),
                        evaluateNode(*node.right, x, y));
    case Node::Kind::Negate:
        return -evaluateNode(*node.left, x, y);
    case Node::Kind::Function:
        return evaluateFunction(node.function, evaluateNode(*node.left, x, y));
    }
    return std::numeric_limits<double>::quiet_NaN();
}

} // namespace

Expression::Expression(std::shared_ptr<const Node> root, bool usesX, bool usesY)
    : root_(std::move(root)), usesX_(usesX), usesY_(usesY) {}

double Expression::evaluate(double x, double y) const {
    if (!root_) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    return evaluateNode(*root_, x, y);
}

ParseResult parse(std::string_view input, ExpressionMode mode, bool english) {
    ParseResult result;
    result.normalized = normalizeInput(input);

    if (result.normalized.empty()) {
        result.error =
            mode == ExpressionMode::Function
                ? tr(english, "请输入函数表达式，例如 x^2 - 4",
                     "Enter a function expression, e.g. x^2 - 4")
                : tr(english, "请输入方程，例如 x^2 + y^2 = 4",
                     "Enter an equation, e.g. x^2 + y^2 = 4");
        result.errorPosition = 0;
        return result;
    }

    std::vector<std::size_t> equalsPositions;
    for (std::size_t i = 0; i < result.normalized.size(); ++i) {
        if (result.normalized[i] == '=') {
            equalsPositions.push_back(i);
        }
    }
    if (equalsPositions.size() > 1) {
        result.error = tr(english, "一个表达式里只能有一个等号",
                          "An expression can contain only one equals sign");
        result.errorPosition = equalsPositions[1];
        return result;
    }

    try {
        NodePtr root;
        bool usesX = false;
        bool usesY = false;

        if (mode == ExpressionMode::Function) {
            std::string expressionText = result.normalized;
            std::size_t offset = 0;

            if (!equalsPositions.empty()) {
                const std::size_t equals = equalsPositions.front();
                const std::string lhs = result.normalized.substr(0, equals);
                const std::string rhs = result.normalized.substr(equals + 1);
                if (lhs != "f(x)" && lhs != "y" && lhs != "f") {
                    result.error = tr(
                        english, "函数模式请只输入等号右侧的表达式",
                        "In function mode, enter only the expression after the equals sign");
                    result.errorPosition = 0;
                    return result;
                }
                expressionText = rhs;
                offset = equals + 1;
            }

            root = parseSide(expressionText, offset, false, english);
            usesX = root->usesX;
            usesY = root->usesY;
            if (usesY) {
                result.error = tr(english, "函数模式只支持变量 x",
                                  "Function mode supports only variable x");
                result.errorPosition = offset;
                return result;
            }
        } else {
            if (equalsPositions.empty()) {
                result.error = tr(
                    english, "方程需要包含等号，例如 x^2 + y^2 = 4",
                    "An equation needs an equals sign, e.g. x^2 + y^2 = 4");
                result.errorPosition = result.normalized.size();
                return result;
            }

            const std::size_t equals = equalsPositions.front();
            const std::string lhs = result.normalized.substr(0, equals);
            const std::string rhs = result.normalized.substr(equals + 1);

            NodePtr left = parseSide(lhs, 0, true, english);
            NodePtr right = parseSide(rhs, equals + 1, true, english);
            root = binaryNode(detail::Node::Kind::Subtract, std::move(left),
                              std::move(right));
            usesX = root->usesX;
            usesY = root->usesY;

            if (!usesX && !usesY) {
                result.error = tr(english, "方程中没有变量 x 或 y",
                                  "The equation contains neither x nor y");
                result.errorPosition = 0;
                return result;
            }
        }

        result.expression = Expression(std::move(root), usesX, usesY);
    } catch (const ParseError& error) {
        result.error = error.message;
        result.errorPosition = std::min(error.position, result.normalized.size());
    } catch (const std::exception& error) {
        result.error = std::string(tr(english, "解析失败：", "Parse failed: ")) +
                       error.what();
        result.errorPosition = 0;
    }

    return result;
}

std::string prettyMath(const std::string& normalized) {
    std::string out;
    out.reserve(normalized.size() + 8);

    auto superscript = [](char digit) -> const char* {
        switch (digit) {
        case '0': return "⁰";
        case '1': return "¹";
        case '2': return "²";
        case '3': return "³";
        case '4': return "⁴";
        case '5': return "⁵";
        case '6': return "⁶";
        case '7': return "⁷";
        case '8': return "⁸";
        case '9': return "⁹";
        default: return nullptr;
        }
    };

    for (std::size_t i = 0; i < normalized.size();) {
        const char c = normalized[i];
        if (c == '^' && i + 1 < normalized.size() &&
            std::isdigit(static_cast<unsigned char>(normalized[i + 1]))) {
            if (const char* glyph = superscript(normalized[i + 1])) {
                out += glyph;
                i += 2;
                continue;
            }
        }
        if (c == '*') {
            out += "·";
            ++i;
            continue;
        }
        if (c == '=') {
            out += " = ";
            ++i;
            continue;
        }
        if (isIdentifierStart(c)) {
            const std::size_t start = i;
            while (i < normalized.size() && isIdentifierChar(normalized[i])) {
                ++i;
            }
            const std::string_view word(normalized.data() + start, i - start);
            if (word == "pi") {
                out += "π";
            } else if (word == "tau") {
                out += "τ";
            } else if (word == "sqrt") {
                out += "√";
            } else if (word == "cbrt") {
                out += "∛";
            } else {
                out.append(word);
            }
            continue;
        }
        out.push_back(c);
        ++i;
    }
    return out;
}

} // namespace fp
