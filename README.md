# Vulkan 2D Renderer

A modern, high-performance **Vulkan-based 2D rendering engine** written in C++23 with C++20 modules. Designed for fast sprite rendering, text, UI elements, and render-to-texture operations.

Built from the ground up with a focus on clean architecture, performance, and ease of use for 2D games and applications.

---

## ✨ Features

- **Modern Vulkan 2D Pipeline** – Optimized for sprites and UI
- **C++23 Modules** – Clean, fast compilation with `.ixx` module files
- **Sprite System** – Create, update, destroy, and layer sprites efficiently
- **Advanced Text Rendering** – Font atlases, monospace text, word wrapping, and render-to-texture text
- **Render Targets** – Powerful offscreen rendering (minimap, UI compositing, etc.)
- **UI-Friendly API** – High-level `Renderer` and `UIText` namespaces
- **Dynamic Sprite Management** – Reuse of sprite slots + free list
- **Solid Color System** – Fast colored rectangles and backgrounds
- **SDL3 Integration** – Windowing and input
- **Event-Driven Rendering** – Only redraw when needed (great for UI/tools)

---

## 📁 Project Structure
```bash
VulkanRenderer/
├── src/
│   ├── graphics_core.ixx          # Core Vulkan setup, sprites, render targets
│   ├── graphics_init.ixx          # Window, device, swapchain, pipelines
│   ├── graphics_types.ixx         # Math types (Rectf, Vec2f, etc.)
│   ├── graphics_font.ixx          # Font atlas & glyph system
│   ├── graphics_text.ixx          # High-level text elements
│   ├── graphics_renderer.ixx      # User-friendly rendering API
│   └── graphics_functions.ixx     # Utility functions
├── shaders/                       # SPIR-V shaders (vert.spv, frag.spv, etc.)
├── assets/
│   ├── fonts/                     # Monospace ont spritesheets 
├── CMakeLists.txt
└── README.md
```

## 🚀 Quick Start

### Prerequisites

- **CMake** 3.20+
- **Vulkan SDK** (latest)
- **C++23** compatible compiler (GCC 14+, Clang 18+, MSVC 2022+)
- **SDL3** (automatically fetched via CMake)

### Build

```bash
git clone https://github.com/yourusername/VulkanRenderer.git
cd VulkanRenderer
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build .
Usage Example
```

```c++
#include "VulkanRenderer/graphics_renderer.ixx"

int main() {
    Renderer::InitGraphics(1440, 720, "My Game");

    // Create text
    auto title = Renderer::CreateText(100, 100, "Hello Vulkan!", true, 1.0f);

    // Create a rectangle
    auto panel = Renderer::CreateRect(50, 50, 300, 200, true, true, Colors::DarkGreen);

    while (running) {
        // Handle input...

        Renderer::PresentScreenEventDriven();  // Only renders when needed
    }

    return 0;
}

```

🛠️ Main Modules
```bash
Module                  Purpose
graphics_core           Low-level Vulkan sprites & render targets
graphics_font           Font atlas creation from spritesheets
graphics_text           High-level text management
graphics_renderer       User-facing API (recommended)
graphics_init           Vulkan initialization & pipelines
```

🎯 Current Capabilities

Fast sprite batching via push constants
GPU-accelerated text via font atlases
Render-to-texture pipeline (great for minimaps, dynamic UI, etc.)
Layered rendering with fine-grained ordering
Memory-efficient sprite recycling
Solid color rendering without extra textures


🗺️ Roadmap
```bash
 - Proper sprite batching / indirect drawing
 - Animation system
 - Particle system
 - Basic scene graph / transform hierarchy
 - Documentation + examples
```

📄 License
This project is licensed under the MIT License — feel free to use it in your own projects.

🤝 Contributing
Contributions, bug reports, and feature requests are welcome!
Feel free to open an issue or submit a pull request.

Built by Nathanial