#ifndef PARSER_H
#define PARSER_H

#include <string>
#include "expr.h"

// Parse string expression into an Expression object
Expression parseExpression(const std::string& str);

#endif
