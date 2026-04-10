// Copyright (c) 2025 AntUI Authors
//
// Licensed under the MIT License. See LICENSE in the project root for details.

#ifndef ANTUI_TERMINAL_H_
#define ANTUI_TERMINAL_H_

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#ifdef max
#undef max
#endif
#ifdef min
#undef min
#endif
#ifdef RGB
#undef RGB
#endif
#else
#include <termios.h>
#endif

namespace antui {

// Terminal size information
struct TerminalSize {
  int width;
  int height;
};

// Terminal control class
class Terminal {
 public:
  Terminal();
  ~Terminal();

  // Disable copy/move
  Terminal(const Terminal&) = delete;
  Terminal& operator=(const Terminal&) = delete;
  Terminal(Terminal&&) = delete;
  Terminal& operator=(Terminal&&) = delete;

  // Initialize terminal in raw/cooked mode
  bool Initialize(bool raw_mode = true);
  void Shutdown();

  // Check if initialized
  bool IsInitialized() const { return initialized_; }

  // Get terminal size
  TerminalSize Size() const;

  // Clear screen
  void ClearScreen();

  // Move cursor
  void MoveCursor(int x, int y);

  // Show/hide cursor
  void ShowCursor(bool show);

  // Set cursor position (0-based)
  void SetCursorPosition(int x, int y);

  // Write text at current position
  void Write(const std::string& text);
  void Write(char c);

  // Flush output
  void Flush();

  // Read a single character (non-blocking if raw mode)
  std::optional<char> ReadChar();

  // Read a key (handles escape sequences)
  std::optional<std::string> ReadKey();

  // Check if input is available
  bool HasInput() const;

  // Set window resize callback
  void OnResize(std::function<void(TerminalSize)> callback);

  // Color capability detection
  bool SupportsTrueColor() const;
  bool Supports256Color() const;
  void DetectColorSupport();

  // Static method to get terminal size without initialization
  static TerminalSize GetSize();

 private:
  void SetupRawMode();
  void RestoreMode();
  void DetectResize();

#ifdef _WIN32
  HANDLE hstdin_;
  HANDLE hstdout_;
  DWORD original_mode_;
  DWORD original_out_mode_;
  CONSOLE_SCREEN_BUFFER_INFO original_info_;
#else
  int fd_;
  struct termios original_termios_;
  struct termios raw_termios_;
#endif

  bool initialized_;
  bool raw_mode_;
  std::atomic<bool> running_;
  std::thread resize_thread_;
  std::mutex resize_mutex_;
  std::function<void(TerminalSize)> resize_callback_;
  TerminalSize current_size_;
  bool true_color_supported_{false};
  bool color_256_supported_{false};
};

// RAII terminal guard
class TerminalGuard {
 public:
  explicit TerminalGuard(bool raw_mode = true);
  ~TerminalGuard();

  Terminal* operator->() { return &terminal_; }
  const Terminal* operator->() const { return &terminal_; }
  Terminal& operator*() { return terminal_; }
  const Terminal& operator*() const { return terminal_; }

 private:
  Terminal terminal_;
};

}  // namespace antui

#endif  // ANTUI_TERMINAL_H_
