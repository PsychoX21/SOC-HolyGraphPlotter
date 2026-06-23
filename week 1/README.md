# Week 1: Build & Debugging Infrastructure (Git, GDB, Make, CMake, Sanitizers)

This week focuses on building, debugging, and testing workflows essential for modern software development. We examine how to build projects robustly and inspect them at runtime to identify bugs and memory safety issues.

## How to Verify

### 1. Building the Projects
You can build using either **GNU Make** or **CMake**:

**Using GNU Make:**
```bash
# Compile both targets
make

# Clean build artifacts
make clean
```

**Using CMake:**
```bash
# Create and navigate to a build directory
mkdir build
cd build

# Configure and generate build files
cmake ..

# Build the executables
cmake --build .
```

### 2. GDB Debugging Demo (Debugging a Crash)
`crash.exe` will crash due to write operations to an uninitialized pointer. Let's inspect this crash using GDB:

```bash
# Start GDB with the compiled executable
gdb ./crash.exe

# inside GDB, start execution:
(gdb) run
# When prompted, enter a number (e.g. 5)

# The program will crash with SIGSEGV (Segmentation Fault).
# Inspect the call stack to see where it crashed:
(gdb) backtrace

# Check local variable values at the point of failure:
(gdb) info locals
# Or inspect specific variables:
(gdb) print buf

# Exit GDB
(gdb) quit
```

### 3. Sanitizer Demo
`sanitizer_demo.exe` is compiled with AddressSanitizer (ASan) and UndefinedBehaviorSanitizer (UBSan). Run it to see how it intercepts memory safety violations at runtime:

```bash
# Test out-of-bounds error interception
./sanitizer_demo.exe bounds

# Test memory leak detection (on exit, ASan reports leaks)
./sanitizer_demo.exe leak
```

---

## Concepts & Definitions

### 1. Git
Git is a distributed version control system tracking file history as a directed acyclic graph (DAG) of commits.
- **Staging Area (Index)**: A middle ground where changes are prepared before being committed.
- **Commit**: A snapshot of the project directory.
- **Merge vs. Rebase**: Merge combines histories by creating a new "merge commit," preserving the branch history layout. Rebase reapplies commits on top of another base tip, creating a linear history.

### 2. GDB (GNU Debugger)
GDB is a runtime debugger allowing symbolic execution inspection.
- **Breakpoint**: Pauses execution at a specific line or function.
- **Watchpoint**: Pauses execution when a target memory address is written or read.
- **Backtrace (`bt`)**: Renders the active call stack frame hierarchy, showing function calls leading up to the current instruction.

### 3. Make vs. CMake
- **Make**: A low-level build executor. It parses a `Makefile` containing explicit targets, dependencies, and shell commands, executing them incrementally based on file modification timestamps.
- **CMake**: A high-level meta-build system. It does not compile code directly; instead, it generates platform-native build systems (like Makefiles on Linux/macOS, MSBuild solution files on Windows, or Ninja files). It is cross-platform, modular, and handles complex external dependency resolution smoothly.

### 4. Sanitizers
Compiler instrumentation options that inject checks into the compiled binary to catch runtime errors:
- **AddressSanitizer (ASan)**: Injects shadow memory checks to catch buffer overflows (stack/heap/global), use-after-free, and memory leaks.
- **UndefinedBehaviorSanitizer (UBSan)**: Inspects operations at runtime for undefined behaviors, such as signed integer overflows, division by zero, null pointer dereferences, or misaligned pointers.
- **ThreadSanitizer (TSan)**: Inspects multithreaded code to detect data races.
