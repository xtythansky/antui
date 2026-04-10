// Copyright (c) 2025 AntUI Authors
//
// Licensed under the MIT License. See LICENSE in the project root for details.

#include "antui/terminal.h"

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <thread>

#ifndef _WIN32
#include <fcntl.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <unistd.h>
#endif

namespace antui {

#ifdef _WIN32
// Windows implementation
Terminal::Terminal()
    : hstdin_(GetStdHandle(STD_INPUT_HANDLE)),
      hstdout_(GetStdHandle(STD_OUTPUT_HANDLE)),
      original_mode_(0),
      original_out_mode_(0),
      initialized_(false),
      raw_mode_(false),
      running_(false) {
  current_size_ = Size();
}

Terminal::~Terminal() { Shutdown(); }

bool Terminal::Initialize(bool raw_mode) {
  if (initialized_) return true;

  raw_mode_ = raw_mode;

  // Save original console mode
  GetConsoleMode(hstdin_, &original_mode_);
  GetConsoleMode(hstdout_, &original_out_mode_);

  if (raw_mode_) {
    // Set raw mode
    DWORD mode = original_mode_;
    mode &= ~(ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT);
    mode |= ENABLE_VIRTUAL_TERMINAL_INPUT;
    SetConsoleMode(hstdin_, mode);

    // Enable ANSI escape sequences for output
    DWORD out_mode = original_out_mode_;
    out_mode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    SetConsoleMode(hstdout_, out_mode);
  }

  initialized_ = true;
  running_ = true;

  // Detect color capabilities
  DetectColorSupport();

  // Start resize detection thread (stored, not detached)
  resize_thread_ = std::thread([this] {
    while (running_) {
      DetectResize();
      std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
  });

  return true;
}

void Terminal::Shutdown() {
  if (!initialized_) return;

  running_ = false;

  // Wait for resize thread to finish
  if (resize_thread_.joinable()) {
    resize_thread_.join();
  }

  RestoreMode();
  initialized_ = false;
}

void Terminal::SetupRawMode() {
  // Handled in Initialize()
}

void Terminal::RestoreMode() {
  ShowCursor(true);
  SetConsoleMode(hstdout_, original_out_mode_);
  SetConsoleMode(hstdin_, original_mode_);
}

TerminalSize Terminal::Size() const {
  CONSOLE_SCREEN_BUFFER_INFO info;
  if (GetConsoleScreenBufferInfo(hstdout_, &info)) {
    return {info.srWindow.Right - info.srWindow.Left + 1,
            info.srWindow.Bottom - info.srWindow.Top + 1};
  }
  return {80, 24};
}

void Terminal::ClearScreen() {
  std::cout << "\033[2J\033[H";
  Flush();
}

void Terminal::MoveCursor(int x, int y) {
  std::cout << "\033[" << (y + 1) << ";" << (x + 1) << "H";
}

void Terminal::ShowCursor(bool show) {
  std::cout << (show ? "\033[?25h" : "\033[?25l");
  Flush();
}

void Terminal::SetCursorPosition(int x, int y) {
  COORD coord = {static_cast<SHORT>(x), static_cast<SHORT>(y)};
  SetConsoleCursorPosition(hstdout_, coord);
}

void Terminal::Write(const std::string& text) { std::cout << text; }

void Terminal::Write(char c) { std::cout << c; }

void Terminal::Flush() { std::cout.flush(); }

std::optional<char> Terminal::ReadChar() {
  INPUT_RECORD record;
  DWORD read;

  if (WaitForSingleObject(hstdin_, 0) == WAIT_OBJECT_0) {
    if (ReadConsoleInput(hstdin_, &record, 1, &read) &&
        record.EventType == KEY_EVENT && record.Event.KeyEvent.bKeyDown) {
      return static_cast<char>(record.Event.KeyEvent.uChar.AsciiChar);
    }
  }
  return std::nullopt;
}

std::optional<std::string> Terminal::ReadKey() {
  INPUT_RECORD record;
  DWORD read;

  if (WaitForSingleObject(hstdin_, 0) == WAIT_OBJECT_0) {
    if (ReadConsoleInput(hstdin_, &record, 1, &read) &&
        record.EventType == KEY_EVENT && record.Event.KeyEvent.bKeyDown) {
      WORD vk = record.Event.KeyEvent.wVirtualKeyCode;
      DWORD ctrl = record.Event.KeyEvent.dwControlKeyState;

      // Handle special keys
      switch (vk) {
        case VK_UP:
          return "up";
        case VK_DOWN:
          return "down";
        case VK_LEFT:
          return "left";
        case VK_RIGHT:
          return "right";
        case VK_RETURN:
          return "return";
        case VK_ESCAPE:
          return "escape";
        case VK_BACK:
          return "backspace";
        case VK_TAB:
          return "tab";
        case VK_HOME:
          return "home";
        case VK_END:
          return "end";
        case VK_PRIOR:
          return "pageup";
        case VK_NEXT:
          return "pagedown";
        case VK_DELETE:
          return "delete";
        case VK_INSERT:
          return "insert";
        case VK_F1:
          return "f1";
        case VK_F2:
          return "f2";
        case VK_F3:
          return "f3";
        case VK_F4:
          return "f4";
        case VK_F5:
          return "f5";
        case VK_F6:
          return "f6";
        case VK_F7:
          return "f7";
        case VK_F8:
          return "f8";
        case VK_F9:
          return "f9";
        case VK_F10:
          return "f10";
        case VK_F11:
          return "f11";
        case VK_F12:
          return "f12";
      }

      // Handle Ctrl+Key
      if (ctrl & (LEFT_CTRL_PRESSED | RIGHT_CTRL_PRESSED)) {
        char c = record.Event.KeyEvent.uChar.AsciiChar;
        if (c >= 1 && c <= 26) {
          return std::string("ctrl+") + static_cast<char>('a' + c - 1);
        }
      }

      char c = record.Event.KeyEvent.uChar.AsciiChar;
      if (c != 0) {
        return std::string(1, c);
      }
    }
  }
  return std::nullopt;
}

bool Terminal::HasInput() const {
  DWORD count = 0;
  GetNumberOfConsoleInputEvents(hstdin_, &count);
  return count > 0;
}

void Terminal::DetectColorSupport() {
  // On Windows with virtual terminal processing, 256-color and true-color
  // are supported via ANSI escape sequences (Windows 10 1511+)
  DWORD mode = 0;
  if (GetConsoleMode(hstdout_, &mode)) {
    if (mode & ENABLE_VIRTUAL_TERMINAL_PROCESSING) {
      color_256_supported_ = true;
      // Check COLORTERM environment variable for true-color hint
      const char* colorterm = std::getenv("COLORTERM");
      if (colorterm &&
          (std::string(colorterm) == "truecolor" ||
           std::string(colorterm) == "24bit")) {
        true_color_supported_ = true;
      } else {
        // Windows Terminal and modern consoles typically support true-color
        // We assume true-color if virtual terminal processing is available
        true_color_supported_ = true;
      }
    }
  }
}

bool Terminal::SupportsTrueColor() const { return true_color_supported_; }
bool Terminal::Supports256Color() const { return color_256_supported_; }

void Terminal::DetectResize() {
  TerminalSize new_size = Size();
  {
    std::lock_guard<std::mutex> lock(resize_mutex_);
    if (new_size.width != current_size_.width ||
        new_size.height != current_size_.height) {
      current_size_ = new_size;
      if (resize_callback_) {
        resize_callback_(new_size);
      }
    }
  }
}

TerminalSize Terminal::GetSize() {
  CONSOLE_SCREEN_BUFFER_INFO info;
  HANDLE hstdout = GetStdHandle(STD_OUTPUT_HANDLE);
  if (GetConsoleScreenBufferInfo(hstdout, &info)) {
    return {info.srWindow.Right - info.srWindow.Left + 1,
            info.srWindow.Bottom - info.srWindow.Top + 1};
  }
  return {80, 24};
}

#else
// Unix/Linux/macOS implementation
namespace {
volatile sig_atomic_t resize_flag = 0;

void ResizeHandler(int) { resize_flag = 1; }
}  // namespace

Terminal::Terminal()
    : fd_(STDIN_FILENO),
      initialized_(false),
      raw_mode_(false),
      running_(false) {
  current_size_ = Size();
}

Terminal::~Terminal() { Shutdown(); }

bool Terminal::Initialize(bool raw_mode) {
  if (initialized_) return true;

  raw_mode_ = raw_mode;

  // Save original terminal settings
  tcgetattr(fd_, &original_termios_);

  if (raw_mode_) {
    SetupRawMode();
  }

  // Install resize handler
  struct sigaction sa;
  sa.sa_handler = ResizeHandler;
  sigemptyset(&sa.sa_mask);
  sa.sa_flags = 0;
  sigaction(SIGWINCH, &sa, nullptr);

  initialized_ = true;
  running_ = true;

  // Detect color capabilities
  DetectColorSupport();

  // Start resize detection thread (stored, not detached)
  resize_thread_ = std::thread([this] {
    while (running_) {
      if (resize_flag) {
        resize_flag = 0;
        DetectResize();
      }
      std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
  });

  return true;
}

void Terminal::Shutdown() {
  if (!initialized_) return;

  running_ = false;

  // Wait for resize thread to finish
  if (resize_thread_.joinable()) {
    resize_thread_.join();
  }

  RestoreMode();
  initialized_ = false;
}

void Terminal::SetupRawMode() {
  raw_termios_ = original_termios_;

  // Disable canonical mode and echo
  raw_termios_.c_lflag &= ~(ICANON | ECHO | ISIG);
  raw_termios_.c_iflag &= ~(IXON | ICRNL | INPCK | ISTRIP);
  raw_termios_.c_cflag |= (CS8);
  raw_termios_.c_oflag &= ~(OPOST);

  // Set read timeout
  raw_termios_.c_cc[VMIN] = 0;
  raw_termios_.c_cc[VTIME] = 1;  // 100ms timeout

  tcsetattr(fd_, TCSAFLUSH, &raw_termios_);
}

void Terminal::RestoreMode() {
  ShowCursor(true);
  tcsetattr(fd_, TCSAFLUSH, &original_termios_);
}

TerminalSize Terminal::Size() const {
  struct winsize ws;
  if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0) {
    return {ws.ws_col, ws.ws_row};
  }
  return {80, 24};
}

void Terminal::ClearScreen() {
  std::cout << "\033[2J\033[H";
  Flush();
}

void Terminal::MoveCursor(int x, int y) {
  std::cout << "\033[" << (y + 1) << ";" << (x + 1) << "H";
}

void Terminal::ShowCursor(bool show) {
  std::cout << (show ? "\033[?25h" : "\033[?25l");
  Flush();
}

void Terminal::SetCursorPosition(int x, int y) { MoveCursor(x, y); }

void Terminal::Write(const std::string& text) { std::cout << text; }

void Terminal::Write(char c) { std::cout << c; }

void Terminal::Flush() { std::cout.flush(); }

std::optional<char> Terminal::ReadChar() {
  char c;
  ssize_t n = read(fd_, &c, 1);
  if (n > 0) {
    return c;
  }
  return std::nullopt;
}

std::optional<std::string> Terminal::ReadKey() {
  auto first = ReadChar();
  if (!first) return std::nullopt;

  char c = *first;

  // Handle escape sequences
  if (c == '\033') {
    auto second = ReadChar();
    if (!second) return "escape";

    if (*second == '[') {
      auto third = ReadChar();
      if (!third) return "escape";

      switch (*third) {
        case 'A':
          return "up";
        case 'B':
          return "down";
        case 'C':
          return "right";
        case 'D':
          return "left";
        case 'H':
          return "home";
        case 'F':
          return "end";
        case '5':
          if (auto tilde = ReadChar(); tilde && *tilde == '~') return "pageup";
          break;
        case '6':
          if (auto tilde = ReadChar(); tilde && *tilde == '~') return "pagedown";
          break;
        case '3':
          if (auto tilde = ReadChar(); tilde && *tilde == '~') return "delete";
          break;
        case '2':
          if (auto tilde = ReadChar(); tilde && *tilde == '~') return "insert";
          break;
      }
    } else if (*second == 'O') {
      auto third = ReadChar();
      if (!third) return "escape";

      switch (*third) {
        case 'H':
          return "home";
        case 'F':
          return "end";
        case 'P':
          return "f1";
        case 'Q':
          return "f2";
        case 'R':
          return "f3";
        case 'S':
          return "f4";
      }
    }

    return "escape";
  }

  // Handle Ctrl+Key
  if (c >= 1 && c <= 26) {
    if (c == 3) return "ctrl+c";
    if (c == 4) return "ctrl+d";
    if (c == 13) return "return";
    return std::string("ctrl+") + static_cast<char>('a' + c - 1);
  }

  // Handle special ASCII
  if (c == 127) return "backspace";
  if (c == '\t') return "tab";
  if (c == '\r' || c == '\n') return "return";

  return std::string(1, c);
}

bool Terminal::HasInput() const {
  fd_set fds;
  FD_ZERO(&fds);
  FD_SET(fd_, &fds);

  struct timeval tv;
  tv.tv_sec = 0;
  tv.tv_usec = 0;

  return select(fd_ + 1, &fds, nullptr, nullptr, &tv) > 0;
}

void Terminal::DetectColorSupport() {
  // Check COLORTERM environment variable
  const char* colorterm = std::getenv("COLORTERM");
  if (colorterm) {
    std::string ct(colorterm);
    if (ct == "truecolor" || ct == "24bit") {
      true_color_supported_ = true;
      color_256_supported_ = true;
      return;
    }
  }

  // Check TERM for 256-color support
  const char* term = std::getenv("TERM");
  if (term) {
    std::string t(term);
    if (t.find("256color") != std::string::npos ||
        t.find("xterm") != std::string::npos ||
        t.find("screen") != std::string::npos ||
        t.find("tmux") != std::string::npos) {
      color_256_supported_ = true;
    }
    // Some terminal emulators support true-color via TERM=xterm-direct
    if (t.find("direct") != std::string::npos) {
      true_color_supported_ = true;
    }
  }

  // Check TERM_PROGRAM for known true-color terminals
  const char* term_program = std::getenv("TERM_PROGRAM");
  if (term_program) {
    std::string tp(term_program);
    if (tp == "iTerm.app" || tp == "WezTerm" || tp == "Hyper" ||
        tp == "Alacritty" || tp == "kitty") {
      true_color_supported_ = true;
      color_256_supported_ = true;
    }
  }
}

bool Terminal::SupportsTrueColor() const { return true_color_supported_; }
bool Terminal::Supports256Color() const { return color_256_supported_; }

void Terminal::DetectResize() {
  TerminalSize new_size = Size();
  {
    std::lock_guard<std::mutex> lock(resize_mutex_);
    if (new_size.width != current_size_.width ||
        new_size.height != current_size_.height) {
      current_size_ = new_size;
      if (resize_callback_) {
        resize_callback_(new_size);
      }
    }
  }
}

TerminalSize Terminal::GetSize() {
  struct winsize ws;
  if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0) {
    return {ws.ws_col, ws.ws_row};
  }
  return {80, 24};
}
#endif

void Terminal::OnResize(std::function<void(TerminalSize)> callback) {
  std::lock_guard<std::mutex> lock(resize_mutex_);
  resize_callback_ = std::move(callback);
}

// TerminalGuard implementation
TerminalGuard::TerminalGuard(bool raw_mode) { terminal_.Initialize(raw_mode); }

TerminalGuard::~TerminalGuard() { terminal_.Shutdown(); }

}  // namespace antui
