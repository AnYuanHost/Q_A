> [!NOTE]
> **名称存疑** - 经 2026-10-18 源码审查, 本文档标题 `LogoutSolutionLanguageContextDictionaries` 未在源代码中找到, 最接近的实现标识符为 `LoginSolutionLanguageContextDictionaries`, `PutSolutionLanguageContextDictionaries`, 可能是文档命名错别字。

# LogoutSolutionLanguageContextDictionaries

***

映射LogoutSolutionLanguageContextDictionaries接受流集合（StreamSet）为定义域，解决方案语言语境字典集合（SolutionLanguageContextDictionaries）为值域，定义为：

    Map LogoutSolutionLangaugeContextDictionaries(&StreamSet, &SolutionLanguageConetxtDictionaries, LogoutSolutionLanguageContextDictionariesFunction);

解决方案语言语境字典注销映射（LogoutSolutionLanguageContextDictionaries）在值域解决方案语言语境字典元素上进行定义域流元素待注销信息的注销。

