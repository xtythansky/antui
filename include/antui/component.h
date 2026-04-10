// Copyright (c) 2025 AntUI Authors
//
// Licensed under the MIT License. See LICENSE in the project root for details.

#ifndef ANTUI_COMPONENT_H_
#define ANTUI_COMPONENT_H_

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "antui/element.h"
#include "antui/event.h"

namespace antui {

// Forward declaration
class Component;
using ComponentPtr = std::shared_ptr<Component>;

// Component base class (interactive element)
class Component : public std::enable_shared_from_this<Component> {
 public:
  Component();
  virtual ~Component() = default;

  // Disable copy
  Component(const Component&) = delete;
  Component& operator=(const Component&) = delete;

  // Render the component to an element
  virtual ElementPtr Render() const = 0;

  // Handle event, return true if handled
  virtual bool HandleEvent(const Event& event);

  // Focus management
  virtual bool IsFocusable() const { return false; }
  virtual bool HasFocus() const { return has_focus_; }
  virtual void SetFocus(bool focus) { has_focus_ = focus; }

  // Parent/child relationships
  ComponentPtr GetParent() const { return parent_.lock(); }
  void SetParent(ComponentPtr parent) { parent_ = parent; }

  const std::vector<ComponentPtr>& GetChildren() const { return children_; }
  virtual void AddChild(ComponentPtr child);
  void RemoveChild(ComponentPtr child);

  // Active child for container components
  virtual ComponentPtr GetActiveChild() const;
  virtual void SetActiveChild(ComponentPtr child);

  // Event capture
  void OnEvent(EventHandler handler) { event_handler_ = std::move(handler); }

  // Get bounding box
  const Box& GetBox() const { return box_; }
  void SetBox(const Box& box) { box_ = box; }

 protected:
  bool has_focus_{false};
  Box box_;
  std::weak_ptr<Component> parent_;
  std::vector<ComponentPtr> children_;
  ComponentPtr active_child_;
  EventHandler event_handler_;
};

// Container component with layout
class Container : public Component {
 public:
  enum class Direction {
    kVertical,
    kHorizontal
  };

  explicit Container(Direction dir = Direction::kVertical);

  ElementPtr Render() const override;
  bool HandleEvent(const Event& event) override;

  void AddChild(ComponentPtr child) override;

  // Navigation
  void NextChild();
  void PreviousChild();

  static ComponentPtr Vertical(std::vector<ComponentPtr> children);
  static ComponentPtr Horizontal(std::vector<ComponentPtr> children);

 private:
  Direction direction_;
  size_t active_index_{0};
};

// Input component
class InputComponent : public Component {
 public:
  InputComponent(std::string* content, const std::string& placeholder = "");

  ElementPtr Render() const override;
  bool HandleEvent(const Event& event) override;
  bool IsFocusable() const override { return true; }

  // Callbacks
  void OnChange(std::function<void()> callback) { on_change_ = std::move(callback); }
  void OnEnter(std::function<void()> callback) { on_enter_ = std::move(callback); }

 private:
  std::string* content_;
  std::string placeholder_;
  size_t cursor_position_{0};
  std::function<void()> on_change_;
  std::function<void()> on_enter_;
};

// Button component
class ButtonComponent : public Component {
 public:
  ButtonComponent(const std::string& label, std::function<void()> on_click);

  ElementPtr Render() const override;
  bool HandleEvent(const Event& event) override;
  bool IsFocusable() const override { return true; }

 private:
  std::string label_;
  std::function<void()> on_click_;
};

// Text display component
class TextComponent : public Component {
 public:
  explicit TextComponent(std::string text);

  ElementPtr Render() const override;

  void SetText(std::string text) { text_ = std::move(text); }
  const std::string& GetText() const { return text_; }

 private:
  std::string text_;
};

// Renderer component (custom render function)
class RendererComponent : public Component {
 public:
  using RenderFunc = std::function<ElementPtr()>;

  explicit RendererComponent(RenderFunc render_func);

  ElementPtr Render() const override;

 private:
  RenderFunc render_func_;
};

// CatchEvent component (event interceptor)
class CatchEventComponent : public Component {
 public:
  CatchEventComponent(ComponentPtr child, EventHandler handler);

  ElementPtr Render() const override;
  bool HandleEvent(const Event& event) override;

 private:
  ComponentPtr child_;
  EventHandler handler_;
};

// Maybe component (conditional rendering)
class MaybeComponent : public Component {
 public:
  MaybeComponent(std::function<bool()> show, ComponentPtr child);

  ElementPtr Render() const override;
  bool HandleEvent(const Event& event) override;

 private:
  std::function<bool()> show_;
  ComponentPtr child_;
};

// ============ Factory Functions ============

ComponentPtr Input(std::string* content, const std::string& placeholder = "");
ComponentPtr Button(const std::string& label, std::function<void()> on_click);
ComponentPtr Text(std::string text);
ComponentPtr Renderer(std::function<ElementPtr()> render_func);
ComponentPtr CatchEvent(ComponentPtr child, EventHandler handler);
ComponentPtr Maybe(std::function<bool()> show, ComponentPtr child);

// Layout containers
namespace ContainerLayout {
ComponentPtr Vertical(std::vector<ComponentPtr> children);
ComponentPtr Horizontal(std::vector<ComponentPtr> children);
}  // namespace ContainerLayout

}  // namespace antui

#endif  // ANTUI_COMPONENT_H_
