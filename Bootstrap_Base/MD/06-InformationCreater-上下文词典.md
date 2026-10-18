# 06-InformationCreater——上下文词典

`InformationCreater.cpp` 提供两种**上下文字典**——为匹配/执行过程维护"当前可见的参数/符号集合"（作用域管理）。

## 数据结构

### `ContextDictionaries`（CD·上下文字典）

通用分页上下文字典——元素按地址存取。

| 槽 | 常量 | 类型 |
|---|---|---|
| 0 | `CD_Order` | 序：每页槽位存上下文元素 |
| 1 | `CD_Parameter` | 序：`<End, PageSize, ExpandSize, RetainSize>`（均 UInt） |

### `ContextActiveDictionaries`（CAD·活动上下文字典）

"当前激活"视图——只含生效中的上下文（可能为 CD 的子集视图或独立结构）。

| 槽 | 常量 | 类型 |
|---|---|---|
| 0 | `CAD_Order` | 序 |
| 1 | `CAD_Parameter` | 序：`<End>`（UInt） |

## Map API

```cpp
Map NewContextDictionaries(&NullElementSet, &NullElementSet, NewContextDictionariesFunction);
Map ReleaseContextDictionaries(&NullElementSet, &ContextDictionaries, ReleaseContextDictionariesFunction);

Map NewContextActiveDictionaries(&NullElementSet, &NullElementSet, NewContextActiveDictionariesFunction);
Map ReleaseContextActiveDictionaries(&NullElementSet, &ContextActiveDictionaries, ReleaseContextActiveDictionariesFunction);
```

### `NewContextDictionaries`

```
建 2 槽序：
  CD_Order      ← 空序（0 页）
  CD_Parameter  ← 4 元素序 <End=0, PageSize=16, ExpandSize=4, RetainSize=16>
```

（具体初值以 `InformationCreater.cpp` 中 `NewContextDictionariesFunction` 实现为准）

### `NewContextActiveDictionaries`

```
建 2 槽序：
  CAD_Order     ← 空序
  CAD_Parameter ← 1 元素序 <End=0>
```

## 用法模式

- **入作用域**：向 `CD_Order` 追加页槽 / `CAD_Order` 追加激活元素
- **出作用域**：`Release`/`Zero` 对应槽或整体
- **查询**：按地址读 `CD_Order[page][slot]`

> 与 `SolutionLanguageContextDictionaries`（SLCD）的关系：SLCD 是**解法语言级**上下文字典（在 `Solution_Language.cpp`）；`ContextDictionaries`/`ContextActiveDictionaries` 是**匹配运行期**上下文（本模块自定义）——二者结构独立但语义互补：SLCD 存脚本参数表，CD/CAD 存匹配过程中的动态上下文。

## 在匹配管线中的角色

`SMFRMFRecursionParameterTest`/`SMFRMRecursionReturn` 访问 `SMPP_Context`（CD 类型）做参数可见性检查——当参数名引用上下文变量时，先在 `SMPP_Context` 查活字典，未命中再查 `SMPP_Dictionaries`。
