# AntUI 接口使用说明文档

> 版本：1.0.0 | 许可证：MIT

本文档为 AntUI C++23 终端 UI 库的完整 API 参考。按模块组织，涵盖所有公开类型、方法、工厂函数和枚举。

---

## 目录

- [1. 头文件包含](#1-头文件包含)
- [2. Terminal 模块](#2-terminal-模块)
- [3. Screen 模块](#3-screen-模块)
- [4. Element 模块](#4-element-模块)
- [5. Event 模块](#5-event-模块)
- [6. Component 模块](#6-component-模块)
- [7. Conch 对话式 CLI 模块](#7-conch-对话式-cli-模块)
- [8. Color 颜色系统](#8-color-颜色系统)

---

## 1. 头文件包含

```cpp
#include <antui/antui.h>  // 包含所有头文件
```

或按需包含单个头文件：

```cpp
#include <antui/terminal.h>
#include <antui/screen.h>
#include <antui/element.h>
#include <antui/event.h>
#include <antui/component.h>
#include <antui/conch.h>
```

命名空间：所有类型和函数均在 `antui` 命名空间下。

---

## 2. Terminal 模块

**头文件**：`<antui/terminal.h>`

### 2.1 TerminalSize

```cpp
struct TerminalSize {
    int width;   // 终端宽度（列数）
    int height;  // 终端高度（行数）
};
```

### 2.2 Terminal

平台终端抽象，提供原始模式、输入读取和大小检测。

#### 构造/析构

```cpp
Terminal();          // 构造，不初始化
~Terminal();         // 析构，自动调用 Shutdown()
```

#### 初始化

```cpp
void Initialize(bool raw_mode = true);  // 初始化终端，默认启用原始模式
void Shutdown();                        // 关闭终端，恢复原始设置，join resize 线程
```

#### 终端信息

```cpp
TerminalSize Size();                    // 返回当前终端尺寸
bool IsInitialized() const;            // 是否已初始化
```

#### 输入

```cpp
bool HasInput();                        // 非阻塞检查是否有输入（POSIX 用 select，Windows 用 GetNumberOfConsoleInputEvents）
char ReadChar();                        // 读取单个字符（原始模式下无缓冲）
std::string ReadKey();                  // 读取按键，返回字符串标识（如 "up", "ctrl+c", "f1"）
```

#### 颜色能力

```cpp
void DetectColorSupport();             // 检测终端颜色支持能力
bool SupportsTrueColor() const;        // 是否支持 24-bit 真彩色
bool Supports256Color() const;          // 是否支持 256 色
```

#### 调整大小回调

```cpp
void OnResize(std::function<void(TerminalSize)> callback);  // 设置终端大小变化回调
```

### 2.3 TerminalGuard

RAII 包装器，构造时调用 `Initialize()`，析构时调用 `Shutdown()`。

```cpp
class TerminalGuard {
public:
    TerminalGuard(Terminal& term, bool raw_mode = true);
    ~TerminalGuard();
};
```

---

## 3. Screen 模块

**头文件**：`<antui/screen.h>`

### 3.1 Box

```cpp
struct Box {
    int x;        // 左上角 x 坐标
    int y;        // 左上角 y 坐标
    int width;    // 宽度
    int height;   // 高度

    Box();                                    // 默认 (0, 0, 0, 0)
    Box(int x, int y, int width, int height);

    bool Contains(int px, int py) const;     // 点是否在区域内
};
```

### 3.2 Size

```cpp
struct Size {
    int width{0};
    int height{0};

    Size() = default;
    Size(int w, int h);

    static Size FullWidth(int height);    // (-1, height) — 宽度 flex
    static Size FullHeight(int width);    // (width, -1) — 高度 flex
    static Size Full();                   // (-1, -1) — 双向 flex
};
```

负值 `width`/`height` 表示 flex 尺寸（占满剩余空间）。

### 3.3 Cell

```cpp
struct Cell {
    char character{' '};              // 显示字符
    ColorValue fg_color;              // 前景色（默认白色 Named(7)）
    ColorValue bg_color;              // 背景色（默认黑色 Named(0)）
    bool bold{false};                 // 粗体
    bool dim{false};                  // 暗淡
    bool underline{false};           // 下划线
    bool blink{false};                // 闪烁
    bool reverse{false};             // 反色（前景/背景交换）
};
```

### 3.4 ScreenBuffer

```cpp
class ScreenBuffer {
public:
    ScreenBuffer();                          // 默认构造 (0, 0)
    ScreenBuffer(int width, int height);     // 指定尺寸

    int Width() const;
    int Height() const;

    void Resize(int width, int height);      // 调整大小（最小 1×1）
    void Clear();                             // 重置所有 Cell 为默认值

    Cell& At(int x, int y);                  // 访问 Cell（assert 边界检查）
    const Cell& At(int x, int y) const;

    bool IsValid(int x, int y) const;        // 边界检查，返回 bool
};
```

### 3.5 Screen

主渲染表面，拥有两个 `ScreenBuffer` 实例用于双缓冲。

#### 初始化与生命周期

```cpp
Screen(Terminal& terminal);              // 关联 Terminal
void Initialize();                       // 初始化终端，隐藏光标，检测颜色，调整缓冲区大小
```

#### 绘制原语

```cpp
void Clear();                            // 清空前缓冲区（填充空格）

// 字符绘制
void DrawChar(int x, int y, char c);    // 在 (x, y) 绘制字符（边界检查）

// 字符串绘制
void DrawString(int x, int y, const std::string& str);   // 绘制字符串（不换行）

// 文本绘制（支持换行）
void DrawText(int x, int y, const std::string& text, int max_width = 0);

// 几何图形
void DrawBox(int x, int y, int width, int height);        // ASCII 线框矩形
void DrawWindow(int x, int y, int width, int height, const std::string& title);  // 带标题的窗口边框
```

#### 样式设置

```cpp
// 前景色
void SetFgColor(int x, int y, uint8_t color);              // 16 色命名色
void SetFgColor(int x, int y, const ColorValue& color);     // 支持真彩色

// 背景色
void SetBgColor(int x, int y, uint8_t color);              // 16 色命名色
void SetBgColor(int x, int y, const ColorValue& color);     // 支持真彩色

// 文本属性
void SetBold(int x, int y, bool bold);
void SetDim(int x, int y, bool dim);
void SetReverse(int x, int y, bool reverse);

// 填充
void Fill(int x, int y, int width, int height, char c = ' ');
void FillRect(int x, int y, int width, int height, const ColorValue& bg_color);
```

#### 渲染与刷新

```cpp
void Present();                          // 差量渲染：仅输出变化的 Cell，交换前后缓冲区
Terminal& GetTerminal();                 // 获取关联的 Terminal 引用
```

#### 颜色查询

```cpp
bool SupportsTrueColor() const;          // 终端是否支持 24-bit 真彩色
bool Supports256Color() const;           // 终端是否支持 256 色
```

### 3.6 ScreenInteractive

事件循环封装，管理 Terminal 和 Screen 的生命周期。

#### 创建

```cpp
static ScreenInteractive Fullscreen();                // 全屏模式
static ScreenInteractive FixedSize(int w, int h);    // 固定尺寸模式
```

#### 运行事件循环

```cpp
// 仅渲染循环，不处理输入
void Run(std::function<void()> render_fn);

// 完整交互循环：渲染 + 键盘输入 + 事件路由到组件
void Run(std::function<void()> render_fn, std::shared_ptr<Component> component);
```

#### 其他

```cpp
Screen& GetScreen();                    // 获取内部 Screen 引用（必须在 Run 内部调用）
void Post(std::function<void()> callback);  // 线程安全的事件投递
void Exit();                            // 设置 running_ = false，退出事件循环
```

---

## 4. Element 模块

**头文件**：`<antui/element.h>`

### 4.1 Element 基类

```cpp
class Element {
public:
    virtual ~Element() = default;

    virtual Size Requirement() const = 0;              // 返回需要的最小空间
    virtual void Render(const RenderContext& ctx) const = 0;  // 渲染到 Screen

    const Box& GetBox() const;
    void SetBox(const Box& box);

protected:
    Box box_;
};

using ElementPtr = std::shared_ptr<Element>;
```

### 4.2 RenderContext

```cpp
struct RenderContext {
    Screen* screen{nullptr};
    Box box;

    RenderContext(Screen* s, const Box& b);
    bool IsValid() const;           // screen != nullptr
};
```

### 4.3 Element 子类

#### TextElement

显示文本字符串，支持 `\n` 换行。

```cpp
class TextElement : public Element {
public:
    explicit TextElement(std::string text);
    Size Requirement() const override;   // 计算 max_line_width × line_count
    void Render(const RenderContext& ctx) const override;
};
```

#### ContainerElement (VBox/HBox)

布局容器，子元素按垂直或水平方向排列。

```cpp
class ContainerElement : public Element {
public:
    enum class Direction { kVertical, kHorizontal };

    ContainerElement(Direction dir, std::vector<ElementPtr> children);
    Size Requirement() const override;
    void Render(const RenderContext& ctx) const override;
    void AddChild(ElementPtr child);
};
```

**Flex 布局**：子元素的 `Requirement()` 返回负值尺寸时，该子元素为 flex 项，占满剩余空间。`ContainerElement::Render()` 使用两遍扫描算法分配 flex 空间。

#### WindowElement

带边框和标题的窗口。

```cpp
class WindowElement : public Element {
public:
    WindowElement(ElementPtr child, std::string title);
    Size Requirement() const override;   // 子元素尺寸 + 2（边框）
    void Render(const RenderContext& ctx) const override;
};
```

#### FillerElement

占满剩余空间，不渲染任何内容。

```cpp
class FillerElement : public Element {
public:
    FillerElement();
    Size Requirement() const override;   // 返回 Size::Full()
    void Render(const RenderContext& ctx) const override;  // 空操作
};
```

#### FlexElement

包裹子元素，使其占满剩余空间。

```cpp
class FlexElement : public Element {
public:
    explicit FlexElement(ElementPtr child);
    Size Requirement() const override;   // 返回 Size::Full()
    void Render(const RenderContext& ctx) const override;  // 传递完整 Box 给子元素
};
```

#### ScrollAreaElement

带垂直滚动的 Flex 容器，确保最新内容可见。

```cpp
class ScrollAreaElement : public Element {
public:
    ScrollAreaElement(ElementPtr child, int scroll_offset, bool auto_scroll);
    Size Requirement() const override;   // 返回 Size::Full()
    void Render(const RenderContext& ctx) const override;
};
```

**滚动行为**：
- `auto_scroll=true` 或 `scroll_offset=0`：渲染子元素底部部分（最新内容可见）
- `auto_scroll=false`：从底部向上偏移 `scroll_offset` 行渲染
- 超出可见区域的字符通过 `Screen::DrawChar()` 的 `IsValid()` 边界检查安全裁剪

#### SeparatorElement

水平（`-` 字符）或垂直（`|` 字符）分隔线。

```cpp
class SeparatorElement : public Element {
public:
    enum class Type { kHorizontal, kVertical };
    explicit SeparatorElement(Type type);
    Size Requirement() const override;   // 水平: Size(0,1)  垂直: Size(1,0)
    void Render(const RenderContext& ctx) const override;
};
```

#### StyledElement

为子元素应用样式装饰。

```cpp
class StyledElement : public Element {
public:
    struct Style {
        std::optional<ColorValue> fg_color;
        std::optional<ColorValue> bg_color;
        std::optional<bool> bold;
        std::optional<bool> dim;
        std::optional<bool> reverse;
    };

    StyledElement(ElementPtr child, Style style);
    Size Requirement() const override;   // 委托给子元素
    void Render(const RenderContext& ctx) const override;  // 先应用样式，再渲染子元素
};
```

#### GradientElement

为子元素应用线性颜色渐变。

```cpp
class GradientElement : public Element {
public:
    enum class Target { kBackground, kForeground };

    GradientElement(ColorValue from, ColorValue to,
                    GradientDirection dir, Target target, ElementPtr child);
    Size Requirement() const override;   // 委托给子元素
    void Render(const RenderContext& ctx) const override;  // 先渲染子元素，再覆盖渐变色
};
```

#### MessageBubbleElement

渲染单条聊天消息，带角色前缀和颜色样式。

```cpp
class MessageBubbleElement : public Element {
public:
    enum class Role { kUser, kAssistant, kTool, kSystem };

    MessageBubbleElement(Role role, const std::string& content,
                         const std::string& tool_name = "");
    Size Requirement() const override;
    void Render(const RenderContext& ctx) const override;
};
```

**角色样式**：

| Role | 前缀 | 前景色 | 特殊样式 |
|:-----|:-----|:-------|:---------|
| `kUser` | `> ` | 青色 (6) | 前缀加粗 |
| `kAssistant` | `  ` | 白色 (7) | 前缀加粗 |
| `kTool` | `  > ` | 黄色 (3) | 前缀加粗 + Dim |
| `kSystem` | `  ! ` | 灰色 (8) | 前缀加粗 |

#### StatusBarElement

单行反色状态栏，左对齐和右对齐文本。

```cpp
class StatusBarElement : public Element {
public:
    StatusBarElement(const std::string& left, const std::string& right);
    Size Requirement() const override;   // Size(0, 1)
    void Render(const RenderContext& ctx) const override;
};
```

### 4.4 枚举

```cpp
enum class GradientDirection {
    kHorizontal,   // 从左到右
    kVertical,      // 从上到下
    kDiagonal       // 从左上到右下
};
```

### 4.5 工厂函数

#### 文本

```cpp
ElementPtr Text(std::string_view str);
ElementPtr Text(const std::string& str);
```

#### 布局容器

```cpp
ElementPtr VBox(std::vector<ElementPtr> children);   // 垂直排列
ElementPtr HBox(std::vector<ElementPtr> children);   // 水平排列
```

#### 窗口

```cpp
ElementPtr Window(std::string title, ElementPtr content);
```

#### 空间与弹性

```cpp
ElementPtr Filler();                          // 占满剩余空间，不渲染
ElementPtr Flex(ElementPtr child);            // 子元素占满剩余空间
ElementPtr FlexGrow(ElementPtr child);         // Flex 的别名
ElementPtr ScrollArea(ElementPtr child, int scroll_offset, bool auto_scroll);  // 可滚动弹性容器
```

#### 分隔线

```cpp
ElementPtr Separator();          // 水平分隔线 (-)
ElementPtr SeparatorEmpty();     // 空分隔（0 尺寸）
ElementPtr VSeparator();          // 垂直分隔线 (|)
```

#### 样式装饰

```cpp
ElementPtr FgColor(uint8_t color, ElementPtr child);              // 16 色前景色
ElementPtr FgColor(const ColorValue& color, ElementPtr child);     // 真彩色前景色
ElementPtr BgColor(uint8_t color, ElementPtr child);              // 16 色背景色
ElementPtr BgColor(const ColorValue& color, ElementPtr child);     // 真彩色背景色
ElementPtr Bold(ElementPtr child);                                 // 粗体
ElementPtr Dim(ElementPtr child);                                  // 暗淡
ElementPtr Inverted(ElementPtr child);                              // 反色
```

#### 渐变装饰

```cpp
ElementPtr GradientBg(ColorValue from, ColorValue to, GradientDirection dir, ElementPtr child);  // 背景渐变
ElementPtr GradientFg(ColorValue from, ColorValue to, GradientDirection dir, ElementPtr child);  // 前景渐变
```

#### 尺寸约束（当前为桩实现，直接返回 child）

```cpp
ElementPtr Sized(int width, int height, ElementPtr child);
ElementPtr Width(int w, ElementPtr child);
ElementPtr Height(int h, ElementPtr child);
```

#### 边框

```cpp
ElementPtr Border(ElementPtr child);          // 带边框
ElementPtr BorderLight(ElementPtr child);       // 轻边框（同 Border）
ElementPtr BorderHeavy(ElementPtr child);       // 重边框（同 Border）
ElementPtr BorderDouble(ElementPtr child);       // 双线边框（同 Border）
```

#### 滚动与指示器（当前为桩实现）

```cpp
ElementPtr Frame(ElementPtr child);              // 滚动容器（直接返回 child）
ElementPtr VScrollIndicator(ElementPtr child);    // 垂直滚动指示器（直接返回 child）
ElementPtr HScrollIndicator(ElementPtr child);    // 水平滚动指示器（直接返回 child）
```

#### 消息与状态栏

```cpp
ElementPtr MessageBubble(MessageBubbleElement::Role role,
                          const std::string& content,
                          const std::string& tool_name = "");
ElementPtr StatusBar(const std::string& left, const std::string& right);
```

### 4.6 管道操作符

```cpp
ElementPtr operator|(ElementPtr element, std::function<ElementPtr(ElementPtr)> decorator);
```

允许链式装饰器组合：

```cpp
auto styled = Text("Hello") | Bold | FgColor(Color::kRed);
auto gradient = Text("Title") | GradientFg(Color::kRed, Color::kOrange, GradientDirection::kVertical);
```

---

## 5. Event 模块

**头文件**：`<antui/event.h>`

### 5.1 EventType

```cpp
enum class EventType {
    kNone,       // 无事件
    kKey,        // 按键事件
    kCharacter,  // 字符输入事件
    kMouse,      // 鼠标事件
    kResize,     // 终端大小变化事件
    kCustom      // 自定义事件
};
```

### 5.2 Key

```cpp
enum class Key {
    kNone, kReturn, kEscape, kBackspace, kTab,
    kUp, kDown, kLeft, kRight,
    kHome, kEnd, kPageUp, kPageDown,
    kInsert, kDelete,
    kF1, kF2, kF3, kF4, kF5, kF6,
    kF7, kF8, kF9, kF10, kF11, kF12,
    kCtrlA, kCtrlB, kCtrlC, ..., kCtrlZ
};
```

### 5.3 MouseEvent

```cpp
enum class MouseButton { kNone, kLeft, kRight, kMiddle };

struct MouseEvent {
    int x;
    int y;
    MouseButton button;
    bool pressed;
    bool moved;
};
```

### 5.4 ResizeEvent

```cpp
struct ResizeEvent {
    int width;
    int height;
};
```

### 5.5 Event

```cpp
class Event {
public:
    // 工厂方法
    static Event None();
    static Event Character(char c);
    static Event Key(Key::Code key_code);
    static Event Mouse(const MouseEvent& mouse);
    static Event Resize(int width, int height);
    static Event Custom(std::function<void()> callback);

    // 类型检查
    bool IsNone() const;
    bool IsCharacter() const;
    bool IsKey() const;
    bool IsMouse() const;
    bool IsResize() const;
    bool IsCustom() const;

    // 数据访问
    char GetCharacter() const;
    Key::Code GetKeyCode() const;
    const MouseEvent& GetMouse() const;
    const ResizeEvent& GetResize() const;

    // 执行自定义事件
    void ExecuteCustom();

    // 比较
    bool operator==(const Event& other) const;
    bool operator!=(const Event& other) const;

    // 预定义事件常量
    static const Event kReturn;
    static const Event kEscape;
    static const Event kBackspace;
    static const Event kTab;
    static const Event kUp, kDown, kLeft, kRight;
    static const Event kHome, kEnd;
    static const Event kPageUp, kPageDown;
    static const Event kInsert, kDelete;
};
```

### 5.6 EventConverter

```cpp
class EventConverter {
public:
    // 将 Terminal::ReadKey() 返回的字符串转换为 Event
    static Event FromTerminalKey(const std::string& key);
};
```

映射规则：
- 单字符 → `Event::Character(c)`
- `"up"/"down"/"left"/"right"` → 方向键
- `"home"/"end"/"page_up"/"page_down"` → 导航键
- `"f1"` ~ `"f12"` → 功能键
- `"ctrl+c"` 等 → Ctrl 组合键
- 控制字符（1-26）→ Ctrl+A ~ Ctrl+Z

### 5.7 EventHandler

```cpp
using EventHandler = std::function<bool(Event)>;
```

返回 `true` 表示事件已处理，`false` 表示未处理（继续传播）。

---

## 6. Component 模块

**头文件**：`<antui/component.h>`

### 6.1 Component 基类

```cpp
class Component : public std::enable_shared_from_this<Component> {
public:
    virtual ~Component() = default;

    // 核心接口
    virtual ElementPtr Render() const = 0;          // 生成 Element 树
    virtual bool HandleEvent(const Event& event);    // 处理事件（三层分发）

    // 焦点管理
    virtual bool IsFocusable() const;               // 默认 false
    bool HasFocus() const;
    void SetFocus(bool focus);

    // 子组件管理
    const std::vector<std::shared_ptr<Component>>& GetChildren() const;
    void AddChild(std::shared_ptr<Component> child);
    void RemoveChild(std::shared_ptr<Component> child);
    std::shared_ptr<Component> GetActiveChild() const;
    void SetActiveChild(std::shared_ptr<Component> child);

    // 父组件
    std::shared_ptr<Component> GetParent() const;
    void SetParent(std::shared_ptr<Component> parent);

    // 自定义事件处理器
    void OnEvent(EventHandler handler);

    // 边界框
    const Box& GetBox() const;
    void SetBox(const Box& box);
};

using ComponentPtr = std::shared_ptr<Component>;
```

**事件分发三层策略**：
1. 自定义事件处理器 (`event_handler_`)
2. 活跃子组件 (`active_child_`)
3. 遍历所有子组件 (`children_`)

### 6.2 Container

布局容器组件，垂直或水平排列子组件，支持焦点导航。

```cpp
class Container : public Component {
public:
    enum class Direction { kVertical, kHorizontal };

    ElementPtr Render() const override;
    bool HandleEvent(const Event& event) override;
    bool IsFocusable() const override;

    // 焦点导航
    void NextChild();      // 下一个可聚焦子组件
    void PreviousChild();  // 上一个可聚焦子组件
};

// 工厂函数
namespace ContainerLayout {
    ComponentPtr Vertical(std::vector<ComponentPtr> children);
    ComponentPtr Horizontal(std::vector<ComponentPtr> children);
}
```

### 6.3 InputComponent

文本输入组件，绑定外部 `std::string`。

```cpp
class InputComponent : public Component {
public:
    InputComponent(std::string* content, std::string placeholder = "");

    ElementPtr Render() const override;
    bool HandleEvent(const Event& event) override;
    bool IsFocusable() const override;

    // 回调
    using OnChangeCallback = std::function<void(const std::string&)>;
    using OnEnterCallback = std::function<void()>;
    void OnChange(OnChangeCallback callback);
    void OnEnter(OnEnterCallback callback);
};

// 工厂函数
ComponentPtr Input(std::string* content, std::string placeholder = "");
```

### 6.4 ButtonComponent

按钮组件，显示标签文本，激活时调用回调。

```cpp
class ButtonComponent : public Component {
public:
    ButtonComponent(std::string label, std::function<void()> on_click);

    ElementPtr Render() const override;
    bool HandleEvent(const Event& event) override;
    bool IsFocusable() const override;
};

// 工厂函数
ComponentPtr Button(const std::string& label, std::function<void()> on_click);
```

### 6.5 TextComponent

静态文本显示组件。

```cpp
class TextComponent : public Component {
public:
    explicit TextComponent(std::string text = "");

    ElementPtr Render() const override;

    void SetText(const std::string& text);
    const std::string& GetText() const;
};

// 工厂函数
ComponentPtr Text(const std::string& text = "");
```

### 6.6 RendererComponent

自定义渲染函数组件。

```cpp
class RendererComponent : public Component {
public:
    explicit RendererComponent(std::function<ElementPtr()> render_fn);

    ElementPtr Render() const override;
};

// 工厂函数
ComponentPtr Renderer(std::function<ElementPtr()> render_fn);
```

### 6.7 CatchEventComponent

事件拦截组件，在事件传递给子组件之前先运行处理函数。

```cpp
class CatchEventComponent : public Component {
public:
    CatchEventComponent(std::shared_ptr<Component> child, EventHandler handler);

    ElementPtr Render() const override;
    bool HandleEvent(const Event& event) override;
};

// 工厂函数
ComponentPtr CatchEvent(std::shared_ptr<Component> child, EventHandler handler);
```

### 6.8 MaybeComponent

条件渲染组件，根据谓词决定是否显示子组件。

```cpp
class MaybeComponent : public Component {
public:
    MaybeComponent(std::shared_ptr<Component> child, std::function<bool()> show);

    ElementPtr Render() const override;
    bool HandleEvent(const Event& event) override;
};

// 工厂函数
ComponentPtr Maybe(std::shared_ptr<Component> child, std::function<bool()> show);
```

---

## 7. Conch 对话式 CLI 模块

**头文件**：`<antui/conch.h>`

### 7.1 ConchRole

```cpp
enum class ConchRole {
    kUser,       // 用户输入
    kAssistant,  // 助手响应
    kTool,       // 工具调用/结果
    kSystem      // 系统通知
};
```

### 7.2 ConchMessage

```cpp
struct ConchMessage {
    ConchRole role;
    std::string content;
    std::string tool_name;                          // 仅 kTool 角色使用
    std::chrono::steady_clock::time_point timestamp;
    ElementPtr raw_element;                         // 非空时跳过 MessageBubble

    // 工厂方法
    static ConchMessage User(const std::string& text);
    static ConchMessage Assistant(const std::string& text);
    static ConchMessage Tool(const std::string& name, const std::string& result);
    static ConchMessage System(const std::string& text);
    static ConchMessage Custom(ElementPtr element);  // 注入自定义 Element
};
```

### 7.3 ConchStatus

```cpp
struct ConchStatus {
    std::string model_name;      // 模型名，如 "claude-sonnet-4-5"
    std::string working_dir;     // 当前工作目录
    int tokens{0};               // Token 计数
    std::string cost;            // 费用字符串，如 "$0.03"
    double elapsed_seconds{0};   // 会话经过时间
};
```

### 7.4 ConchComponent

对话式 CLI 界面组件。

```cpp
class ConchComponent : public Component {
public:
    using SubmitCallback = std::function<void(ConchComponent&, const std::string&)>;

    ConchComponent();

    // Component 接口
    ElementPtr Render() const override;
    bool HandleEvent(const Event& event) override;
    bool IsFocusable() const override;

    // 消息管理
    void AddMessage(const ConchMessage& message);
    const std::vector<ConchMessage>& GetMessages() const;
    void ClearMessages();

    // 流式输出
    void BeginStreaming(ConchRole role = ConchRole::kAssistant);
    void AppendStream(const std::string& text);
    void EndStream();
    bool IsStreaming() const;

    // 状态栏
    void SetStatus(const ConchStatus& status);
    const ConchStatus& GetStatus() const;

    // 标题栏
    void SetTitle(const std::string& title);
    const std::string& GetTitle() const;

    // 占位符文本
    void SetPlaceholder(const std::string& placeholder);
    const std::string& GetPlaceholder() const;

    // 提交回调
    void OnSubmit(SubmitCallback callback);

    // 滚动控制
    void ScrollToBottom();
    void ScrollUp(int lines = 1);
    void ScrollDown(int lines = 1);
    int GetScrollOffset() const;

    // 输入访问
    const std::string& GetInputContent() const;
    void SetInputContent(const std::string& content);
    void ClearInput();

    // 便捷运行方法
    void Run(ScreenInteractive& screen);
};
```

**输入处理**：
- 可打印 ASCII 字符：插入到光标位置
- `kBackspace`：删除光标前一个字符
- `kDelete`：删除光标后一个字符
- `kLeft`/`kRight`：移动光标
- `kHome`/`kEnd`：移动到输入开头/末尾
- `kReturn`：提交输入（调用 `DoSubmit()`）
- `kPageUp`/`kPageDown`：滚动 10 行
- `kEscape`/`Ctrl+C`：退出

**Render 生成布局**：
1. 标题栏（Inverted TextElement，如果 title 非空）
2. 消息区域（ScrollArea 包裹 VBox）
3. 分隔线
4. 输入区（HBox: Inverted ` > ` 前缀 + 输入文本，焦点时显示 `\u2588` 块光标）
5. 状态栏（StatusBar: 左侧 model+目录, 右侧 token+费用+时间）

### 7.5 Conch::Builder

```cpp
namespace Conch {

class Builder {
public:
    Builder& title(const std::string& t);
    Builder& model_name(const std::string& m);
    Builder& working_dir(const std::string& d);
    Builder& placeholder(const std::string& p);
    Builder& on_submit(ConchComponent::SubmitCallback cb);

    std::shared_ptr<ConchComponent> build();
};

}  // namespace Conch
```

**使用示例**：

```cpp
auto conch = Conch::Builder()
    .title("AntConch")
    .model_name("antui-demo-v1")
    .working_dir(".")
    .placeholder("Type a message...")
    .on_submit([](ConchComponent& c, const std::string& input) {
        c.AddMessage(ConchMessage::Assistant("Echo: " + input));
    })
    .build();

auto screen = ScreenInteractive::Fullscreen();
conch->Run(screen);
```

---

## 8. Color 颜色系统

**头文件**：`<antui/screen.h>`（ColorValue、Color 命名空间）

### 8.1 ColorType 枚举

```cpp
enum class ColorType {
    kNamed,        // 16 色命名色（索引 0-15）
    kPalette256,   // 256 色索引
    kTrueColor     // 24-bit RGB 真彩色
};
```

### 8.2 ColorValue 结构体

```cpp
struct ColorValue {
    ColorType type;
    uint8_t index;   // kNamed 或 kPalette256 使用
    uint8_t r, g, b; // kTrueColor 使用

    ColorValue();                        // 默认色（kNamed, 255 = 无颜色）
    explicit ColorValue(uint8_t named_idx); // 从命名索引构造

    // 工厂方法
    static ColorValue Named(uint8_t idx);         // 16 色命名色 (0-15)
    static ColorValue Palette256(uint8_t idx);     // 256 色索引 (0-255)
    static ColorValue RGB(uint8_t r, uint8_t g, uint8_t b);  // 24-bit 真彩色

    // 查询
    bool IsDefault() const;                        // type==kNamed && index==255

    // 转换
    uint8_t ToPalette256() const;                  // RGB → 256 色最接近匹配

    // 插值
    static ColorValue Lerp(const ColorValue& from, const ColorValue& to, float t);

    // 比较
    bool operator==(const ColorValue& other) const;
    bool operator!=(const ColorValue& other) const;
};
```

**ToPalette256 映射规则**：
- 灰度（r==g==b）：映射到索引 232-255（24 级灰度）
- 彩色：映射到 6×6×6 色立方体（索引 16-231）
- 公式：`16 + 36×(r/51) + 6×(g/51) + (b/51)`

### 8.3 Color 命名空间

```cpp
namespace Color {
    ColorValue Black();        // Named(0)
    ColorValue Red();          // Named(1)
    ColorValue Green();        // Named(2)
    ColorValue Yellow();       // Named(3)
    ColorValue Blue();         // Named(4)
    ColorValue Magenta();      // Named(5)
    ColorValue Cyan();         // Named(6)
    ColorValue White();        // Named(7)
    ColorValue BrightBlack();  // Named(8)
    ColorValue BrightRed();    // Named(9)
    ColorValue BrightGreen();  // Named(10)
    ColorValue BrightYellow(); // Named(11)
    ColorValue BrightBlue();   // Named(12)
    ColorValue BrightMagenta();// Named(13)
    ColorValue BrightCyan();   // Named(14)
    ColorValue BrightWhite();  // Named(15)
    ColorValue Default();      // Named(255) — 无颜色

    // 兼容常量
    constexpr uint8_t kBlack   = 0;
    constexpr uint8_t kRed    = 1;
    constexpr uint8_t kGreen  = 2;
    constexpr uint8_t kYellow = 3;
    constexpr uint8_t kBlue   = 4;
    constexpr uint8_t kMagenta= 5;
    constexpr uint8_t kCyan   = 6;
    constexpr uint8_t kWhite  = 7;
    constexpr uint8_t kDefault= 255;
}
```

### 8.4 Cell 颜色字段

`Cell` 结构体的 `fg_color` 和 `bg_color` 字段为 `ColorValue` 类型，支持所有三种颜色类型。

### 8.5 颜色渲染路径

| 颜色类型 | ANSI 转义序列 |
|:---------|:-------------|
| Named (0-7) | `ESC[30-37m` / `ESC[40-47m` |
| Named (8-15) | `ESC[90-97m` / `ESC[100-107m` |
| Palette256 | `ESC[38;5;Nm` / `ESC[48;5;Nm` |
| TrueColor | `ESC[38;2;r;g;bm` / `ESC[48;2;r;g;bm` |

TrueColor 在不支持时自动降级为 Palette256（通过 `ToPalette256()`）。