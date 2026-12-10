# Monitor_Base-Project

## 归属与桥接架构

- **对应知识库**：Monitor_KRS（监控知识库，私域偏移 0x3B0000，入口 66194）
- **动态库与转发机制**：Monitor_Base.dll（全部 11 个原语均经 SvcUmsFwdTable 同模块转发，消除旧 SvcPMapUmsExtras 裸指针跨堆风险）

## 映射集完备性评估

将「宿主指标采集提供者（AttachProvider）」与「可脚本编排的规则判定逻辑（SetPlan / GetPlan / SetSelect / GetSelect / Sample / Evaluate / Report / Status / Reset）」彻底解耦：DLL 侧不自行起后台线程（节拍器归宿主或 `.lan` 方案），既消除 DLL 卸载线程悬空风险，又覆盖采集→筛选→阈值判定→增量告警拉取→复位的全闭环。

## 导出原语清单（共 11 项）

| 映射名 | 定义域集合 | 值域集合 | 核心职责 |
| --- | --- | --- | --- |
| [`MonitorVersion`](./Monitor_Base/MonitorVersion.md) | `NullElementSet` | `NullElementSet` | 返回监控知识库插件版本标识流 |
| [`MonitorAttachProvider`](./Monitor_Base/MonitorAttachProvider.md) | `ElementOrderSet` | `BoolSet` | 向监控库挂接宿主 `MonitorProvider` 跨模块指标查询回调表指针 |
| [`MonitorSetPlan`](./Monitor_Base/MonitorSetPlan.md) | `ElementOrderSet` | `UIntSet` | 配置或替换监控阈值判定规则计划表 |
| [`MonitorGetPlan`](./Monitor_Base/MonitorGetPlan.md) | `NullElementSet` | `ElementOrderSet` | 回读当前生效的监控规则计划表快照 |
| [`MonitorSetSelect`](./Monitor_Base/MonitorSetSelect.md) | `ElementOrderSet` | `BoolSet` | 设置监控变量白名单与量纲掩码筛选器（v2 按需采集） |
| [`MonitorGetSelect`](./Monitor_Base/MonitorGetSelect.md) | `NullElementSet` | `ElementOrderSet` | 回读当前设置的监控变量筛选器配置 |
| [`MonitorSample`](./Monitor_Base/MonitorSample.md) | `NullElementSet` | `ElementOrderSet` | 经已挂接的 Provider 即时采集一帧受监控指标样本（不触发告警入队） |
| [`MonitorEvaluate`](./Monitor_Base/MonitorEvaluate.md) | `NullElementSet` | `UIntSet` | 执行单步监控闭环：采集一帧指标 + 按生效规则逐条判定 + 将违例追加至告警队列 |
| [`MonitorReport`](./Monitor_Base/MonitorReport.md) | `ElementOrderSet` | `ElementOrderSet` | 按告警序号游标增量拉取已触发的告警记录序列 |
| [`MonitorStatus`](./Monitor_Base/MonitorStatus.md) | `NullElementSet` | `ElementOrderSet` | 读取监控子系统整体状态摘要（Provider 挂接态、规则数、累计采样轮次与累计告警数） |
| [`MonitorReset`](./Monitor_Base/MonitorReset.md) | `NullElementSet` | `BoolSet` | 清空监控库内已配置的规则表、筛选器与历史告警队列（保留 Provider 挂接） |
