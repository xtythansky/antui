// Copyright (c) 2025 AntUI Authors
//
// Licensed under the MIT License. See LICENSE in the project root for details.

#include "antui/conch.h"

#include <algorithm>
#include <chrono>
#include <sstream>

#include "antui/screen.h"

namespace antui {

// Use alias to avoid element/component factory name collisions
namespace el = antui;

// ============ ConchComponent Implementation ============

ConchComponent::ConchComponent() = default;

void ConchComponent::AddMessage(const ConchMessage& message) {
  messages_.push_back(message);
  // If auto-scroll is active, scroll to the bottom
  if (auto_scroll_) {
    scroll_offset_ = 0;
  }
}

void ConchComponent::ClearMessages() {
  messages_.clear();
  scroll_offset_ = 0;
}

void ConchComponent::BeginStreaming(ConchRole role) {
  if (streaming_) EndStream();
  streaming_ = true;
  stream_role_ = role;
  stream_buffer_.clear();
  // Add a placeholder message for the streaming content
  ConchMessage msg;
  msg.role = role;
  msg.content = "";
  msg.timestamp = std::chrono::steady_clock::now();
  messages_.push_back(msg);
  if (auto_scroll_) scroll_offset_ = 0;
}

void ConchComponent::AppendStream(const std::string& text) {
  if (!streaming_) return;
  stream_buffer_ += text;
  // Update the last message with the streamed content
  if (!messages_.empty()) {
    messages_.back().content = stream_buffer_;
  }
}

void ConchComponent::EndStream() {
  if (!streaming_) return;
  streaming_ = false;
  // The last message already has the full streamed content
  stream_buffer_.clear();
}

void ConchComponent::SetStatus(const ConchStatus& status) {
  status_ = status;
}

void ConchComponent::SetTitle(const std::string& title) {
  title_ = title;
}

void ConchComponent::SetPlaceholder(const std::string& placeholder) {
  placeholder_ = placeholder;
}

void ConchComponent::SetInputContent(const std::string& content) {
  input_content_ = content;
  cursor_position_ = content.length();
}

void ConchComponent::ClearInput() {
  input_content_.clear();
  cursor_position_ = 0;
}

void ConchComponent::ScrollToBottom() {
  scroll_offset_ = 0;
  auto_scroll_ = true;
}

void ConchComponent::ScrollUp(int lines) {
  scroll_offset_ += lines;
  auto_scroll_ = false;
}

void ConchComponent::ScrollDown(int lines) {
  scroll_offset_ = std::max(0, scroll_offset_ - lines);
  if (scroll_offset_ == 0) {
    auto_scroll_ = true;
  }
}

int ConchComponent::GetLineCount(const std::string& text, int width) const {
  if (width <= 0) return 1;
  int lines = 1;
  int current = 0;
  for (char c : text) {
    if (c == '\n') {
      lines++;
      current = 0;
    } else {
      current++;
      if (current >= width) {
        lines++;
        current = 0;
      }
    }
  }
  return lines;
}

int ConchComponent::ComputeMessageLines(int available_width) const {
  int total = 0;
  for (const auto& msg : messages_) {
    std::string prefix;
    switch (msg.role) {
      case ConchRole::kUser:      prefix = "> "; break;
      case ConchRole::kAssistant: prefix = "  "; break;
      case ConchRole::kTool:      prefix = "  > "; break;
      case ConchRole::kSystem:    prefix = "  ! "; break;
    }
    std::string full;
    if (msg.role == ConchRole::kTool && !msg.tool_name.empty()) {
      full = prefix + "[" + msg.tool_name + "] " + msg.content;
    } else {
      full = prefix + msg.content;
    }
    // +1 for the spacing line after each message
    total += GetLineCount(full, available_width) + 1;
  }
  return total;
}

ElementPtr ConchComponent::Render() const {
  // Build the message list elements
  std::vector<ElementPtr> message_elements;
  message_elements.reserve(messages_.size());

  for (const auto& msg : messages_) {
    // If the message carries a raw element, use it directly
    if (msg.raw_element) {
      message_elements.push_back(msg.raw_element);
      continue;
    }

    MessageBubbleElement::Role role = MessageBubbleElement::Role::kSystem;
    switch (msg.role) {
      case ConchRole::kUser:      role = MessageBubbleElement::Role::kUser; break;
      case ConchRole::kAssistant: role = MessageBubbleElement::Role::kAssistant; break;
      case ConchRole::kTool:      role = MessageBubbleElement::Role::kTool; break;
      case ConchRole::kSystem:    role = MessageBubbleElement::Role::kSystem; break;
    }
    message_elements.push_back(
        el::MessageBubble(role, msg.content, msg.tool_name));
  }

  // Build the message area (scrollable content in a flex container)
  auto message_area = el::VBox(std::move(message_elements));

  // Build the input prompt
  std::string prompt_display;
  if (!input_content_.empty()) {
    prompt_display = input_content_;
  } else {
    prompt_display = placeholder_;
  }

  // Add cursor indicator at the current position when focused
  std::string prompt_line;
  if (has_focus_) {
    // Insert a block cursor character at cursor position
    if (cursor_position_ <= prompt_display.length()) {
      prompt_line = prompt_display.substr(0, cursor_position_)
                  + "\u2588"  // Block cursor (full block)
                  + prompt_display.substr(cursor_position_);
    } else {
      prompt_line = prompt_display + "\u2588";
    }
  } else {
    prompt_line = prompt_display;
  }

  ElementPtr prompt_element = std::make_shared<TextElement>(prompt_line);
  // Dim the placeholder text when unfocused and empty
  if (input_content_.empty() && !has_focus_) {
    prompt_element = el::Dim(prompt_element);
  }
  // Input prefix with inverted style for visibility
  auto prompt_prefix = el::Inverted(
      std::make_shared<TextElement>(" > "));
  auto prompt_row = el::HBox({prompt_prefix, prompt_element});

  // Build the status bar
  std::string status_left;
  if (!status_.model_name.empty()) {
    status_left += status_.model_name;
  }
  if (!status_.working_dir.empty()) {
    if (!status_left.empty()) status_left += " | ";
    // Show only the last directory component
    std::string dir = status_.working_dir;
    auto last_sep = dir.find_last_of("/\\");
    if (last_sep != std::string::npos && last_sep + 1 < dir.length()) {
      status_left += dir.substr(last_sep + 1);
    } else {
      status_left += dir;
    }
  }
  if (!title_.empty() && status_left.empty()) {
    status_left = title_;
  }

  std::string status_right;
  if (status_.tokens > 0) {
    status_right += std::to_string(status_.tokens) + " tok";
  }
  if (!status_.cost.empty()) {
    if (!status_right.empty()) status_right += " | ";
    status_right += status_.cost;
  }
  if (status_.elapsed_seconds > 0) {
    if (!status_right.empty()) status_right += " | ";
    int secs = static_cast<int>(status_.elapsed_seconds);
    int mins = secs / 60;
    secs = secs % 60;
    if (mins > 0) {
      status_right += std::to_string(mins) + "m" + std::to_string(secs) + "s";
    } else {
      status_right += std::to_string(secs) + "s";
    }
  }

  auto status_bar = el::StatusBar(status_left, status_right);

  // Compose the full layout: title | messages (flex) | separator | prompt | status
  std::vector<ElementPtr> layout_children;

  // Title bar (if set)
  if (!title_.empty()) {
    auto title_bar = el::Inverted(
        std::make_shared<TextElement>(" " + title_ + " "));
    layout_children.push_back(title_bar);
  }

  // Message area (takes remaining space with scroll support)
  layout_children.push_back(
      el::ScrollArea(message_area, scroll_offset_, auto_scroll_));

  // Separator between messages and input
  layout_children.push_back(el::Separator());

  // Input prompt
  layout_children.push_back(prompt_row);

  // Status bar
  layout_children.push_back(status_bar);

  return el::VBox(std::move(layout_children));
}

bool ConchComponent::HandleEvent(const Event& event) {
  // Handle scroll keys first
  if (event.IsKey()) {
    switch (event.GetKeyCode()) {
      case Key::kPageUp:
        ScrollUp(10);
        return true;
      case Key::kPageDown:
        ScrollDown(10);
        return true;
      case Key::kHome:
        scroll_offset_ = 9999;
        auto_scroll_ = false;
        return true;
      case Key::kEnd:
        ScrollToBottom();
        return true;
      default:
        break;
    }
  }

  // Handle input events
  HandleInputEvent(event);

  // Base class event handling
  return Component::HandleEvent(event);
}

void ConchComponent::HandleInputEvent(const Event& event) {
  if (event.IsCharacter()) {
    char c = event.GetCharacter();
    if (c >= 32 && c < 127) {
      // Printable ASCII
      input_content_.insert(cursor_position_, 1, c);
      cursor_position_++;
      return;
    }
  }

  if (event.IsKey()) {
    switch (event.GetKeyCode()) {
      case Key::kReturn:
        DoSubmit();
        break;

      case Key::kBackspace:
        if (cursor_position_ > 0) {
          input_content_.erase(cursor_position_ - 1, 1);
          cursor_position_--;
        }
        break;

      case Key::kDelete:
        if (cursor_position_ < input_content_.length()) {
          input_content_.erase(cursor_position_, 1);
        }
        break;

      case Key::kLeft:
        if (cursor_position_ > 0) {
          cursor_position_--;
        }
        break;

      case Key::kRight:
        if (cursor_position_ < input_content_.length()) {
          cursor_position_++;
        }
        break;

      case Key::kHome:
        cursor_position_ = 0;
        break;

      case Key::kEnd:
        cursor_position_ = input_content_.length();
        break;

      default:
        break;
    }
  }
}

void ConchComponent::DoSubmit() {
  if (input_content_.empty()) return;

  // Add user message
  AddMessage(ConchMessage::User(input_content_));

  // Invoke submit callback
  if (on_submit_) {
    on_submit_(*this, input_content_);
  }

  // Clear input
  ClearInput();
}

void ConchComponent::Run(ScreenInteractive& screen) {
  auto self = shared_from_this();
  ScreenInteractive* screen_ptr = &screen;
  screen.Run([screen_ptr, self]() {
    auto element = self->Render();
    // GetScreen() must be called inside the lambda because
    // the Screen object is created inside ScreenInteractive::Run(),
    // which hasn't executed yet when this lambda is captured.
    Screen& s = screen_ptr->GetScreen();
    Box root_box(0, 0, s.Width(), s.Height());
    RenderContext ctx(&s, root_box);
    element->Render(ctx);
  }, self);
}

// ============ Builder Implementation ============

namespace Conch {

std::shared_ptr<ConchComponent> Builder::build() {
  auto conch = std::make_shared<ConchComponent>();
  conch->SetTitle(title_);
  conch->SetPlaceholder(placeholder_);

  ConchStatus status;
  status.model_name = model_name_;
  status.working_dir = working_dir_;
  conch->SetStatus(status);

  if (on_submit_) {
    conch->OnSubmit(std::move(on_submit_));
  }

  return conch;
}

}  // namespace Conch

}  // namespace antui
