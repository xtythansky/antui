// Copyright (c) 2025 AntUI Authors
//
// Licensed under the MIT License. See LICENSE in the project root for details.

#ifndef ANTUI_ELEMENT_H_
#define ANTUI_ELEMENT_H_

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include "antui/screen.h"

namespace antui {

// Forward declaration
class Element;
using ElementPtr = std::shared_ptr<Element>;

// Size constraints
struct Size {
  int width{0};
  int height{0};

  Size() = default;
  Size(int w, int h) : width(w), height(h) {}

  static Size FullWidth(int height) { return Size{-1, height}; }
  static Size FullHeight(int width) { return Size{width, -1}; }
  static Size Full() { return Size{-1, -1}; }
};

// Render context
struct RenderContext {
  Screen* screen{nullptr};
  Box box;

  RenderContext(Screen* s, const Box& b) : screen(s), box(b) {}

  bool IsValid() const { return screen != nullptr; }
};

// Element base class
class Element {
 public:
  virtual ~Element() = default;

  // Get required size
  virtual Size Requirement() const = 0;

  // Render the element
  virtual void Render(const RenderContext& ctx) const = 0;

  // Get/set box
  const Box& GetBox() const { return box_; }
  void SetBox(const Box& box) { box_ = box; }

 protected:
  Box box_;
};

// Text element
class TextElement : public Element {
 public:
  explicit TextElement(std::string text);

  Size Requirement() const override;
  void Render(const RenderContext& ctx) const override;

 private:
  std::string text_;
  mutable Size cached_size_;
  mutable bool cached_{false};
};

// Container element (vbox/hbox)
class ContainerElement : public Element {
 public:
  enum class Direction {
    kVertical,
    kHorizontal
  };

  ContainerElement(Direction dir, std::vector<ElementPtr> children);

  Size Requirement() const override;
  void Render(const RenderContext& ctx) const override;

  void AddChild(ElementPtr child);

 private:
  Direction direction_;
  std::vector<ElementPtr> children_;
};

// Window element (with border and title)
class WindowElement : public Element {
 public:
  WindowElement(ElementPtr child, std::string title);

  Size Requirement() const override;
  void Render(const RenderContext& ctx) const override;

 private:
  ElementPtr child_;
  std::string title_;
};

// Filler element (takes remaining space)
class FillerElement : public Element {
 public:
  FillerElement();

  Size Requirement() const override { return Size::Full(); }
  void Render(const RenderContext& ctx) const override;
};

// Flex element (wraps child to take remaining space, renders child inside)
class FlexElement : public Element {
 public:
  explicit FlexElement(ElementPtr child);

  Size Requirement() const override;
  void Render(const RenderContext& ctx) const override;

 private:
  ElementPtr child_;
};

// Scroll area element (flex-sized container with vertical scroll support)
// Renders its child shifted up by the computed scroll offset, ensuring
// the latest content is visible when auto-scroll is active.
class ScrollAreaElement : public Element {
 public:
  ScrollAreaElement(ElementPtr child, int scroll_offset, bool auto_scroll)
      : child_(std::move(child)),
        scroll_offset_(scroll_offset),
        auto_scroll_(auto_scroll) {}

  Size Requirement() const override { return Size::Full(); }

  void Render(const RenderContext& ctx) const override {
    if (!ctx.IsValid() || !child_) return;

    auto child_req = child_->Requirement();
    int child_height = (child_req.height < 0) ? 0 : child_req.height;
    int visible_height = ctx.box.height;

    // Calculate how many rows to skip from the top
    int skip_y = 0;
    if (child_height > visible_height) {
      if (auto_scroll_ || scroll_offset_ == 0) {
        // Show the bottom of the content (latest messages)
        skip_y = child_height - visible_height;
      } else {
        // Show content that is scroll_offset_ lines above the bottom
        skip_y = child_height - visible_height - scroll_offset_;
        if (skip_y < 0) skip_y = 0;
      }
    }

    // Render the child shifted up by skip_y.
    // Characters at negative y-coordinates are safely clipped by
    // Screen::DrawChar's bounds checking (IsValid rejects y < 0).
    Box scrolled_box(ctx.box.x, ctx.box.y - skip_y, ctx.box.width,
                     child_height);
    RenderContext child_ctx(ctx.screen, scrolled_box);
    child_->Render(child_ctx);
  }

 private:
  ElementPtr child_;
  int scroll_offset_;
  bool auto_scroll_;
};

// Separator element
class SeparatorElement : public Element {
 public:
  enum class Type {
    kHorizontal,
    kVertical
  };

  explicit SeparatorElement(Type type);

  Size Requirement() const override;
  void Render(const RenderContext& ctx) const override;

 private:
  Type type_;
};

// Styled element wrapper
class StyledElement : public Element {
 public:
  struct Style {
    std::optional<ColorValue> fg_color;
    std::optional<ColorValue> bg_color;
    std::optional<bool> bold;
    std::optional<bool> dim;
    std::optional<bool> reverse;
  };

  StyledElement(ElementPtr child, Style style);

  Size Requirement() const override;
  void Render(const RenderContext& ctx) const override;

 private:
  ElementPtr child_;
  Style style_;
};

// Message bubble element (renders a single chat message with role-based styling)
class MessageBubbleElement : public Element {
 public:
  // Message role
  enum class Role {
    kUser,
    kAssistant,
    kTool,
    kSystem
  };

  MessageBubbleElement(Role role, const std::string& content,
                       const std::string& tool_name = "");

  Size Requirement() const override;
  void Render(const RenderContext& ctx) const override;

 private:
  Role role_;
  std::string content_;
  std::string tool_name_;
  mutable Size cached_size_;
  mutable bool cached_{false};

  // Get prefix string for the role
  std::string GetPrefix() const;
  // Get foreground color for the role
  ColorValue GetRoleColor() const;
};

// Status bar element (renders a single-line info bar with inverted style)
class StatusBarElement : public Element {
 public:
  StatusBarElement(const std::string& left, const std::string& right);

  Size Requirement() const override;
  void Render(const RenderContext& ctx) const override;

 private:
  std::string left_text_;   // Left-aligned content (model + cwd)
  std::string right_text_;  // Right-aligned content (time + tokens + cost)
};

// Gradient direction
enum class GradientDirection {
  kHorizontal,  // Left to right
  kVertical,    // Top to bottom
  kDiagonal     // Top-left to bottom-right
};

// Gradient element (applies linear color gradient over child)
class GradientElement : public Element {
 public:
  enum class Target {
    kBackground,  // Gradient applied to background color
    kForeground   // Gradient applied to foreground color
  };

  GradientElement(ColorValue from, ColorValue to,
                  GradientDirection dir, Target target, ElementPtr child);

  Size Requirement() const override;
  void Render(const RenderContext& ctx) const override;

 private:
  ColorValue from_;
  ColorValue to_;
  GradientDirection direction_;
  Target target_;
  ElementPtr child_;
};

// ============ Factory Functions ============

// Text
ElementPtr Text(std::string_view str);
ElementPtr Text(const std::string& str);

// Layout containers
ElementPtr VBox(std::vector<ElementPtr> children);
ElementPtr HBox(std::vector<ElementPtr> children);

// Window
ElementPtr Window(std::string title, ElementPtr content);

// Filler
ElementPtr Filler();

// Separators
ElementPtr Separator();
ElementPtr SeparatorEmpty();
ElementPtr VSeparator();

// Styling decorators (uint8_t backward compatible)
ElementPtr FgColor(uint8_t color, ElementPtr child);
ElementPtr BgColor(uint8_t color, ElementPtr child);

// Styling decorators (ColorValue - supports true-color)
ElementPtr FgColor(const ColorValue& color, ElementPtr child);
ElementPtr BgColor(const ColorValue& color, ElementPtr child);

ElementPtr Bold(ElementPtr child);
ElementPtr Dim(ElementPtr child);
ElementPtr Inverted(ElementPtr child);

// Gradient decorators
ElementPtr GradientBg(ColorValue from, ColorValue to,
                     GradientDirection dir, ElementPtr child);
ElementPtr GradientFg(ColorValue from, ColorValue to,
                     GradientDirection dir, ElementPtr child);

// Size constraints
ElementPtr Sized(int width, int height, ElementPtr child);
ElementPtr Width(int w, ElementPtr child);
ElementPtr Height(int h, ElementPtr child);
// Flex / ScrollArea
ElementPtr Flex(ElementPtr child);
ElementPtr FlexGrow(ElementPtr child);
ElementPtr ScrollArea(ElementPtr child, int scroll_offset, bool auto_scroll);

// Border
ElementPtr Border(ElementPtr child);
ElementPtr BorderLight(ElementPtr child);
ElementPtr BorderHeavy(ElementPtr child);
ElementPtr BorderDouble(ElementPtr child);

// Frame (scrollable)
ElementPtr Frame(ElementPtr child);
ElementPtr VScrollIndicator(ElementPtr child);
ElementPtr HScrollIndicator(ElementPtr child);

// Message bubble (for ConchComponent)
ElementPtr MessageBubble(MessageBubbleElement::Role role,
                         const std::string& content,
                         const std::string& tool_name = "");

// Status bar
ElementPtr StatusBar(const std::string& left, const std::string& right);

// Pipe operator for chaining decorators
inline ElementPtr operator|(ElementPtr element,
                            std::function<ElementPtr(ElementPtr)> decorator) {
  return decorator(element);
}

}  // namespace antui

#endif  // ANTUI_ELEMENT_H_
