# KBGitTransferSingleKB

***

映射 `KBGitTransferSingleKB` 接受 `UniversalSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map KBGitTransferSingleKB(&UniversalSet, &ElementOrderSet, KBGitTransferSingleKBFunction);
```

- **功能概述**：优先按名录中的 releaseAssetUrl 从 GitHub Releases 下载编译打包好的 <KBId>-v<semver>-r<rev>.krs.zip，校验 packageSha256 后解包出 krs/、krs_solutions/ 与 bin/*.dll 并核验 manifestSha256；若无 Release 包则自动回退单仓稀疏检出。
- **归属知识库**：KBComm_KRS（通信知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`UniversalSet`）作用输入元素**：
  [0] TargetKBId（UTF-8 字符串流：待从 GitHub 同步的知识库 ID）
- **值域（`ElementOrderSet`）产出输出元素**：
  3 槽 ElementOrder：[0] ok:UInt(0/1)；[1] stagedKBDir:Stream（解包暂存路径）；[2] manifestSha256:Stream

## 映射执行机制与所有权语义

内置 curl.exe --ssl-no-revoke 与 Python urllib 双通道下载及宽字符 Unicode 安全 Zip 解包器。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBGitTransferSingleKB
InElem
OutElem
Tractable
```
