# KBCommPackVerify

***

映射 `KBCommPackVerify` 接受 `ElementOrderSet` 为定义域，`ElementOrderSet` 为值域，C++ 原型定义如下：

```C++
Map KBCommPackVerify(&ElementOrderSet, &ElementOrderSet, KBCommPackVerifyFunction);
```

- **功能概述**：使用宽字符 UTF-8 规范相对路径字典序与标准 FIPS 180-4 SHA-256 算法计算暂存知识库目录摘要，并与远端名录声明的 manifestSha256 比对防篡改。
- **归属知识库**：KBComm_KRS（通信知识库）
- **登记映射检索器**：`KRSPDZ_PMapSet`

***

## 定义域与值域元素契约

- **定义域（`ElementOrderSet`）作用输入元素**：
  2 槽 ElementOrder：[0] StagedDirPath:Stream（暂存目录路径）；[1] ExpectedSha256:Stream（期望的 64 位十六进制 SHA-256 摘要，空串表示仅计算）
- **值域（`ElementOrderSet`）产出输出元素**：
  2 槽 ElementOrder：[0] matchOk:UInt(1=校验通过,0=哈希失配或目录缺失)；[1] computedSha256:Stream

## 映射执行机制与所有权语义

与 Python kb_github_publisher.py 的 compute_dir_manifest_sha256 逐比特严格一致，支持含中文文件名（如《意向性对象手册.md》）。

***

## 案例（`.lan` 问答流图节点模板）

```lan
KBCommPackVerify
( Arg0 Arg1 )
OutElem
Tractable
```
