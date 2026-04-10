// Copyright (c) 2025 AntUI Authors
//
// Licensed under the MIT License. See LICENSE in the project root for details.

#ifndef ANTUI_EVENT_H_
#define ANTUI_EVENT_H_

#include <functional>
#include <optional>
#include <string>
#include <variant>

namespace antui {

// Event types
enum class EventType {
  kNone,
  kKey,
  kCharacter,
  kMouse,
  kResize,
  kCustom
};

// Key codes
struct Key {
  enum Code {
    kNone,
    kReturn,
    kEscape,
    kBackspace,
    kTab,
    kUp,
    kDown,
    kLeft,
    kRight,
    kHome,
    kEnd,
    kPageUp,
    kPageDown,
    kInsert,
    kDelete,
    kF1,
    kF2,
    kF3,
    kF4,
    kF5,
    kF6,
    kF7,
    kF8,
    kF9,
    kF10,
    kF11,
    kF12,
    kCtrlA,
    kCtrlB,
    kCtrlC,
    kCtrlD,
    kCtrlE,
    kCtrlF,
    kCtrlG,
    kCtrlH,
    kCtrlI,
    kCtrlJ,
    kCtrlK,
    kCtrlL,
    kCtrlM,
    kCtrlN,
    kCtrlO,
    kCtrlP,
    kCtrlQ,
    kCtrlR,
    kCtrlS,
    kCtrlT,
    kCtrlU,
    kCtrlV,
    kCtrlW,
    kCtrlX,
    kCtrlY,
    kCtrlZ
  };
};

// Mouse button
enum class MouseButton {
  kNone,
  kLeft,
  kRight,
  kMiddle
};

// Mouse event
struct MouseEvent {
  int x{0};
  int y{0};
  MouseButton button{MouseButton::kNone};
  bool pressed{false};
  bool moved{false};
};

// Resize event
struct ResizeEvent {
  int width{0};
  int height{0};
};

// Event class
class Event {
 public:
  Event() : type_(EventType::kNone) {}

  // Factory methods
  static Event None() { return Event(); }
  static Event Character(char c) {
    Event e;
    e.type_ = EventType::kCharacter;
    e.character_ = c;
    return e;
  }
  static Event Key(Key::Code code) {
    Event e;
    e.type_ = EventType::kKey;
    e.key_code_ = code;
    return e;
  }
  static Event Mouse(const MouseEvent& mouse) {
    Event e;
    e.type_ = EventType::kMouse;
    e.mouse_ = mouse;
    return e;
  }
  static Event Resize(int width, int height) {
    Event e;
    e.type_ = EventType::kResize;
    e.resize_ = ResizeEvent{width, height};
    return e;
  }
  static Event Custom(std::function<void()> callback) {
    Event e;
    e.type_ = EventType::kCustom;
    e.custom_callback_ = std::move(callback);
    return e;
  }

  // Type checkers
  bool IsNone() const { return type_ == EventType::kNone; }
  bool IsCharacter() const { return type_ == EventType::kCharacter; }
  bool IsKey() const { return type_ == EventType::kKey; }
  bool IsMouse() const { return type_ == EventType::kMouse; }
  bool IsResize() const { return type_ == EventType::kResize; }
  bool IsCustom() const { return type_ == EventType::kCustom; }

  // Getters
  EventType GetType() const { return type_; }
  char GetCharacter() const { return character_; }
  Key::Code GetKeyCode() const { return key_code_; }
  const MouseEvent& GetMouse() const { return mouse_; }
  const ResizeEvent& GetResize() const { return resize_; }

  // Execute custom event
  void ExecuteCustom() const {
    if (custom_callback_) {
      custom_callback_();
    }
  }

  // Comparison operators
  bool operator==(const Event& other) const {
    if (type_ != other.type_) return false;
    switch (type_) {
      case EventType::kNone:
        return true;
      case EventType::kCharacter:
        return character_ == other.character_;
      case EventType::kKey:
        return key_code_ == other.key_code_;
      case EventType::kMouse:
        return mouse_.x == other.mouse_.x && mouse_.y == other.mouse_.y;
      case EventType::kResize:
        return resize_.width == other.resize_.width &&
               resize_.height == other.resize_.height;
      case EventType::kCustom:
        return false;  // Custom events are never equal
    }
    return false;
  }

  bool operator!=(const Event& other) const { return !(*this == other); }

  // Predefined events
  static Event kReturn;
  static Event kEscape;
  static Event kBackspace;
  static Event kTab;
  static Event kUp;
  static Event kDown;
  static Event kLeft;
  static Event kRight;
  static Event kHome;
  static Event kEnd;
  static Event kPageUp;
  static Event kPageDown;
  static Event kInsert;
  static Event kDelete;

 private:
  EventType type_;
  char character_{0};
  Key::Code key_code_{Key::kNone};
  MouseEvent mouse_{};
  ResizeEvent resize_{};
  std::function<void()> custom_callback_;
};

// Event handler type
using EventHandler = std::function<bool(Event)>;

// Event converter from terminal key strings
class EventConverter {
 public:
  static Event FromTerminalKey(const std::string& key);
};

}  // namespace antui

#endif  // ANTUI_EVENT_H_
