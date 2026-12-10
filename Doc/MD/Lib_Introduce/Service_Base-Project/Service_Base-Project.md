# Service_Base-Project

## 归属与桥接架构

- **对应知识库**：Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS
- **动态库与转发机制**：Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）

## 映射集完备性评估

集成了前后端文件交换 TLV 协议（15 个）、知识库与运行态检视及流图压实维护（12 个）、范畴服务核心原语（CategoryProbe / CategoryBoundaryCheck / CategorySync / CategoryAudit 共 4 个）、服务路由/表单回执/算术脚本辅助/候选筛选（18 个）以及 17 个专属 `*_Debug_KRS` 子图替换模拟原语，全部驻留宿主同模块 `SvcPMapTable`，零跨模块堆释放风险。

## 导出原语清单（共 69 项）

| 映射名 | 定义域集合 | 值域集合 | 核心职责 |
| --- | --- | --- | --- |
| [`ServicePack`](./Service_Base/ServicePack.md) | `ElementOrderSet` | `ElementOrderSet` | 将类型标签（0..4）与内容元素封装为标准二元 TLV 类型包（TypedPackage） |
| [`ServiceEncode`](./Service_Base/ServiceEncode.md) | `ElementOrderSet` | `NullElementSet` | 将嵌套 TLV 类型包树序列化为紧凑二进制字节流（不含文件帧头） |
| [`ServiceDecode`](./Service_Base/ServiceDecode.md) | `ElementOrderSet` | `ElementOrderSet` | 将 TLV 二进制字节流反序列化还原为嵌套类型包树 |
| [`ServiceRequestNext`](./Service_Base/ServiceRequestNext.md) | `ElementOrderSet` | `ElementOrderSet` | 扫描服务交换目录认领序号最小的待处理请求文件（`.req`）并解码 |
| [`ServiceRespond`](./Service_Base/ServiceRespond.md) | `ElementOrderSet` | `NullElementSet` | 从请求包提取 seq 并将响应三元组原子编码写入 `responses/<seq>.rsp` |
| [`ServiceField`](./Service_Base/ServiceField.md) | `ElementOrderSet` | `NullElementSet` | 从请求类型包中按保留名（`seq`/`op`/`params`）或参数名提取对应内容元素 |
| [`ServiceFieldSeq`](./Service_Base/ServiceFieldSeq.md) | `ElementOrderSet` | `UIntSet` | 从请求类型包或表单包中直接提取 32 位请求序号（`seq`） |
| [`ServiceFieldEq`](./Service_Base/ServiceFieldEq.md) | `ElementOrderSet` | `NullElementSet` | 判定请求类型包中指定字段的字节内容是否与期望字面量完全相等 |
| [`ServiceOrderItem`](./Service_Base/ServiceOrderItem.md) | `ElementOrderSet` | `ElementOrderSet` | 按 UInt 下标从元素序列中提取子元素的深拷贝 |
| [`ServiceOrderItemKeep`](./Service_Base/ServiceOrderItemKeep.md) | `ElementOrderSet` | `ElementOrderSet` | 按 UInt 下标从元素序列中提取子元素并完整保留原序列不被消费清空 |
| [`ServiceResponseMake`](./Service_Base/ServiceResponseMake.md) | `ElementOrderSet` | `ElementOrderSet` | 将 `(ok, payloadPkg, errStream)` 组装为 `ServiceRespond` 所需的标准三槽响应序 |
| [`ServiceOr`](./Service_Base/ServiceOr.md) | `ElementOrderSet` | `NullElementSet` | 对两个或序列中的布尔条件执行逻辑或（OR）归约 |
| [`ServiceAnd`](./Service_Base/ServiceAnd.md) | `ElementOrderSet` | `NullElementSet` | 对两个布尔条件执行逻辑与（AND）组合判定 |
| [`ServiceNot`](./Service_Base/ServiceNot.md) | `ElementOrderSet` | `NullElementSet` | 对布尔元素执行逻辑非（NOT）取反 |
| [`ServiceUIntStr`](./Service_Base/ServiceUIntStr.md) | `ElementOrderSet` | `NullElementSet` | 将 32 位无符号整数（UInt）格式化为十进制 ASCII 字符串字节流（含结尾 NUL） |
| [`ServiceKBaseList`](./Service_Base/ServiceKBaseList.md) | `ElementOrderSet` | `ElementOrderSet` | 枚举内核当前已登记的全部知识库及其挂载语境状态（TagOrder 类型包） |
| [`ServiceKBaseObjects`](./Service_Base/ServiceKBaseObjects.md) | `ElementOrderSet` | `ElementOrderSet` | 枚举指定已挂载语境内的全部意向性对象超索引与 ShowStream 名称列表 |
| [`ServiceKBaseObject`](./Service_Base/ServiceKBaseObject.md) | `ElementOrderSet` | `ElementOrderSet` | 读取指定语境内单个意向性对象的完整 `<质性, 质料>` 序偶表并编码为 TLV 对象包 |
| [`KBOpFindLibrary`](./Service_Base/KBOpFindLibrary.md) | `ElementOrderSet` | `NullElementSet` | 面向脚本的知识库定位原语：按方案所属库（scope=0）或入口超索引解析已挂载语境号 |
| [`KBOpFindObject`](./Service_Base/KBOpFindObject.md) | `ElementOrderSet` | `NullElementSet` | 在指定知识库语境内按对象名称（ShowStream 或 stable-id）定位意向性对象超索引 |
| [`KBOpFetch`](./Service_Base/KBOpFetch.md) | `ElementOrderSet` | `ElementOrderSet` | 直接从已挂载语境读取指定意向性对象在给定质性超索引槽上的原始质料并摊平为五元组 |
| [`UiDataFetch`](./Service_Base/UiDataFetch.md) | `ElementOrderSet` | `ElementOrderSet` | 面向界面脚本的零反射取数原语：调用内核列表/对象查询并将结果摊平为制表符分隔（DSV）文本流 |
| [`ServiceInspectContexts`](./Service_Base/ServiceInspectContexts.md) | `ElementOrderSet` | `ElementOrderSet` | 检视总环境检索器（EES）当前挂载的全部 SubEES 语境统计表 |
| [`ServiceInspectQFlow`](./Service_Base/ServiceInspectQFlow.md) | `ElementOrderSet` | `ElementOrderSet` | 采集零轮询机当前实时问答流图（QuestionFlowMap）的节点、前后驱有向边与状态计数快照 |
| [`ServiceInspectQFlowGuarded`](./Service_Base/ServiceInspectQFlowGuarded.md) | `ElementOrderSet` | `ElementOrderSet` | 带 SEH 结构化异常防护壳的实时问答流图快照采集原语 |
| [`ServiceInspectMachine`](./Service_Base/ServiceInspectMachine.md) | `ElementOrderSet` | `ElementOrderSet` | 采集零轮询机本体运行状态（名称、角色、递归状态、轮次、在途派单数及问答流图摘要） |
| [`ServiceQuestionFlowMaintain`](./Service_Base/ServiceQuestionFlowMaintain.md) | `NullElementSet` | `ElementOrderSet` | 在单语句原子窗口内悬停后推与自举构建、压实（Defragment）问答流图以回收已完成惰性节点并恢复闸门 |
| [`ServiceRouteLoad`](./Service_Base/ServiceRouteLoad.md) | `ElementOrderSet` | `ElementOrderSet` | 从服务路由表对象（524335）装载并物化全部 `op → SLM` 内存路由表 |
| [`ServiceRouteFilter`](./Service_Base/ServiceRouteFilter.md) | `ElementOrderSet` | `NullElementSet` | 根据当前写门闩忙碌态从路由表生成本轮允许认领的 `op` 白名单流 |
| [`ServiceRouteMatch`](./Service_Base/ServiceRouteMatch.md) | `ElementOrderSet` | `NullElementSet` | 将已认领的请求包与内存路由表比对并输出待抛出的处理方案键名流 |
| [`ServiceRouteDomain`](./Service_Base/ServiceRouteDomain.md) | `ElementOrderSet` | `ElementOrderSet` | 将捕获结果（BCR）、有效路由对 `{键, SLM}×N`、Engine 与地址分配器（ACM）打包为单元素紧凑构建域并写回 BCR |
| [`ServiceGateBusy`](./Service_Base/ServiceGateBusy.md) | `ElementOrderSet` | `NullElementSet` | 查询服务层全局写操作门闩当前是否处于忙碌占用态 |
| [`ServiceGateMark`](./Service_Base/ServiceGateMark.md) | `ElementOrderSet` | `NullElementSet` | 在认领到写类服务请求时置位写操作门闩（响应写盘完成时由 ServiceRespond 自动释放） |
| [`ServiceFormSubmit`](./Service_Base/ServiceFormSubmit.md) | `ElementOrderSet` | `NullElementSet` | 向服务交换目录投递交互式表单定义并等待前端用户提交填写结果（支持多字段字典回执） |
| [`ServiceFormReceipt`](./Service_Base/ServiceFormReceipt.md) | `ElementOrderSet` | `NullElementSet` | 向前端写入只读结果回执卡片（无需用户二次输入，立即完成） |
| [`FilterApplyAllowLoad`](./Service_Base/FilterApplyAllowLoad.md) | `ElementOrderSet` | `UIntSet` | 三段式多方案捕获后的筛选执行原语：按匹配判据在 BEPD 候选字典中唯一放行匹配方案的 AllowLoad 位 |
| [`DbgCatchKeyedPending`](./Service_Base/DbgCatchKeyedPending.md) | `OrderedPairSet` | `ElementOrderSet` | 沙盒调试循环专用的挂起启发节点扫描捕获原语（以 DbgRoutes 登记键表为权威判据） |
| [`AssistKBOpCall`](./Service_Base/AssistKBOpCall.md) | `ElementOrderSet` | `ElementOrderSet` | 辅助知识库服务请求统一分发算子（处理 `assist.kb.*` 与 `kb.obj.*` 知识库运维指令） |
| [`CalcParseExpr`](./Service_Base/CalcParseExpr.md) | `ElementOrderSet` | `ElementOrderSet` | 解析四则运算表达式文本流（如 `"12 + 5"`），拆出左操作数、运算符与右操作数 |
| [`CalcPostKeyedTask`](./Service_Base/CalcPostKeyedTask.md) | `ElementOrderSet` | `BoolSet` | 按任务键名向指定引擎投递挂起启发任务节点（过渡期辅助算子，新方案应优先采用启发占位节点） |
| [`CalcPostKeyedIf`](./Service_Base/CalcPostKeyedIf.md) | `ElementOrderSet` | `BoolSet` | 带布尔条件门控的键控启发性子任务投递原语（条件为真才抛出子任务，为假跳过） |
| [`UIntFromStream`](./Service_Base/UIntFromStream.md) | `ElementOrderSet` | `UIntSet` | 将 ASCII 数字字节流解析转换为 32 位无符号整数（UInt）元素 |
| [`IntFromStream`](./Service_Base/IntFromStream.md) | `ElementOrderSet` | `NullElementSet` | 将可带正负号的 ASCII 数字字节流解析为 32 位有符号整数（Int）元素 |
| [`DoubleFromStream`](./Service_Base/DoubleFromStream.md) | `ElementOrderSet` | `NullElementSet` | 将浮点文本字节流解析为 64 位双精度浮点数（Double）元素 |
| [`CalcUIntStr`](./Service_Base/CalcUIntStr.md) | `ElementOrderSet` | `NullElementSet` | 将无符号整数（UInt）转换为计算器显示用十进制字符串字节流 |
| [`CalcIntStr`](./Service_Base/CalcIntStr.md) | `ElementOrderSet` | `NullElementSet` | 将 32 位有符号整数（Int）格式化为带符号十进制字符串字节流 |
| [`IntIsZero`](./Service_Base/IntIsZero.md) | `ElementOrderSet` | `BoolSet` | 判定 32 位整数（Int/UInt）元素的值是否为 0 |
| [`CalcWaitItem`](./Service_Base/CalcWaitItem.md) | `ElementOrderSet` | `NullElementSet` | 轮询等待计算语境中指定共享项就绪并取出其当前值 |
| [`CategoryProbe`](./Service_Base/CategoryProbe.md) | `ElementOrderSet` | `ElementOrderSet` | 实时内省目标知识库的挂载语境、意向性对象规模、已归档方案数与自身范畴（CategoryInfo）存在状态 |
| [`CategoryBoundaryCheck`](./Service_Base/CategoryBoundaryCheck.md) | `ElementOrderSet` | `ElementOrderSet` | 依据目标知识库及其受依赖库的 CategoryInfo 与 ConnInfo，裁决请求符号属于范畴内受理、越界委派或越界拒绝 |
| [`CategorySync`](./Service_Base/CategorySync.md) | `ElementOrderSet` | `ElementOrderSet` | 在目标知识库中幂等创建或更新权威「自身范畴认识（CategoryInfo / 范畴信息）」意向性对象 |
| [`CategoryAudit`](./Service_Base/CategoryAudit.md) | `ElementOrderSet` | `ElementOrderSet` | 审计目标知识库的 CategoryInfo 自身范畴对象完备性、服务契约合法性及委派目标一致性 |
| [`CalcDebugSim`](./Service_Base/CalcDebugSim.md) | `ElementOrderSet` | `NullElementSet` | `Calc_Debug_KRS` 提供的专属子图替换调试模拟原语（面向 Calc_KRS / Calc_Service_KRS 的父子任务拆分验证） |
| [`MathDebugSim`](./Service_Base/MathDebugSim.md) | `ElementOrderSet` | `NullElementSet` | `Math_Debug_KRS` 提供的专属子图替换调试模拟原语（面向 Math_KRS / MathInit_KRS 的父子任务拆分验证） |
| [`LogicDebugSim`](./Service_Base/LogicDebugSim.md) | `ElementOrderSet` | `NullElementSet` | `LogicSyllogism_Debug_KRS` 提供的专属子图替换调试模拟原语（面向 Logic_Syllogism_KRS / Logic_Term..Deduction_KRS 的父子任务拆分验证） |
| [`ParadigmDebugSim`](./Service_Base/ParadigmDebugSim.md) | `ElementOrderSet` | `NullElementSet` | `Paradigm_Debug_KRS` 提供的专属子图替换调试模拟原语（面向 Paradigm_Core..View_KRS / CaseFixture_KRS 的父子任务拆分验证） |
| [`SubAgentDebugSim`](./Service_Base/SubAgentDebugSim.md) | `ElementOrderSet` | `NullElementSet` | `SubAgent_Debug_KRS` 提供的专属子图替换调试模拟原语（面向 SubAgent_KRS 的父子任务拆分验证） |
| [`ImGuiDebugSim`](./Service_Base/ImGuiDebugSim.md) | `ElementOrderSet` | `NullElementSet` | `ImGui_Debug_KRS` 提供的专属子图替换调试模拟原语（面向 ImGuiCore_KRS / ImGuiWidget_KRS / ImGuiTheme_KRS 的父子任务拆分验证） |
| [`MonitorDebugSim`](./Service_Base/MonitorDebugSim.md) | `ElementOrderSet` | `NullElementSet` | `Monitor_Debug_KRS` 提供的专属子图替换调试模拟原语（面向 Monitor_KRS 的父子任务拆分验证） |
| [`UiFrameDebugSim`](./Service_Base/UiFrameDebugSim.md) | `ElementOrderSet` | `NullElementSet` | `UiFrame_Debug_KRS` 提供的专属子图替换调试模拟原语（面向 UiFrame_KRS / UiRender_KRS 的父子任务拆分验证） |
| [`ContextDebugSim`](./Service_Base/ContextDebugSim.md) | `ElementOrderSet` | `NullElementSet` | `Context_Debug_KRS` 提供的专属子图替换调试模拟原语（面向 Context_KRS 的父子任务拆分验证） |
| [`FilterDebugSim`](./Service_Base/FilterDebugSim.md) | `ElementOrderSet` | `NullElementSet` | `Filter_Debug_KRS` 提供的专属子图替换调试模拟原语（面向 Filter_KRS 的父子任务拆分验证） |
| [`AssistDebugSim`](./Service_Base/AssistDebugSim.md) | `ElementOrderSet` | `NullElementSet` | `Assist_Debug_KRS` 提供的专属子图替换调试模拟原语（面向 Assist_KRS 的父子任务拆分验证） |
| [`WorkshopDebugSim`](./Service_Base/WorkshopDebugSim.md) | `ElementOrderSet` | `NullElementSet` | `Workshop_Debug_KRS` 提供的专属子图替换调试模拟原语（面向 Workshop_KRS 的父子任务拆分验证） |
| [`ServiceDebugSim`](./Service_Base/ServiceDebugSim.md) | `ElementOrderSet` | `NullElementSet` | `Service_Debug_KRS` 提供的专属子图替换调试模拟原语（面向 Service_KRS 的父子任务拆分验证） |
| [`ZeroPollingDebugSim`](./Service_Base/ZeroPollingDebugSim.md) | `ElementOrderSet` | `NullElementSet` | `ZeroPolling_Debug_KRS` 提供的专属子图替换调试模拟原语（面向 ZeroPollingRun_KRS 的父子任务拆分验证） |
| [`QfmDebugSim`](./Service_Base/QfmDebugSim.md) | `ElementOrderSet` | `NullElementSet` | `QuestionFlowMaintain_Debug_KRS` 提供的专属子图替换调试模拟原语（面向 QuestionFlowMaintain_KRS 的父子任务拆分验证） |
| [`ConstantDebugSim`](./Service_Base/ConstantDebugSim.md) | `ElementOrderSet` | `NullElementSet` | `Constant_Debug_KRS` 提供的专属子图替换调试模拟原语（面向 Constant_KRS 的父子任务拆分验证） |
| [`CategoryDebugSim`](./Service_Base/CategoryDebugSim.md) | `ElementOrderSet` | `NullElementSet` | `CategoryService_Debug_KRS` 提供的专属子图替换调试模拟原语（面向 CategoryService_KRS 的父子任务拆分验证） |
