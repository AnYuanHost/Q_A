> [!NOTE]
> **名称存疑** - 经 2026-10-18 源码审查, 本文档标题 `SetKRSPollingDrivenPrivateMapSearcher` 未在源代码中找到, 最接近的实现标识符为 `SetKRSPollingDrivenZeroPrivateMapSearcher`, `SetPollingDrivenZeroPrivateMapSearcher`, 可能是文档命名错别字。

# SetKRSPollingDrivenPrivateMapSearcher

***

映射SetKRSPollingDrivenPrivateMapSearcher接受元素序列集合（ElementOrderSet）为定义域，知识库零轮询机集合（KRSPollingDrivenZero）为值域，定义为：

    Map SetKRSPollingDrivenPrivateMapSearcher(&ElementOrderSet, &KRSPollingDrivenZero, SetKRSPollingDrivenPrivateMapSearcherFunction);

知识库零轮询机私有映射集合映射设置映射（SetKRSPollingDrivenPrivateMapSearcher）将定义域元素序列元素设置到值域知识库零轮询机元素对应位置上。

