# Q_A 知识库包与 GitHub / 服务器端同步发布标准（v1.0）

> 适用范围：Q_A 平台动态知识库加载与生命周期管理体系（`KBEntry_KRS` / `KBComm_KRS` / `KBSync_KRS` / `KBDepend_KRS` / `KBLoadFlow_KRS` / `KBUnloadFlow_KRS` / `KBVersion_KRS` / `KBPublish_KRS`），以及远端知识库注册中心仓库 `https://github.com/AnYuanHost/Q_A_KRS` 与知识库服务器端交换源。

---

## 1. 设计目标与职责分离原则

为保证知识库在 **GitHub 远端仓库**、**知识库服务器（KB Server）** 与 **本地内核运行环境** 三端之间实现确定性、零污染、可校验的同步，知识库发布载体严格实行 **「源码进仓、编译包进 Release、名录统一索引」** 的双载体分离标准：

1. **源码直接发布至 Git 仓库主干（`src/<KBId>/`）**：
   - 承载人类可读、可审计、可二次编译的知识库源代码（`.lan` / `.pi` 解决方案脚本、声明式对象规范 `.spec.json` 与生成脚本、C++ 插件工程 `.h` / `.cpp` / `.vcxproj`、`branch_filters.txt` 分支筛选规则、`意向性对象手册.md` 及 `kb_source.json` 源码清单）。
   - **禁止**向 `src/<KBId>/` 混入二进制构建产物（`merged.txt`、散存 `<SI>.txt`、`*.dll`、`*.obj`、`*.pdb`）。
2. **编译并打包好的知识库包发布为 GitHub Release 资产（`<KBId>-v<semver>-r<rev>.krs.zip`）**：
   - 承载经内核/工具链合并编译后的单文件意向性网络（`merged.txt`）、方案归档对象、配套运行期脚本、可选插件动态链接库（`bin/x64/Debug/<Plugin>.dll`）与自描述包清单 `kb_package.json`。
   - 每个知识库包以独立 `.krs.zip` 资产挂载于 GitHub Releases，并由包级 `packageSha256` 与解压后运行目录级 `manifestSha256` 双重校验。
3. **远端主名录统一索引（`kb_catalog.remote.json`）**：
   - 驻留 Git 仓库根目录（以及服务器端同步根目录），记录所有可动态加载知识库的锚定信息、依赖 DAG、线性版本戳 `{rev, semver}`、Release 下载地址 `releaseAssetUrl`、双重 SHA-256 摘要以及供人/AI 检索指明的 `evalProfile`。

---

## 2. 远端 GitHub 仓库布局标准（`Q_A_KRS`）

```text
Q_A_KRS/ (branch: main)
├── README.md                          # 远端知识库中心总览、名录统计与同步说明
├── KB_PACKAGE_STANDARD.md             # 知识库包与双端同步标准规范（本文档同步副本）
├── kb_catalog.remote.json             # 远端主名录（全部可动态加载知识库的元数据与 Release 索引）
└── src/                               # 各动态知识库直接发布的源代码树
    └── <KBId>/
        ├── kb_source.json             # 源码级构建与归属清单（锚定段位、依赖、归属方案、C++ 工程映射）
        ├── 意向性对象手册.md           # UTF-8 知识库意向性对象结构与质性/质料说明手册
        ├── branch_filters.txt         # [可选] 0x28102 自定义分支筛选器绑定声明
        ├── solutions/                 # [可选] 归属本知识库的解决方案脚本源码（UTF-8 无 BOM）
        │   ├── <Stem>.lan
        │   ├── <Stem>.pi
        │   └── cases/                 # [可选] 归属本知识库的调试/测试案例脚本
        ├── spec/                      # [可选] 声明式意向性建库规范（*.spec.json）与构建器脚本
        └── cpp/                       # [可选，hasDll=true 时必含] C++ 插件动态库工程源码
            └── <PluginProj>_Base/
                ├── <PluginProj>_Base.vcxproj
                └── h.cpp/
                    ├── *.h
                    └── *.cpp
```

---

## 3. 编译态知识库包标准（`.krs.zip` Release Asset）

### 3.1 包文件命名规范

```text
<KBId>-v<semver>-r<rev>.krs.zip
```

- `<KBId>`：知识库唯一标识符（如 `Calc_Service_KRS`、`ImGuiCore_KRS`、`GitHubSyncDemo_KRS`）。
- `<semver>`：三位语义化版本号（如 `1.0.0`、`1.1.0`）。
- `<rev>`：单调递增正整数线性修订戳（`1, 2, 3, ...`），由 `KBPublish_KRS` 统一核发并由 `KBVersion_KRS` 按 $O(1)$ 整数序判定新旧。
- **GitHub Release Tag 约定**：
  - 全量基线发布标签：`kb-bundle-v1.0.0`（承载初始全量动态知识库 `.krs.zip` 资产）；
  - 单库独立发布 / 增量更新标签：`kb-<KBId>-v<semver>-r<rev>`（或挂入聚合标签，具体下载地址以 `kb_catalog.remote.json` 中该条目的 `releaseAssetUrl` 为唯一权威指针）。

### 3.2 包内部目录拓扑规范

ZIP 归档统一采用正斜杠（`/`）UTF-8 相对路径、固定确定性时间戳与 `DEFLATE` 压缩：

```text
<KBId>-v<semver>-r<rev>.krs.zip
├── kb_package.json                    # 自描述包清单（格式版本、锚定、依赖、双重哈希与文件清单）
├── krs/                               # 核心运行期目录 —— 原子提交至本地 KRS/<KBId>/
│   ├── merged.txt                     # 单文件合并态 GBK+TLV 意向性对象与方案归档根存储（必含，严禁混入冗余 <SI>.txt 散文件）
│   ├── _version.txt                   # [可选] 库版本戳附加文本
│   ├── 意向性对象手册.md               # 意向性对象手册（供内核工作区与前端对象面板直读）
│   ├── branch_filters.txt             # [可选] 0x28102 自定义分支筛选规则表
│   └── solutions/                     # [可选] 库内私有随附 .lan / .pi 脚本（UTF-8 无 BOM）
│       └── <Stem>.{lan,pi}
├── krs_solutions/                     # [可选] 归属本库且需投递至本地全局 KRS/Data/KRS_Solution/ 的脚本
│   ├── <Stem>.{lan,pi}
│   └── cases/
│       └── <CaseStem>.{lan,pi}
└── bin/                               # [可选，hasDll=true 时必含] 插件动态链接库二进制载荷
    └── x64/
        └── Debug/
            └── <PluginProj>_Base.dll  # 对应 artifact.dllPath（..\..\x64\Debug\<PluginProj>_Base.dll）
```

### 3.3 `kb_package.json` 自描述清单 Schema

```json
{
  "packageFormatVersion": 1,
  "kbId": "Calc_Service_KRS",
  "name": "计算器前后端服务知识库",
  "anchoring": {
    "anchorUid": 66168,
    "isiOffset": "0x340000",
    "dictSI": 3407875
  },
  "artifact": {
    "storageKind": "merged",
    "relativeEntry": "merged.txt",
    "hasDll": false,
    "dllPath": "",
    "hasSolutions": true,
    "hasBranchFilters": false,
    "loadProfile": "SolutionLib"
  },
  "dependencies": {
    "depends": [65623, 66139],
    "dependKBIds": ["Service_KRS", "Calc_KRS"]
  },
  "versionInfo": {
    "rev": 1,
    "semver": "1.0.0",
    "manifestSha256": "<64-hex: krs/ 目录规范化清单 SHA-256>"
  },
  "evalProfile": {
    "domain": "dom.calc.service",
    "summary": "计算器前后端服务知识库...",
    "keywordsText": "..."
  },
  "ownedSolutions": ["CalculatorStart", "CalcResultForm", "CalcResultError"],
  "files": [
    {
      "path": "krs/merged.txt",
      "size": 18420,
      "sha256": "<64-hex>"
    }
  ]
}
```

### 3.4 双重确定性 SHA-256 校验规范

1. **`packageSha256`（传输层包校验）**：
   - 对整个 `<KBId>-v<semver>-r<rev>.krs.zip` 二进制字节流计算 FIPS 180-4 SHA-256（小写十六进制 64 字符）。
   - `KBComm_KRS` 下载资产后在解压前首先核验 `packageSha256`，防止半包、代理截断或损坏归档进入暂存区。
2. **`manifestSha256`（运行期目录清单校验）**：
   - 对 `krs/`（即本地化后的 `KRS/<KBId>/`）递归枚举相对路径（正斜杠 `/` 分隔，跳过 `.git`；当目录下存在 `merged.txt` 时，自动忽略顶层纯数字 `<SI>.txt` 散存临时文件以消除开发期中间态漂移），按字典序升序排列后逐行拼接：
     ```text
     <rel_posix_path>:<file_sha256_lower_hex>\n
     ```
     再对该拼接字节流计算 SHA-256。
   - 解压后由 `KBCommPackVerify` 核验 `manifestSha256`，落盘后写入本地 `kb_catalog.json` 并供 `KBVersionCompareTarget` 做运行期一致性审计。

---

## 4. `kb_catalog.remote.json` 与本地 `kb_catalog.json` 同步字段映射

远端 `kb_catalog.remote.json` 与本地 `KRS/Data/KB_Registry/kb_catalog.json` 共享同一条目结构，在 `versionInfo` 中扩展远端包定位四元组（完全向后兼容 `schemaVersion: 1`）：

| 字段路径 | 类型 | 语义说明 |
|---|---|---|
| `versionInfo.rev` | `uint` | 单调递增线性修订号（`1, 2, ...`），`Remote.rev > Local.rev` 判定需更新 |
| `versionInfo.semver` | `string` | 语义化版本标签（如 `"1.0.0"`） |
| `versionInfo.manifestSha256` | `string` | `krs/` 运行目录规范化清单 SHA-256 |
| `versionInfo.packageSha256` | `string` | `.krs.zip` Release 资产文件 SHA-256 |
| `versionInfo.releaseTag` | `string` | GitHub Release Tag（如 `"kb-bundle-v1.0.0"`） |
| `versionInfo.releaseAssetName` | `string` | Release 资产文件名（如 `"Calc_Service_KRS-v1.0.0-r1.krs.zip"`） |
| `versionInfo.releaseAssetUrl` | `string` | GitHub Release 资产直连下载 URL（`https://github.com/<owner>/<repo>/releases/download/<tag>/<asset>`） |
| `versionInfo.sourcePath` | `string` | 仓库内源码相对路径（如 `"src/Calc_Service_KRS"`） |

---

## 5. GitHub 与知识库服务器端（KB Server）双源同步协议

| 同步动作 | GitHub 通道（`KBGit*`） | 知识库服务器通道（`KBServer*`） |
|---|---|---|
| **连通性探测（Ping）** | `git ls-remote <gitRepoUrl> HEAD` | 探测 `<serverEndpoint>` 目录或 HTTP `/health` 可达性 |
| **拉取远端名录（Roster Pull）** | `git clone --depth 1 --filter=blob:none --no-checkout` 稀疏检出 `/kb_catalog.remote.json` | 拉取 `<serverEndpoint>/kb_catalog.remote.json` |
| **名录合并（Commit Roster）** | 新库以 `isLocalized=false, autoMount=false` 写入本地 `kb_catalog.json`；已存在库刷新远端 `release*` / `packageSha256` 下载指针，保留已本地化库的本地 `rev` 以供 `KBVersion_KRS` 检测新版本 | 与 GitHub 通道完全一致 |
| **拉取单库包（Single KB Pull）** | 依据名录 `releaseAssetUrl` 通过 HTTPS（自动继承系统 `HTTP_PROXY` / `HTTPS_PROXY`）下载 `.krs.zip` Release 包 → 校验 `packageSha256` → 解压至暂存区 → `KBCommPackVerify` 校验 `manifestSha256`（对无 Release 的本地测试裸仓自动回退 `packages/<KBId>` 稀疏检出） | 优先拉取 `<serverEndpoint>/releases/<releaseAssetName>`（与 GitHub Release 同构 `.krs.zip` 包并校验双重哈希），兼容回退 `<serverEndpoint>/packages/<KBId>/` 目录镜像 |
| **原子提交（Atomic Commit）** | 备份旧 `KRS/<KBId>/` → 原子替换 `krs/` 至 `KRS/<KBId>/` → 同步随附 `krs_solutions/` 至 `KRS/Data/KRS_Solution/` 及 `bin/x64/Debug/*.dll` 至 `x64/Debug/` → 失败自动回滚备份 | 与 GitHub 通道完全一致 |
| **发布导出（Publish Export）** | `KBPublish_KRS` 校验本地 `merged.txt` → 分配锚定或递增 `rev` → 构建 `.krs.zip` 包并提取源码至 `src/<KBId>/` → 推送源码与 `kb_catalog.remote.json` 至 GitHub → 创建/上传 GitHub Release `.krs.zip` 资产 | 同步将 `.krs.zip` 与更新后的 `kb_catalog.remote.json` 镜像至 `<serverEndpoint>/releases/` |
