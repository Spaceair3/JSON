# JSON.hpp

A fast, lightweight, single-header JSON parser and serializer written in modern C++20 with zero external dependencies.

## Features
- **Single-header & zero dependencies:** Drop `JSON.hpp` into your project and `#include` it.
- **Compact memory footprint:** Tagged union representation with full Rule-of-5 copy/move safety and inline string storage.
- **Insertion-ordered objects:** Preserves key order while using a hybrid linear/hash lookup (`std::string_view`) for fast access.
- **Ergonomic C++20 API:**
  - Concept-constrained constructors for standard containers (`std::vector`, `std::list`, `std::set`, `std::array`) and maps (`std::map`, `std::unordered_map`).
  - Type-safe `as<T>()` conversions with cross-numeric support.
  - Chained auto-promoting object creation (`doc["a"]["b"]["c"] = 42`).
  - Python-style negative array indexing (`arr[-1]`).
- **Configurable serialization:** Supports compact output, custom indentation, and optional Unicode escaping (`\uXXXX`).

## Requirements
- A C++20 compatible compiler:
  - **MSVC** 19.29+ (`/std:c++20`)
  - **GCC** 11+ (`-std=c++20`)
  - **Clang** 16+ (`-std=c++20`)

## Quickstart

```cpp
#include <iostream>
#include <string>
#include <vector>
#include "JSON.hpp"

int main() {
    using namespace JSON;

    // 1. Construct JSON values from C++ types
    json doc;
    doc["project"] = "JSON.hpp";
    doc["version"] = 1;
    doc["stable"] = true;
    doc["license"] = nullptr;
    doc["tags"] = std::vector<std::string>{"cpp20", "header-only", "json"};
    doc["nested"]["deep"]["value"] = 42;

    // 2. Serialize to compact or pretty-printed JSON
    std::string compact = json_encode(doc);
    std::string pretty  = json_encode(doc, 4); // 4-space indent
    std::cout << pretty << "\n";

    // 3. Parse JSON text & inspect values
    json parsed = json_parse(pretty);

    if (parsed["project"].is(string)) {
        std::cout << "Project: " << parsed["project"].as<std::string>() << "\n";
    }
    if (parsed["tags"].is(array)) {
        std::cout << "Last tag: " << parsed["tags"][-1].as<std::string>() << "\n";
    }

    return 0;
}
```

## API Overview

### Types & Type Checking
Check the underlying JSON type using `j.is(...)` with `JSON::datatypes` (`null`, `boolean`, `number`, `string`, `array`, `object`):
```cpp
if (val.is(JSON::number)) {
    double n = val.as<double>();
}
```

### Extracting Values (`as<T>()`)
Convert JSON values back into C++ types (throws `std::runtime_error` on incompatible types):
- `val.as<std::nullptr_t>()`
- `val.as<bool>()`
- `val.as<int>()`, `val.as<long long>()`, `val.as<unsigned long long>()`
- `val.as<double>()`
- `val.as<std::string>()`
- `val.as<JSON::arr>()`, `val.as<JSON::obj>()`

### Encoding Options
```cpp
std::string json_encode(
    const json& data,
    std::size_t indent = 0,         // 0 = compact, >0 = spaces per indent level
    std::size_t depth = 0,          // initial indentation depth
    bool escape_unicode = true      // true = escape non-ASCII as \uXXXX, false = raw UTF-8
);
```

## Building & Running Tests

### Using CMake
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build --output-on-failure -C Release
```

### Direct Compilation
```bash
# GCC / Clang
g++ -std=c++20 -O2 test.cpp -o test && ./test

# MSVC
cl /std:c++20 /O2 /EHsc test.cpp
```

## License
This project is licensed under the MIT License — see the [LICENSE](LICENSE) file for details.
