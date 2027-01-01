# rlgui

A lightweight C11 game UI library with a simple, extensible widget system.

## Overview

rlgui is a game-oriented UI library designed to provide reusable interface
components, built for use with [raylib](https://www.raylib.com/)

The library currently targets raylib as its first rendering backend.

## Features

- [ ] Widget system
- [ ] Layout system
- [ ] Input handling
- [ ] Rendering abstraction
- [ ] Theme support
- [ ] Single-header distribution

## Requirements

- C11-compatible compiler
- CMake 3.21+
- raylib

## Building

```bash
git clone https://github.com/geyerartur/rlgui.git
cd rlgui

cmake -S . -B build
cmake --build build
```

To build the raylib example, install raylib and enable examples:

```bash
cmake -S . -B build -DRLGUI_BUILD_EXAMPLES=ON
cmake --build build --target <example_name>
```

## Usage

Documentation and usage examples will be added as the API stabilizes.

## License

rlgui is licensed under the MIT License. See [LICENSE](LICENSE).