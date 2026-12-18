# 版本打包规则

## 强制触发规则（每次改动后必打包）
- **任何功能、C++ 内核、知识库（KRS）、解决方案脚本或 Web 前后端改动完成后，在交付给用户前必须立即执行一次小版本打包**，以便用户直接在 `dist/` 下的最新版本包中查看与体验最新效果。
- 打包前先检查 `dist/` 中当前最大的 `Q_A_Service_W<x.y>` 版本号，递增次序号（如 `W6.41` -> `W6.42`）并执行：
  `powershell -ExecutionPolicy Bypass -File tools\package-service.ps1 -Ver W<x.y>`

## 小版本（默认）
- 日常每次调整后的打包均属小版本
- 命令：`powershell -ExecutionPolicy Bypass -File tools\package-service.ps1 -Ver W<x.y>`
- 输出：`dist/Q_A_Service_W<x.y>/` + `.zip`
- 保留策略：dist/ 下 `Q_A_Service_W*` 目录与 zip **自动仅保留最新 3 个**（脚本末尾自动 prune）

## 大版本（显式核验）
- **仅当用户明确要求且核验通过后**才能打大版本
- 命令：`package-service.ps1 -PkgName Q_A_Service_W<x.0> -Major -Confirm`
- 输出：`dist/history/`（历史版本记录文件夹，不参与小版本清理）
- `-Major` 不带 `-Confirm` 会拒绝执行

## 全景展示特殊打包（`dist/Show`）
- 用途：在 `dist/Show` 文件夹下打包展示 `Q_A` 主仓与 `Q_A_KRS` 远端动态知识库仓的全部产物（全量 17 个 Release EXE、15 个 Debug DLL、140 个预本地化知识库、完整 `Q_A_KRS` v2.0 仓库镜像 `src/` + `sdk/` + `tools/` + 120 个 `releases/*.krs.zip`、Web 工作台全量快照、VS Code 插件、MCP 服务套件及完整文档交付资料）。
- 命令：`powershell -ExecutionPolicy Bypass -File tools\package-show.ps1`（可选 `-Zip` 额外生成 `dist\Show.zip`）
- 保留策略：`dist/Show` 独立于 `Q_A_Service_W*` 小版本自动清理策略之外，不会被 `package-service.ps1` 自动删除。


## 大版本（Major Release）定义与规则

**定义**：一个开发阶段完成、可分发给其他人的交付版本。

**版本号三段语义** `A.B.C`：

| 段 | 含义 | 归零规则 |
|---|---|---|
| A | 内核架构版本 | A 更新时 B、C 归零重新计数 |
| B | 大的功能变动 | B 更新时 C 归零重新计数 |
| C | 小的功能变动 | — |

**约束**：
- 大版本号更新**必须由人发起**，且内容**已通过审核**后才能打包
- Devin 内的日常调整一律属 C 段小版本（沿用 `Q_A_Service_W*` 命名 + 保留最新 3 个）
- 大版本打包用 `-Major -Confirm` 开关，产物进 `dist/history/` 永久归档
- 大版本发布前的准入核验：端到端验收通过、无已知阻断 bug、skill/文档同步


## 默认小版本规则

**凡未明确指明属大版本的改动，一律按小版本打包**（`Q_A_Service_W*` 命名、`dist/` 留最新 3）。
仅当用户显式声明"大版本/阶段版本/可分发版本"且完成审核，才走 `-Major -Confirm`。

## 包体积与磁盘占用（exFAT 簇浪费分析与优化思路）

**现象**：`dist/Q_A_Service_W*/` 目录"占用空间"可达"大小"的 ~5 倍
（W4.22 实测 37M → 187M）。**这不是包内容膨胀，而是文件系统分配单元效应。**

### 成因链

1. **D: 卷为 exFAT、分配单元 128KB**（`Win32_Volume.BlockSize=131072`，
   Samsung_T5）——任何文件至少占 1 簇；<4KB 文件浪费 ≥124KB/个。
2. 包内小文件 ~1100 个 <4K（占条目 ~87%），仅簇浪费 ~140MB：
   - `KRS_Base` ~220 个内核对象 `<SI>.txt`（内核引导按文件直读，
     无 merged 通道，属设计保留）× 2（主库 + 沙盒运行期副本）
   - `KRS/Data/KRS_Solution` ~200 个 `.lan/.pi` 脚本 × 2
   - 各库 `意向性对象手册.md`/`_version.txt`、前端 js/css、插件清单
3. **运行期放大（非打包缺陷）**：包启动 web 服务后 sandbox 插件
   `warmDbg` 保活会在 `webapp/app/data/sandbox/dbg/` 用 `copyLayout`
   播种第二份 `x64/Release` + `KRS`（~575 文件）——目录后续膨胀
   属预期，zip 内不含它（已核验）。

### 优化方案（分层）

1. **度量口径（已落地）**：交付物以 zip 为准（无簇浪费，W4.22=5.2MB）；
   包目录是中间产物。脚本 zip 前输出 `package: N files / M MB
   apparent, K files <4K` 统计行，供人工判读。
2. **zip 确定性（已落地）**：脚本 zip 前 `Purge runtime residue`——
   清 `Service_Exchange/{requests,responses}/*`、
   `webapp/app/data/{sandbox,server-port.txt,server-pid.txt}`、
   `*.log`，保证 zip 与构建时刻一致、不混入运行期产物。
3. **落盘位置**：对簇浪费敏感时 `-OutDir` 指向 NTFS 盘（4KB 簇，
   1100 个小文件仅浪费 ~4MB）；留在 exFAT 移动盘则只留 zip、
   目录用后靠自动 prune（最新 3）回收。
4. **小文件收敛（长期方向，与 §3.20 merged 规则同源）**：
   - 业务知识库一律 `merged.txt` 单文件（已完成 Calc/MathInit/Math）；
   - `KRS_Base` 无 merged 通道是引导限制——如需消除其 ~220 个
     散文件，须先给内核引导读路径加 merged 通道（`BootstrapKRSLoadTest`/
     `Intentionality_Manager` 逐文件直读处），属内核改动另立项；
   - `.lan/.pi` 脚本源文件是调试/手册数据源，保持散文件不合并。
5. **运行期沙盒瘦身（可选）**：`plugins/sandbox/main.js` 的
   `copyLayout` 已排 Obsidian/Adam/Eve/Test_KRS；进一步可按登记库
   白名单复制——收益有限（KRS_Base/Solution 必需），exFAT 盘上
   不可用硬链接/目录联接规避（不支持）。
