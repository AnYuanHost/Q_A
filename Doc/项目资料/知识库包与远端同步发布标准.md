# Q_A 知识库包与 GitHub / 服务器端同步发布标准（v2.0）

> 适用范围：Q_A 平台内核种子库（19 个 `isSeed=true` 静态种子库 + `KRS_Base`）与动态知识库加载生命周期体系（`KBEntry_KRS` / `KBComm_KRS` / `KBSync_KRS` / `KBDepend_KRS` / `KBLoadFlow_KRS` / `KBUnloadFlow_KRS` / `KBVersion_KRS` / `KBPublish_KRS`），以及远端动态知识库权威源码与包注册中心 `https://github.com/AnYuanHost/Q_A_KRS`。

---

## 1. 设计目标与职责分离原则

为支持将所有可动态加载知识库的**源码、无损意向性对象定义、C++ 插件工程、映射手册/设计文档及解决方案脚本**完整独立托管于 `Q_A_KRS` 仓库，同时允许 `Q_A` 主仓以 **「纯净 19 种子库内核包」** 分发并在运行期按需在线拉取本地化与热加载（包括 `MapOverview_KRS` / `MapOverview_Base.dll` 与 `SolutionOverview_KRS` / `SolutionOverview_Base.dll`），平台实行以下三层规范：

1. **内核种子库与动态扩展库严格分层**：
   - **内核种子库（`Q_A` 主仓固有，`isSeed=true`，共 19 个 + `KRS_Base`）**：`Bootstrap_KRS`、`Constant_KRS`、`Service_KRS`、`Context_KRS`、`Workshop_KRS`、`Assist_KRS`、`MaterialType_KRS`、`Filter_KRS`、`QuestionFlowMaintain_KRS`、`CategoryService_KRS`、`Math_KRS`（内核底层静态算术基础库）以及 8 个知识库生命周期种子库（`KBEntry_KRS`、`KBComm_KRS`、`KBSync_KRS`、`KBDepend_KRS`、`KBLoadFlow_KRS`、`KBUnloadFlow_KRS`、`KBVersion_KRS`、`KBPublish_KRS`）。
   - **动态扩展知识库（`Q_A_KRS` 托管，`isSeed=false`，共 120 个）**：全部领域知识库、UI/监控/子智能体/零轮询插件库、`MapOverview_KRS`（含独立 `MapOverview_Base.dll`）、`SolutionOverview_KRS`（含独立 `SolutionOverview_Base.dll`）、31 个专属 `*_MapOverview_KRS` 与配套 `*_Debug_KRS`。
2. **源码、无损对象定义与全量文档直接由 `Q_A_KRS` Git 统一管理（`src/<KBId>/` + `sdk/` + `tools/`）**：
   - **C++ 元素·集合·映射源码（`src/<KBId>/h.cpp/`）**：直接存储 `.h` / `.cpp` 源码及独立构建描述（`<Proj>_Base.vcxproj`、`CMakeLists.txt`），配合仓库顶层 `sdk/`（内核插件公共头文件与第三方 vendored 依赖）可独立构建。
   - **无损意向性网络文本源（`src/<KBId>/objects/objects.json`）**：以确定性 JSON 记录库内全部意向性对象与双射超索引序偶，可通过 `Q_A_KRS/tools/krs_source_compiler.py` 100% 逐字节无损编译还原 `merged.txt`，确保 Git 仓库不混入二进制 TLV 产物的同时具备完整自举重建能力。
   - **全量随库文档（`意向性对象手册.md` + `src/<KBId>/docs/`）**：收纳归属该库的逐映射 Markdown 手册（`docs/maps/`）、专题设计文档（`docs/design/`）与示例（`docs/examples/`），并随 `.krs.zip` 同步打包至 `krs/docs/`，本地化后落盘于 `KRS/<KBId>/docs/`。
3. **每知识库独立维护最新版本 GitHub Release 包（`kb-<KBId>-v<semver>-r<rev>`）**：
   - 每个动态知识库均单独维护唯一最新版本的 Release（挂载 `<KBId>-v<semver>-r<rev>.krs.zip`），版本推进（`rev` 递增）时自动清理被取代的旧版 Release 与旧 Tag。

---

## 2. 远端 GitHub 仓库布局标准（`Q_A_KRS` v2.0）

```text
Q_A_KRS/ (branch: main)
├── README.md                          # 远端知识库中心总览、名录统计与独立构建说明
├── KB_PACKAGE_STANDARD.md             # 知识库包与双端同步标准规范（v2.0）
├── kb_catalog.remote.json             # 远端主名录（120 个可动态加载知识库的元数据与 Release 索引）
├── sdk/                               # 内核插件编译 SDK（从 Q_A 导出的公共头文件与 vendored 依赖）
│   ├── sdk_manifest.json
│   ├── include/<CoreModule>/h.cpp/*.h
│   └── third_party/imgui/*
├── tools/                             # Q_A_KRS 自包含建库编译器与打包发布工具链
│   ├── krs_source_compiler.py         # objects/objects.json <-> merged.txt 确定性无损编译器与单库打包器
│   └── kb_github_publisher.py         # 全量/单库同步与 GitHub Release 发布管理器
└── src/                               # 各动态知识库完整源代码与文档树
    └── <KBId>/
        ├── kb_source.json             # 源码级构建与归属清单（sourceFormatVersion: 3）
        ├── 意向性对象手册.md           # UTF-8 知识库意向性对象结构与质性/质料说明手册
        ├── objects/
        │   └── objects.json           # 无损人类可读意向性对象源（可 100% 字节级编译还原 merged.txt）
        ├── docs/                      # [可选] 归属本知识库的完整文档集
        │   ├── maps/                  # 归属本库的逐映射 API / 机制 Markdown 手册
        │   ├── design/                # 归属本库的架构设计文档
        │   └── examples/              # 归属本库的示例脚本或说明
        ├── branch_filters.txt         # [可选] 0x28102 自定义分支筛选器绑定声明
        ├── solutions/                 # [可选] 归属本库的全部 .lan / .pi 脚本（含 branch_filters 关联方案及 cases/）
        ├── spec/                      # [可选] 声明式建库规范（*.spec.json）与生成器脚本（无数量截断）
        └── h.cpp/                     # [含 C++ 元素/集合/映射实现时必含] 直接由 Git 管理的 DLL 源码与工程配置
            ├── *.h
            ├── *.cpp
            ├── <Proj>_Base.vcxproj
            └── CMakeLists.txt
```

---

## 3. 编译态知识库包标准（`.krs.zip` Release Asset）

### 3.1 包文件与 Release Tag 规范

- 包文件名：`<KBId>-v<semver>-r<rev>.krs.zip`
- 每库独立最新版本 Release Tag：`kb-<KBId>-v<semver>-r<rev>`（升级时自动淘汰该库旧版 Release 与旧 Tag）。

### 3.2 包内部目录拓扑规范

```text
<KBId>-v<semver>-r<rev>.krs.zip
├── kb_package.json                    # 自描述包清单（格式版本、锚定、依赖、双重哈希与文件清单）
├── krs/                               # 核心运行期目录 —— 原子提交至本地 KRS/<KBId>/
│   ├── merged.txt                     # 单文件合并态 GBK+TLV 意向性对象与方案归档根存储
│   ├── _version.txt                   # [可选] 库版本戳附加文本
│   ├── 意向性对象手册.md               # 意向性对象手册
│   ├── docs/                          # [可选] 随包本地化的映射手册（docs/maps/*.md）与设计资料
│   ├── branch_filters.txt             # [可选] 0x28102 自定义分支筛选规则表
│   └── solutions/                     # [可选] 库内私有随附 .lan / .pi 脚本（UTF-8 无 BOM）
├── krs_solutions/                     # [可选] 归属本库且需投递至本地全局 KRS/Data/KRS_Solution/ 的脚本
│   ├── <Stem>.{lan,pi}
│   └── cases/<CaseStem>.{lan,pi}
└── bin/                               # [可选，hasDll=true 时必含] 插件动态链接库二进制载荷
    └── x64/Debug/<PluginProj>_Base.dll
```

### 3.3 按需自动本地化与纯净内核包（`Q_A_Service` Pure-Seed Mode）协同约定

1. **纯净内核分发包（`Q_A_Service`）**：
   - 默认仅预置 `KRS_Base` 与 **19 个内核种子库**（`isSeed=true`）及其核心运行程序/DLL/种子脚本，不预装动态扩展知识库与动态插件 DLL（含 `MapOverview_Base.dll` / `SolutionOverview_Base.dll`）。
2. **首次请求自动拉取名录与按需本地化热加载**：
   - 当内核收到 `kb.lifecycle.load` 或 `map.overview.*` / `solution.overview.*` 请求且目标动态库不在本地名录中时，自动通过 `KBSync` 从 `https://github.com/AnYuanHost/Q_A_KRS.git` 稀疏拉取 `kb_catalog.remote.json` 合并入本地名录；
   - 随后自动下载目标库（及其拓扑依赖库）对应的最新 `.krs.zip` Release 包，完成 `packageSha256` 与 `manifestSha256` 双重校验、落盘 `KRS/<KBId>/`（含 `docs/maps/`）与 `x64/Debug/<Plugin>.dll`、挂载 EES 语境并通过 `CoreKRSBridgeKRSMaps` 动态装入插件 DLL 后立即提供服务。
