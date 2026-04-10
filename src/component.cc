// Copyright (c) 2025 AntUI Authors
//
// Licensed under the MIT License. See LICENSE in the project root for details.

#include "antui/component.h"

namespace antui {

// Import element factory functions for use in component Render() methods
// These are needed because component factory functions like Text() shadow them
namespace el = antui;  // alias for disambiguation

// Component base class implementation
Component::Component() = default;

bool Component::HandleEvent(const Event& event) {
  // Try to handle with custom handler first
  if (event_handler_ && event_handler_(event)) {
    return true;
  }

  // Pass to active child
  if (active_child_) {
    return active_child_->HandleEvent(event);
  }

  // Pass to children
  for (auto& child : children_) {
    if (child->HandleEvent(event)) {
      return true;
    }
  }

  return false;
}

void Component::AddChild(ComponentPtr child) {
  if (child) {
    child->SetParent(shared_from_this());
    children_.push_back(std::move(child));

    // Set first focusable child as active
    if (!active_child_ && children_.back()->IsFocusable()) {
      active_child_ = children_.back();
      children_.back()->SetFocus(true);
    }
  }
}

void Component::RemoveChild(ComponentPtr child) {
  auto it = std::find(children_.begin(), children_.end(), child);
  if (it != children_.end()) {
    if (active_child_ == *it) {
      active_child_->SetFocus(false);
      active_child_ = nullptr;
    }
    (*it)->SetParent(nullptr);
    children_.erase(it);
  }
}

ComponentPtr Component::GetActiveChild() const { return active_child_; }

void Component::SetActiveChild(ComponentPtr child) {
  if (active_child_) {
    active_child_->SetFocus(false);
  }
  active_child_ = child;
  if (active_child_) {
    active_child_->SetFocus(true);
  }
}

// Container implementation
Container::Container(Direction dir) : direction_(dir) {}

ElementPtr Container::Render() const {
  std::vector<ElementPtr> elements;
  elements.reserve(children_.size());

  for (const auto& child : children_) {
    elements.push_back(child->Render());
  }

  if (direction_ == Direction::kVertical) {
    return VBox(std::move(elements));
  } else {
    return HBox(std::move(elements));
  }
}

bool Container::HandleEvent(const Event& event) {
  // Handle navigation between children
  if (event.IsKey()) {
    auto key = event.GetKeyCode();

    if ((direction_ == Direction::kVertical && key == Key::kDown) ||
        (direction_ == Direction::kHorizontal && key == Key::kRight)) {
      NextChild();
      return true;
    }

    if ((direction_ == Direction::kVertical && key == Key::kUp) ||
        (direction_ == Direction::kHorizontal && key == Key::kLeft)) {
      PreviousChild();
      return true;
    }
  }

  // Pass to base class
  return Component::HandleEvent(event);
}

void Container::AddChild(ComponentPtr child) {
  Component::AddChild(child);
}

void Container::NextChild() {
  if (children_.empty()) return;

  // Find current active index
  size_t current = 0;
  for (size_t i = 0; i < children_.size(); ++i) {
    if (children_[i] == active_child_) {
      current = i;
      break;
    }
  }

  // Find next focusable child
  for (size_t i = 1; i <= children_.size(); ++i) {
    size_t idx = (current + i) % children_.size();
    if (children_[idx]->IsFocusable()) {
      SetActiveChild(children_[idx]);
      return;
    }
  }
}

void Container::PreviousChild() {
  if (children_.empty()) return;

  // Find current active index
  size_t current = 0;
  for (size_t i = 0; i < children_.size(); ++i) {
    if (children_[i] == active_child_) {
      current = i;
      break;
    }
  }

  // Find previous focusable child
  for (size_t i = 1; i <= children_.size(); ++i) {
    size_t idx = (current + children_.size() - i) % children_.size();
    if (children_[idx]->IsFocusable()) {
      SetActiveChild(children_[idx]);
      return;
    }
  }
}

ComponentPtr Container::Vertical(std::vector<ComponentPtr> children) {
  auto container = std::make_shared<Container>(Direction::kVertical);
  for (auto& child : children) {
    container->AddChild(std::move(child));
  }
  return container;
}

ComponentPtr Container::Horizontal(std::vector<ComponentPtr> children) {
  auto container = std::make_shared<Container>(Direction::kHorizontal);
  for (auto& child : children) {
    container->AddChild(std::move(child));
  }
  return container;
}

// InputComponent implementation
InputComponent::InputComponent(std::string* content, const std::string& placeholder)
    : content_(content), placeholder_(placeholder) {
  if (content_) {
    cursor_position_ = content_->length();
  }
}

ElementPtr InputComponent::Render() const {
  std::string display_text;

  if (content_ && !content_->empty()) {
    display_text = *content_;
  } else {
    display_text = placeholder_;
  }

  return Window(std::string(""), std::make_shared<TextElement>(display_text));
}

bool InputComponent::HandleEvent(const Event& event) {
  if (!content_) return false;

  if (event.IsCharacter()) {
    char c = event.GetCharacter();
    if (c >= 32 && c < 127) {  // Printable ASCII
      content_->insert(cursor_position_, 1, c);
      cursor_position_++;
      if (on_change_) on_change_();
      return true;
    }
  }

  if (event.IsKey()) {
    switch (event.GetKeyCode()) {
      case Key::kBackspace:
        if (cursor_position_ > 0) {
          content_->erase(cursor_position_ - 1, 1);
          cursor_position_--;
          if (on_change_) on_change_();
          return true;
        }
        return false;

      case Key::kDelete:
        if (cursor_position_ < content_->length()) {
          content_->erase(cursor_position_, 1);
          if (on_change_) on_change_();
        }
        return true;

      case Key::kLeft:
        if (cursor_position_ > 0) {
          cursor_position_--;
        }
        return true;

      case Key::kRight:
        if (cursor_position_ < content_->length()) {
          cursor_position_++;
        }
        return true;

      case Key::kHome:
        cursor_position_ = 0;
        return true;

      case Key::kEnd:
        cursor_position_ = content_->length();
        return true;

      case Key::kReturn:
        if (on_enter_) on_enter_();
        return true;

      default:
        break;
    }
  }

  return false;
}

// ButtonComponent implementation
ButtonComponent::ButtonComponent(const std::string& label, std::function<void()> on_click)
    : label_(label), on_click_(std::move(on_click)) {}

ElementPtr ButtonComponent::Render() const {
  auto style = has_focus_ ? Bold : Dim;
  return Window(std::string(""), style(std::make_shared<TextElement>("[" + label_ + "]")));
}

bool ButtonComponent::HandleEvent(const Event& event) {
  if (event.IsKey() && event.GetKeyCode() == Key::kReturn) {
    if (on_click_) {
      on_click_();
    }
    return true;
  }

  if (event.IsCharacter() && event.GetCharacter() == ' ') {
    if (on_click_) {
      on_click_();
    }
    return true;
  }

  return false;
}

// TextComponent implementation
TextComponent::TextComponent(std::string text) : text_(std::move(text)) {}

ElementPtr TextComponent::Render() const { return std::make_shared<TextElement>(text_); }

// RendererComponent implementation
RendererComponent::RendererComponent(RenderFunc render_func)
    : render_func_(std::move(render_func)) {}

ElementPtr RendererComponent::Render() const {
  if (render_func_) {
    return render_func_();
  }
  return std::make_shared<TextElement>("");
}

// CatchEventComponent implementation
CatchEventComponent::CatchEventComponent(ComponentPtr child, EventHandler handler)
    : child_(std::move(child)), handler_(std::move(handler)) {}

ElementPtr CatchEventComponent::Render() const { return child_->Render(); }

bool CatchEventComponent::HandleEvent(const Event& event) {
  if (handler_ && handler_(event)) {
    return true;
  }
  return child_->HandleEvent(event);
}

// MaybeComponent implementation
MaybeComponent::MaybeComponent(std::function<bool()> show, ComponentPtr child)
    : show_(std::move(show)), child_(std::move(child)) {}

ElementPtr MaybeComponent::Render() const {
  if (show_ && show_()) {
    return child_->Render();
  }
  return std::make_shared<TextElement>("");
}

bool MaybeComponent::HandleEvent(const Event& event) {
  if (show_ && show_()) {
    return child_->HandleEvent(event);
  }
  return false;
}

// ============ Factory Functions ============

ComponentPtr Input(std::string* content, const std::string& placeholder) {
  return std::make_shared<InputComponent>(content, placeholder);
}

ComponentPtr Button(const std::string& label, std::function<void()> on_click) {
  return std::make_shared<ButtonComponent>(label, std::move(on_click));
}

ComponentPtr Text(std::string text) {
  return std::make_shared<TextComponent>(std::move(text));
}

ComponentPtr Renderer(std::function<ElementPtr()> render_func) {
  return std::make_shared<RendererComponent>(std::move(render_func));
}

ComponentPtr CatchEvent(ComponentPtr child, EventHandler handler) {
  return std::make_shared<CatchEventComponent>(std::move(child), std::move(handler));
}

ComponentPtr Maybe(std::function<bool()> show, ComponentPtr child) {
  return std::make_shared<MaybeComponent>(std::move(show), std::move(child));
}

namespace ContainerLayout {
ComponentPtr Vertical(std::vector<ComponentPtr> children) {
  return Container::Vertical(std::move(children));
}

ComponentPtr Horizontal(std::vector<ComponentPtr> children) {
  return Container::Horizontal(std::move(children));
}
}  // namespace ContainerLayout

}  // namespace antui
