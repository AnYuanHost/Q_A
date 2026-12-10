---
name: qa-project-atlas
description: >-
  Project knowledge atlas and direct-access guide for the Q_A deduction/Q&A platform.
  Activate this skill whenever you need to understand the Q_A project architecture,
  locate authoritative rules, manuals, C++ API references, KRS knowledge bases, .lan/.pi
  solutions, frontend/MCP docs, or directly read large Markdown files (3k-13k+ lines),
  Word (.docx) dev logs, Excel (.xlsx) symbol/SI tables, Draw.io (.drawio) diagrams, and
  KRS TLV archives without hitting truncation, encoding, or mirror-copy traps.
---

# Q_A 项目资料全景与直读导航（qa-project-atlas）

本 Skill 为 Q_A（问答 / 演绎推理平台）提供**全量资料路由表**与**零依赖直读工具**，确保在查阅规则、理论、C++ 内核 API、自举引擎、知识库（KRS）、脚本语言（`.lan`/`.pi`）、前端插件与历史日志时，**一次命中权威源头、避开沙盒副本与编码陷阱**。

完整目录清单与各资料体量统计见 [references/catalog.md](./references/catalog.md)；跨格式直读脚本为 [scripts/qa_docs.py](./scripts/qa_docs.py)。

---

## 1. 按任务场景的一跳路由表

| 任务 / 问题场景 | 必读权威源头（按优先级） | 访问方式 |
|---|---|---|
| **总规约、红线与历史故障期** | `AGENTS.md`（本地协作总规约，9600+ 行）、`.devin/rules/alignment.md`（八类对齐验算契约）、`.devin/rules/packaging.md` | 先跑 `qa_docs.py toc AGENTS.md` 定位行号，再用 `read_file` 按 `StartLine`/`EndLine` 读对应节 |
| **新接手 / 编译 / 启动 / 闸门** | `README.md`、`README_DEV.md`、`tools/launch/*.ps1`、`tools/kb_selftest.py` | 直接 `read_file`；启动只认 `start-all.cmd` + `verify-conn.cmd` |
| **内核启动、EES、KRS 存取、KRSPDZ 零轮询机** | `.devin/skills/kernel-runtime-logic/SKILL.md`（13600+ 行）、`Doc/MD/MainMarkDown.md` | 先 `qa_docs.py toc .devin/skills/kernel-runtime-logic/SKILL.md` 查章节行号，再分段精读 |
| **自举匹配与捕获-筛选-构建流水线** | `Bootstrap_Base/MD/README.md` 及 `00`~`09` 共 11 篇专册 | 直接 `read_file` 按编号阅读（单篇 2~19 KB） |
| **前后端文件交换协议（TLV / req / rsp）** | `.devin/skills/kernel-service-protocol/SKILL.md`（3200+ 行）、`Service_Base/h.cpp/Service.cpp`、`ServiceDaemon.cpp` | `qa_docs.py toc` 定位后分段 `read_file` |
| **`.lan` / `.pi` 解决方案编写与调试** | `前端网页/app/docs/脚本语言手册.md`、`Doc/MD/Solution_Language_Manual.md`、`.devin/skills/solution-script-writing/SKILL.md` | 手册直接 `read_file`；现成样本查 `KRS/Data/KRS_Solution/<Stem>.{lan,pi}`（223 套） |
| **新增/修改知识库（KRS）与 C++ 插件库** | `.devin/skills/plugin-development/SKILL.md`、`.devin/agents/kbase-dev.md`、`Doc/项目资料/知识库分离标准与规程.md` | 查看具体库结构用 `qa_docs.py krs <库名或方案名>` 或读 `KRS/<Name>_KRS/意向性对象手册.md` |
| **查询单个 C++ 内核函数 / 结构体 API** | `Doc/MD/Lib_Introduce/Q_A_Lib_Introduce.md` + 15 个 `*-Project/` 下 815 篇逐函数文档；符号表 `Txt/ESM_LibManage/` 与 `Doc/接口文档/主程序/Q_A_Table.xlsx` | `qa_docs.py api <函数名或模块名>` 直接定位 Markdown 手册与符号表行 |
| **基础哲学与理论（非公理 / 意向性网络 / 问答理论）** | `Doc/MD/TextualMaterial/Catalogue.md` 及其子目录（22 篇）、`KRS/Data/Obsidian/Q_A/`（93 篇概念图谱） | 从 `Catalogue.md` 逐级 `read_file` |
| **专题知识库群架构设计（认识论 / 演绎 / 范式 / 零轮询 / ImGui / 监控）** | `Doc/项目资料/*.md`（18 篇设计方案与报告）+ `Doc/项目资料/计划书附件/*.md`（7 篇） | 直接 `read_file`（详见 `references/catalog.md` §4） |
| **前端网页、流图渲染与内置插件** | `前端网页/项目手册.md`、`.devin/agents/frontend-ui.md`、`前端网页/app/docs/文档索引.md`、`前端网页/app/docs/插件/*.md` | 直接 `read_file`；流图渲染强制口径以 `AGENTS.md` 首节为准 |
| **未完结专项任务 / 疑难排查沉淀** | `.devin/tasks/*.md`（5 份专项交底）、`.devin/skills/problem-solving/SKILL.md`（5000+ 行案例库） | `qa_docs.py search <关键词> --scope skills` 或 `toc` 定位 |
| **早期开发日志、错误排查、超索引表（Office / 图纸）** | `Doc/文档一览.xlsx`、`Doc/开发日志/**/*.docx`（42 篇）+ `*.drawio`（34 张）、`Doc/错误日志/**/*.docx`（3 篇）、`Doc/接口文档/**` | 用 `qa_docs.py xlsx` / `qa_docs.py docx` / `qa_docs.py drawio` 直接提取文本与表格 |
| **MCP 服务端集成** | `MCP/README.md`、`q_a_mcp/README.md`、`.devin/mcp_config.json` | 直接 `read_file` |

---

## 2. 直读工具 `qa_docs.py` 用法（零第三方依赖）

所有命令在仓库根通过 PowerShell 执行（强制加 `-X utf8` 防止 Windows GBK 控制台乱码）：

```powershell
# 1) 查看全仓资料实时盘点与健康摘要
python -X utf8 .agents/skills/qa-project-atlas/scripts/qa_docs.py overview

# 2) 提取超长 Markdown 的章节大纲与精确行号（适用于 AGENTS.md 与 5 个领域 Skill）
python -X utf8 .agents/skills/qa-project-atlas/scripts/qa_docs.py toc AGENTS.md --max-level 2
python -X utf8 .agents/skills/qa-project-atlas/scripts/qa_docs.py toc .devin/skills/kernel-runtime-logic/SKILL.md

# 3) 按行号安全切片读取任意文本（自动兼容 UTF-8/GBK 并过滤裸 \x00）
python -X utf8 .agents/skills/qa-project-atlas/scripts/qa_docs.py slice AGENTS.md 1 140

# 4) 在权威资料中检索关键词（自动排除 sandbox/_dbgcase/dist/_backup 等镜像副本）
#    --scope 可选: all | rules | skills | manuals | api | krs | frontend | tasks | project
python -X utf8 .agents/skills/qa-project-atlas/scripts/qa_docs.py search "VerifyConn" --scope all
python -X utf8 .agents/skills/qa-project-atlas/scripts/qa_docs.py search "AllowLoad" --scope skills

# 5) 定位内核 815 篇逐函数 API 手册与 ESM 符号表
python -X utf8 .agents/skills/qa-project-atlas/scripts/qa_docs.py api SubEESSelect
python -X utf8 .agents/skills/qa-project-atlas/scripts/qa_docs.py api Intentionality-Project

# 6) 查询知识库（KRS）手册、TLV 记录统计或 .lan/.pi 解决方案源码
python -X utf8 .agents/skills/qa-project-atlas/scripts/qa_docs.py krs Bootstrap_KRS
python -X utf8 .agents/skills/qa-project-atlas/scripts/qa_docs.py krs CalculatorStart

# 7) 直接读取 .docx / .xlsx / .drawio（无需安装 Office 或第三方库）
python -X utf8 .agents/skills/qa-project-atlas/scripts/qa_docs.py xlsx Doc/文档一览.xlsx
python -X utf8 .agents/skills/qa-project-atlas/scripts/qa_docs.py xlsx Doc/接口文档/知识库/意向性超索引.xlsx
python -X utf8 .agents/skills/qa-project-atlas/scripts/qa_docs.py docx Doc/接口文档/主程序/Q_A.docx --head 80
python -X utf8 .agents/skills/qa-project-atlas/scripts/qa_docs.py drawio "Doc/开发日志/主程序开发日志/问答机开发日志/所用图/知识库1期规划.drawio"
```

---

## 3. 访问项目资料时的五大避坑守则

1. **权威路径 vs 镜像副本（严禁读错源）**：
   - **唯一权威知识库与方案源**：仓库根 `KRS/`（`KRS/<Name>_KRS/` 与 `KRS/Data/KRS_Solution/`）。
   - **以下均为运行期/测试期镜像或备份，检索资料时一律跳过**：
     - `前端网页/app/data/sandbox/<id>/KRS/`（前端沙盒隔离副本）
     - `_dbgcase/`、`_semtest*`、`_sbx_*`、`_krs_bak/`、`tools/_backup/`
     - `dist/Q_A_Service_*/`、`dist/Q_A_DevKit_*/`、`q_a_mcp/KRS/`
2. **超长 Markdown 禁止盲目从头连读**：
   - `AGENTS.md`（9600+ 行）、`kernel-runtime-logic/SKILL.md`（13600+ 行）、`plugin-development/SKILL.md`（5200+ 行）、`problem-solving/SKILL.md`（5000+ 行）、`solution-script-writing/SKILL.md`（3500+ 行）、`kernel-service-protocol/SKILL.md`（3200+ 行）单次 `read_file`（上限 800 行 / 46 KB）只能看到冰山一角。
   - **标准动作**：先跑 `qa_docs.py toc <file>` 或 `qa_docs.py search <kw>` 拿到目标行号，再用 `read_file(Path, StartLine, EndLine)` 精确读取。
3. **KRS 存储文件（`merged.txt` / `<SI>.txt`）是二进制 GBK+TLV，不是纯文本**：
   - `KRS/*_KRS/merged.txt` 采用 `0xFF <tag> <len:4 LE> <GBK payload> 0x00` 编码，**严禁用文本编辑器或普通文本替换直接改写**（会破坏长度前缀导致截断 `LOST`）。
   - 查阅库对象含义应读同目录下的 `意向性对象手册.md`（UTF-8 Markdown），或用 `qa_docs.py krs <库名>` 解析 TLV 摘要，或内核运行期通过 `python tools/svc.py kbase.objects` 查询。
4. **`.lan` / `.pi` 与 `Txt/` 的编码区别**：
   - `KRS/Data/KRS_Solution/*.{lan,pi}` 必须是 **无 BOM 的 UTF-8/ASCII**（UTF-8 BOM 会导致内核 `stage_lan` 静默编译失败）。
   - `Txt/` 目录存放的是**内核静态初始化表与测试数据**（并非说明文档），如 `Txt/ESM_LibManage/ESM_Name.txt`，改动会影响底层符号注册。
5. **Windows PowerShell 5.1 调用约定**：
   - 当前终端为 Windows PowerShell 5.1：命令串联用 `;`（禁用 `&&` / `||`）；跑 Python 一律带 `python -X utf8`；传多行 Python 代码用 `@' ... '@ | python -X utf8 -` 管道，避免双引号转义报错。
