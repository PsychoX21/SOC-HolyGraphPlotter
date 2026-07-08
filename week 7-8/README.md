# Weeks 7-8: Mathematical expression DSL & Parsing

This folder contains the consolidated work for Weeks 7 and 8 of the Holy Graph Plotter project. We construct a complete mathematical expression evaluation engine using Abstract Syntax Trees (ASTs), build an operator-overloaded C++ Domain Specific Language (DSL), write a runtime string parser, and implement symbolic differentiation for analytical surface normals.

---

## How to Verify
Compile and run the program:

**Using GNU Make:**
```bash
make
./dsl_plotter.exe
```

**Using CMake:**
```bash
mkdir build
cd build
cmake ..
cmake --build .
./dsl_plotter.exe
```

### Changing the Equation at Runtime
1. Open the file `equation.txt` in the `week 7-8` directory.
2. Edit the equation (e.g. change it to `sin(x) + cos(y)` or `cos(x * y)`).
3. Save the file and restart `dsl_plotter.exe`. The application will parse, differentiate, and render your new surface dynamically.

---

## Concepts & Definitions

### 1. Abstract Syntax Tree (AST) Design (Week 7)
Instead of storing formulas as text strings, we parse them into a tree structure of objects representing mathematical nodes:
* **`ExprNode`**: The base interface class defining three main actions:
  1. `evaluate(x, y, t)`: Returns the numeric evaluation of the subtree.
  2. `differentiate(var)`: Returns a new AST node representing the symbolic derivative of the subtree.
  3. `toString()`: Returns a text representation of the expression.
* **Specialized Nodes**:
  * `ConstNode`: Stores constant values (e.g., `3.14`).
  * `VariableNode`: Stores symbols (e.g., `x`, `y`, `t`).
  * `BinaryOpNode` (`AddNode`, `SubNode`, `MulNode`, `DivNode`): Combines two child subtrees.
  * `FuncCallNode` (`SinNode`, `CosNode`): Applies mathematical functions to a single subtree.

### 2. Operator-Overloaded C++ DSL (Week 7/8)
To allow writing equations directly in C++ syntax rather than manually nesting constructors, we wrap our AST nodes inside an `Expression` class and overload standard C++ operators:
```cpp
Expression x("x");
Expression y("y");
// This looks like standard algebra, but compiles into a deeply nested AST tree structure!
Expression expr = sin(x) * cos(y); 
```
This is achieved by defining binary operator overloads (`operator+`, `operator*`, etc.) that take `Expression` arguments and return a new `Expression` containing the combined operator node.

### 3. Symbolic Differentiation (Week 7/8)
Rather than estimating derivatives numerically, the expression engine computes the **exact mathematical derivative** of the tree symbolically. Each AST node subclass implements its own differentiation rule:
* **Constant Rule**: $d/dx(C) = 0$
* **Variable Rule**: $d/dx(x) = 1$, $d/dx(y) = 0$
* **Product Rule**: $d/dx(u \cdot v) = u'v + uv'$
* **Quotient Rule**: $d/dx(u / v) = \frac{u'v - uv'}{v^2}$
* **Chain Rule**: $d/dx(\sin(u)) = \cos(u) \cdot u'$

This generates a secondary derivative tree that is evaluated at runtime to calculate exact analytical normals for any arbitrary user equation, ensuring perfectly smooth Phong shading on dynamically loaded graphs.

### 4. Runtime String Parser (Week 8)
To support loading expressions from text files at runtime, we implemented a compiler-style frontend:
* **Lexer (Tokenizer)**: Scans input text and breaks it into semantic tokens (`Number`, `Identifier`, `Plus`, `LParen`, etc.), skipping whitespace.
* **Recursive Descent Parser**: A top-down parser that analyzes tokens according to mathematical operator precedence:
  $$\text{Expression} \to \text{Term} \, \{ \pm \, \text{Term} \}$$
  $$\text{Term} \to \text{Factor} \, \{ \times/\div \, \text{Factor} \}$$
  $$\text{Factor} \to \text{Unary} \, | \, \text{Primary}$$
  $$\text{Primary} \to \text{Number} \, | \, \text{Variable} \, | \, \text{Function(Expression)} \, | \, \text{(Expression)}$$
  It parses the token stream and returns a fully assembled AST tree.
