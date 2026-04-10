// Copyright (c) 2025 AntUI Authors
//
// Licensed under the MIT License. See LICENSE in the project root for details.

// AntConch interactive example
//
// Commands:
//   /help   - Show available commands
//   /exit   - Quit the program
//   /status - Show session statistics
//   /clear  - Clear conversation history
//   /model  - Show model info and terminal capabilities
//
// Any other text (not starting with /) will be echoed back.

#include <chrono>
#include <cstring>
#include <iostream>
#include <string>

#include "antui/antui.h"

using namespace antui;

// Trim leading/trailing whitespace
static std::string Trim(const std::string& s) {
  size_t start = s.find_first_not_of(" \t\r\n");
  if (start == std::string::npos) return "";
  size_t end = s.find_last_not_of(" \t\r\n");
  return s.substr(start, end - start + 1);
}

// Check if input starts with a command prefix
static bool IsCommand(const std::string& input, const std::string& cmd) {
  if (input.length() < cmd.length()) return false;
  return input.compare(0, cmd.length(), cmd) == 0;
}

int main() {
  std::cout << "AntConch - Interactive CLI" << std::endl;
  std::cout << "===========================" << std::endl;

  // Session tracking
  auto session_start = std::chrono::steady_clock::now();
  int message_count = 0;
  int total_tokens = 0;

  // Ant LOGO with red-to-orange vertical gradient
  const char* kAntLogo =
      "     :::        ::::::   ::::    :::  ::::::::::  \n"
      "   :+: :+:     :+:   :+: :+:     :+:  :+:         \n"
      "  +:+   +:+    +:+  :+:+ +:+     +:+  +:+         \n"
      " +#+     +:+   +#+ +#+ +:+ +#+   +#+  +#++:++#    \n"
      " ###########   ##+#+#  +#+ +#+  +#+   +#+         \n"
      " +#+     +#+   #+#      #+#   +#+#+#+   +#+         \n"
      " #+#      #+#  #+#       #+#    #+#    #+#         \n"
      " ###       ### ###        ###    ###   ##########  \n";

  // Build the conch interface
  auto conch = Conch::Builder()
      .title("AntConch")
      .model_name("antui-demo-v1")
      .working_dir(".")
      .placeholder("Type a message, or /help for commands...")
      .on_submit([&](ConchComponent& c, const std::string& input) {
        std::string text = Trim(input);
        if (text.empty()) return;

        message_count++;
        total_tokens += static_cast<int>(text.length());

        // ---- Command handling ----
        if (IsCommand(text, "/help")) {
          c.AddMessage(ConchMessage::Assistant(
              "Available commands:\n"
              "\n"
              "  /help    Show this help message\n"
              "  /exit    Quit the program\n"
              "  /status  Show session statistics\n"
              "  /clear   Clear conversation history\n"
              "  /model   Show model and terminal capabilities\n"
              "\n"
              "Any other text will be echoed back as a response."));
          return;
        }

        if (IsCommand(text, "/exit") || IsCommand(text, "/quit")) {
          c.AddMessage(ConchMessage::System("Goodbye!"));
          // The next event loop iteration will see the Escape/Ctrl+C and exit
          return;
        }

        if (IsCommand(text, "/status")) {
          auto elapsed = std::chrono::steady_clock::now() - session_start;
          int secs = static_cast<int>(
              std::chrono::duration<double>(elapsed).count());
          int mins = secs / 60;
          secs = secs % 60;
          char time_buf[64];
          if (mins > 0) {
            snprintf(time_buf, sizeof(time_buf), "%dm%ds", mins, secs);
          } else {
            snprintf(time_buf, sizeof(time_buf), "%ds", secs);
          }

          std::string status_text =
              "Session status:\n"
              "  Messages:   " + std::to_string(message_count) + "\n"
              "  Tokens:     " + std::to_string(total_tokens) + "\n"
              "  Duration:   " + std::string(time_buf) + "\n"
              "  Model:      antui-demo-v1\n"
              "  Working dir: .";
          c.AddMessage(ConchMessage::Assistant(status_text));

          // Also update the status bar
          ConchStatus s;
          s.model_name = "antui-demo-v1";
          s.working_dir = ".";
          s.tokens = total_tokens;
          s.elapsed_seconds = std::chrono::duration<double>(elapsed).count();
          char cost_buf[32];
          snprintf(cost_buf, sizeof(cost_buf), "$%.4f",
                   total_tokens * 0.001);
          s.cost = cost_buf;
          c.SetStatus(s);
          return;
        }

        if (IsCommand(text, "/clear")) {
          c.ClearMessages();
          c.AddMessage(ConchMessage::System("Conversation cleared."));
          c.AddMessage(ConchMessage::Assistant(
              "History cleared. How can I help you?"));
          return;
        }

        if (IsCommand(text, "/model")) {
          c.AddMessage(ConchMessage::Assistant(
              "Model: antui-demo-v1\n"
              "Library: AntUI C++23 TUI\n"
              "Component: AntConch\n"
              "True-color: supported (with 256-color fallback)\n"
              "Gradient: supported (horizontal, vertical, diagonal)"));
          return;
        }

        // Unknown command starting with /
        if (text[0] == '/') {
          std::string cmd = text.substr(1);
          size_t space = cmd.find(' ');
          if (space != std::string::npos) cmd = cmd.substr(0, space);
          c.AddMessage(ConchMessage::Assistant(
              "Unknown command: /" + cmd + "\n"
              "Type /help to see available commands."));
          return;
        }

        // ---- Normal echo mode ----
        // Add user message
        c.AddMessage(ConchMessage::User(text));

        // Echo back as assistant
        std::string echo = "Echo: " + text;
        c.AddMessage(ConchMessage::Assistant(echo));

        // Update status bar
        auto elapsed = std::chrono::steady_clock::now() - session_start;
        ConchStatus s;
        s.model_name = "antui-demo-v1";
        s.working_dir = ".";
        s.tokens = total_tokens;
        s.elapsed_seconds = std::chrono::duration<double>(elapsed).count();
        char cost_buf[32];
        snprintf(cost_buf, sizeof(cost_buf), "$%.4f",
                 total_tokens * 0.001);
        s.cost = cost_buf;
        c.SetStatus(s);
      })
      .build();

  // Add LOGO with gradient
  auto logo_element = GradientFg(
      ColorValue::RGB(220, 30, 30),
      ColorValue::RGB(255, 165, 0),
      GradientDirection::kVertical,
      std::make_shared<TextElement>(kAntLogo));
  conch->AddMessage(ConchMessage::Custom(logo_element));

  // Capability description with gradient
  auto desc_element = GradientFg(
      ColorValue::RGB(255, 100, 30),
      ColorValue::RGB(255, 200, 50),
      GradientDirection::kVertical,
      std::make_shared<TextElement>(
          "              AntConch\n"
          "  A Conversational CLI Framework\n"
          "  Built with AntUI C++23 TUI Library\n"
          "\n"
          "  * User / Assistant / Tool / System messages\n"
          "  * Real-time streaming output\n"
          "  * True-color & gradient support\n"
          "  * Scrollable message history\n"
          "  * Interactive prompt with cursor\n"
          "  * Command system (/help, /exit, etc.)\n"
          "  * Zero dependency, cross-platform\n"));
  conch->AddMessage(ConchMessage::Custom(desc_element));

  // Initial system and welcome messages
  conch->AddMessage(ConchMessage::System("AntConch v1.0.0 | Session started"));
  conch->AddMessage(ConchMessage::Assistant(
      "Welcome! I'm AntConch, a conversational CLI.\n"
      "Type /help for commands, or just say anything.\n"
      "Press Escape or Ctrl+C to quit."));
  conch->AddMessage(ConchMessage::Tool("init", "Session initialized"));

  // Set initial status
  ConchStatus initial_status;
  initial_status.model_name = "antui-demo-v1";
  initial_status.working_dir = ".";
  initial_status.tokens = 0;
  initial_status.cost = "$0.0000";
  initial_status.elapsed_seconds = 0;
  conch->SetStatus(initial_status);

  // Run the interactive session
  auto screen = ScreenInteractive::Fullscreen();
  conch->Run(screen);

  std::cout << std::endl;
  std::cout << "Session ended." << std::endl;
  return 0;
}