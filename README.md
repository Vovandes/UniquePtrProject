# Custom UniquePtr implementation

Educational project: a custom smart pointer with move semantics, custom deleters, and array specialization (UniquePtr<T[]>).

## Features
- RAII memory management
- Support for custom deleters (e.g., FILE*, malloc/free)
- Partial specialization for arrays with operator[]
- Fully tested with various scenarios
- Built with CMake and C++20

## Build
```bash
cmake -B build
cmake --build build
