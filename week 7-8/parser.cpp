#include "parser.h"
#include <vector>
#include <cctype>
#include <sstream>
#include <iostream>

enum class TokenType {
    Number,
    Identifier,
    Plus,
    Minus,
    Mul,
    Div,
    LParen,
    RParen,
    End
};

struct Token {
    TokenType type;
    std::string value;
};

// Simple Lexer (Tokenizer)
std::vector<Token> tokenize(const std::string& str) {
    std::vector<Token> tokens;
    size_t i = 0;
    while (i < str.length()) {
        char ch = str[i];
        if (std::isspace(ch)) {
            i++;
            continue;
        }

        if (ch == '+') {
            tokens.push_back({TokenType::Plus, "+"});
            i++;
        } else if (ch == '-') {
            tokens.push_back({TokenType::Minus, "-"});
            i++;
        } else if (ch == '*') {
            tokens.push_back({TokenType::Mul, "*"});
            i++;
        } else if (ch == '/') {
            tokens.push_back({TokenType::Div, "/"});
            i++;
        } else if (ch == '(') {
            tokens.push_back({TokenType::LParen, "("});
            i++;
        } else if (ch == ')') {
            tokens.push_back({TokenType::RParen, ")"});
            i++;
        } else if (std::isdigit(ch) || ch == '.') {
            std::string val;
            while (i < str.length() && (std::isdigit(str[i]) || str[i] == '.')) {
                val += str[i];
                i++;
            }
            tokens.push_back({TokenType::Number, val});
        } else if (std::isalpha(ch)) {
            std::string val;
            while (i < str.length() && (std::isalnum(str[i]) || str[i] == '_')) {
                val += str[i];
                i++;
            }
            tokens.push_back({TokenType::Identifier, val});
        } else {
            // Ignore invalid characters or print warning
            i++;
        }
    }
    tokens.push_back({TokenType::End, ""});
    return tokens;
}

// Recursive Descent Parser
class Parser {
private:
    std::vector<Token> tokens;
    size_t index = 0;

    Token peek() {
        return tokens[index];
    }

    Token consume() {
        return tokens[index++];
    }

    void match(TokenType type) {
        if (tokens[index].type == type) {
            index++;
        } else {
            throw std::runtime_error("Unexpected token: " + tokens[index].value);
        }
    }

    // AST Builder methods
    std::shared_ptr<ExprNode> parseExpression() {
        auto node = parseTerm();
        while (peek().type == TokenType::Plus || peek().type == TokenType::Minus) {
            auto token = consume();
            auto right = parseTerm();
            if (token.type == TokenType::Plus) {
                node = std::make_shared<AddNode>(node, right);
            } else {
                node = std::make_shared<SubNode>(node, right);
            }
        }
        return node;
    }

    std::shared_ptr<ExprNode> parseTerm() {
        auto node = parseFactor();
        while (peek().type == TokenType::Mul || peek().type == TokenType::Div) {
            auto token = consume();
            auto right = parseFactor();
            if (token.type == TokenType::Mul) {
                node = std::make_shared<MulNode>(node, right);
            } else {
                node = std::make_shared<DivNode>(node, right);
            }
        }
        return node;
    }

    std::shared_ptr<ExprNode> parseFactor() {
        // Unary operators
        if (peek().type == TokenType::Minus) {
            consume();
            // -X parsed as 0 - X
            return std::make_shared<SubNode>(std::make_shared<ConstNode>(0.0), parseFactor());
        }
        if (peek().type == TokenType::Plus) {
            consume();
            return parseFactor();
        }
        return parsePrimary();
    }

    std::shared_ptr<ExprNode> parsePrimary() {
        auto token = peek();
        if (token.type == TokenType::Number) {
            consume();
            return std::make_shared<ConstNode>(std::stod(token.value));
        }

        if (token.type == TokenType::Identifier) {
            consume();
            std::string name = token.value;
            
            // Check if it is a function call (e.g. sin(x))
            if (peek().type == TokenType::LParen) {
                consume(); // consume '('
                auto arg = parseExpression();
                match(TokenType::RParen); // consume ')'
                
                if (name == "sin") {
                    return std::make_shared<SinNode>(arg);
                } else if (name == "cos") {
                    return std::make_shared<CosNode>(arg);
                } else {
                    throw std::runtime_error("Unknown function: " + name);
                }
            }
            
            // Otherwise, it is a variable (x, y, t)
            return std::make_shared<VariableNode>(name);
        }

        if (token.type == TokenType::LParen) {
            consume();
            auto node = parseExpression();
            match(TokenType::RParen);
            return node;
        }

        throw std::runtime_error("Failed parsing primary expression at: " + token.value);
    }

public:
    Parser(const std::vector<Token>& t) : tokens(t) {}

    Expression parse() {
        auto ast = parseExpression();
        if (peek().type != TokenType::End) {
            throw std::runtime_error("Trailing characters in expression.");
        }
        return Expression(ast);
    }
};

Expression parseExpression(const std::string& str) {
    auto tokens = tokenize(str);
    Parser parser(tokens);
    return parser.parse();
}
