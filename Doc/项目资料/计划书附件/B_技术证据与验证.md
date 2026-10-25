# 技术证据与验证

**对应计划书**：3.1 产品功能、3.5 产品验证与可行性、附录“技术架构图 / 案例矩阵 / 自检报告”  
**基线包**：`Q_A_Service_W3-20261024-final`  
**本地验证副本**：`Q_A_Service_W3-local`（仅 1 个前端文件修复）  
**日期**：2026-10-25

---

## 一、六个知识库与对象规模

| 知识库 | 空间 | 对象数 | 方案 | 主要职能 |
|---|---|---:|---:|---|
| 内核知识库 `KRS_Base` | `0x10000` | 97 | 1 | 内核对象、启动方案、内核级字典与登记 |
| 自举构建库 `Bootstrap_KRS` | `0x20000` | 139 | 8 | 构建 / 收尾 8 阶段：循环、初始化、分派、构建、清理、注销 |
| 常量库 `Constant_KRS` | `0x70000` | 6 | — | 常量与符号表、DLL 符号桥接 |
| 服务库 `Service_KRS` | `0x80000` | 118 | 7 | 服务引擎、文件交换协议、ping/echo/inspect/默认/停机/循环 |
| 语境库 `Context_KRS` | `0x90000` | 22 | 1 | 语境构造原语、语境继承 / 指派 |
| 工作坊库 `Workshop_KRS` | `0xA0000` | 6 | — | 对象写入、版本化提交、快照回滚、乐观并发、幂等重放 |
| **合计** | — | **388** | **17** | — |

> **口径**：上表为归档口径。内核运行时会话可能显示 390（内核 98、服务 119），多出的 2 个是运行时对象；对外统一使用 388。

## 二、方案归档与归属

- 17 个已登记脚本方案：内核库 1、自举构建库 8、服务库 7、语境库 1。
- 另有 1 个孤儿脚本 `ServiceInspectContexts`：没有库字典归属，前端标注“未登记归属”，不计入 17。
- 归档结构：双图（前图 / 后图）+ 图数据四件套 + 参数字典，每组 16 个对象；内核启动时优先从知识库档案加载，档案缺失时回退源文件编译。
- 归属判定：以库字典中实际加载的档案对象（ISID）为权威，不按目录或文件名猜测。

## 三、编辑工坊提交链（这一版的分水岭）

```text
kbase.object 读取对象
  → 编辑 .lan / .pi / 流图
  → 校验（语法 / 参数 / 结构）
  → ws.commit（baseVersion + requestId + ops）
  → version + 1，生成快照 vN-xxxxxxxx
  → ws.snapshots / ws.snapshot.restore 回滚
```

| 能力 | 机制 |
|---|---|
| 版本化 | 每个 context 一个单调版本号，`ws.version` 查询 |
| 乐观并发 | 提交必须带 `baseVersion`；陈旧版本返回 409 `conflict` |
| 幂等重放 | 同一 `requestId` 重复提交返回 `replayed`，不重复加版本 |
| 对象写入 | `login` 新建、`put` 更新、`logout` 删除 |
| 快照 | `ws.snapshots` 列出，`ws.snapshot.restore` 恢复 |
| 回滚后继续写 | 恢复快照后可继续提交，10/10 用例覆盖 |

**10 项端到端用例**：`version` · `commit` · `object` · `replay` · `conflict` · `put` · `snapshots` · `logout` · `restore` · 回滚后继续写。

## 四、验证矩阵

| 验证项 | 方法 | 结果 |
|---|---|---|
| 内核案例矩阵 | Visual Studio 2026 逐案构建并运行 | 9/9 通过（部分进入轮询主循环） |
| 标准启动端到端 | 运行 `Q_A_Start.exe` 完整启动序列 | 6 个知识库挂载；9 个方案从档案加载；自举脚本 PASS 并正常收尾 |
| 服务守护进程 | 启动 daemon 并发送协议请求 | 7 个方案从档案加载；ping / echo / inspect 全通 |
| 语境库生成 | 运行 `Context_Base.exe` 全量自检 | 全部 PASS，档案与区间重写正确 |
| 方案归属 | 对照各库已加载字典逐项核验 | 17 个已登记方案归属全部正确；孤儿脚本如实标注 |
| 前端实时观测 | 浏览器持续刷新问答流图 | 节点实时呈现，轮询机按节点绑定显示，视图状态跨刷新保持 |
| 部署包 | 打包脚本产出并双栈运行验证 | 自包含约 4.1 MB，解压即用，仓库与部署两套环境结果一致 |
| 编辑工坊提交链 | `ws.*` 端到端脚本 10 项用例 | 全部通过；快照回滚后仍可继续写入；重复请求幂等返回 |
| 浏览器五视图 | Playwright 依次切换五个视图 | 0 console error / 0 pageerror；服务库 14 个库内方案可见 |

## 五、证据索引

| 证据 | 位置 |
|---|---|
| 完整测试与验收报告 | `04_测试与验收报告.md` / `.docx` / `.pdf` |
| 接口与数据契约 | `03_接口与数据契约.md` / `.docx` / `.pdf` |
| 工作坊 10 项用例脚本 | `附件/_w3_test.js` |
| 工作区六库截图 | `附件/截图/w3_workspace_kb.png` |
| 知识库图谱截图 | `附件/截图/w3_kbase.png` |
| 解决方案源码截图 | `附件/截图/w3_solutions.png` |
| 脚本工作台截图 | `附件/截图/w3_workspace_script.png` |
| 对象详情截图 | `附件/截图/w3_workspace_obj.png` |
| 两版 19 页路演 PPT | `PPT成品/` |

## 六、复现命令

```powershell
# 1. 启动内核
cd Q_A_Service_W3-local\x64\Release
.\Service_Base.exe --daemon

# 2. 启动前端（新开窗口）
$env:SERVICE_EXCHANGE_DIR = "E:\...\Q_A_Service_W3-local\KRS\Service_Exchange"
$env:KERNEL_MODE = "service"
cd E:\...\Q_A_Service_W3-local\webapp\app
node server\server.js

# 3. 验证
curl http://localhost:3789/api/v1/status
curl "http://localhost:3789/api/v1/ws/version?context=7"
curl "http://localhost:3789/api/v1/ws/snapshots?context=7"

# 4. 工作坊 10 项用例（会写入/回滚，建议在独立副本执行）
node server\_w3_test.js
```

> `_w3_test.js` 顶部的 `SERVICE_EXCHANGE_DIR` 默认值可能是旧机器路径，执行前改成当前包的 `KRS\Service_Exchange`。

## 七、未覆盖 / 未验证

1. 多用户并发写同一 context 的极端竞争（只验证单写者 + 409 冲突）。
2. 大规模对象 / 方案加载的性能与内存占用。
3. Windows 10、非 x64 环境。
4. 快照长期保留的磁盘增长与清理策略。
5. `ws.commit` 在内核异常 / 断电时的持久化边界。

> 以上不影响“已跑通”的结论，但不应在申报材料中写成“全场景验证”。

---

*本附件数据来自 2026-10-25 本地副本实测；原包 `Q_A_Service_W3-20261024-final` 未修改。*
