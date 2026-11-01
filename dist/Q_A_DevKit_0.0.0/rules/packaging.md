# 版本打包规则

## 小版本（默认）
- Devin 内每次调整后的打包均属小版本
- 命令：`tools/package-service.ps1 -PkgName Q_A_Service_W<x.y>`
- 输出：`dist/Q_A_Service_W<x.y>/` + `.zip`
- 保留策略：dist/ 下 `Q_A_Service_W*` 目录与 zip **自动仅保留最新 3 个**（脚本末尾自动 prune）

## 大版本（显式核验）
- **仅当用户明确要求且核验通过后**才能打大版本
- 命令：`package-service.ps1 -PkgName Q_A_Service_W<x.0> -Major -Confirm`
- 输出：`dist/history/`（历史版本记录文件夹，不参与小版本清理）
- `-Major` 不带 `-Confirm` 会拒绝执行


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
