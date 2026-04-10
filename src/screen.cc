// Copyright (c) 2025 AntUI Authors
//
// Licensed under the MIT License. See LICENSE in the project root for details.

#include "antui/screen.h"

#include <algorithm>
#include <cassert>
#include <sstream>
#include <thread>

#include "antui/component.h"
#include "antui/event.h"

namespace antui {

// ============ ColorValue implementation ============

uint8_t ColorValue::ToPalette256() const {
  switch (type) {
    case ColorType::kNamed:
    case ColorType::kPalette256:
      return index;
    case ColorType::kTrueColor:
      break;
  }

  // Convert RGB to nearest 256-color palette index
  // 256-color palette layout:
  //   0-7:   standard 8 colors
  //   8-15:  bright 8 colors
  //   16-231: 6x6x6 color cube (r*36 + g*6 + b + 16), where r,g,b in 0-5
  //   232-255: 24 grayscale shades

  // Try grayscale first (if r ≈ g ≈ b)
  if (r == g && g == b) {
    if (r < 8) return 16;  // closest to black in color cube
    if (r > 248) return 231;  // closest to white in color cube
    // Map to grayscale range 232-255
    return static_cast<uint8_t>(232 + (r - 8) * 24 / 247);
  }

  // Map to 6x6x6 color cube (indices 16-231)
  auto scale = [](uint8_t v) -> int {
    // Map 0-255 to 0-5
    if (v < 48) return 0;
    if (v < 115) return 1;
    return std::min(5, (v - 35) * 6 / 205);
  };
  int ri = scale(r);
  int gi = scale(g);
  int bi = scale(b);
  return static_cast<uint8_t>(16 + ri * 36 + gi * 6 + bi);
}

ColorValue ColorValue::Lerp(const ColorValue& from, const ColorValue& to,
                            float t) {
  // Clamp t to [0, 1]
  t = std::max(0.0f, std::min(1.0f, t));

  // If both are the same type, interpolate accordingly
  // For simplicity, always produce a true-color result when interpolating
  // between different color types, or when either is true-color

  auto to_rgb = [](const ColorValue& c)
      -> std::tuple<uint8_t, uint8_t, uint8_t> {
    switch (c.type) {
      case ColorType::kTrueColor:
        return {c.r, c.g, c.b};
      case ColorType::kNamed:
      case ColorType::kPalette256:
        // Convert palette index to approximate RGB
        if (c.index < 16) {
          // Standard 16 colors - approximate RGB values
          static const uint8_t kColorRGB[16][3] = {
              {0, 0, 0},       // 0: black
              {128, 0, 0},     // 1: red
              {0, 128, 0},     // 2: green
              {128, 128, 0},   // 3: yellow
              {0, 0, 128},     // 4: blue
              {128, 0, 128},   // 5: magenta
              {0, 128, 128},   // 6: cyan
              {192, 192, 192}, // 7: white
              {128, 128, 128}, // 8: gray
              {255, 0, 0},     // 9: bright red
              {0, 255, 0},     // 10: bright green
              {255, 255, 0},   // 11: bright yellow
              {0, 0, 255},     // 12: bright blue
              {255, 0, 255},   // 13: bright magenta
              {0, 255, 255},   // 14: bright cyan
              {255, 255, 255}  // 15: bright white
          };
          return {kColorRGB[c.index][0], kColorRGB[c.index][1],
                  kColorRGB[c.index][2]};
        }
        if (c.index >= 232) {
          // Grayscale: 232-255 map to 8-238 in steps of ~10
          uint8_t gray = static_cast<uint8_t>(8 + (c.index - 232) * 10);
          return {gray, gray, gray};
        }
        if (c.index >= 16 && c.index <= 231) {
          // 6x6x6 color cube
          int idx = c.index - 16;
          int ri = idx / 36;
          int gi = (idx % 36) / 6;
          int bi = idx % 6;
          auto scale = [](int v) -> uint8_t {
            return static_cast<uint8_t>(v == 0 ? 0 : (55 + v * 40));
          };
          return {scale(ri), scale(gi), scale(bi)};
        }
        return {255, 255, 255};  // default
    }
    return {255, 255, 255};
  };

  auto [r1i, g1i, b1i] = to_rgb(from);
  auto [r2i, g2i, b2i] = to_rgb(to);

  auto lerp_channel = [](uint8_t a, uint8_t b, float t) -> uint8_t {
    return static_cast<uint8_t>(a + (b - a) * t);
  };

  return ColorValue::RGB(lerp_channel(r1i, r2i, t), lerp_channel(g1i, g2i, t),
                         lerp_channel(b1i, b2i, t));
}

// ScreenBuffer implementation
ScreenBuffer::ScreenBuffer(int width, int height)
    : width_(std::max(1, width)), height_(std::max(1, height)),
      cells_(static_cast<size_t>(width_) * static_cast<size_t>(height_)) {}

void ScreenBuffer::Resize(int width, int height) {
  width_ = std::max(1, width);
  height_ = std::max(1, height);
  cells_.resize(static_cast<size_t>(width_) * static_cast<size_t>(height_));
  Clear();
}

Cell& ScreenBuffer::At(int x, int y) {
  assert(x >= 0 && x < width_ && y >= 0 && y < height_);
  return cells_[static_cast<size_t>(y) * static_cast<size_t>(width_) +
                static_cast<size_t>(x)];
}

const Cell& ScreenBuffer::At(int x, int y) const {
  assert(x >= 0 && x < width_ && y >= 0 && y < height_);
  return cells_[static_cast<size_t>(y) * static_cast<size_t>(width_) +
                static_cast<size_t>(x)];
}

void ScreenBuffer::Clear() {
  for (auto& cell : cells_) {
    cell = Cell{};
  }
}

bool ScreenBuffer::IsValid(int x, int y) const {
  return x >= 0 && x < width_ && y >= 0 && y < height_;
}

// Screen implementation
Screen::Screen(Terminal& terminal)
    : terminal_(terminal),
      buffer_(80, 24),
      prev_buffer_(80, 24),
      initialized_(false) {}

Screen::~Screen() {
  if (initialized_) {
    terminal_.ShowCursor(true);
  }
}

void Screen::Initialize() {
  terminal_.Initialize(true);
  terminal_.ShowCursor(false);
  true_color_supported_ = terminal_.SupportsTrueColor();
  Resize();
  initialized_ = true;
}

void Screen::Resize() {
  auto size = terminal_.Size();
  buffer_.Resize(size.width, size.height);
  prev_buffer_.Resize(size.width, size.height);
  Clear();
}

void Screen::Clear() { buffer_.Clear(); }

void Screen::Present() {
  if (!initialized_) return;

  std::ostringstream output;
  Cell prev_style{};

  for (int y = 0; y < buffer_.Height(); ++y) {
    for (int x = 0; x < buffer_.Width(); ++x) {
      const Cell& cell = buffer_.At(x, y);
      const Cell& prev = prev_buffer_.At(x, y);

      // Skip unchanged cells
      if (cell.character == prev.character && cell.fg_color == prev.fg_color &&
          cell.bg_color == prev.bg_color && cell.bold == prev.bold &&
          cell.dim == prev.dim && cell.reverse == prev.reverse) {
        continue;
      }

      // Position cursor to the changed cell
      output << "\033[" << (y + 1) << ";" << (x + 1) << "H";

      // Build escape sequence for style changes
      if (cell.fg_color != prev_style.fg_color ||
          cell.bg_color != prev_style.bg_color ||
          cell.bold != prev_style.bold || cell.dim != prev_style.dim ||
          cell.reverse != prev_style.reverse) {
        output << BuildEscapeSequence(cell, prev_style);
        prev_style = cell;
      }

      // Output character
      output << cell.character;
    }
  }

  // Reset style at end
  output << "\033[0m";

  terminal_.Write(output.str());
  terminal_.Flush();

  // Swap buffers
  prev_buffer_ = buffer_;
}

std::string Screen::BuildEscapeSequence(const Cell& cell, const Cell& prev) {
  std::ostringstream seq;
  seq << "\033[";
  bool first = true;

  // Reset if needed
  if (prev.bold || prev.dim || prev.underline || prev.reverse ||
      !prev.fg_color.IsDefault() || !prev.bg_color.IsDefault()) {
    seq << "0";
    first = false;
  }

  // Bold
  if (cell.bold) {
    if (!first) seq << ";";
    seq << "1";
    first = false;
  }

  // Dim
  if (cell.dim) {
    if (!first) seq << ";";
    seq << "2";
    first = false;
  }

  // Reverse (inverted)
  if (cell.reverse) {
    if (!first) seq << ";";
    seq << "7";
    first = false;
  }

  // Underline
  if (cell.underline) {
    if (!first) seq << ";";
    seq << "4";
    first = false;
  }

  // Foreground color
  if (!cell.fg_color.IsDefault()) {
    if (!first) seq << ";";
    switch (cell.fg_color.type) {
      case ColorType::kNamed: {
        uint8_t idx = cell.fg_color.index;
        if (idx < 8) {
          seq << (30 + idx);
        } else if (idx < 16) {
          seq << (90 + idx - 8);
        }
        break;
      }
      case ColorType::kPalette256:
        seq << "38;5;" << static_cast<int>(cell.fg_color.index);
        break;
      case ColorType::kTrueColor:
        if (true_color_supported_) {
          seq << "38;2;" << static_cast<int>(cell.fg_color.r) << ";"
              << static_cast<int>(cell.fg_color.g) << ";"
              << static_cast<int>(cell.fg_color.b);
        } else {
          // Fallback to 256-color palette
          seq << "38;5;" << static_cast<int>(cell.fg_color.ToPalette256());
        }
        break;
    }
    first = false;
  }

  // Background color
  if (!cell.bg_color.IsDefault()) {
    if (!first) seq << ";";
    switch (cell.bg_color.type) {
      case ColorType::kNamed: {
        uint8_t idx = cell.bg_color.index;
        if (idx < 8) {
          seq << (40 + idx);
        } else if (idx < 16) {
          seq << (100 + idx - 8);
        }
        break;
      }
      case ColorType::kPalette256:
        seq << "48;5;" << static_cast<int>(cell.bg_color.index);
        break;
      case ColorType::kTrueColor:
        if (true_color_supported_) {
          seq << "48;2;" << static_cast<int>(cell.bg_color.r) << ";"
              << static_cast<int>(cell.bg_color.g) << ";"
              << static_cast<int>(cell.bg_color.b);
        } else {
          // Fallback to 256-color palette
          seq << "48;5;" << static_cast<int>(cell.bg_color.ToPalette256());
        }
        break;
    }
    first = false;
  }

  seq << "m";
  return seq.str();
}

void Screen::DrawChar(int x, int y, char c) {
  if (buffer_.IsValid(x, y)) {
    buffer_.At(x, y).character = c;
  }
}

void Screen::DrawString(int x, int y, const std::string& text) {
  int cx = x;
  for (char c : text) {
    if (buffer_.IsValid(cx, y)) {
      buffer_.At(cx, y).character = c;
    }
    cx++;
  }
}

void Screen::DrawText(int x, int y, const std::string& text, int max_width) {
  int cx = x;
  int count = 0;
  for (char c : text) {
    if (count >= max_width) break;
    if (buffer_.IsValid(cx, y)) {
      buffer_.At(cx, y).character = c;
    }
    cx++;
    count++;
  }
}

void Screen::SetFgColor(int x, int y, uint8_t color) {
  if (buffer_.IsValid(x, y)) {
    buffer_.At(x, y).fg_color = ColorValue::Named(color);
  }
}

void Screen::SetBgColor(int x, int y, uint8_t color) {
  if (buffer_.IsValid(x, y)) {
    buffer_.At(x, y).bg_color = ColorValue::Named(color);
  }
}

void Screen::SetFgColor(int x, int y, const ColorValue& color) {
  if (buffer_.IsValid(x, y)) {
    buffer_.At(x, y).fg_color = color;
  }
}

void Screen::SetBgColor(int x, int y, const ColorValue& color) {
  if (buffer_.IsValid(x, y)) {
    buffer_.At(x, y).bg_color = color;
  }
}

void Screen::SetBold(int x, int y, bool bold) {
  if (buffer_.IsValid(x, y)) {
    buffer_.At(x, y).bold = bold;
  }
}

void Screen::SetDim(int x, int y, bool dim) {
  if (buffer_.IsValid(x, y)) {
    buffer_.At(x, y).dim = dim;
  }
}

void Screen::SetReverse(int x, int y, bool reverse) {
  if (buffer_.IsValid(x, y)) {
    buffer_.At(x, y).reverse = reverse;
  }
}

void Screen::Fill(int x, int y, int w, int h, char c) {
  for (int dy = 0; dy < h; ++dy) {
    for (int dx = 0; dx < w; ++dx) {
      DrawChar(x + dx, y + dy, c);
    }
  }
}

void Screen::FillRect(int x, int y, int w, int h, uint8_t bg_color) {
  FillRect(x, y, w, h, ColorValue::Named(bg_color));
}

void Screen::FillRect(int x, int y, int w, int h, const ColorValue& bg_color) {
  for (int dy = 0; dy < h; ++dy) {
    for (int dx = 0; dx < w; ++dx) {
      if (buffer_.IsValid(x + dx, y + dy)) {
        buffer_.At(x + dx, y + dy).bg_color = bg_color;
      }
    }
  }
}

bool Screen::SupportsTrueColor() const { return true_color_supported_; }

void Screen::DrawBox(int x, int y, int w, int h) {
  if (w < 2 || h < 2) return;

  // Corners
  DrawChar(x, y, '+');
  DrawChar(x + w - 1, y, '+');
  DrawChar(x, y + h - 1, '+');
  DrawChar(x + w - 1, y + h - 1, '+');

  // Horizontal lines
  for (int dx = 1; dx < w - 1; ++dx) {
    DrawChar(x + dx, y, '-');
    DrawChar(x + dx, y + h - 1, '-');
  }

  // Vertical lines
  for (int dy = 1; dy < h - 1; ++dy) {
    DrawChar(x, y + dy, '|');
    DrawChar(x + w - 1, y + dy, '|');
  }
}

void Screen::DrawWindow(int x, int y, int w, int h, const std::string& title) {
  DrawBox(x, y, w, h);

  // Draw title
  if (!title.empty() && w > 4) {
    int title_len = std::min(static_cast<int>(title.length()), w - 4);
    int title_x = x + 2;
    DrawString(title_x, y, title.substr(0, title_len));
  }
}

// ScreenInteractive implementation
ScreenInteractive::ScreenInteractive()
    : terminal_(std::make_unique<Terminal>()),
      screen_(nullptr),
      running_(false) {}

ScreenInteractive::~ScreenInteractive() { Exit(); }

ScreenInteractive ScreenInteractive::Fullscreen() {
  return ScreenInteractive();
}

ScreenInteractive ScreenInteractive::FixedSize(int width, int height) {
  // TODO: Implement proper fixed-size terminal initialization
  // For now, falls back to fullscreen mode
  (void)width;
  (void)height;
  return ScreenInteractive();
}

void ScreenInteractive::Run(std::function<void()> render) {
  Run(std::move(render), nullptr);
}

void ScreenInteractive::Run(std::function<void()> render,
                             ComponentPtr component) {
  bool expected = false;
  if (!running_.compare_exchange_strong(expected, true)) return;

  component_ = std::move(component);

  terminal_->Initialize(true);
  screen_ = std::make_unique<Screen>(*terminal_);
  screen_->Initialize();

  // Handle resize
  terminal_->OnResize([this](TerminalSize size) {
    (void)size;
    Post([this] {
      if (screen_) screen_->Resize();
    });
  });

  // Main loop
  while (running_) {
    // Process posted events
    ProcessEvents();

    // Read keyboard input
    if (terminal_->HasInput()) {
      auto key = terminal_->ReadKey();
      if (key) {
        Event event = EventConverter::FromTerminalKey(*key);
        if (component_) {
          component_->HandleEvent(event);
        }
        // Check for quit (Escape key or Ctrl+C)
        if (event.IsKey() &&
            (event.GetKeyCode() == Key::kEscape ||
             event.GetKeyCode() == Key::kCtrlC)) {
          break;
        }
      }
    }

    // Render
    screen_->Clear();
    render();
    screen_->Present();

    // Small delay to prevent CPU spinning
    std::this_thread::sleep_for(
        std::chrono::milliseconds(16));  // ~60 FPS
  }

  component_.reset();
  screen_.reset();
  terminal_->Shutdown();
  running_ = false;
}

void ScreenInteractive::Exit() { running_ = false; }

void ScreenInteractive::Post(std::function<void()> callback) {
  std::lock_guard<std::mutex> lock(event_mutex_);
  event_queue_.push_back(std::move(callback));
}

void ScreenInteractive::ProcessEvents() {
  std::vector<std::function<void()>> events;
  {
    std::lock_guard<std::mutex> lock(event_mutex_);
    events = std::move(event_queue_);
    event_queue_.clear();
  }

  for (auto& event : events) {
    event();
  }
}

}  // namespace antui
