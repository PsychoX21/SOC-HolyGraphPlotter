#ifndef EXPR_H
#define EXPR_H

#include <string>
#include <memory>
#include <cmath>
#include <stdexcept>

class ExprNode {
public:
    virtual ~ExprNode() = default;
    virtual double evaluate(double x, double y, double t) const = 0;
    virtual std::shared_ptr<ExprNode> differentiate(const std::string& var) const = 0;
    virtual std::string toString() const = 0;
};

// Forward declaration of Expression wrapper
class Expression;

// Helper to create constant nodes
std::shared_ptr<ExprNode> makeConst(double val);

class ConstNode : public ExprNode {
public:
    double value;
    ConstNode(double val) : value(val) {}
    double evaluate(double x, double y, double t) const override { return value; }
    std::shared_ptr<ExprNode> differentiate(const std::string& var) const override {
        return makeConst(0.0);
    }
    std::string toString() const override {
        return std::to_string(value);
    }
};

class VariableNode : public ExprNode {
public:
    std::string name;
    VariableNode(const std::string& n) : name(n) {}
    double evaluate(double x, double y, double t) const override {
        if (name == "x") return x;
        if (name == "y") return y;
        if (name == "t") return t;
        throw std::runtime_error("Unknown variable: " + name);
    }
    std::shared_ptr<ExprNode> differentiate(const std::string& var) const override {
        return makeConst(name == var ? 1.0 : 0.0);
    }
    std::string toString() const override {
        return name;
    }
};

class AddNode : public ExprNode {
public:
    std::shared_ptr<ExprNode> lhs, rhs;
    AddNode(std::shared_ptr<ExprNode> l, std::shared_ptr<ExprNode> r) : lhs(l), rhs(r) {}
    double evaluate(double x, double y, double t) const override {
        return lhs->evaluate(x, y, t) + rhs->evaluate(x, y, t);
    }
    std::shared_ptr<ExprNode> differentiate(const std::string& var) const override {
        return std::make_shared<AddNode>(lhs->differentiate(var), rhs->differentiate(var));
    }
    std::string toString() const override {
        return "(" + lhs->toString() + " + " + rhs->toString() + ")";
    }
};

class SubNode : public ExprNode {
public:
    std::shared_ptr<ExprNode> lhs, rhs;
    SubNode(std::shared_ptr<ExprNode> l, std::shared_ptr<ExprNode> r) : lhs(l), rhs(r) {}
    double evaluate(double x, double y, double t) const override {
        return lhs->evaluate(x, y, t) - rhs->evaluate(x, y, t);
    }
    std::shared_ptr<ExprNode> differentiate(const std::string& var) const override {
        return std::make_shared<SubNode>(lhs->differentiate(var), rhs->differentiate(var));
    }
    std::string toString() const override {
        return "(" + lhs->toString() + " - " + rhs->toString() + ")";
    }
};

class MulNode : public ExprNode {
public:
    std::shared_ptr<ExprNode> lhs, rhs;
    MulNode(std::shared_ptr<ExprNode> l, std::shared_ptr<ExprNode> r) : lhs(l), rhs(r) {}
    double evaluate(double x, double y, double t) const override {
        return lhs->evaluate(x, y, t) * rhs->evaluate(x, y, t);
    }
    std::shared_ptr<ExprNode> differentiate(const std::string& var) const override {
        // Product Rule: (u*v)' = u'*v + u*v'
        auto term1 = std::make_shared<MulNode>(lhs->differentiate(var), rhs);
        auto term2 = std::make_shared<MulNode>(lhs, rhs->differentiate(var));
        return std::make_shared<AddNode>(term1, term2);
    }
    std::string toString() const override {
        return "(" + lhs->toString() + " * " + rhs->toString() + ")";
    }
};

class DivNode : public ExprNode {
public:
    std::shared_ptr<ExprNode> lhs, rhs;
    DivNode(std::shared_ptr<ExprNode> l, std::shared_ptr<ExprNode> r) : lhs(l), rhs(r) {}
    double evaluate(double x, double y, double t) const override {
        double denom = rhs->evaluate(x, y, t);
        if (denom == 0.0) return 0.0; // Avoid crash
        return lhs->evaluate(x, y, t) / denom;
    }
    std::shared_ptr<ExprNode> differentiate(const std::string& var) const override {
        // Quotient Rule: (u/v)' = (u'*v - u*v') / v^2
        auto num1 = std::make_shared<MulNode>(lhs->differentiate(var), rhs);
        auto num2 = std::make_shared<MulNode>(lhs, rhs->differentiate(var));
        auto numerator = std::make_shared<SubNode>(num1, num2);
        auto denominator = std::make_shared<MulNode>(rhs, rhs);
        return std::make_shared<DivNode>(numerator, denominator);
    }
    std::string toString() const override {
        return "(" + lhs->toString() + " / " + rhs->toString() + ")";
    }
};

// Common math functions
class SinNode : public ExprNode {
public:
    std::shared_ptr<ExprNode> arg;
    SinNode(std::shared_ptr<ExprNode> a) : arg(a) {}
    double evaluate(double x, double y, double t) const override {
        return std::sin(arg->evaluate(x, y, t));
    }
    std::shared_ptr<ExprNode> differentiate(const std::string& var) const override;
    std::string toString() const override {
        return "sin(" + arg->toString() + ")";
    }
};

class CosNode : public ExprNode {
public:
    std::shared_ptr<ExprNode> arg;
    CosNode(std::shared_ptr<ExprNode> a) : arg(a) {}
    double evaluate(double x, double y, double t) const override {
        return std::cos(arg->evaluate(x, y, t));
    }
    std::shared_ptr<ExprNode> differentiate(const std::string& var) const override;
    std::string toString() const override {
        return "cos(" + arg->toString() + ")";
    }
};

// Inline helper definition
inline std::shared_ptr<ExprNode> makeConst(double val) {
    return std::make_shared<ConstNode>(val);
}

// Implementations of differentiation for functions (using chain rule)
inline std::shared_ptr<ExprNode> SinNode::differentiate(const std::string& var) const {
    // d/dx(sin(u)) = cos(u) * u'
    auto cosU = std::make_shared<CosNode>(arg);
    return std::make_shared<MulNode>(cosU, arg->differentiate(var));
}

inline std::shared_ptr<ExprNode> CosNode::differentiate(const std::string& var) const {
    // d/dx(cos(u)) = -sin(u) * u'
    auto sinU = std::make_shared<SinNode>(arg);
    auto negSinU = std::make_shared<SubNode>(makeConst(0.0), sinU);
    return std::make_shared<MulNode>(negSinU, arg->differentiate(var));
}

// C++ DSL Expression Wrapper class
class Expression {
public:
    std::shared_ptr<ExprNode> node;

    Expression(double val) {
        node = std::make_shared<ConstNode>(val);
    }
    Expression(const std::string& name) {
        node = std::make_shared<VariableNode>(name);
    }
    Expression(std::shared_ptr<ExprNode> n) : node(n) {}

    double evaluate(double x, double y, double t = 0.0) const {
        return node->evaluate(x, y, t);
    }

    Expression differentiate(const std::string& var) const {
        return Expression(node->differentiate(var));
    }

    std::string toString() const {
        return node->toString();
    }

    // DSL Operator Overloads
    friend Expression operator+(const Expression& lhs, const Expression& rhs) {
        return Expression(std::make_shared<AddNode>(lhs.node, rhs.node));
    }
    friend Expression operator-(const Expression& lhs, const Expression& rhs) {
        return Expression(std::make_shared<SubNode>(lhs.node, rhs.node));
    }
    friend Expression operator*(const Expression& lhs, const Expression& rhs) {
        return Expression(std::make_shared<MulNode>(lhs.node, rhs.node));
    }
    friend Expression operator/(const Expression& lhs, const Expression& rhs) {
        return Expression(std::make_shared<DivNode>(lhs.node, rhs.node));
    }

    // Helper functions for C++ DSL math functions
    friend Expression sin(const Expression& arg) {
        return Expression(std::make_shared<SinNode>(arg.node));
    }
    friend Expression cos(const Expression& arg) {
        return Expression(std::make_shared<CosNode>(arg.node));
    }
};

#endif
