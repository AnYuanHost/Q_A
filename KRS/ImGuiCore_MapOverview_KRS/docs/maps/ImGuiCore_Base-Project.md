# ImGuiCore_Base-Project

## 归属与桥接架构

- **对应知识库**：ImGuiCore_KRS（ImGui 核心知识库，私域偏移 0x350000，入口 66176）
- **动态库与转发机制**：ImGuiCore_Base.dll（全部 54 个原语均经 SvcUmsFwdTable 同模块转发，零跨模块堆释放风险）

## 映射集完备性评估

覆盖即时模式 GUI 的完整正交基：上下文与帧状态机（Init / Destroy / IsValid / NewFrame / Render / FrameStats）、窗口与复合布局（Begin / End / SetNextSize / BeginChild / EndChild / BeginTabBar..EndTabItem / Table..TableNextCol / Splitter / Tree / TreePop / SameLine / Indent / Separator / Dummy）、文本与交互控件（Text / TextFmt / TextColored / TextSized / TextWrapped / SeparatorText / Button / Selectable / Checkbox / SliderInt / SliderFloat / InputText / InputTextMultiline）、样式与坐标反查（SetStyleColor / SetStyleVar / ItemRect）、矢量画布（DrawLayer / CanvasInput / DrawLine / DrawCircle / DrawTriangle / DrawText）以及无窗口自动化回归必需的输入注入原语（InjectMouse / InjectClick / InjectRelease / InjectChar / InjectWheel）共 54 个原语。严格校验创建线程 ID 与 INIT↔FRAME 帧序状态机（违例置错误码 1..4 并安全返回 false，绝不崩溃）。

## 导出原语清单（共 54 项）

| 映射名 | 定义域集合 | 值域集合 | 核心职责 |
| --- | --- | --- | --- |
| [`ImGuiCoreVersion`](./ImGuiCore_Base/ImGuiCoreVersion.md) | `NullElementSet` | `NullElementSet` | 返回 ImGui 核心库版本标识流 `"imgui-core/0.2"` |
| [`ImGuiInit`](./ImGuiCore_Base/ImGuiInit.md) | `ElementOrderSet` | `NullElementSet` | 创建 headless ImGuiContext 上下文并绑定创建线程与显示尺寸 |
| [`ImGuiDestroy`](./ImGuiCore_Base/ImGuiDestroy.md) | `ElementOrderSet` | `NullElementSet` | 销毁指定句柄的 ImGuiContext 并从上下文表摘除 |
| [`ImGuiIsValid`](./ImGuiCore_Base/ImGuiIsValid.md) | `ElementOrderSet` | `NullElementSet` | 检查 ImGui 上下文句柄是否存活有效（不校验线程 ID） |
| [`ImGuiNewFrame`](./ImGuiCore_Base/ImGuiNewFrame.md) | `ElementOrderSet` | `NullElementSet` | 开启新绘制帧（前置：已 Init 且当前不在未闭合帧内） |
| [`ImGuiRender`](./ImGuiCore_Base/ImGuiRender.md) | `ElementOrderSet` | `NullElementSet` | 结束当前绘制帧并生成 DrawData 绘制列表（前置：FRAME 态） |
| [`ImGuiBegin`](./ImGuiCore_Base/ImGuiBegin.md) | `ElementOrderSet` | `NullElementSet` | 在当前帧开启具名窗口容器（须与 ImGuiEnd 成对调用） |
| [`ImGuiEnd`](./ImGuiCore_Base/ImGuiEnd.md) | `ElementOrderSet` | `NullElementSet` | 闭合当前窗口容器（与 ImGuiBegin 配对） |
| [`ImGuiSetNextSize`](./ImGuiCore_Base/ImGuiSetNextSize.md) | `ElementOrderSet` | `NullElementSet` | 预设下一个窗口或子区域的初始像素宽高 |
| [`ImGuiText`](./ImGuiCore_Base/ImGuiText.md) | `ElementOrderSet` | `NullElementSet` | 在当前窗口内输出纯文本行（不做格式化占位解析，防格式串漏洞） |
| [`ImGuiTextFmt`](./ImGuiCore_Base/ImGuiTextFmt.md) | `ElementOrderSet` | `NullElementSet` | 按受控格式模板输出带单个浮点/数值参数的格式化文本 |
| [`ImGuiTextColored`](./ImGuiCore_Base/ImGuiTextColored.md) | `ElementOrderSet` | `BoolSet` | 以指定 32 位 RGBA/ARGB 颜色输出着色文本行 |
| [`ImGuiTextSized`](./ImGuiCore_Base/ImGuiTextSized.md) | `ElementOrderSet` | `BoolSet` | 按指定字号缩放比例渲染标题或强调文本 |
| [`ImGuiTextWrapped`](./ImGuiCore_Base/ImGuiTextWrapped.md) | `ElementOrderSet` | `BoolSet` | 按当前容器可用宽度自动折行渲染长段落文本 |
| [`ImGuiSeparatorText`](./ImGuiCore_Base/ImGuiSeparatorText.md) | `ElementOrderSet` | `BoolSet` | 渲染带内嵌小标题文本的水平分组分隔线 |
| [`ImGuiButton`](./ImGuiCore_Base/ImGuiButton.md) | `ElementOrderSet` | `NullElementSet` | 渲染可点击按钮并返回本帧是否被点击命中 |
| [`ImGuiSelectable`](./ImGuiCore_Base/ImGuiSelectable.md) | `ElementOrderSet` | `BoolSet` | 渲染列表/菜单可选择行并返回本帧选中状态 |
| [`ImGuiDummy`](./ImGuiCore_Base/ImGuiDummy.md) | `ElementOrderSet` | `BoolSet` | 在布局流中插入指定宽高的空白占位块 |
| [`ImGuiInputText`](./ImGuiCore_Base/ImGuiInputText.md) | `ElementOrderSet` | `NullElementSet` | 渲染单行文本输入框并返回编辑/提交后的字符串流 |
| [`ImGuiInputTextMultiline`](./ImGuiCore_Base/ImGuiInputTextMultiline.md) | `ElementOrderSet` | `ElementOrderSet` | 渲染多行文本编辑区并返回当前内容与变更标志 |
| [`ImGuiCheckbox`](./ImGuiCore_Base/ImGuiCheckbox.md) | `ElementOrderSet` | `NullElementSet` | 渲染布尔复选框并返回交互后的最新布尔值 |
| [`ImGuiSliderInt`](./ImGuiCore_Base/ImGuiSliderInt.md) | `ElementOrderSet` | `NullElementSet` | 渲染有符号整数滑块控件并返回最新整数值 |
| [`ImGuiSliderFloat`](./ImGuiCore_Base/ImGuiSliderFloat.md) | `ElementOrderSet` | `NullElementSet` | 渲染双精度浮点滑块控件并返回最新浮点值 |
| [`ImGuiSeparator`](./ImGuiCore_Base/ImGuiSeparator.md) | `ElementOrderSet` | `NullElementSet` | 在当前布局容器中插入水平分隔线 |
| [`ImGuiSameLine`](./ImGuiCore_Base/ImGuiSameLine.md) | `ElementOrderSet` | `NullElementSet` | 指示下一个控件与上一控件排在同一水平行 |
| [`ImGuiIndent`](./ImGuiCore_Base/ImGuiIndent.md) | `ElementOrderSet` | `NullElementSet` | 调整后续控件的水平缩进偏移（正数右缩进，负数反缩进） |
| [`ImGuiTree`](./ImGuiCore_Base/ImGuiTree.md) | `ElementOrderSet` | `NullElementSet` | 创建可折叠树节点（返回 true 时须在子树绘制结束后调用 ImGuiTreePop） |
| [`ImGuiTreePop`](./ImGuiCore_Base/ImGuiTreePop.md) | `ElementOrderSet` | `NullElementSet` | 闭合已展开的树节点作用域（与 ImGuiTree 配对） |
| [`ImGuiTable`](./ImGuiCore_Base/ImGuiTable.md) | `ElementOrderSet` | `BoolSet` | 开启多列结构化表格容器（返回 true 时须配对调用 ImGuiEndTable） |
| [`ImGuiEndTable`](./ImGuiCore_Base/ImGuiEndTable.md) | `ElementOrderSet` | `BoolSet` | 闭合当前表格容器（与 ImGuiTable 配对） |
| [`ImGuiTableNextRow`](./ImGuiCore_Base/ImGuiTableNextRow.md) | `ElementOrderSet` | `BoolSet` | 在当前打开的表格中推进到下一数据行 |
| [`ImGuiTableNextCol`](./ImGuiCore_Base/ImGuiTableNextCol.md) | `ElementOrderSet` | `BoolSet` | 在当前表格行中推进到下一单元格列 |
| [`ImGuiBeginTabBar`](./ImGuiCore_Base/ImGuiBeginTabBar.md) | `ElementOrderSet` | `BoolSet` | 开启标签页栏容器（返回 true 时须配对 ImGuiEndTabBar） |
| [`ImGuiEndTabBar`](./ImGuiCore_Base/ImGuiEndTabBar.md) | `ElementOrderSet` | `BoolSet` | 闭合当前标签页栏容器 |
| [`ImGuiBeginTabItem`](./ImGuiCore_Base/ImGuiBeginTabItem.md) | `ElementOrderSet` | `BoolSet` | 声明单个标签页项（激活选中返回 true，且须配对 ImGuiEndTabItem） |
| [`ImGuiEndTabItem`](./ImGuiCore_Base/ImGuiEndTabItem.md) | `ElementOrderSet` | `BoolSet` | 闭合当前选中的标签页内容作用域 |
| [`ImGuiSplitter`](./ImGuiCore_Base/ImGuiSplitter.md) | `ElementOrderSet` | `UIntSet` | 渲染可拖拽水平/垂直分割条并返回调整后的首区像素尺寸 |
| [`ImGuiBeginChild`](./ImGuiCore_Base/ImGuiBeginChild.md) | `ElementOrderSet` | `BoolSet` | 开启带独立滚动与裁剪区的子面板容器（须无条件配对 ImGuiEndChild） |
| [`ImGuiEndChild`](./ImGuiCore_Base/ImGuiEndChild.md) | `ElementOrderSet` | `BoolSet` | 闭合当前子面板容器（与 ImGuiBeginChild 配对） |
| [`ImGuiSetStyleColor`](./ImGuiCore_Base/ImGuiSetStyleColor.md) | `ElementOrderSet` | `BoolSet` | 修改当前上下文指定 ImGuiCol 颜色槽的 RGBA/ARGB 配色 |
| [`ImGuiSetStyleVar`](./ImGuiCore_Base/ImGuiSetStyleVar.md) | `ElementOrderSet` | `BoolSet` | 修改当前上下文指定 ImGuiStyleVar 样式变量的数值（圆角/内边距/透明度等） |
| [`ImGuiItemRect`](./ImGuiCore_Base/ImGuiItemRect.md) | `ElementOrderSet` | `ElementOrderSet` | 读取当前帧上一个刚绘制完的控件在屏幕空间中的最小/最大矩形坐标 |
| [`ImGuiFrameStats`](./ImGuiCore_Base/ImGuiFrameStats.md) | `ElementOrderSet` | `NullElementSet` | 读取上一已完成帧的绘制统计（帧号、顶点数、索引数、CmdList 数） |
| [`ImGuiDrawLayer`](./ImGuiCore_Base/ImGuiDrawLayer.md) | `ElementOrderSet` | `BoolSet` | 切换后续矢量绘制指令的目标图层（窗口前景/背景/画布层） |
| [`ImGuiCanvasInput`](./ImGuiCore_Base/ImGuiCanvasInput.md) | `ElementOrderSet` | `ElementOrderSet` | 开辟指定宽高的交互画布区并捕获鼠标悬停、拖拽与滚轮状态 |
| [`ImGuiDrawLine`](./ImGuiCore_Base/ImGuiDrawLine.md) | `ElementOrderSet` | `BoolSet` | 在当前窗口/画布 DrawList 上绘制抗锯齿矢量线段 |
| [`ImGuiDrawCircle`](./ImGuiCore_Base/ImGuiDrawCircle.md) | `ElementOrderSet` | `BoolSet` | 在当前 DrawList 上绘制空心或实心矢量圆 |
| [`ImGuiDrawTriangle`](./ImGuiCore_Base/ImGuiDrawTriangle.md) | `ElementOrderSet` | `BoolSet` | 在当前 DrawList 上绘制空心或实心矢量三角形（流图箭头绘制基元） |
| [`ImGuiDrawText`](./ImGuiCore_Base/ImGuiDrawText.md) | `ElementOrderSet` | `BoolSet` | 在当前 DrawList 的任意像素坐标处直接绘制矢量文本标注 |
| [`ImGuiInjectMouse`](./ImGuiCore_Base/ImGuiInjectMouse.md) | `ElementOrderSet` | `NullElementSet` | 向 headless 上下文输入队列注入鼠标移动与按键按下/抬起状态 |
| [`ImGuiInjectClick`](./ImGuiCore_Base/ImGuiInjectClick.md) | `ElementOrderSet` | `NullElementSet` | 在帧前向输入队列注入指定坐标的鼠标左键按下事件（配合下一帧 ImGuiInjectRelease 构成完整点击） |
| [`ImGuiInjectRelease`](./ImGuiCore_Base/ImGuiInjectRelease.md) | `ElementOrderSet` | `NullElementSet` | 在帧前向输入队列注入鼠标左键释放事件以触发按钮/可选项命中判定 |
| [`ImGuiInjectChar`](./ImGuiCore_Base/ImGuiInjectChar.md) | `ElementOrderSet` | `NullElementSet` | 向 headless 上下文输入队列注入单个 Unicode 字符输入事件（驱动 InputText 测试） |
| [`ImGuiInjectWheel`](./ImGuiCore_Base/ImGuiInjectWheel.md) | `ElementOrderSet` | `NullElementSet` | 向 headless 上下文输入队列注入水平/垂直滚轮增量事件（驱动滚动与画布缩放测试） |
