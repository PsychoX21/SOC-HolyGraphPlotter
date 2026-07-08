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
    virtual std::string toGLSL() const = 0;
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
    std::string toGLSL() const override {
        std::string s = std::to_string(value);
        if (s.find('.') == std::string::npos) {
            s += ".0";
        }
        return s;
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
    std::string toGLSL() const override {
        if (name == "t") return "uTime";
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
    std::string toGLSL() const override {
        return "(" + lhs->toGLSL() + " + " + rhs->toGLSL() + ")";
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
    std::string toGLSL() const override {
        return "(" + lhs->toGLSL() + " - " + rhs->toGLSL() + ")";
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
        auto term1 = std::make_shared<MulNode>(lhs->differentiate(var), rhs);
        auto term2 = std::make_shared<MulNode>(lhs, rhs->differentiate(var));
        return std::make_shared<AddNode>(term1, term2);
    }
    std::string toString() const override {
        return "(" + lhs->toString() + " * " + rhs->toString() + ")";
    }
    std::string toGLSL() const override {
        return "(" + lhs->toGLSL() + " * " + rhs->toGLSL() + ")";
    }
};

class DivNode : public ExprNode {
public:
    std::shared_ptr<ExprNode> lhs, rhs;
    DivNode(std::shared_ptr<ExprNode> l, std::shared_ptr<ExprNode> r) : lhs(l), rhs(r) {}
    double evaluate(double x, double y, double t) const override {
        double denom = rhs->evaluate(x, y, t);
        if (denom == 0.0) return 0.0;
        return lhs->evaluate(x, y, t) / denom;
    }
    std::shared_ptr<ExprNode> differentiate(const std::string& var) const override {
        auto num1 = std::make_shared<MulNode>(lhs->differentiate(var), rhs);
        auto num2 = std::make_shared<MulNode>(lhs, rhs->differentiate(var));
        auto numerator = std::make_shared<SubNode>(num1, num2);
        auto denominator = std::make_shared<MulNode>(rhs, rhs);
        return std::make_shared<DivNode>(numerator, denominator);
    }
    std::string toString() const override {
        return "(" + lhs->toString() + " / " + rhs->toString() + ")";
    }
    std::string toGLSL() const override {
        return "(" + lhs->toGLSL() + " / " + rhs->toGLSL() + ")";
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
    std::string toString() const override { return "sin(" + arg->toString() + ")"; }
    std::string toGLSL() const override { return "sin(" + arg->toGLSL() + ")"; }
};

class CosNode : public ExprNode {
public:
    std::shared_ptr<ExprNode> arg;
    CosNode(std::shared_ptr<ExprNode> a) : arg(a) {}
    double evaluate(double x, double y, double t) const override {
        return std::cos(arg->evaluate(x, y, t));
    }
    std::shared_ptr<ExprNode> differentiate(const std::string& var) const override;
    std::string toString() const override { return "cos(" + arg->toString() + ")"; }
    std::string toGLSL() const override { return "cos(" + arg->toGLSL() + ")"; }
};

class TanNode : public ExprNode {
public:
    std::shared_ptr<ExprNode> arg;
    TanNode(std::shared_ptr<ExprNode> a) : arg(a) {}
    double evaluate(double x, double y, double t) const override {
        return std::tan(arg->evaluate(x, y, t));
    }
    std::shared_ptr<ExprNode> differentiate(const std::string& var) const override;
    std::string toString() const override { return "tan(" + arg->toString() + ")"; }
    std::string toGLSL() const override { return "tan(" + arg->toGLSL() + ")"; }
};

class SqrtNode : public ExprNode {
public:
    std::shared_ptr<ExprNode> arg;
    SqrtNode(std::shared_ptr<ExprNode> a) : arg(a) {}
    double evaluate(double x, double y, double t) const override {
        double val = arg->evaluate(x, y, t);
        return val < 0.0 ? 0.0 : std::sqrt(val);
    }
    std::shared_ptr<ExprNode> differentiate(const std::string& var) const override;
    std::string toString() const override { return "sqrt(" + arg->toString() + ")"; }
    std::string toGLSL() const override { return "sqrt(" + arg->toGLSL() + ")"; }
};

class ExpNode : public ExprNode {
public:
    std::shared_ptr<ExprNode> arg;
    ExpNode(std::shared_ptr<ExprNode> a) : arg(a) {}
    double evaluate(double x, double y, double t) const override {
        return std::exp(arg->evaluate(x, y, t));
    }
    std::shared_ptr<ExprNode> differentiate(const std::string& var) const override;
    std::string toString() const override { return "exp(" + arg->toString() + ")"; }
    std::string toGLSL() const override { return "exp(" + arg->toGLSL() + ")"; }
};

class LogNode : public ExprNode {
public:
    std::shared_ptr<ExprNode> arg;
    LogNode(std::shared_ptr<ExprNode> a) : arg(a) {}
    double evaluate(double x, double y, double t) const override {
        double val = arg->evaluate(x, y, t);
        return val <= 0.0 ? -99.0 : std::log(val);
    }
    std::shared_ptr<ExprNode> differentiate(const std::string& var) const override;
    std::string toString() const override { return "log(" + arg->toString() + ")"; }
    std::string toGLSL() const override { return "log(" + arg->toGLSL() + ")"; }
};

class AbsNode : public ExprNode {
public:
    std::shared_ptr<ExprNode> arg;
    AbsNode(std::shared_ptr<ExprNode> a) : arg(a) {}
    double evaluate(double x, double y, double t) const override {
        return std::abs(arg->evaluate(x, y, t));
    }
    std::shared_ptr<ExprNode> differentiate(const std::string& var) const override;
    std::string toString() const override { return "abs(" + arg->toString() + ")"; }
    std::string toGLSL() const override { return "abs(" + arg->toGLSL() + ")"; }
};

class PowNode : public ExprNode {
public:
    std::shared_ptr<ExprNode> base, exponent;
    PowNode(std::shared_ptr<ExprNode> b, std::shared_ptr<ExprNode> e) : base(b), exponent(e) {}
    
    double evaluate(double x, double y, double t) const override {
        double b = base->evaluate(x, y, t);
        double e = exponent->evaluate(x, y, t);
        if (b < 0.0 && std::floor(e) != e) return 0.0;
        return std::pow(b, e);
    }
    
    std::shared_ptr<ExprNode> differentiate(const std::string& var) const override {
        // d/dx( u^v ) = u^v * ( dv/dx * ln(u) + v * (du/dx / u) )
        auto lnU = std::make_shared<LogNode>(base);
        auto term1 = std::make_shared<MulNode>(exponent->differentiate(var), lnU);
        auto du_div_u = std::make_shared<DivNode>(base->differentiate(var), base);
        auto term2 = std::make_shared<MulNode>(exponent, du_div_u);
        auto sum = std::make_shared<AddNode>(term1, term2);
        auto self = std::make_shared<PowNode>(base, exponent);
        return std::make_shared<MulNode>(self, sum);
    }
    
    std::string toString() const override {
        return "pow(" + base->toString() + ", " + exponent->toString() + ")";
    }
    
    std::string toGLSL() const override {
        return "pow(" + base->toGLSL() + ", " + exponent->toGLSL() + ")";
    }
};

// Inline helper definition
inline std::shared_ptr<ExprNode> makeConst(double val) {
    return std::make_shared<ConstNode>(val);
}

// Implementations of differentiation for functions (using chain rule)
inline std::shared_ptr<ExprNode> SinNode::differentiate(const std::string& var) const {
    auto cosU = std::make_shared<CosNode>(arg);
    return std::make_shared<MulNode>(cosU, arg->differentiate(var));
}

inline std::shared_ptr<ExprNode> CosNode::differentiate(const std::string& var) const {
    auto sinU = std::make_shared<SinNode>(arg);
    auto negSinU = std::make_shared<SubNode>(makeConst(0.0), sinU);
    return std::make_shared<MulNode>(negSinU, arg->differentiate(var));
}

inline std::shared_ptr<ExprNode> TanNode::differentiate(const std::string& var) const {
    auto cosU = std::make_shared<CosNode>(arg);
    auto cosU2 = std::make_shared<MulNode>(cosU, cosU);
    return std::make_shared<DivNode>(arg->differentiate(var), cosU2);
}

inline std::shared_ptr<ExprNode> SqrtNode::differentiate(const std::string& var) const {
    auto twoSqrtU = std::make_shared<MulNode>(makeConst(2.0), std::make_shared<SqrtNode>(arg));
    return std::make_shared<DivNode>(arg->differentiate(var), twoSqrtU);
}

inline std::shared_ptr<ExprNode> ExpNode::differentiate(const std::string& var) const {
    auto expU = std::make_shared<ExpNode>(arg);
    return std::make_shared<MulNode>(expU, arg->differentiate(var));
}

inline std::shared_ptr<ExprNode> LogNode::differentiate(const std::string& var) const {
    return std::make_shared<DivNode>(arg->differentiate(var), arg);
}

inline std::shared_ptr<ExprNode> AbsNode::differentiate(const std::string& var) const {
    auto absU = std::make_shared<AbsNode>(arg);
    auto signU = std::make_shared<DivNode>(arg, absU);
    return std::make_shared<MulNode>(signU, arg->differentiate(var));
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

    std::string toGLSL() const {
        return node->toGLSL();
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
    friend Expression operator^(const Expression& lhs, const Expression& rhs) {
        return Expression(std::make_shared<PowNode>(lhs.node, rhs.node));
    }

    // Helper functions for C++ DSL math functions
    friend Expression sin(const Expression& arg) { return Expression(std::make_shared<SinNode>(arg.node)); }
    friend Expression cos(const Expression& arg) { return Expression(std::make_shared<CosNode>(arg.node)); }
    friend Expression tan(const Expression& arg) { return Expression(std::make_shared<TanNode>(arg.node)); }
    friend Expression sqrt(const Expression& arg) { return Expression(std::make_shared<SqrtNode>(arg.node)); }
    friend Expression exp(const Expression& arg) { return Expression(std::make_shared<ExpNode>(arg.node)); }
    friend Expression log(const Expression& arg) { return Expression(std::make_shared<LogNode>(arg.node)); }
    friend Expression abs(const Expression& arg) { return Expression(std::make_shared<AbsNode>(arg.node)); }
    friend Expression pow(const Expression& base, const Expression& exponent) { return Expression(std::make_shared<PowNode>(base.node, exponent.node)); }
};

#endif
