# AntUI — C++23 终端 UI 库 技术设计文档

## 1. 项目概述

AntUI 是一个轻量级、跨平台、零依赖的 C++23 终端 UI（TUI）库。它提供声明式元素系统和交互式组件系统，支持真彩色渲染、线性渐变、双缓冲优化，为开发者提供构建现代终端界面的能力。

**核心特性**：
- 跨平台：Windows (Win32 Console API) 和 POSIX (termios) 双平台支持
- 零依赖：仅依赖 C++23 标准库和平台原生 API
- 真彩色：24-bit RGB 颜色，自动降级到 256 色
- 双缓冲：增量渲染，仅输出变化的单元格
- 声明式 UI：Element 树描述界面，Component 管理交互状态
- 渐变支持：水平/垂直/对角方向的线性颜色渐变

**设计目标**：
- 渲染延迟 < 16ms（60 FPS 目标）
- 头文件可单独包含，支持静态库集成
- CMake 构建，C++23 标准

---

## 2. 系统架构

### 2.1 五层架构

```mermaid
flowchart TB
    classDef app fill:#E8D8F0,stroke:#333,color:#333,stroke-width:1px
    classDef comp fill:#D8F0E8,stroke:#333,color:#333,stroke-width:1px
    classDef elem fill:#E8F0D8,stroke:#333,color:#333,stroke-width:1px
    classDef screen fill:#D8E8F0,stroke:#333,color:#333,stroke-width:1px
    classDef term fill:#F0E8D8,stroke:#333,color:#333,stroke-width:1px

    subgraph AppLayer["应用层"]
        A["ScreenInteractive"]:::app
    end

    subgraph CompLayer["组件层"]
        B["ConchComponent"]:::comp
        C["InputComponent"]:::comp
        D["ButtonComponent"]:::comp
        E["Container"]:::comp
        F["TextComponent"]:::comp
        G["RendererComponent"]:::comp
        H["CatchEventComponent"]:::comp
        I["MaybeComponent"]:::comp
    end

    subgraph ElemLayer["元素层"]
        J["TextElement"]:::elem
        K["ContainerElement\n(VBox/HBox)"]:::elem
        L["WindowElement"]:::elem
        M["FlexElement"]:::elem
        N["ScrollAreaElement"]:::elem
        O["StyledElement"]:::elem
        P["GradientElement"]:::elem
        Q["MessageBubbleElement"]:::elem
        R["StatusBarElement"]:::elem
        S["SeparatorElement"]:::elem
        T["FillerElement"]:::elem
    end

    subgraph ScreenLayer["屏幕层"]
        U["Screen"]:::screen
        V["ScreenBuffer"]:::screen
        W["ColorValue"]:::screen
    end

    subgraph TermLayer["终端层"]
        X["Terminal"]:::term
        Y["EventConverter"]:::term
    end

    A --> B & C & D & E & F & G & H & I
    B & C & D & E & F & G & H & I --> J & K & L & M & N & O & P & Q & R & S & T
    J & K & L & M & N & O & P & Q & R & S & T --> U
    U --> V & W
    U --> X
    X --> Y
```

### 2.2 核心设计原则：Component/Element 双层模式

AntUI 的核心设计是 **Component/Element 双层模式**：

- **Element（元素层）**：声明式、无状态、纯渲染。Element 通过 `Requirement()` 描述需要的空间，通过 `Render(ctx)` 将内容绘制到 Screen 上。Element 不处理事件，不持有可变状态。

- **Component（组件层）**：交互式、有状态、事件驱动。Component 持有状态（如输入内容、焦点、滚动位置），处理键盘/鼠标事件，并通过 `Render()` 方法将状态转换为 Element 树。Component 桥接了交互层和声明层。

这种分离使得界面描述（Element）可以纯粹地组合和嵌套，而交互逻辑（Component）独立管理状态和事件。

```mermaid
flowchart LR
    classDef comp fill:#D8F0E8,stroke:#333,color:#333,stroke-width:1px
    classDef elem fill:#E8F0D8,stroke:#333,color:#333,stroke-width:1px

    C["Component\n(状态 + 事件)"]:::comp -->|"Render()"| E["Element\n(声明式渲染)"]:::elem
    E -->|"Render(ctx)"| S["Screen Buffer"]

    E2["Element 子类"]:::elem
    E --> E2
```

### 2.3 数据流

```mermaid
sequenceDiagram
    autonumber
    participant User as 终端用户
    participant Term as Terminal
    participant SI as ScreenInteractive
    participant Comp as Component
    participant Elem as Element
    participant Screen as Screen

    User->>Term: 键盘输入 / 窗口调整
    Term->>SI: ReadKey() / OnResize()
    SI->>Comp: HandleEvent(event)
    Comp->>Comp: 更新内部状态
    SI->>Comp: Render()
    Comp->>Elem: 构建 Element 树
    Elem->>Screen: Render(ctx) 绘制到 buffer_
    SI->>Screen: Present() 差量输出到终端
    Screen->>User: 可见界面更新
```

---

## 3. 核心模块设计

### 3.1 Terminal 层

Terminal 层是对平台终端 API 的抽象，提供原始模式、输入读取和终端大小检测。

```mermaid
classDiagram
    class TerminalSize {
        +int width
        +int height
    }

    class Terminal {
        -bool initialized_
        -bool raw_mode_
        -atomic~bool~ running_
        -thread resize_thread_
        -mutex resize_mutex_
        -TerminalSize current_size_
        -function~void(TerminalSize)~ resize_callback_
        +Initialize(bool raw_mode)
        +Shutdown()
        +Size() TerminalSize
        +ReadChar() char
        +ReadKey() string
        +HasInput() bool
        +DetectColorSupport()
        +SupportsTrueColor() bool
        +Supports256Color() bool
        +OnResize(callback)
    }

    class TerminalGuard {
        +TerminalGuard(Terminal&, bool)
        +~TerminalGuard()
    }

    Terminal --> TerminalSize : returns
    TerminalGuard --> Terminal : RAII
```

**平台实现**：

| 功能 | Windows | POSIX |
|:-----|:--------|:------|
| 原始模式 | `SetConsoleMode(ENABLE_VIRTUAL_TERMINAL_INPUT)` | `tcsetattr(ICANON\|ECHO\|ISIG off, VMIN=0, VTIME=1)` |
| 输入读取 | `GetNumberOfConsoleInputEvents` + `ReadConsoleInput` + `VK_*` 映射 | `select()` + `read()` + ANSI 转义序列解析 |
| 大小检测 | 轮询（100ms）+ `GetConsoleScreenBufferInfo` | `SIGWINCH` 信号 + 轮询（50ms）+ `ioctl(TIOCGWINSZ)` |
| 颜色检测 | `ENABLE_VIRTUAL_TERMINAL_PROCESSING` + `COLORTERM` 环境变量 | `COLORTERM`/`TERM`/`TERM_PROGRAM` 环境变量 |

**线程安全**：
- `resize_thread_` 是可 `join()` 的线程，`Shutdown()` 中安全 `join()`
- `resize_mutex_` 保护 `current_size_` 和 `resize_callback_`
- `running_` 使用 `std::atomic<bool>` 防止 TOCTOU

### 3.2 Screen 层

Screen 层管理双缓冲渲染、Cell 单元格模型和 ANSI 转义序列构建。

#### 3.2.1 颜色系统

```mermaid
flowchart LR
    classDef named fill:#E8F0F8,stroke:#333,color:#333
    classDef pal fill:#F8F0D8,stroke:#333,color:#333
    classDef rgb fill:#FFE0E0,stroke:#333,color:#333

    subgraph ColorTypes["ColorValue 类型"]
        A["Named(0-15)\n16 色命名色"]:::named
        B["Palette256(0-255)\n256 色索引色"]:::pal
        C["RGB(r,g,b)\n24-bit 真彩色"]:::rgb
    end

    subgraph Degradation["渲染降级路径"]
        D["BuildEscapeSequence()"]:::named
    end

    A --> D
    B --> D
    C -->|"不支持真彩色时\nToPalette256()"| B
    B -->|"38;5;N"| E["终端输出"]
    A -->|"30-37/90-97"| E
    C -->|"38;2;r;g;b"| E
```

`ColorValue` 支持三种颜色类型，渲染时自动降级：

| 终端能力 | `ColorValue::RGB` 渲染方式 |
|:---------|:---------------------------|
| 支持 True Color | `ESC[38;2;r;g;b` 24-bit 直接输出 |
| 仅支持 256 色 | `ESC[38;5;N` 通过 `ToPalette256()` 降级 |
| 无颜色支持 | 同样降级到 256 色最接近匹配 |

`ToPalette256()` 使用 6×6×6 色立方体（索引 16-231）和 24 级灰度（索引 232-255）进行映射。

`ColorValue::Lerp(from, to, t)` 在两个颜色之间线性插值，将命名色和 256 色先转换为近 RGB 值，输出始终为 `kTrueColor` 类型。

#### 3.2.2 双缓冲渲染

```mermaid
flowchart TD
    Start["Present()"] --> Loop{"遍历所有 Cell"}
    Loop -->|下一个| A{"cell == prev_cell?"}
    A -->|完全相同| Skip["跳过"]
    A -->|有变化| B["定位光标 \\033[y;xH"]
    B --> C["BuildEscapeSequence()\n构建最小 ESC 序列"]
    C --> D["输出字符"]
    D --> Loop
    Skip --> Loop
    Loop -->|遍历完毕| E["输出 \\033[0m 重置"]
    E --> Swap["交换 buffer_ 和 prev_buffer_"]
    Swap --> Done["完成"]
```

`Present()` 通过比较前后两帧的 Cell（字符 + 前景色 + 背景色 + bold/dim/reverse），仅输出发生变化的单元格，极大减少了终端 I/O。

#### 3.2.3 ScreenInteractive 事件循环

```mermaid
flowchart TD
    Start["Run(render, component)"] --> Atomic["compare_exchange_strong\n(running_)"]
    Atomic -->|成功| Init["Initialize Terminal\n注册 OnResize 回调"]
    Init --> Loop{"running_?"}
    Loop -->|Yes| Post["ProcessEvents()\n处理投递事件"]
    Post --> Input{"HasInput()?"}
    Input -->|Yes| Read["ReadKey() → FromTerminalKey()"]
    Read --> Route["component→HandleEvent(event)"]
    Route --> ExitCheck{"Escape/Ctrl+C?"}
    ExitCheck -->|Yes| Stop["running_ = false"]
    ExitCheck -->|No| Render["Clear + render + Present"]
    Input -->|No| Render
    Render --> Sleep["sleep_for(16ms)"]
    Sleep --> Loop
    Loop -->|No| Shutdown["Shutdown Terminal\njoin resize_thread_"]
    Stop --> Shutdown
    Shutdown --> Done["结束"]
```

关键设计：
- `compare_exchange_strong` 保证事件循环仅进入一次
- resize 事件通过 `Post()` 投递到主线程，避免跨线程直接操作 screen buffer
- `event_queue_` 由 `event_mutex_` 保护
- 16ms 间隔对应约 60 FPS

### 3.3 Element 层

Element 是声明式 UI 的核心，每个 Element 描述界面的一个部分。

#### 3.3.1 Element 基类

```mermaid
classDiagram
    class Element {
        <<abstract>>
        +Requirement() const Size
        +Render(ctx: RenderContext) const
        +GetBox() const Box
        +SetBox(box: Box)
        #box_ : Box
    }

    class RenderContext {
        +Screen* screen
        +Box box
        +IsValid() bool
    }

    class Size {
        +int width
        +int height
        +Full()$ Size
        +FullWidth(h)$ Size
        +FullHeight(w)$ Size
    }

    Element --> RenderContext : uses
    Element --> Size : returns
```

**核心方法**：
- `Requirement()`：返回 Element 需要的最小空间。负值表示 flex（占满剩余空间）。
- `Render(ctx)`：在给定的 `RenderContext`（Screen + Box）内绘制自身。

#### 3.3.2 Element 子类一览

```mermaid
classDiagram
    Element <|-- TextElement
    Element <|-- ContainerElement
    Element <|-- WindowElement
    Element <|-- FillerElement
    Element <|-- FlexElement
    Element <|-- ScrollAreaElement
    Element <|-- SeparatorElement
    Element <|-- StyledElement
    Element <|-- GradientElement
    Element <|-- MessageBubbleElement
    Element <|-- StatusBarElement

    class TextElement {
        -string text_
        +TextElement(text: string)
    }

    class ContainerElement {
        -Direction direction_
        -vector~ElementPtr~ children_
        +ContainerElement(dir, children)
        +AddChild(child)
    }

    class WindowElement {
        -ElementPtr child_
        -string title_
    }

    class FlexElement {
        -ElementPtr child_
        +Requirement() Size::Full()
    }

    class ScrollAreaElement {
        -ElementPtr child_
        -int scroll_offset_
        -bool auto_scroll_
        +Requirement() Size::Full()
    }

    class StyledElement {
        -ElementPtr child_
        -Style style_
    }

    class GradientElement {
        -ColorValue from_, to_
        -GradientDirection direction_
        -Target target_
        -ElementPtr child_
    }

    class MessageBubbleElement {
        -Role role_
        -string content_
        -string tool_name_
        +GetPrefix() string
        +GetRoleColor() ColorValue
    }

    class StatusBarElement {
        -string left_text_
        -string right_text_
        +Requirement() Size(0, 1)
    }
```

#### 3.3.3 Flex 布局算法

`ContainerElement::Render()` 使用两遍扫描的 Flex 布局算法：

```
第一遍（计算空间）：
  total_main = 固定尺寸子元素的主轴尺寸之和
  flex_count = 尺寸为负值（flex）的子元素数量
  flex_size = max(0, (available - total_main) / flex_count)

第二遍（渲染子元素）：
  对每个子元素：
    如果主轴尺寸 < 0（flex），分配 flex_size
    否则，使用 Requirement() 报告的尺寸
    创建 Box 并递归渲染
    沿主轴方向推进位置
```

负值 `Size` 约定：`Size(-1, -1)` 表示两个方向都是 flex，`Size(-1, h)` 表示宽度 flex、高度固定。

#### 3.3.4 ScrollAreaElement 滚动机制

`ScrollAreaElement` 解决消息区域超出可见高度时的滚动问题：

1. `Requirement()` 返回 `Size::Full()`，占据剩余空间
2. `Render()` 计算子元素总高度与可见高度的差值
3. 当 `auto_scroll_` 为 true 或 `scroll_offset_ == 0` 时，渲染子元素的底部部分（最新消息可见）
4. 当手动滚动时，从底部向上偏移 `scroll_offset_` 行渲染
5. 位于可见区域之外的字符（负 y 坐标）被 `Screen::DrawChar()` 的 `IsValid()` 边界检查安全裁剪

#### 3.3.5 工厂函数

所有 Element 通过工厂函数创建，支持管道操作符 `|` 链式组合：

```cpp
// 基础创建
auto text = Text("Hello");
auto layout = VBox({text, Separator(), Filler()});

// 装饰器链式组合
auto styled = Text("Important") | Bold | FgColor(Color::kRed);
auto gradient = Text("Title") | GradientFg(Color::kRed, Color::kOrange, GradientDirection::kVertical);
```

完整工厂函数列表：

| 分类 | 工厂函数 |
|:-----|:---------|
| 文本 | `Text(string)` |
| 布局 | `VBox(children)`, `HBox(children)` |
| 窗口 | `Window(title, content)` |
| 空间 | `Filler()`, `Flex(child)`, `FlexGrow(child)`, `ScrollArea(child, offset, auto_scroll)` |
| 分隔 | `Separator()`, `SeparatorEmpty()`, `VSeparator()` |
| 样式 | `FgColor(color, child)`, `BgColor(color, child)`, `Bold(child)`, `Dim(child)`, `Inverted(child)` |
| 渐变 | `GradientBg(from, to, dir, child)`, `GradientFg(from, to, dir, child)` |
| 消息 | `MessageBubble(role, content, tool_name)`, `StatusBar(left, right)` |
| 边框 | `Border(child)`, `BorderLight/Heavy/Double(child)` |

### 3.4 Component 层

Component 是有状态、交互式的 UI 单元，通过 `Render()` 方法将自身状态转换为 Element 树。

```mermaid
classDiagram
    class Component {
        <<abstract>>
        #bool has_focus_
        #Box box_
        #weak_ptr~Component~ parent_
        #vector~ComponentPtr~ children_
        #ComponentPtr active_child_
        #EventHandler event_handler_
        +Render() const ElementPtr
        +HandleEvent(event) bool
        +IsFocusable() bool
        +HasFocus() bool
        +SetFocus(focus)
        +OnEvent(handler)
    }

    Component <|-- Container
    Component <|-- InputComponent
    Component <|-- ButtonComponent
    Component <|-- TextComponent
    Component <|-- RendererComponent
    Component <|-- CatchEventComponent
    Component <|-- MaybeComponent
    Component <|-- ConchComponent

    class Container {
        -Direction direction_
        +Vertical(children)$ ComponentPtr
        +Horizontal(children)$ ComponentPtr
    }

    class InputComponent {
        -string* content_
        -string placeholder_
        -size_t cursor_position_
        +OnChange(callback)
        +OnEnter(callback)
    }

    class ButtonComponent {
        -string label_
        -function~void()~ on_click_
    }

    class ConchComponent {
        -vector~ConchMessage~ messages_
        -int scroll_offset_
        -bool auto_scroll_
        -string input_content_
        -ConchStatus status_
        -SubmitCallback on_submit_
        +AddMessage(msg)
        +BeginStreaming(role) / AppendStream(text) / EndStream()
        +SetStatus(status)
        +ScrollToBottom() / ScrollUp() / ScrollDown()
    }
```

**事件分发三层策略**：

```mermaid
flowchart TD
    E["事件到达"] --> A{"自定义处理器\n(event_handler_)"}
    A -->|处理| Handled["返回 true"]
    A -->|未处理| B{"活跃子组件\n(active_child_)"}
    B -->|处理| Handled2["返回 true"]
    B -->|未处理| C{"遍历所有子组件\n(children_)"}
    C -->|某个子组件处理| Handled3["返回 true"]
    C -->|均未处理| NotHandled["返回 false"]
```

**Container 导航**：垂直 Container 使用上下箭头键在可聚焦子组件间切换焦点，水平 Container 使用左右箭头键。导航支持循环（到末尾后回到开头）。

### 3.5 Event 层

```mermaid
classDiagram
    class EventType {
        <<enumeration>>
        kNone
        kKey
        kCharacter
        kMouse
        kResize
        kCustom
    }

    class Key {
        <<enumeration>>
        kNone kReturn kEscape kBackspace kTab
        kUp kDown kLeft kRight
        kHome kEnd kPageUp kPageDown
        kInsert kDelete
        kF1 ... kF12
        kCtrlA ... kCtrlZ
    }

    class Event {
        -EventType type_
        -variant data
        +None()$ Event
        +Character(c)$ Event
        +Key(code)$ Event
        +Mouse(me)$ Event
        +Resize(w, h)$ Event
        +Custom(fn)$ Event
        +IsCharacter() bool
        +IsKey() bool
        +IsMouse() bool
        +IsResize() bool
        +GetCharacter() char
        +GetKeyCode() Key::Code
    }

    class EventConverter {
        +FromTerminalKey(key)$ Event
    }

    Event --> EventType
    Event --> Key
    EventConverter --> Event : creates
```

`EventConverter::FromTerminalKey()` 映射终端键字符串到 Event：
- 单字符 → `Event::Character(c)`
- `"up"/"down"/"left"/"right"` → 方向键事件
- `"f1"` ~ `"f12"` → 功能键事件
- `"ctrl+c"` → Ctrl+C 事件
- 控制字符（1-26）→ Ctrl+A ~ Ctrl+Z

---

## 4. AntConch 对话式 CLI 组件

`ConchComponent` 是 AntUI 的旗舰组件，提供类似 Claude Code 的对话式 CLI 界面。

### 4.1 界面布局

```
┌─────────────────────────────────┐  ← 标题栏 (Inverted)
│ AntConch                        │
├─────────────────────────────────┤
│                                 │
│ > 用户消息                      │  ← 消息区域 (ScrollArea)
│   助手回复                      │
│   > [工具名] 工具结果            │
│   ! 系统消息                    │
│                                 │
├─────────────────────────────────┤  ← 分隔线
│ > 输入内容█                     │  ← 输入区 (HBox)
├─────────────────────────────────┤
│ model | dir          tok | cost │  ← 状态栏 (StatusBar)
└─────────────────────────────────┘
```

### 4.2 消息角色与样式

| 角色 | 前缀 | 前景色 | 特殊样式 |
|:-----|:-----|:-------|:---------|
| `kUser` | `> ` | 青色 (6) | 前缀加粗 |
| `kAssistant` | `  ` | 白色 (7) | 前缀加粗 |
| `kTool` | `  > ` | 黄色 (3) | 前缀加粗 + Dim |
| `kSystem` | `  ! ` | 灰色 (8) | 前缀加粗 |

### 4.3 流式输出

`ConchComponent` 支持流式输出，适用于 LLM 逐字生成场景：

```mermaid
sequenceDiagram
    participant App as 应用
    participant Conch as ConchComponent

    App->>Conch: BeginStreaming(kAssistant)
    Note over Conch: 创建占位消息
    App->>Conch: AppendStream("Hello")
    Note over Conch: 更新最后一条消息内容
    App->>Conch: AppendStream(" world")
    Note over Conch: 追加到流式缓冲区
    App->>Conch: EndStream()
    Note over Conch: 流式输出完成
```

### 4.4 Builder 模式

```cpp
auto conch = Conch::Builder()
    .title("MyCLI")
    .model_name("gpt-4")
    .working_dir(".")
    .placeholder("Type a message...")
    .on_submit([](ConchComponent& c, const string& input) {
        c.AddMessage(ConchMessage::Assistant("Echo: " + input));
    })
    .build();
```

### 4.5 ConchMessage 数据模型

| 字段 | 类型 | 说明 |
|:-----|:-----|:-----|
| `role` | `ConchRole` | 消息角色（User/Assistant/Tool/System） |
| `content` | `string` | 消息文本内容 |
| `tool_name` | `string` | 工具名（仅 kTool 角色使用） |
| `timestamp` | `steady_clock::time_point` | 时间戳 |
| `raw_element` | `ElementPtr` | 自定义渲染元素（非空时跳过 MessageBubble） |

`ConchMessage::Custom(element)` 工厂方法允许注入任意 Element（如带渐变的 LOGO），渲染时直接使用 `raw_element` 而不是创建 MessageBubble。

---

## 5. 线程模型

```mermaid
sequenceDiagram
    autonumber
    participant Main as 主线程
    participant SI as ScreenInteractive
    participant RT as Resize 线程
    participant Term as Terminal

    Main->>SI: Run(render, component)
    SI->>SI: compare_exchange_strong(running_)
    SI->>Term: Initialize(true)
    SI->>Term: OnResize(callback)
    Note over SI,Term: callback 捕获 Screen::Post()

    loop 事件循环 (16ms/帧)
        SI->>SI: ProcessEvents()
        SI->>Term: HasInput()
        alt 有输入
            Term-->>SI: 键字符串
            SI->>SI: EventConverter::FromTerminalKey()
            SI->>SI: component->HandleEvent()
        end
        SI->>SI: Clear + render() + Present()
        SI->>SI: sleep_for(16ms)
    end

    RT->>Term: 检测终端大小变化
    alt 大小变化
        RT->>RT: lock(resize_mutex_)
        RT->>SI: Post(resize_callback)
        Note over RT,SI: Post() 通过 event_mutex_ 投递到 event_queue_
        RT->>RT: unlock(resize_mutex_)
    end

    Main->>SI: Exit() → running_ = false
    SI->>Term: Shutdown()
    Note over SI,Term: join() resize_thread_
```

**线程安全保证**：
- `running_` 是 `std::atomic<bool>`，防止 TOCTOU
- `resize_mutex_` 保护 `current_size_` 和 `resize_callback_`
- `event_mutex_` 保护 `event_queue_`
- resize 回调通过 `Post()` 投递到主线程，不直接操作 screen buffer

---

## 6. 构建系统

### 6.1 CMake 配置

```cmake
cmake_minimum_required(VERSION 3.25)
project(antui VERSION 1.0.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 23)

# 编译选项
# GCC/Clang: -Wall -Wextra -Wpedantic
# MSVC: /W4 /permissive-

# 构建选项
option(ANTUI_BUILD_EXAMPLES "Build examples" ON)
option(ANTUI_BUILD_TESTS "Build tests" ON)
option(ANTUI_INSTALL "Enable installation" ON)

# 依赖
# POSIX: pthread
```

### 6.2 编译器要求

| 编译器 | 最低版本 |
|:-------|:---------|
| GCC | 13+ |
| Clang | 16+ |
| MSVC | 2022 17.8+ |

### 6.3 构建命令

```bash
mkdir build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
cmake --build . --parallel
ctest  # 运行测试
```