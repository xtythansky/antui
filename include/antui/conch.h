// Copyright (c) 2025 AntUI Authors
//
// Licensed under the MIT License. See LICENSE in the project root for details.

// AntConch: A conversational CLI interface component.
// Like a terminal conch shell -- speak into it and it speaks back.
// Provides a Claude Code-style REPL layout with a scrollable message list,
// multiline input prompt, and status bar.

#ifndef ANTUI_CONCH_H_
#define ANTUI_CONCH_H_

#include <chrono>
#include <functional>
#include <string>
#include <vector>

#include "antui/component.h"

namespace antui {

// ============ Data Types ============

// Message role in the conversation
enum class ConchRole {
  kUser,      // User input
  kAssistant, // Assistant response
  kTool,      // Tool call/result
  kSystem     // System notification
};

// A single message in the conversation
struct ConchMessage {
  ConchRole role;
  std::string content;
  std::string tool_name;   // Only used when role == kTool
  std::chrono::steady_clock::time_point timestamp;
  ElementPtr raw_element;  // When set, Render() uses this instead of MessageBubble

  // Factory methods
  static ConchMessage User(const std::string& text) {
    return {ConchRole::kUser, text, {}, std::chrono::steady_clock::now(), nullptr};
  }
  static ConchMessage Assistant(const std::string& text) {
    return {ConchRole::kAssistant, text, {}, std::chrono::steady_clock::now(), nullptr};
  }
  static ConchMessage Tool(const std::string& name, const std::string& result) {
    return {ConchRole::kTool, result, name, std::chrono::steady_clock::now(), nullptr};
  }
  static ConchMessage System(const std::string& text) {
    return {ConchRole::kSystem, text, {}, std::chrono::steady_clock::now(), nullptr};
  }
  // Custom element message: renders the given element directly (no bubble wrapper)
  static ConchMessage Custom(ElementPtr element) {
    return {ConchRole::kSystem, {}, {}, std::chrono::steady_clock::now(),
            std::move(element)};
  }
};

// Status bar information
struct ConchStatus {
  std::string model_name;     // e.g. "claude-sonnet-4-5"
  std::string working_dir;    // Current directory
  int tokens{0};              // Token count
  std::string cost;           // e.g. "$0.03"
  double elapsed_seconds{0};  // Time since session start
};

// ============ ConchComponent ============

// Top-level conversational CLI interface component.
// Manages message list, prompt input, and status bar.
class ConchComponent : public Component {
 public:
  // Submit callback: receives the user's input text
  using SubmitCallback = std::function<void(ConchComponent&, const std::string&)>;

  ConchComponent();
  ~ConchComponent() override = default;

  // Component interface
  ElementPtr Render() const override;
  bool HandleEvent(const Event& event) override;
  bool IsFocusable() const override { return true; }

  // Message management
  void AddMessage(const ConchMessage& message);
  const std::vector<ConchMessage>& GetMessages() const { return messages_; }
  void ClearMessages();

  // Streaming support for real-time output
  void BeginStreaming(ConchRole role = ConchRole::kAssistant);
  void AppendStream(const std::string& text);
  void EndStream();
  bool IsStreaming() const { return streaming_; }

  // Status bar
  void SetStatus(const ConchStatus& status);
  const ConchStatus& GetStatus() const { return status_; }

  // Title bar
  void SetTitle(const std::string& title);
  const std::string& GetTitle() const { return title_; }

  // Placeholder text
  void SetPlaceholder(const std::string& placeholder);
  const std::string& GetPlaceholder() const { return placeholder_; }

  // Submit callback
  void OnSubmit(SubmitCallback callback) { on_submit_ = std::move(callback); }

  // Scroll control
  void ScrollToBottom();
  void ScrollUp(int lines = 1);
  void ScrollDown(int lines = 1);
  int GetScrollOffset() const { return scroll_offset_; }

  // Input access
  const std::string& GetInputContent() const { return input_content_; }
  void SetInputContent(const std::string& content);
  void ClearInput();

  // Convenience: run with a ScreenInteractive
  void Run(class ScreenInteractive& screen);

 private:
  // Message list state
  std::vector<ConchMessage> messages_;
  int scroll_offset_{0};         // Number of lines scrolled up from bottom
  bool auto_scroll_{true};       // Auto-scroll to bottom on new messages

  // Prompt input state
  std::string input_content_;
  size_t cursor_position_{0};
  std::string placeholder_{"Type a message..."};

  // Streaming state
  bool streaming_{false};
  ConchRole stream_role_{ConchRole::kAssistant};
  std::string stream_buffer_;

  // Status bar
  ConchStatus status_;
  std::string title_;

  // Callbacks
  SubmitCallback on_submit_;

  // Internal helpers
  int ComputeMessageLines(int available_width) const;
  int GetLineCount(const std::string& text, int width) const;
  void HandleInputEvent(const Event& event);
  void DoSubmit();
};

// ============ Builder ============

// Builder pattern for convenient ConchComponent construction
namespace Conch {

class Builder {
 public:
  Builder& title(const std::string& t) { title_ = t; return *this; }
  Builder& model_name(const std::string& m) { model_name_ = m; return *this; }
  Builder& working_dir(const std::string& d) { working_dir_ = d; return *this; }
  Builder& placeholder(const std::string& p) { placeholder_ = p; return *this; }
  Builder& on_submit(ConchComponent::SubmitCallback cb) {
    on_submit_ = std::move(cb); return *this;
  }

  std::shared_ptr<ConchComponent> build();

 private:
  std::string title_{"AntConch"};
  std::string model_name_;
  std::string working_dir_;
  std::string placeholder_{"Type a message..."};
  ConchComponent::SubmitCallback on_submit_;
};

}  // namespace Conch

}  // namespace antui

#endif  // ANTUI_CONCH_H_
