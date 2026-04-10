// Copyright (c) 2025 AntUI Authors
//
// Licensed under the MIT License. See LICENSE in the project root for details.

#ifndef ANTUI_SCREEN_H_
#define ANTUI_SCREEN_H_

#include <cstdint>
#include <cstdlib>
#include <functional>
#include <memory>
#include <mutex>
#include <vector>

#include "antui/terminal.h"

namespace antui {

// Forward declaration for Component support
class Component;
using ComponentPtr = std::shared_ptr<Component>;

// ============ Color System ============

// Color type discriminant
enum class ColorType : uint8_t {
  kNamed,       // 16-color named (0-15) + kDefault (255)
  kPalette256,  // 256-color palette index (0-255)
  kTrueColor    // 24-bit RGB
};

// Type-safe color value supporting named, palette, and true-color
struct ColorValue {
  ColorType type{ColorType::kNamed};
  uint8_t index{7};       // named/palette index (used when type != kTrueColor)
  uint8_t r{255};         // red component (0-255, used when type == kTrueColor)
  uint8_t g{255};         // green component (0-255, used when type == kTrueColor)
  uint8_t b{255};         // blue component (0-255, used when type == kTrueColor)

  ColorValue() = default;

  // Construct from named/palette index
  explicit ColorValue(uint8_t idx) : type(ColorType::kNamed), index(idx) {}

  // Full constructor
  ColorValue(ColorType t, uint8_t idx, uint8_t red, uint8_t green, uint8_t blue)
      : type(t), index(idx), r(red), g(green), b(blue) {}

  // Factory methods
  static ColorValue Named(uint8_t idx) {
    return ColorValue(ColorType::kNamed, idx, 0, 0, 0);
  }
  static ColorValue Palette256(uint8_t idx) {
    return ColorValue(ColorType::kPalette256, idx, 0, 0, 0);
  }
  static ColorValue RGB(uint8_t red, uint8_t green, uint8_t blue) {
    return ColorValue(ColorType::kTrueColor, 0, red, green, blue);
  }

  // Comparison
  bool operator==(const ColorValue& other) const {
    if (type != other.type) return false;
    switch (type) {
      case ColorType::kNamed:
      case ColorType::kPalette256:
        return index == other.index;
      case ColorType::kTrueColor:
        return r == other.r && g == other.g && b == other.b;
    }
    return false;
  }
  bool operator!=(const ColorValue& other) const { return !(*this == other); }

  // Check if this is the "default" (no override) color
  bool IsDefault() const {
    return type == ColorType::kNamed && index == 255;
  }

  // Convert true-color to nearest 256-color palette index
  uint8_t ToPalette256() const;

  // Linear interpolation between two colors
  static ColorValue Lerp(const ColorValue& from, const ColorValue& to, float t);
};

// Cell attributes
struct Cell {
  char character{' '};
  ColorValue fg_color{ColorValue::Named(7)};  // Default foreground (white)
  ColorValue bg_color{ColorValue::Named(0)};  // Default background (black)
  bool bold{false};
  bool dim{false};
  bool underline{false};
  bool blink{false};
  bool reverse{false};
};

// Color definitions (named constants as ColorValue)
namespace Color {
inline ColorValue Black()     { return ColorValue::Named(0); }
inline ColorValue Red()       { return ColorValue::Named(1); }
inline ColorValue Green()     { return ColorValue::Named(2); }
inline ColorValue Yellow()    { return ColorValue::Named(3); }
inline ColorValue Blue()      { return ColorValue::Named(4); }
inline ColorValue Magenta()   { return ColorValue::Named(5); }
inline ColorValue Cyan()      { return ColorValue::Named(6); }
inline ColorValue White()     { return ColorValue::Named(7); }
inline ColorValue Gray()      { return ColorValue::Named(8); }
inline ColorValue BrightRed()     { return ColorValue::Named(9); }
inline ColorValue BrightGreen()   { return ColorValue::Named(10); }
inline ColorValue BrightYellow()  { return ColorValue::Named(11); }
inline ColorValue BrightBlue()    { return ColorValue::Named(12); }
inline ColorValue BrightMagenta() { return ColorValue::Named(13); }
inline ColorValue BrightCyan()    { return ColorValue::Named(14); }
inline ColorValue BrightWhite()   { return ColorValue::Named(15); }
inline ColorValue Default()       { return ColorValue::Named(255); }

// Legacy uint8_t constants for backward compatibility
constexpr uint8_t kBlack = 0;
constexpr uint8_t kRed = 1;
constexpr uint8_t kGreen = 2;
constexpr uint8_t kYellow = 3;
constexpr uint8_t kBlue = 4;
constexpr uint8_t kMagenta = 5;
constexpr uint8_t kCyan = 6;
constexpr uint8_t kWhite = 7;
constexpr uint8_t kGray = 8;
constexpr uint8_t kBrightRed = 9;
constexpr uint8_t kBrightGreen = 10;
constexpr uint8_t kBrightYellow = 11;
constexpr uint8_t kBrightBlue = 12;
constexpr uint8_t kBrightMagenta = 13;
constexpr uint8_t kBrightCyan = 14;
constexpr uint8_t kBrightWhite = 15;
constexpr uint8_t kDefault = 255;
}  // namespace Color

// Box constraints for layout
struct Box {
  int x{0};
  int y{0};
  int width{0};
  int height{0};

  Box() = default;
  Box(int x_pos, int y_pos, int w, int h) : x(x_pos), y(y_pos), width(w), height(h) {}

  bool Contains(int px, int py) const {
    return px >= x && px < x + width && py >= y && py < y + height;
  }
};

// Screen buffer for double buffering
class ScreenBuffer {
 public:
  ScreenBuffer(int width, int height);

  // Resize buffer
  void Resize(int width, int height);

  // Get dimensions
  int Width() const { return width_; }
  int Height() const { return height_; }

  // Access cell
  Cell& At(int x, int y);
  const Cell& At(int x, int y) const;

  // Clear buffer
  void Clear();

  // Check if position is valid
  bool IsValid(int x, int y) const;

 private:
  int width_;
  int height_;
  std::vector<Cell> cells_;
};

// Main screen class
class Screen {
 public:
  explicit Screen(Terminal& terminal);
  ~Screen();

  // Disable copy/move
  Screen(const Screen&) = delete;
  Screen& operator=(const Screen&) = delete;
  Screen(Screen&&) = delete;
  Screen& operator=(Screen&&) = delete;

  // Initialize
  void Initialize();

  // Resize to terminal size
  void Resize();

  // Get dimensions
  int Width() const { return buffer_.Width(); }
  int Height() const { return buffer_.Height(); }

  // Clear screen buffer
  void Clear();

  // Present buffer to terminal
  void Present();

  // Draw operations
  void DrawChar(int x, int y, char c);
  void DrawString(int x, int y, const std::string& text);
  void DrawText(int x, int y, const std::string& text, int max_width);

  // Set attributes (uint8_t backward compatible)
  void SetFgColor(int x, int y, uint8_t color);
  void SetBgColor(int x, int y, uint8_t color);

  // Set attributes (ColorValue - supports true-color)
  void SetFgColor(int x, int y, const ColorValue& color);
  void SetBgColor(int x, int y, const ColorValue& color);

  void SetBold(int x, int y, bool bold);
  void SetDim(int x, int y, bool dim);
  void SetReverse(int x, int y, bool reverse);

  // Fill area
  void Fill(int x, int y, int w, int h, char c);
  void FillRect(int x, int y, int w, int h, uint8_t bg_color);
  void FillRect(int x, int y, int w, int h, const ColorValue& bg_color);

  // Draw box
  void DrawBox(int x, int y, int w, int h);
  void DrawWindow(int x, int y, int w, int h, const std::string& title);

  // Access terminal
  Terminal& GetTerminal() { return terminal_; }

  // Color capability
  bool SupportsTrueColor() const;

 private:
  void PresentCell(const Cell& cell, const Cell& prev_cell, int x, int y);
  std::string BuildEscapeSequence(const Cell& cell, const Cell& prev);

  Terminal& terminal_;
  ScreenBuffer buffer_;
  ScreenBuffer prev_buffer_;
  bool initialized_;
  Cell current_style_;
  bool true_color_supported_{false};
};

// Interactive screen with event loop
class ScreenInteractive {
 public:
  static ScreenInteractive Fullscreen();
  static ScreenInteractive FixedSize(int width, int height);

  ~ScreenInteractive();

  // Disable copy/move
  ScreenInteractive(const ScreenInteractive&) = delete;
  ScreenInteractive& operator=(const ScreenInteractive&) = delete;
  ScreenInteractive(ScreenInteractive&&) = delete;
  ScreenInteractive& operator=(ScreenInteractive&&) = delete;

  // Run the event loop
  void Run(std::function<void()> render);

  // Run the event loop with a component for event handling
  void Run(std::function<void()> render, ComponentPtr component);

  // Exit the event loop
  void Exit();

  // Post an event to be processed
  void Post(std::function<void()> callback);

  // Access screen
  Screen& GetScreen() { return *screen_; }

  // Check if running
  bool IsRunning() const { return running_; }

 private:
  ScreenInteractive();

  void ProcessEvents();

  std::unique_ptr<Terminal> terminal_;
  std::unique_ptr<Screen> screen_;
  std::atomic<bool> running_;
  std::vector<std::function<void()>> event_queue_;
  std::mutex event_mutex_;
  ComponentPtr component_;
};

}  // namespace antui

#endif  // ANTUI_SCREEN_H_
