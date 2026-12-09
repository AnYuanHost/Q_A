# WorkshopKRSCreate

***

映射 `WorkshopKRSCreate` 接受 `ElementOrderSet` 为定义域，`BoolSet` 为值域，C++ 原型定义如下：

```C++
Map WorkshopKRSCreate(&ElementOrderSet, &BoolSet, WorkshopKRSCreateFunction);
```

- **功能概述**：在指定目录初始化一个全新业务知识库的 6 个标准基础意向性对象骨架。
- **归属知识库**：Workshop_KRS（工作坊知识库，私域偏移 0x0A0000，入口 65633）
- **导出与引擎转发通道**：Workshop_Base.dll（全部 13 个原语统一经 SvcUmsFwdTable 同模块转发）

***

## 定义域与值域契约

- **定义域（`ElementOrderSet`）槽位结构**：
  [0] Folder（Stream：新知识库目录路径）；[1] Offset（UInt：64KB 对齐的私域超索引偏移基址）；[2] LibName（Stream：知识库中文/标准显示名）
- **值域（`BoolSet`）输出结构**：
  BoolSet（成功生成 Offset+0..5 六个基础对象文件返回 true，目录不可写或偏移非法返回 false）

## 映射特点与边界/所有权语义

一次性生成 ISIMI 管理者（+0）、首页空序（+1）、CannedData（+2）、ISID 字典（+3）、基础信息实例（+4）与空符号表实例（+5），建库后可直接执行 `kbase.merge` 转为单文件 `merged.txt` 模式。

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
WorkshopKRSCreate
( FolderS OffsetU LibNameS )
CreateOk
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
FolderS String ../../KRS/Demo_KRS Unlimited Common
OffsetU UInt 6291456 Unlimited Common
LibNameS String 示例知识库 Unlimited Common
CreateOk Bool 0 Unlimited Login
```
