// Copyright (c) 2025 AntUI Authors
//
// Licensed under the MIT License. See LICENSE in the project root for details.

// Basic example of using AntUI library

#include <chrono>
#include <iostream>
#include <string>
#include <thread>

#include "antui/antui.h"

int main() {
  using namespace antui;

  std::cout << "AntUI Basic Example" << std::endl;
  std::cout << "===================" << std::endl;
  std::cout << std::endl;

  // Example 1: Terminal size
  auto size = Terminal::GetSize();
  std::cout << "Terminal size: " << size.width << "x" << size.height
            << std::endl;

  // Example 2: ColorValue demonstration
  auto red = ColorValue::RGB(255, 60, 60);
  auto blue = ColorValue::RGB(60, 120, 255);
  auto green = ColorValue::Named(Color::kGreen);
  auto palette = ColorValue::Palette256(202);

  std::cout << "ColorValue types:" << std::endl;
  std::cout << "  RGB red:   type=" << static_cast<int>(red.type)
            << " r=" << static_cast<int>(red.r)
            << " g=" << static_cast<int>(red.g)
            << " b=" << static_cast<int>(red.b) << std::endl;
  std::cout << "  RGB blue:  type=" << static_cast<int>(blue.type)
            << " r=" << static_cast<int>(blue.r)
            << " g=" << static_cast<int>(blue.g)
            << " b=" << static_cast<int>(blue.b) << std::endl;
  std::cout << "  Named green: index=" << static_cast<int>(green.index)
            << std::endl;
  std::cout << "  Palette 202: index=" << static_cast<int>(palette.index)
            << std::endl;

  // Example 3: Color interpolation
  auto mid = ColorValue::Lerp(red, blue, 0.5f);
  std::cout << "  Lerp(red, blue, 0.5): r=" << static_cast<int>(mid.r)
            << " g=" << static_cast<int>(mid.g)
            << " b=" << static_cast<int>(mid.b) << std::endl;

  // Example 4: 256-color fallback
  auto pal = red.ToPalette256();
  std::cout << "  RGB(255,60,60) -> palette256: " << static_cast<int>(pal)
            << std::endl;

  // Example 5: Simple screen rendering with colors
  Terminal terminal;
  if (!terminal.Initialize(true)) {
    std::cerr << "Failed to initialize terminal" << std::endl;
    return 1;
  }

  Screen screen(terminal);
  screen.Initialize();

  // Clear and draw some content
  screen.Clear();

  // Draw a window
  screen.DrawWindow(2, 2, 40, 10, "Hello AntUI");

  // Draw some text with true-color foreground
  screen.DrawString(4, 4, "Welcome to AntUI!");
  screen.SetFgColor(4, 4, ColorValue::RGB(255, 200, 50));
  screen.SetFgColor(5, 4, ColorValue::RGB(255, 200, 50));

  screen.DrawString(4, 6, "A C++ Terminal UI Library");
  screen.SetFgColor(4, 6, ColorValue::RGB(100, 200, 255));

  screen.DrawString(4, 8, "Press any key to exit...");
  screen.SetFgColor(4, 8, ColorValue::Named(Color::kGray));

  // Draw a gradient background bar
  for (int x = 4; x < 38; ++x) {
    float t = static_cast<float>(x - 4) / 33.0f;
    ColorValue grad = ColorValue::Lerp(
        ColorValue::RGB(60, 120, 255), ColorValue::RGB(255, 60, 100), t);
    screen.SetBgColor(x, 11, grad);
    screen.DrawChar(x, 11, ' ');
  }

  // Draw another gradient (horizontal) using named colors
  for (int x = 4; x < 38; ++x) {
    float t = static_cast<float>(x - 4) / 33.0f;
    ColorValue grad = ColorValue::Lerp(
        Color::Red(), Color::Blue(), t);
    screen.SetBgColor(x, 13, grad);
    screen.DrawChar(x, 13, ' ');
  }

  // Present to terminal
  screen.Present();

  // Wait for key press
  while (!terminal.HasInput()) {
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
  }

  terminal.ReadKey();

  // Cleanup
  terminal.Shutdown();

  std::cout << "Example completed!" << std::endl;

  return 0;
}
