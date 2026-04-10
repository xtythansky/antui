// Copyright (c) 2025 AntUI Authors
//
// Licensed under the MIT License. See LICENSE in the project root for details.

#include "antui/element.h"

#include <algorithm>
#include <numeric>

namespace antui {

// TextElement implementation
TextElement::TextElement(std::string text)
    : text_(std::move(text)), cached_(false) {}

Size TextElement::Requirement() const {
  if (!cached_) {
    // Calculate size based on text content
    int max_width = 0;
    int current_width = 0;
    int lines = 1;

    for (char c : text_) {
      if (c == '\n') {
        max_width = std::max(max_width, current_width);
        current_width = 0;
        lines++;
      } else {
        current_width++;
      }
    }
    max_width = std::max(max_width, current_width);

    cached_size_ = Size(max_width, lines);
    cached_ = true;
  }
  return cached_size_;
}

void TextElement::Render(const RenderContext& ctx) const {
  if (!ctx.IsValid()) return;

  int x = ctx.box.x;
  int y = ctx.box.y;
  int max_x = ctx.box.x + ctx.box.width;
  int max_y = ctx.box.y + ctx.box.height;

  for (char c : text_) {
    if (c == '\n') {
      x = ctx.box.x;
      y++;
      if (y >= max_y) break;
    } else {
      if (x < max_x && y < max_y) {
        ctx.screen->DrawChar(x, y, c);
      }
      x++;
    }
  }
}

// ContainerElement implementation
ContainerElement::ContainerElement(Direction dir,
                                   std::vector<ElementPtr> children)
    : direction_(dir), children_(std::move(children)) {}

Size ContainerElement::Requirement() const {
  int total_width = 0;
  int total_height = 0;

  for (const auto& child : children_) {
    auto req = child->Requirement();
    // Treat negative (flex) sizes as 0 for requirement calculation
    int req_w = (req.width < 0) ? 0 : req.width;
    int req_h = (req.height < 0) ? 0 : req.height;
    if (direction_ == Direction::kVertical) {
      total_width = std::max(total_width, req_w);
      total_height += req_h;
    } else {
      total_width += req_w;
      total_height = std::max(total_height, req_h);
    }
  }

  return Size(total_width, total_height);
}

void ContainerElement::Render(const RenderContext& ctx) const {
  if (!ctx.IsValid() || children_.empty()) return;

  int x = ctx.box.x;
  int y = ctx.box.y;

  // Calculate flex space
  int total_main = 0;
  int flex_count = 0;

  for (const auto& child : children_) {
    auto req = child->Requirement();
    if (direction_ == Direction::kVertical) {
      if (req.height < 0) {
        flex_count++;
      } else {
        total_main += req.height;
      }
    } else {
      if (req.width < 0) {
        flex_count++;
      } else {
        total_main += req.width;
      }
    }
  }

  int available_main = (direction_ == Direction::kVertical) ? ctx.box.height
                                                            : ctx.box.width;
  int flex_size =
      (flex_count > 0) ? std::max(0, (available_main - total_main) / flex_count)
                       : 0;

  // Render children
  for (const auto& child : children_) {
    auto req = child->Requirement();

    int child_width, child_height;

    if (direction_ == Direction::kVertical) {
      child_width = ctx.box.width;
      child_height = (req.height < 0) ? flex_size : req.height;
    } else {
      child_width = (req.width < 0) ? flex_size : req.width;
      child_height = ctx.box.height;
    }

    // Clamp to remaining space
    child_width = std::min(child_width, ctx.box.x + ctx.box.width - x);
    child_height = std::min(child_height, ctx.box.y + ctx.box.height - y);

    if (child_width > 0 && child_height > 0) {
      Box child_box(x, y, child_width, child_height);
      RenderContext child_ctx(ctx.screen, child_box);
      child->Render(child_ctx);
    }

    // Advance position
    if (direction_ == Direction::kVertical) {
      y += child_height;
    } else {
      x += child_width;
    }
  }
}

void ContainerElement::AddChild(ElementPtr child) {
  children_.push_back(std::move(child));
}

// WindowElement implementation
WindowElement::WindowElement(ElementPtr child, std::string title)
    : child_(std::move(child)), title_(std::move(title)) {}

Size WindowElement::Requirement() const {
  auto child_req = child_->Requirement();
  // Add border space
  return Size(child_req.width + 2, child_req.height + 2);
}

void WindowElement::Render(const RenderContext& ctx) const {
  if (!ctx.IsValid()) return;

  // Draw border
  ctx.screen->DrawWindow(ctx.box.x, ctx.box.y, ctx.box.width, ctx.box.height,
                         title_);

  // Render child inside
  if (ctx.box.width > 2 && ctx.box.height > 2) {
    Box child_box(ctx.box.x + 1, ctx.box.y + 1, ctx.box.width - 2,
                  ctx.box.height - 2);
    RenderContext child_ctx(ctx.screen, child_box);
    child_->Render(child_ctx);
  }
}

// FillerElement implementation
FillerElement::FillerElement() {}

void FillerElement::Render(const RenderContext& ctx) const {
  // Filler doesn't render anything, just takes space
  (void)ctx;
}

// FlexElement implementation
FlexElement::FlexElement(ElementPtr child)
    : child_(std::move(child)) {}

Size FlexElement::Requirement() const {
  // Return Full() so ContainerElement allocates all remaining space
  return Size::Full();
}

void FlexElement::Render(const RenderContext& ctx) const {
  if (!ctx.IsValid() || !child_) return;
  // Render child inside the allocated flex area
  child_->Render(ctx);
}

// SeparatorElement implementation
SeparatorElement::SeparatorElement(Type type) : type_(type) {}

Size SeparatorElement::Requirement() const {
  if (type_ == Type::kHorizontal) {
    return Size(0, 1);
  } else {
    return Size(1, 0);
  }
}

void SeparatorElement::Render(const RenderContext& ctx) const {
  if (!ctx.IsValid()) return;

  if (type_ == Type::kHorizontal) {
    for (int x = ctx.box.x; x < ctx.box.x + ctx.box.width; ++x) {
      ctx.screen->DrawChar(x, ctx.box.y, '-');
    }
  } else {
    for (int y = ctx.box.y; y < ctx.box.y + ctx.box.height; ++y) {
      ctx.screen->DrawChar(ctx.box.x, y, '|');
    }
  }
}

// StyledElement implementation
StyledElement::StyledElement(ElementPtr child, Style style)
    : child_(std::move(child)), style_(std::move(style)) {}

Size StyledElement::Requirement() const { return child_->Requirement(); }

void StyledElement::Render(const RenderContext& ctx) const {
  if (!ctx.IsValid()) return;

  // Apply style to region before rendering child
  for (int y = ctx.box.y; y < ctx.box.y + ctx.box.height; ++y) {
    for (int x = ctx.box.x; x < ctx.box.x + ctx.box.width; ++x) {
      if (style_.fg_color) {
        ctx.screen->SetFgColor(x, y, *style_.fg_color);
      }
      if (style_.bg_color) {
        ctx.screen->SetBgColor(x, y, *style_.bg_color);
      }
      if (style_.bold) {
        ctx.screen->SetBold(x, y, *style_.bold);
      }
      if (style_.dim) {
        ctx.screen->SetDim(x, y, *style_.dim);
      }
      if (style_.reverse) {
        ctx.screen->SetReverse(x, y, *style_.reverse);
      }
    }
  }

  child_->Render(ctx);
}

// GradientElement implementation
GradientElement::GradientElement(ColorValue from, ColorValue to,
                                 GradientDirection dir, Target target,
                                 ElementPtr child)
    : from_(from),
      to_(to),
      direction_(dir),
      target_(target),
      child_(std::move(child)) {}

Size GradientElement::Requirement() const { return child_->Requirement(); }

void GradientElement::Render(const RenderContext& ctx) const {
  if (!ctx.IsValid()) return;

  // First render the child to establish character content
  child_->Render(ctx);

  // Then overlay gradient colors on each cell
  for (int y = ctx.box.y; y < ctx.box.y + ctx.box.height; ++y) {
    for (int x = ctx.box.x; x < ctx.box.x + ctx.box.width; ++x) {
      // Calculate interpolation parameter t based on direction
      float t = 0.0f;
      switch (direction_) {
        case GradientDirection::kHorizontal:
          t = (ctx.box.width > 1)
                  ? static_cast<float>(x - ctx.box.x) / (ctx.box.width - 1)
                  : 0.0f;
          break;
        case GradientDirection::kVertical:
          t = (ctx.box.height > 1)
                  ? static_cast<float>(y - ctx.box.y) / (ctx.box.height - 1)
                  : 0.0f;
          break;
        case GradientDirection::kDiagonal: {
          float tx = (ctx.box.width > 1)
                         ? static_cast<float>(x - ctx.box.x) / (ctx.box.width - 1)
                         : 0.0f;
          float ty = (ctx.box.height > 1)
                         ? static_cast<float>(y - ctx.box.y) / (ctx.box.height - 1)
                         : 0.0f;
          t = (tx + ty) / 2.0f;
          break;
        }
      }

      ColorValue interpolated = ColorValue::Lerp(from_, to_, t);

      if (target_ == Target::kBackground) {
        ctx.screen->SetBgColor(x, y, interpolated);
      } else {
        ctx.screen->SetFgColor(x, y, interpolated);
      }
    }
  }
}

// ============ Factory Functions ============

// MessageBubbleElement implementation
MessageBubbleElement::MessageBubbleElement(Role role,
                                           const std::string& content,
                                           const std::string& tool_name)
    : role_(role), content_(content), tool_name_(tool_name), cached_(false) {}

std::string MessageBubbleElement::GetPrefix() const {
  switch (role_) {
    case Role::kUser:      return "> ";
    case Role::kAssistant: return "  ";
    case Role::kTool:      return "  > ";
    case Role::kSystem:    return "  ! ";
  }
  return "  ";
}

ColorValue MessageBubbleElement::GetRoleColor() const {
  switch (role_) {
    case Role::kUser:      return ColorValue::Named(6);  // Cyan
    case Role::kAssistant: return ColorValue::Named(7);  // White
    case Role::kTool:      return ColorValue::Named(3);  // Yellow
    case Role::kSystem:    return ColorValue::Named(8);  // Gray
  }
  return ColorValue::Named(7);
}

Size MessageBubbleElement::Requirement() const {
  if (!cached_) {
    std::string prefix = GetPrefix();
    std::string full_text = prefix + content_;
    // If this is a tool message with a name, prepend it
    if (role_ == Role::kTool && !tool_name_.empty()) {
      full_text = prefix + "[" + tool_name_ + "] " + content_;
    }

    int max_width = 0;
    int current_width = 0;
    int lines = 1;

    for (char c : full_text) {
      if (c == '\n') {
        max_width = std::max(max_width, current_width);
        current_width = 0;
        lines++;
      } else {
        current_width++;
      }
    }
    max_width = std::max(max_width, current_width);

    // Add one empty line after each message for spacing
    cached_size_ = Size(max_width, lines + 1);
    cached_ = true;
  }
  return cached_size_;
}

void MessageBubbleElement::Render(const RenderContext& ctx) const {
  if (!ctx.IsValid()) return;

  int x = ctx.box.x;
  int y = ctx.box.y;
  int max_x = ctx.box.x + ctx.box.width;
  int max_y = ctx.box.y + ctx.box.height;

  // Build the full display text
  std::string prefix = GetPrefix();
  std::string full_text;
  if (role_ == Role::kTool && !tool_name_.empty()) {
    full_text = prefix + "[" + tool_name_ + "] " + content_;
  } else {
    full_text = prefix + content_;
  }

  ColorValue role_color = GetRoleColor();
  bool is_dim = (role_ == Role::kTool);
  int prefix_len = static_cast<int>(prefix.length());
  int chars_drawn = 0;

  for (char c : full_text) {
    if (y >= max_y) break;

    if (c == '\n') {
      x = ctx.box.x;
      y++;
      chars_drawn = 0;
    } else {
      if (x < max_x && y < max_y) {
        ctx.screen->DrawChar(x, y, c);
        // Apply role color to the character
        ctx.screen->SetFgColor(x, y, role_color);
        // Dim tool messages
        if (is_dim) {
          ctx.screen->SetDim(x, y, true);
        }
        // Bold the prefix characters
        if (chars_drawn < prefix_len) {
          ctx.screen->SetBold(x, y, true);
        }
      }
      x++;
      chars_drawn++;
    }
  }
  // The bottom empty line (spacing) is already blank by default
}

// StatusBarElement implementation
StatusBarElement::StatusBarElement(const std::string& left,
                                   const std::string& right)
    : left_text_(left), right_text_(right) {}

Size StatusBarElement::Requirement() const {
  // Status bar is always 1 line high, full width
  return Size(0, 1);
}

void StatusBarElement::Render(const RenderContext& ctx) const {
  if (!ctx.IsValid()) return;

  int width = ctx.box.width;
  int x = ctx.box.x;
  int y = ctx.box.y;

  // Fill the entire bar with spaces and inverted style
  for (int dx = 0; dx < width; ++dx) {
    if (ctx.screen->GetTerminal().IsInitialized()) {
      ctx.screen->DrawChar(x + dx, y, ' ');
      ctx.screen->SetReverse(x + dx, y, true);
    }
  }

  // Draw left-aligned text
  int left_len = std::min(static_cast<int>(left_text_.length()), width);
  for (int i = 0; i < left_len; ++i) {
    ctx.screen->DrawChar(x + i, y, left_text_[i]);
    ctx.screen->SetReverse(x + i, y, true);
  }

  // Draw right-aligned text
  int right_len = static_cast<int>(right_text_.length());
  if (right_len > 0 && right_len < width) {
    int start_x = x + width - right_len;
    for (int i = 0; i < right_len && (start_x + i) < (x + width); ++i) {
      ctx.screen->DrawChar(start_x + i, y, right_text_[i]);
      ctx.screen->SetReverse(start_x + i, y, true);
    }
  }
}

ElementPtr Text(std::string_view str) {
  return std::make_shared<TextElement>(std::string(str));
}

ElementPtr Text(const std::string& str) {
  return std::make_shared<TextElement>(str);
}

ElementPtr VBox(std::vector<ElementPtr> children) {
  return std::make_shared<ContainerElement>(ContainerElement::Direction::kVertical,
                                            std::move(children));
}

ElementPtr HBox(std::vector<ElementPtr> children) {
  return std::make_shared<ContainerElement>(
      ContainerElement::Direction::kHorizontal, std::move(children));
}

ElementPtr Window(std::string title, ElementPtr content) {
  return std::make_shared<WindowElement>(std::move(content), std::move(title));
}

ElementPtr Filler() { return std::make_shared<FillerElement>(); }

ElementPtr Separator() {
  return std::make_shared<SeparatorElement>(SeparatorElement::Type::kHorizontal);
}

ElementPtr SeparatorEmpty() {
  // Empty separator - just returns a 0-size element
  return std::make_shared<TextElement>("");
}

ElementPtr VSeparator() {
  return std::make_shared<SeparatorElement>(SeparatorElement::Type::kVertical);
}

ElementPtr FgColor(uint8_t color, ElementPtr child) {
  StyledElement::Style style;
  style.fg_color = ColorValue::Named(color);
  return std::make_shared<StyledElement>(std::move(child), style);
}

ElementPtr BgColor(uint8_t color, ElementPtr child) {
  StyledElement::Style style;
  style.bg_color = ColorValue::Named(color);
  return std::make_shared<StyledElement>(std::move(child), style);
}

ElementPtr FgColor(const ColorValue& color, ElementPtr child) {
  StyledElement::Style style;
  style.fg_color = color;
  return std::make_shared<StyledElement>(std::move(child), style);
}

ElementPtr BgColor(const ColorValue& color, ElementPtr child) {
  StyledElement::Style style;
  style.bg_color = color;
  return std::make_shared<StyledElement>(std::move(child), style);
}

ElementPtr Bold(ElementPtr child) {
  StyledElement::Style style;
  style.bold = true;
  return std::make_shared<StyledElement>(std::move(child), style);
}

ElementPtr Dim(ElementPtr child) {
  StyledElement::Style style;
  style.dim = true;
  return std::make_shared<StyledElement>(std::move(child), style);
}

ElementPtr Inverted(ElementPtr child) {
  StyledElement::Style style;
  style.reverse = true;
  return std::make_shared<StyledElement>(std::move(child), style);
}

ElementPtr GradientBg(ColorValue from, ColorValue to,
                      GradientDirection dir, ElementPtr child) {
  return std::make_shared<GradientElement>(from, to, dir,
      GradientElement::Target::kBackground, std::move(child));
}

ElementPtr GradientFg(ColorValue from, ColorValue to,
                      GradientDirection dir, ElementPtr child) {
  return std::make_shared<GradientElement>(from, to, dir,
      GradientElement::Target::kForeground, std::move(child));
}

ElementPtr Sized(int width, int height, ElementPtr child) {
  // For now, just return the child - proper size constraint would need more
  // work
  (void)width;
  (void)height;
  return child;
}

ElementPtr Width(int w, ElementPtr child) {
  (void)w;
  return child;
}

ElementPtr Height(int h, ElementPtr child) {
  (void)h;
  return child;
}

ElementPtr Flex(ElementPtr child) {
  return std::make_shared<FlexElement>(std::move(child));
}

ElementPtr FlexGrow(ElementPtr child) { return Flex(std::move(child)); }

ElementPtr ScrollArea(ElementPtr child, int scroll_offset, bool auto_scroll) {
  return std::make_shared<ScrollAreaElement>(std::move(child), scroll_offset,
                                             auto_scroll);
}

ElementPtr Border(ElementPtr child) {
  return std::make_shared<WindowElement>(std::move(child), "");
}

ElementPtr BorderLight(ElementPtr child) { return Border(std::move(child)); }

ElementPtr BorderHeavy(ElementPtr child) { return Border(std::move(child)); }

ElementPtr BorderDouble(ElementPtr child) { return Border(std::move(child)); }

ElementPtr Frame(ElementPtr child) {
  // Frame allows scrolling - for now just pass through
  return child;
}

ElementPtr VScrollIndicator(ElementPtr child) {
  // Add scroll indicator - for now just pass through
  return child;
}

ElementPtr HScrollIndicator(ElementPtr child) { return child; }

ElementPtr MessageBubble(MessageBubbleElement::Role role,
                         const std::string& content,
                         const std::string& tool_name) {
  return std::make_shared<MessageBubbleElement>(role, content, tool_name);
}

ElementPtr StatusBar(const std::string& left, const std::string& right) {
  return std::make_shared<StatusBarElement>(left, right);
}

}  // namespace antui
