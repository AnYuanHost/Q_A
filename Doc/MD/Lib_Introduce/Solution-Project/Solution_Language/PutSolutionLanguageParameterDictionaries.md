# PutSolutionLanguageParameterDictionaries

***

映射PutSolutionLanguageParameterDictionaries接受元素序偶集合（OrderedPairSet）为定义域，解决方案语言参数字典集合（SolutionLanguageParameterDictionaries）为值域，定义为：

    Map PutSolutionLanguageParameterDictionaries(&OrderedPairSet, &SolutionLanguageParameterDictionaries, PutSolutionLanguageParameterDictionariesFunction);

解决方案语言参数字典存入基本信息映射（PutSolutionLanguageParameterDictionaries）分析定义域元素序偶元素，其结构为：<UIntSet, UniversalSet>，其信息为：<地址信息，待操作信息>。按照地址信息将待操作信息写入到值域解决方案语言参数字典元素的对应位置上。

关于如何完成解决方案文件语言参数字典基本数据存入，参考[Solution_Language案例](Solution_Language_Case.md)
