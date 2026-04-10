// Copyright (c) 2025 AntUI Authors
//
// Licensed under the MIT License. See LICENSE in the project root for details.

#include "antui/event.h"

namespace antui {

// Static event definitions
Event Event::kReturn = Event::Key(Key::kReturn);
Event Event::kEscape = Event::Key(Key::kEscape);
Event Event::kBackspace = Event::Key(Key::kBackspace);
Event Event::kTab = Event::Key(Key::kTab);
Event Event::kUp = Event::Key(Key::kUp);
Event Event::kDown = Event::Key(Key::kDown);
Event Event::kLeft = Event::Key(Key::kLeft);
Event Event::kRight = Event::Key(Key::kRight);
Event Event::kHome = Event::Key(Key::kHome);
Event Event::kEnd = Event::Key(Key::kEnd);
Event Event::kPageUp = Event::Key(Key::kPageUp);
Event Event::kPageDown = Event::Key(Key::kPageDown);
Event Event::kInsert = Event::Key(Key::kInsert);
Event Event::kDelete = Event::Key(Key::kDelete);

Event EventConverter::FromTerminalKey(const std::string& key) {
  if (key.empty()) {
    return Event::None();
  }

  // Single character
  if (key.length() == 1) {
    char c = key[0];

    // Control characters
    if (c == '\r' || c == '\n') return Event::kReturn;
    if (c == '\t') return Event::kTab;
    if (c == 27) return Event::kEscape;
    if (c == 127) return Event::kBackspace;

    // Ctrl+A through Ctrl+Z
    if (c >= 1 && c <= 26) {
      switch (c) {
        case 1:
          return Event::Key(Key::kCtrlA);
        case 2:
          return Event::Key(Key::kCtrlB);
        case 3:
          return Event::Key(Key::kCtrlC);
        case 4:
          return Event::Key(Key::kCtrlD);
        case 5:
          return Event::Key(Key::kCtrlE);
        case 6:
          return Event::Key(Key::kCtrlF);
        case 7:
          return Event::Key(Key::kCtrlG);
        case 8:
          return Event::Key(Key::kCtrlH);
        case 9:
          return Event::Key(Key::kCtrlI);
        case 10:
          return Event::Key(Key::kCtrlJ);
        case 11:
          return Event::Key(Key::kCtrlK);
        case 12:
          return Event::Key(Key::kCtrlL);
        case 13:
          return Event::Key(Key::kCtrlM);
        case 14:
          return Event::Key(Key::kCtrlN);
        case 15:
          return Event::Key(Key::kCtrlO);
        case 16:
          return Event::Key(Key::kCtrlP);
        case 17:
          return Event::Key(Key::kCtrlQ);
        case 18:
          return Event::Key(Key::kCtrlR);
        case 19:
          return Event::Key(Key::kCtrlS);
        case 20:
          return Event::Key(Key::kCtrlT);
        case 21:
          return Event::Key(Key::kCtrlU);
        case 22:
          return Event::Key(Key::kCtrlV);
        case 23:
          return Event::Key(Key::kCtrlW);
        case 24:
          return Event::Key(Key::kCtrlX);
        case 25:
          return Event::Key(Key::kCtrlY);
        case 26:
          return Event::Key(Key::kCtrlZ);
      }
    }

    return Event::Character(c);
  }

  // Special keys (escape sequences)
  if (key == "up") return Event::kUp;
  if (key == "down") return Event::kDown;
  if (key == "left") return Event::kLeft;
  if (key == "right") return Event::kRight;
  if (key == "home") return Event::kHome;
  if (key == "end") return Event::kEnd;
  if (key == "pageup") return Event::kPageUp;
  if (key == "pagedown") return Event::kPageDown;
  if (key == "insert") return Event::kInsert;
  if (key == "delete") return Event::kDelete;
  if (key == "backspace") return Event::kBackspace;
  if (key == "escape") return Event::kEscape;
  if (key == "return") return Event::kReturn;
  if (key == "tab") return Event::kTab;
  if (key == "f1") return Event::Key(Key::kF1);
  if (key == "f2") return Event::Key(Key::kF2);
  if (key == "f3") return Event::Key(Key::kF3);
  if (key == "f4") return Event::Key(Key::kF4);
  if (key == "f5") return Event::Key(Key::kF5);
  if (key == "f6") return Event::Key(Key::kF6);
  if (key == "f7") return Event::Key(Key::kF7);
  if (key == "f8") return Event::Key(Key::kF8);
  if (key == "f9") return Event::Key(Key::kF9);
  if (key == "f10") return Event::Key(Key::kF10);
  if (key == "f11") return Event::Key(Key::kF11);
  if (key == "f12") return Event::Key(Key::kF12);

  // Ctrl combinations
  if (key == "ctrl+c") return Event::Key(Key::kCtrlC);
  if (key == "ctrl+d") return Event::Key(Key::kCtrlD);
  if (key == "ctrl+z") return Event::Key(Key::kCtrlZ);

  // Default to first character
  return Event::Character(key[0]);
}

}  // namespace antui
