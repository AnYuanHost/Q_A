# 沙盒插件（`sandbox`）

***

`sandbox` 插件在 `app/data/sandbox/<id>/` 下构造与主运行树同构的**进程级隔离副本**（独立 `Service_Base.exe --daemon --sandbox` 与独立 `KRS/Service_Exchange`），承载系统调试（`id='dbg'`）、脚本语言调试（`id='script'`）、试提交（`applyDraft`）与声明式回归断言（`dbgCase`），任何实验或异常均不污染主守护进程。

***

## 统一八段式沙盒调试链路

与 `SandboxDebug_KRS`（`entry=66206`）及 16 个专属领域调试知识库 `<Domain>_Debug_KRS`（`entry=66207..66222`）严格对齐：

1. **自检（`inspect` / `sandbox.status`）**：核验沙盒守护进程存活与 PID 换代状态。
2. **布防（`inspireStart` / `sandbox.inspire.start`）**：部署 `DbgInspireLoop` 启发循环（默认 `attach=0` 按需路由极速重臂，约 50ms；`attach=1` 挂载全量档案解法字典）。
3. **子图替换布桩（`stubs`）**：将父方案后置图中的 `Untractable` 启发性子任务键预绑定到对应 `<Domain>_Debug_KRS` 下的 `<Child>_DbgReplace` 模拟替换方案，并按需配置 `*DebugSim` 返回值（`out` / `isBool`）与伴随槽副作用（`set`）。
4. **登记路由（`taskRegister` / `refs`）**：物化被测父方案与未打桩的真实子方案引用链（深度 ≤ 6）至 `DbgRoutes`。
5. **按名绑参投递（`taskPost` / `loadTask`）**：将具名参数 `{ParamName: UInt|Bool}` 注入共享语境槽并投递 `Pending` 父任务（支持 `allowAny=true` 检验任意父方案拆分过程）。
6. **逐轮泵进（`step` / `sandbox.step`）**：驱动零轮询机执行四相位，父方案启发性子节点经原生捕获-筛选-构建-`SolutionReplace` 替换为子图并自然收敛。
7. **观测与闭环断言（`vars` + `qflow` + `simTrace` + `dbgCase`）**：实时回传链式流图 `qflow.chains`、变量快照（含释放前最后有效值）、模拟原语命中轨迹 `simTrace`（`domainLib / taskKey / calls / lastOut`）与输出槽断言报告。
8. **收场（`exit` / `sandbox.exit`）**：拆解驻留引擎、注销临时语境项、清空模拟配置与消费位图。

***

## 贡献命令（`contributes.commands`）

| 命令 ID | 底层协议 / 行为 | 说明 |
|---|---|---|
| `create` / `start` / `stop` / `reset` / `destroy` | 异步增量布局复制 + 进程管理 | 创建、启动（自动同步最新 exe 与 `KRS_Solution` / `*_Debug_KRS/solutions` 脚本）、停止、重置或销毁沙盒 |
| `debugCatalog` | 纯 Node 静态分析与目录索引 | 返回 16 个专属调试库、61 条拆分检验案例、81+ 个 `*_DbgReplace` 替换桩，并解析指定方案或草稿 `.lan/.pi` 的图 1 参数与图 2 启发性子任务（含 `*Source` 自动穿透目标真方案） |
| `loadTask` | `sandbox.loadTask` | 写入草稿 `.lan/.pi`、重臂、注册 `stubs` 与 `refs`、按名绑参投递并返回扁平首帧快照 |
| `inspireStart` | `sandbox.inspire.start` | 重臂启发循环并清空旧路由 |
| `entryList` / `taskList` | `sandbox.entry.list` / `sandbox.task.list` | 查询工作坊顶层启发入口字典与已装载任务清单 |
| `taskRegister` / `taskPost` | `sandbox.task.register` / `sandbox.task.post` | 注册任务路由；按具名 `args` 与 `stubs` 原子投递父任务 |
| `step` / `vars` / `exit` | `sandbox.step` / `sandbox.vars` / `sandbox.exit` | 单步推进（含实时 `simTrace`）、变量转储、退出清理 |
| `dbgCase` | `sandbox.dbg.case` | 一键执行「布防→布桩→登记→绑参→投递→泵进→输出槽与桩命中断言→收场」闭环 |
| `applyDraft` / `run` / `load` / `inspect` / `log` | `ws.commit` / `sandbox.run` / `sandbox.load` / `sandbox.status` | 工作区试提交、轨迹运行、沙盒状态与合并日志尾部查询 |

***

## 三方一致性审计

所有内核沙盒协议调用均受 `tools/sandbox_debug_audit.py` 闸门保护，确保 `ServiceDaemon.cpp` 实现、`SandboxDebug_KRS` 意向性对象声明与 `plugins/sandbox/main.js` 调用集合 **13 条 `sandbox.*` op 精确相等**。
