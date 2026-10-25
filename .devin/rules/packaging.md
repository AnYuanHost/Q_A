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
