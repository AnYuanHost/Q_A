> [!WARNING]
> **已过时(Outdated)** - 经 2026-10-18 源码审查, 本文档主题标识符 `BreakQuestionFlowMap` 未在当前源代码中找到实现, 文档内容很可能已不再适用。

# BreakQuestionFlowMap

***

映射BreakQuestionFlowMap接受无符号整型集合（UIntSet）为定义域，问答流图集合（QuestionFlowMap）为值域，定义为：

    Map BreakQuestionFlowMap(&UIntSet, &QuestionFlowMap, BreakQuestionFlowMapFunction);

问答流图破坏节点映射（BreakQuestionFlowMap）按照定义域地址信息，在值域问答流图元素中释放指定位置的节点。

