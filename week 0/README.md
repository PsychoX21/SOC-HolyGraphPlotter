# Week 0: C++ Refresher

This week covers fundamental and modern C++ concepts crucial for high-performance systems and graphics programming (like OpenGL). Understanding resource management and memory layout here lays the groundwork for writing safe, efficient C++ code.

---

## Concepts & Definitions

### 1. References
References act as aliases to existing variables. Unlike pointers, they cannot be null and cannot be reseated (redirected to point to a different variable) after initialization.
- **Lvalue Reference (`T&`)**: Binds to named objects (lvalues) that persist in memory. Used extensively for passing parameters to functions without copying.
- **Rvalue Reference (`T&&`)**: Binds to temporary objects (rvalues) that are about to be destroyed. This enables *move semantics*, allowing the transfer of resources (like heap pointers) from a temporary object to a new one instead of performing an expensive copy.

### 2. RAII (Resource Acquisition Is Initialization)
RAII is a central C++ design pattern that binds resource lifetime to object lifetime.
- **Acquisition**: A resource (heap memory, file handles, sockets, mutex locks) is acquired in the class constructor.
- **Release**: The resource is automatically released in the destructor.
- **Why it matters**: Since the stack is guaranteed to unwind when an object goes out of scope (even during exceptions), RAII guarantees that no resources are leaked, eliminating manual cleanups like `free()` or `fclose()`.

### 3. Smart Pointers
Smart pointers are template classes that wrap raw pointers to implement RAII for heap memory:
- **`std::unique_ptr<T>`**: Represeents exclusive ownership of a resource. Cannot be copied, only moved. The resource is destroyed when the `unique_ptr` goes out of scope.
- **`std::shared_ptr<T>`**: Represents shared ownership. It maintains an internal **reference count** on a control block on the heap. When the last `shared_ptr` pointing to the resource is destroyed, the reference count reaches zero, and the resource is freed.
- **`std::weak_ptr<T>`**: Holds a non-owning observer reference to a resource managed by `std::shared_ptr`. It does not increment the reference count. It is used to break **circular dependencies** (where two shared pointers point to each other, preventing their ref counts from ever reaching zero) and can be checked for validity using `.lock()`.

### 4. Operator & Function Overloading
- **Operator Overloading**: Extends custom behavior to standard operators (`+`, `-`, `*`, `<<`, etc.) when applied to user-defined types (e.g., performing vector addition `v1 + v2`).
- **Function Overloading**: Declaring multiple functions with the same name but different parameter lists (signatures). The compiler resolves which function to call at compile-time based on the arguments provided (static polymorphism).

### 5. Templates Preview
Templates enable **generic programming** in C++. They allow you to write functions and classes where the data type is parameterized (e.g., `Box<T>`).
- The compiler generates specific class or function instances (template instantiation) at compile-time depending on the types used, ensuring zero runtime overhead compared to manual code replication.
