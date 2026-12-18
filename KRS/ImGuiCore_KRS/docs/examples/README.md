# ImGui 知识库示例脚本

> 期七十七（四期）交付　2026-11-17

## 定位

按设计方案的三层职责：

| 层 | 职责 |
| --- | --- |
| **知识库**（`ImGuiCore_Base` / `ImGuiWidget_Base` / `ImGuiTheme_Base`） | **只提供能力**：imgui 原语 Map、控件指令编解码、主题数据编码 |
| **解决方案**（本目录的 `.lan` / `.pi`） | **提供调用逻辑**：何时 Init、每帧调哪些控件、何时 Destroy |
| **daemon / 调试 exe** | 仅作调试载体，可替换 |

所以这些脚本才是「谁来决定画什么」的地方 —— C++ 里没有硬编码任何界面。

## 脚本清单

| 文件 | 演示功能 | 节点数 | 用到的原语 |
| --- | --- | --- | --- |
| `CounterWindow.lan/.pi` | 计数器窗口：文本 + 按钮 | 8 | Init / NewFrame / Begin / Text / Button / End / Render / Destroy |
| `FormInput.lan/.pi` | 表单输入：输入框 + 提交 + 回显 | 9 | + InputText |
| `ListPanel.lan/.pi` | 列表面板：分隔线 + 多个可选按钮 | 12 | + Separator |
| `LayoutDemo.lan/.pi` | 布局演示：SetNextSize / SameLine / Indent / Tree | 16 | + SetNextSize / SameLine / Indent / Tree / TreePop |

## 调用编排（以 CounterWindow 为例）

```
Init(640, 400, Title) → WinHandle
  ↓
[每帧]
  NewFrame(WinHandle)
  Begin(WinHandle, Title) → WinVisible
  Text(WinHandle, CounterLabel) → TextA
  Button(WinHandle, "AddOne", 80, 24) → Clicked     ← 返回值决定是否 Counter+1
  End(WinHandle)
  Render(WinHandle)                                  ← 真窗口下这里会 Present
  ↓
Destroy(WinHandle)
```

**关键约定**：

1. **帧循环在脚本里**，知识库不做任何「自动重绘」。脚本必须完整走
   `NewFrame → … → Render` 一轮。
2. **`Render` 内部负责 Present**（真窗口模式下），脚本不需要额外调用。
3. **状态存脚本变量**（计数器值、输入内容、选中项），**不存知识库对象**。
   理由：知识库是能力提供者、不承担业务状态；脚本变量随执行链天然存活。
   只有跨会话需持久的数据（如窗口几何偏好）才落知识库对象。
4. **imgui 1.93 行为**：每个窗口**首帧不出绘制数据**（顶点数 0），第 2 帧起正常。
   所以断言「应有顶点」时必须让窗口跑到第 2 帧。

## 语法校验

`.lan` 结构：两个 `{...}` 块。

- 第 1 块：图1 前置问答流（映射名 / 输入槽 / 输出槽 / 状态）
- 第 2 块：图2 后置问答流，每个节点 4 行：
  ```
  <映射名>
  ( <参数…> )
  <输出槽>
  <状态：Tractable / Pending / Untractable / TraUntractable>
  ```

`.pi` 结构：每行声明一个变量
```
<变量名> <类型> <值或符号> <数量> Common
```

**四期已校验**（`node` 脚本，全部通过）：

- 四个 `.lan` 均为 2 块、节点行数被 4 整除（8/9/12/16 个节点）、状态名合法
- 四个 `.pi` 声明的变量**全部**被对应 `.lan` 引用，且无重复声明

## 与知识库的对应关系

| 脚本里的映射名 | 实现所在库 | 偏移段 |
| --- | --- | --- |
| `ImGuiInit` `ImGuiNewFrame` `ImGuiBegin` `ImGuiText` `ImGuiButton` `ImGuiInputText` `ImGuiEnd` `ImGuiRender` `ImGuiDestroy` `ImGuiSeparator` `ImGuiSameLine` `ImGuiIndent` `ImGuiTree` `ImGuiTreePop` `ImGuiSetNextSize` | `ImGuiCore_Base` | `0x350000`（登记 66176） |
| `WidgetEncodeCmd` `WidgetDecodeCmd` | `ImGuiWidget_Base` | `0x360000`（登记 66181） |
| `ThemeBuildPreset` `ThemeLookupColor` | `ImGuiTheme_Base` | `0x370000`（登记 66186） |

## 当前限制（四期如实记录）

1. **脚本尚不能真正跑起来**。这些 `.lan` 是**结构合法的示例**，但要让内核解释执行，
   还缺两步：
   - 三个库的 Map 尚未通过 `CoreKRSBridgeKRSMaps` 接入内核符号表（需内核登记链
     与 DLL 装载路径完整跑通）；
   - 脚本引用了一组变量（`ImGuiEngine` / `WinHandle` / `Title` 等），需要在
     宿主侧播种（参考服务库的 `Common` 字面量播种机制）。
2. **帧循环次数由谁控制未定**。真实运行需要宿主提供「下一帧」的驱动
   （类似服务库的 `sandbox.step`）。四期只交付了脚本结构与知识库能力。
3. **真窗口后端已验证可用**（`ImGuiCore_Base.exe --smoke N` 实测 20/20 帧），
   但从脚本编排到真窗口呈现这一段链路尚未接通。

## 下一步（五期建议）

1. 让三个库的 Map 真正进入内核符号表（`CoreKRSBridgeKRSMaps` 端到端验证）。
2. 提供脚本侧帧驱动（宿主循环 or 新增 `ImGuiStep` 原语）。
3. 用一个最小脚本（CounterWindow）打通「脚本 → 知识库 → 真窗口」全链路，
   作为五期的验收标准。