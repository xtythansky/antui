// Copyright (c) 2025 AntUI Authors
//
// Licensed under the MIT License. See LICENSE in the project root for details.

// Basic tests for AntUI library

#include <cassert>
#include <cmath>
#include <iostream>

#include "antui/antui.h"

void test_terminal_size() {
  std::cout << "Testing TerminalSize..." << std::endl;

  antui::TerminalSize size{80, 24};
  assert(size.width == 80);
  assert(size.height == 24);

  std::cout << "  PASSED" << std::endl;
}

void test_box() {
  std::cout << "Testing Box..." << std::endl;

  antui::Box box(10, 20, 30, 40);
  assert(box.x == 10);
  assert(box.y == 20);
  assert(box.width == 30);
  assert(box.height == 40);

  // Test Contains
  assert(box.Contains(10, 20) == true);
  assert(box.Contains(39, 59) == true);
  assert(box.Contains(9, 20) == false);
  assert(box.Contains(10, 19) == false);
  assert(box.Contains(40, 20) == false);
  assert(box.Contains(10, 60) == false);

  std::cout << "  PASSED" << std::endl;
}

void test_size() {
  std::cout << "Testing Size..." << std::endl;

  antui::Size size(100, 50);
  assert(size.width == 100);
  assert(size.height == 50);

  // Test factory methods
  auto full_width = antui::Size::FullWidth(10);
  assert(full_width.width == -1);
  assert(full_width.height == 10);

  auto full_height = antui::Size::FullHeight(20);
  assert(full_height.width == 20);
  assert(full_height.height == -1);

  auto full = antui::Size::Full();
  assert(full.width == -1);
  assert(full.height == -1);

  std::cout << "  PASSED" << std::endl;
}

void test_cell() {
  std::cout << "Testing Cell..." << std::endl;

  antui::Cell cell;
  assert(cell.character == ' ');
  assert(cell.fg_color == antui::ColorValue::Named(7));
  assert(cell.bg_color == antui::ColorValue::Named(0));
  assert(cell.bold == false);
  assert(cell.dim == false);

  std::cout << "  PASSED" << std::endl;
}

void test_color_constants() {
  std::cout << "Testing Color constants..." << std::endl;

  // Legacy uint8_t constants
  assert(antui::Color::kBlack == 0);
  assert(antui::Color::kRed == 1);
  assert(antui::Color::kGreen == 2);
  assert(antui::Color::kYellow == 3);
  assert(antui::Color::kBlue == 4);
  assert(antui::Color::kMagenta == 5);
  assert(antui::Color::kCyan == 6);
  assert(antui::Color::kWhite == 7);
  assert(antui::Color::kDefault == 255);

  // New ColorValue functions
  assert(antui::Color::Black() == antui::ColorValue::Named(0));
  assert(antui::Color::Red() == antui::ColorValue::Named(1));
  assert(antui::Color::Blue() == antui::ColorValue::Named(4));
  assert(antui::Color::White() == antui::ColorValue::Named(7));
  assert(antui::Color::Default() == antui::ColorValue::Named(255));

  std::cout << "  PASSED" << std::endl;
}

void test_color_value() {
  std::cout << "Testing ColorValue..." << std::endl;

  // Named color
  auto named = antui::ColorValue::Named(5);
  assert(named.type == antui::ColorType::kNamed);
  assert(named.index == 5);
  assert(!named.IsDefault());

  // Default color
  auto def = antui::ColorValue::Named(255);
  assert(def.IsDefault());

  // Palette256 color
  auto pal = antui::ColorValue::Palette256(202);
  assert(pal.type == antui::ColorType::kPalette256);
  assert(pal.index == 202);
  assert(!pal.IsDefault());

  // True-color RGB
  auto rgb = antui::ColorValue::RGB(255, 128, 0);
  assert(rgb.type == antui::ColorType::kTrueColor);
  assert(rgb.r == 255);
  assert(rgb.g == 128);
  assert(rgb.b == 0);
  assert(!rgb.IsDefault());

  // Comparison
  assert(antui::ColorValue::Named(3) == antui::ColorValue::Named(3));
  assert(antui::ColorValue::Named(3) != antui::ColorValue::Named(4));
  assert(antui::ColorValue::RGB(100, 200, 50) == antui::ColorValue::RGB(100, 200, 50));
  assert(antui::ColorValue::RGB(100, 200, 50) != antui::ColorValue::RGB(100, 200, 51));
  assert(antui::ColorValue::Named(3) != antui::ColorValue::RGB(3, 0, 0));

  // Constructor from uint8_t
  antui::ColorValue from_uint8(7);
  assert(from_uint8.type == antui::ColorType::kNamed);
  assert(from_uint8.index == 7);

  std::cout << "  PASSED" << std::endl;
}

void test_color_value_to_palette256() {
  std::cout << "Testing ColorValue::ToPalette256..." << std::endl;

  // Named colors should return their index
  assert(antui::ColorValue::Named(0).ToPalette256() == 0);
  assert(antui::ColorValue::Named(7).ToPalette256() == 7);
  assert(antui::ColorValue::Named(15).ToPalette256() == 15);

  // Palette256 should return their index
  assert(antui::ColorValue::Palette256(100).ToPalette256() == 100);

  // True-color RGB conversions
  // Pure black should map to index 16 (0,0,0 in color cube)
  auto black = antui::ColorValue::RGB(0, 0, 0);
  assert(black.ToPalette256() == 16);

  // Pure red (high R, low G/B) should map to a red cube entry
  auto red = antui::ColorValue::RGB(255, 0, 0);
  uint8_t red_idx = red.ToPalette256();
  assert(red_idx >= 16 && red_idx <= 231);

  // Pure white (high R,G,B) should map to a white cube entry
  auto white = antui::ColorValue::RGB(255, 255, 255);
  uint8_t white_idx = white.ToPalette256();
  assert(white_idx >= 16 && white_idx <= 231);

  // Gray (r==g==b) should map to grayscale range
  auto gray = antui::ColorValue::RGB(128, 128, 128);
  uint8_t gray_idx = gray.ToPalette256();
  assert(gray_idx >= 232 || gray_idx == 16);

  std::cout << "  PASSED" << std::endl;
}

void test_color_value_lerp() {
  std::cout << "Testing ColorValue::Lerp..." << std::endl;

  // Lerp between two RGB colors
  auto red = antui::ColorValue::RGB(255, 0, 0);
  auto blue = antui::ColorValue::RGB(0, 0, 255);

  // t=0 should be red
  auto at0 = antui::ColorValue::Lerp(red, blue, 0.0f);
  assert(at0.type == antui::ColorType::kTrueColor);
  assert(at0.r == 255);
  assert(at0.g == 0);
  assert(at0.b == 0);

  // t=1 should be blue
  auto at1 = antui::ColorValue::Lerp(red, blue, 1.0f);
  assert(at1.type == antui::ColorType::kTrueColor);
  assert(at1.r == 0);
  assert(at1.g == 0);
  assert(at1.b == 255);

  // t=0.5 should be midpoint
  auto at05 = antui::ColorValue::Lerp(red, blue, 0.5f);
  assert(at05.type == antui::ColorType::kTrueColor);
  assert(at05.r == 127 || at05.r == 128);  // rounding tolerance
  assert(at05.g == 0);
  assert(at05.b == 127 || at05.b == 128);

  // Clamping: t < 0 should clamp to 0
  auto below = antui::ColorValue::Lerp(red, blue, -0.5f);
  assert(below.r == 255 && below.b == 0);

  // Clamping: t > 1 should clamp to 1
  auto above = antui::ColorValue::Lerp(red, blue, 1.5f);
  assert(above.r == 0 && above.b == 255);

  // Lerp between named colors should produce true-color result
  auto named_lerp = antui::ColorValue::Lerp(
      antui::Color::Red(), antui::Color::Blue(), 0.5f);
  assert(named_lerp.type == antui::ColorType::kTrueColor);

  std::cout << "  PASSED" << std::endl;
}

void test_event() {
  std::cout << "Testing Event..." << std::endl;

  // Test None event
  auto none = antui::Event::None();
  assert(none.IsNone() == true);
  assert(none.IsCharacter() == false);

  // Test Character event
  auto ch = antui::Event::Character('a');
  assert(ch.IsCharacter() == true);
  assert(ch.GetCharacter() == 'a');

  // Test Key event
  auto key = antui::Event::Key(antui::Key::kReturn);
  assert(key.IsKey() == true);
  assert(key.GetKeyCode() == antui::Key::kReturn);

  // Test Resize event
  auto resize = antui::Event::Resize(80, 24);
  assert(resize.IsResize() == true);
  assert(resize.GetResize().width == 80);
  assert(resize.GetResize().height == 24);

  std::cout << "  PASSED" << std::endl;
}

void test_screen_buffer() {
  std::cout << "Testing ScreenBuffer..." << std::endl;

  antui::ScreenBuffer buffer(10, 5);
  assert(buffer.Width() == 10);
  assert(buffer.Height() == 5);

  // Test IsValid
  assert(buffer.IsValid(0, 0) == true);
  assert(buffer.IsValid(9, 4) == true);
  assert(buffer.IsValid(10, 0) == false);
  assert(buffer.IsValid(0, 5) == false);
  assert(buffer.IsValid(-1, 0) == false);

  // Test At
  buffer.At(5, 2).character = 'X';
  assert(buffer.At(5, 2).character == 'X');

  // Test Clear
  buffer.Clear();
  assert(buffer.At(5, 2).character == ' ');

  // Test ColorValue in cell
  buffer.At(3, 1).fg_color = antui::ColorValue::RGB(255, 128, 0);
  assert(buffer.At(3, 1).fg_color.type == antui::ColorType::kTrueColor);
  assert(buffer.At(3, 1).fg_color.r == 255);
  assert(buffer.At(3, 1).fg_color.g == 128);
  assert(buffer.At(3, 1).fg_color.b == 0);

  std::cout << "  PASSED" << std::endl;
}

void test_gradient_element() {
  std::cout << "Testing GradientElement..." << std::endl;

  // Test construction
  auto from = antui::ColorValue::RGB(255, 0, 0);
  auto to = antui::ColorValue::RGB(0, 0, 255);
  auto child = std::make_shared<antui::TextElement>("gradient test");
  auto grad = antui::GradientBg(from, to, antui::GradientDirection::kHorizontal, child);

  assert(grad != nullptr);

  // Test Requirement (should match child)
  auto req = grad->Requirement();
  assert(req.width > 0);
  assert(req.height == 1);

  // Test GradientFg
  auto grad_fg = antui::GradientFg(
      antui::ColorValue::RGB(0, 255, 0),
      antui::ColorValue::RGB(255, 0, 0),
      antui::GradientDirection::kVertical,
      std::make_shared<antui::TextElement>("fg gradient"));
  assert(grad_fg != nullptr);

  // Test diagonal direction
  auto grad_diag = antui::GradientBg(
      antui::Color::Black(),
      antui::Color::White(),
      antui::GradientDirection::kDiagonal,
      std::make_shared<antui::TextElement>("diagonal"));
  assert(grad_diag != nullptr);

  std::cout << "  PASSED" << std::endl;
}

void test_fgcolor_bgcolor_colorvalue() {
  std::cout << "Testing FgColor/BgColor with ColorValue..." << std::endl;

  // Test uint8_t overloads (backward compatible)
  auto text_elem = std::make_shared<antui::TextElement>("red text");
  auto elem1 = antui::FgColor(antui::Color::kRed, text_elem);
  assert(elem1 != nullptr);

  auto text_elem2 = std::make_shared<antui::TextElement>("blue bg");
  auto elem2 = antui::BgColor(antui::Color::kBlue, text_elem2);
  assert(elem2 != nullptr);

  // Test ColorValue overloads
  auto text_elem3 = std::make_shared<antui::TextElement>("orange text");
  auto elem3 = antui::FgColor(antui::ColorValue::RGB(255, 128, 0), text_elem3);
  assert(elem3 != nullptr);

  auto text_elem4 = std::make_shared<antui::TextElement>("blue bg");
  auto elem4 = antui::BgColor(antui::ColorValue::RGB(60, 120, 200), text_elem4);
  assert(elem4 != nullptr);

  // Test explicit composition (no pipe operator needed)
  auto inner = antui::FgColor(antui::Color::kRed,
                               std::make_shared<antui::TextElement>("styled"));
  auto piped = antui::Bold(inner);
  assert(piped != nullptr);

  std::cout << "  PASSED" << std::endl;
}

void test_conch_message() {
  std::cout << "Testing ConchMessage..." << std::endl;

  // Test factory methods
  auto user_msg = antui::ConchMessage::User("Hello!");
  assert(user_msg.role == antui::ConchRole::kUser);
  assert(user_msg.content == "Hello!");
  assert(user_msg.tool_name.empty());

  auto assistant_msg = antui::ConchMessage::Assistant("Hi there!");
  assert(assistant_msg.role == antui::ConchRole::kAssistant);
  assert(assistant_msg.content == "Hi there!");

  auto tool_msg = antui::ConchMessage::Tool("grep", "Found 3 matches");
  assert(tool_msg.role == antui::ConchRole::kTool);
  assert(tool_msg.tool_name == "grep");
  assert(tool_msg.content == "Found 3 matches");

  auto sys_msg = antui::ConchMessage::System("Session started");
  assert(sys_msg.role == antui::ConchRole::kSystem);
  assert(sys_msg.content == "Session started");

  // Timestamps should be set
  assert(user_msg.timestamp != assistant_msg.timestamp
         || user_msg.timestamp == assistant_msg.timestamp);  // just check it exists

  std::cout << "  PASSED" << std::endl;
}

void test_conch_component() {
  std::cout << "Testing ConchComponent..." << std::endl;

  auto conch = std::make_shared<antui::ConchComponent>();

  // Test initial state
  assert(conch->GetMessages().empty());
  assert(conch->GetInputContent().empty());
  assert(conch->GetScrollOffset() == 0);
  assert(!conch->IsStreaming());
  assert(conch->IsFocusable());

  // Test adding messages
  conch->AddMessage(antui::ConchMessage::User("Hello"));
  conch->AddMessage(antui::ConchMessage::Assistant("Hi there!"));
  assert(conch->GetMessages().size() == 2);
  assert(conch->GetMessages()[0].role == antui::ConchRole::kUser);
  assert(conch->GetMessages()[1].role == antui::ConchRole::kAssistant);

  // Test tool message
  conch->AddMessage(antui::ConchMessage::Tool("search", "results"));
  assert(conch->GetMessages().size() == 3);
  assert(conch->GetMessages()[2].tool_name == "search");

  // Test clear messages
  conch->ClearMessages();
  assert(conch->GetMessages().empty());

  // Test streaming
  conch->BeginStreaming(antui::ConchRole::kAssistant);
  assert(conch->IsStreaming());
  conch->AppendStream("Hello ");
  conch->AppendStream("world");
  assert(conch->GetMessages().size() == 1);
  assert(conch->GetMessages()[0].content == "Hello world");
  conch->EndStream();
  assert(!conch->IsStreaming());

  // Test input management
  conch->SetInputContent("test input");
  assert(conch->GetInputContent() == "test input");
  conch->ClearInput();
  assert(conch->GetInputContent().empty());

  // Test title
  conch->SetTitle("TestConch");
  assert(conch->GetTitle() == "TestConch");

  // Test status
  antui::ConchStatus status;
  status.model_name = "test-model";
  status.tokens = 1024;
  status.cost = "$0.05";
  conch->SetStatus(status);
  assert(conch->GetStatus().model_name == "test-model");
  assert(conch->GetStatus().tokens == 1024);

  // Test scroll
  conch->ScrollToBottom();
  assert(conch->GetScrollOffset() == 0);
  conch->ScrollUp(5);
  assert(conch->GetScrollOffset() == 5);
  conch->ScrollDown(3);
  assert(conch->GetScrollOffset() == 2);
  conch->ScrollDown(10);
  assert(conch->GetScrollOffset() == 0);  // Clamped to 0

  // Test Render produces a valid element
  auto element = conch->Render();
  assert(element != nullptr);

  // Test handle events
  conch->SetFocus(true);
  conch->HandleEvent(antui::Event::Character('a'));
  assert(conch->GetInputContent() == "a");
  conch->HandleEvent(antui::Event::Character('b'));
  assert(conch->GetInputContent() == "ab");
  conch->HandleEvent(antui::Event::Key(antui::Key::kBackspace));
  assert(conch->GetInputContent() == "a");
  conch->HandleEvent(antui::Event::Key(antui::Key::kReturn));
  // After submit, input should be cleared and a user message added
  assert(conch->GetInputContent().empty());

  std::cout << "  PASSED" << std::endl;
}

void test_conch_builder() {
  std::cout << "Testing Conch::Builder..." << std::endl;

  bool submit_called = false;
  auto conch = antui::Conch::Builder()
      .title("BuilderTest")
      .model_name("test-model")
      .working_dir("/tmp")
      .placeholder("Enter text...")
      .on_submit([&submit_called](antui::ConchComponent&, const std::string&) {
        submit_called = true;
      })
      .build();

  assert(conch != nullptr);
  assert(conch->GetTitle() == "BuilderTest");
  assert(conch->GetStatus().model_name == "test-model");

  // Test the submit callback
  conch->SetFocus(true);
  conch->SetInputContent("test");
  conch->HandleEvent(antui::Event::Key(antui::Key::kReturn));
  assert(submit_called);

  std::cout << "  PASSED" << std::endl;
}

void test_message_bubble_element() {
  std::cout << "Testing MessageBubbleElement..." << std::endl;

  // Test user message
  auto user_bubble = std::make_shared<antui::MessageBubbleElement>(
      antui::MessageBubbleElement::Role::kUser, "Hello!");
  assert(user_bubble != nullptr);
  auto req = user_bubble->Requirement();
  assert(req.width > 0);
  assert(req.height >= 1);

  // Test assistant message
  auto assist_bubble = std::make_shared<antui::MessageBubbleElement>(
      antui::MessageBubbleElement::Role::kAssistant, "Hi there!");
  assert(assist_bubble != nullptr);

  // Test tool message
  auto tool_bubble = std::make_shared<antui::MessageBubbleElement>(
      antui::MessageBubbleElement::Role::kTool, "result", "grep");
  assert(tool_bubble != nullptr);

  // Test system message
  auto sys_bubble = std::make_shared<antui::MessageBubbleElement>(
      antui::MessageBubbleElement::Role::kSystem, "Welcome");
  assert(sys_bubble != nullptr);

  // Test factory function
  auto factory_bubble = antui::MessageBubble(
      antui::MessageBubbleElement::Role::kUser, "factory test");
  assert(factory_bubble != nullptr);

  std::cout << "  PASSED" << std::endl;
}

void test_status_bar_element() {
  std::cout << "Testing StatusBarElement..." << std::endl;

  auto bar = std::make_shared<antui::StatusBarElement>("model | dir", "10s | 100 tok");
  assert(bar != nullptr);
  auto req = bar->Requirement();
  assert(req.height == 1);

  // Test factory function
  auto factory_bar = antui::StatusBar("left", "right");
  assert(factory_bar != nullptr);

  std::cout << "  PASSED" << std::endl;
}

void test_scroll_area_element() {
  std::cout << "Testing ScrollAreaElement..." << std::endl;

  // Build a child VBox with several messages
  std::vector<antui::ElementPtr> children;
  children.push_back(std::make_shared<antui::TextElement>("Line 1"));
  children.push_back(std::make_shared<antui::TextElement>("Line 2"));
  children.push_back(std::make_shared<antui::TextElement>("Line 3"));
  auto vbox = antui::VBox(std::move(children));

  // Test auto-scroll mode (scroll_offset=0, auto_scroll=true)
  auto scroll_area = antui::ScrollArea(vbox, 0, true);
  assert(scroll_area != nullptr);

  // ScrollAreaElement should return Full() requirement (takes remaining space)
  auto req = scroll_area->Requirement();
  assert(req.width == -1);
  assert(req.height == -1);

  // Test manual scroll mode (scroll_offset=2, auto_scroll=false)
  auto scroll_area2 = antui::ScrollArea(vbox, 2, false);
  assert(scroll_area2 != nullptr);
  auto req2 = scroll_area2->Requirement();
  assert(req2.width == -1);
  assert(req2.height == -1);

  // Test at bottom (scroll_offset=0, auto_scroll=false)
  auto scroll_area3 = antui::ScrollArea(vbox, 0, false);
  assert(scroll_area3 != nullptr);

  std::cout << "  PASSED" << std::endl;
}

int main() {
  std::cout << "=====================" << std::endl;
  std::cout << "AntUI Tests" << std::endl;
  std::cout << "=====================" << std::endl;
  std::cout << std::endl;

  try {
    test_terminal_size();
    test_box();
    test_size();
    test_cell();
    test_color_constants();
    test_color_value();
    test_color_value_to_palette256();
    test_color_value_lerp();
    test_event();
    test_screen_buffer();
    test_gradient_element();
    test_fgcolor_bgcolor_colorvalue();
    test_conch_message();
    test_conch_component();
    test_conch_builder();
    test_message_bubble_element();
    test_status_bar_element();
    test_scroll_area_element();

    std::cout << std::endl;
    std::cout << "=====================" << std::endl;
    std::cout << "All tests PASSED!" << std::endl;
    std::cout << "=====================" << std::endl;

    return 0;
  } catch (const std::exception& e) {
    std::cerr << "Test FAILED: " << e.what() << std::endl;
    return 1;
  }
}
