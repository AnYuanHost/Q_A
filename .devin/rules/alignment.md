# 强制对齐标准（Alignment Contract）

本文件是**强制**的。凡涉及下列特征的结构，动手改代码前必须先完成本文件
规定的对齐验算；验算不通过不允许修改。

存在的理由：本项目的历史故障里，绝大多数不是"算法写错"，而是
**同一个概念在两个地方用了两套坐标/两套语义/两套名字**。
每一处都表现为"表是空的""值是垃圾""参数绑不上"，而真正错的是口径。

---

## 0. 总则：任何"跨边界"的传递都必须先证明对齐

一条数据从 A 传到 B 时，以下五件事**全部**要一一对应，缺一项就是隐患：

| # | 对齐项 | 不对齐时的表现 |
|---|---|---|
| 1 | **槽位**（第几槽） | 读到别的字段（常表现为"值合理但不对") |
| 2 | **坐标系**（行/页/扁平槽） | 只有少数行"偶然对齐"，其余全空 |
| 3 | **单位**（字节 / 元素个数） | 边界算大或算小，越界写或提前退出 |
| 4 | **语义**（赋值/转移/清零是否释放） | 悬空、双重释放、看似交换实则清空 |
| 5 | **名字**（键名/语境名/加工名） | 建好了但没人能读到 |

**判定口径：只要 A 与 B 是不同函数/不同时期/不同结构，就默认不对齐，
必须验算后才可认为对齐。** 不允许"名字看起来一样所以应该一样"。

---

## 1. 结构槽位对齐（slot）

### 强制要求

**改任何槽号常量之前，必须先用探针量出 `GetEleOrderSize(Domain)`
和每个候选槽的 `KeySpace` / 子项数。**

### 为什么（真实事故）

把 `SolutionFactoryConstructRealityInformationFunction` 里的
`Domain[1]`/`Domain[2]` 改成 `Domain[2]`/`Domain[3]`，理由是该结构
"应该是 7 槽的 `SolutionLanguageExplainManager`，所以错位一格"。
实测：

```
[SFD] domN=3 d1ks=1 d2ks=1 d3ks=0     ← 只有 3 槽，Domain[3] 不存在
```

结果越界访问 `0xC0000005`，`ok=False`，每轮从 20s 掉到 0.2s。

**根因：形参名叫 `Domain` 不代表它是 SLM。**
同名结构在不同 map 里是完全不同的东西。

### 必做验算

```cpp
fprintf(stderr, "[ALIGN] name=<形参> N=%u\n", (unsigned)GetEleOrderSize(Domain));
for (unsigned i = 0; i < GetEleOrderSize(Domain); i++) {
    Element& E = GetEleOrder(Domain, i);
    fprintf(stderr, "  [%u] ks=%p n=%u sz=%zu\n",
        i, (void*)E.KeySpace, (unsigned)GetEleOrderSize(E), E.Size);
}
```

**读数与假设不符时，改假设，不改代码。**

### 覆盖面

每个 `Xxx_OrderSize` 常量（`SLPD_OrderSize`、`SLCD_OrderSize`、
`BEPD_OrderSize`、`BSDM_OrderSize`、`SL_OrderSize`、`CoreKRSD_OrderSize`、
`DEM_OrderSize` …）旁边的槽号常量，都属于本条款管辖。
新增/修改槽必须同时更新：结构定义、`OrderSize`、所有读写点、Release 点。

---

## 2. 坐标系统一对齐（page / row / flat slot）

### 强制要求

**页号与槽号必须同源推导，不允许一部分用 `N / PageSize`、
另一部分用 `(N % PageSize) * OrderSize` 拼出来。**

### 标准写法（二选一，全库统一）

**扁平槽口径**（参数/语境字典当前采用）：

```
page = Index / PageSize
slot = (Index % PageSize) * OrderSize + 子槽号
```

**行口径**：

```
page  = Index / (PageSize * OrderSize)
slot  = (Index % (PageSize * OrderSize)) * OrderSize + 子槽号
```

两种都可能对，**关键是读写两端必须是同一种**。

### 为什么（真实事故）

- 字典写者 `page = Address / PageSize` 但 `slot = (Address % PageSize) * OrderSize + 域`，
  `OrderSize != 1` 时两者错位，`GetEleOrder` 无边界检查 → **堆溢出写**，
  把邻居页表踩成 `Size=3`。
- 读侧写成 `GetEleOrder(Page, N % PageSize)`，写侧是 `(N % PageSize) * OrderSize`。
  `OrderSize=7` 时只在 `N ∈ {0, 7}` 重合 —— 表现为"只有第 0 行和第 7 行有内容"。

### 必做验算

**用等差关系判定布局，不要靠数推算**：dump 页的非空行号，
若为 `0, 7, 14, 21` 则步长 = `OrderSize`，即扁平槽口径。

**小样本会骗人**：`N=0` 永远对齐，`N=OrderSize` 也可能对齐，
所以只看前两行必然误判。**至少要看到第 3 个非空项。**

---

## 3. 单位对齐（byte vs element）

### 强制要求

`GetEleOrderSize(Ele)` **已经**是元素个数：

```cpp
#define GetEleOrderSize(Ele) ((Ele).Size / sizeof(Element))
```

**禁止**再写 `GetEleOrderSize(...) / sizeof(Element)` —— 那是本仓库的高频 bug。

`Element::Size` 是**字节**；`UIntNewElementOrderFunction(N)` 的 `N` 是**个数**
（内部 `Size = sizeof(Element) * N`）。

### 判据

- 比较"索引"时用 `GetEleOrderSize`
- 比较"缓冲大小"时用 `.Size`
- 两者混用会出现"`isz=64` vs `slot=10`"这类明明越界却不崩的假安全

### 必做验算

全局扫 `GetEleOrderSize(...) / sizeof(Element)` 与 `% sizeof(Element)`
（后者合法，用于判定"是不是序"）。

---

## 4. 赋值语义对齐（|= / &= / Zero / Release）

### 强制要求（逐条背下来，不允许凭印象）

| 操作 | 行为 | 是否释放缓冲 |
|---|---|---|
| `dst \|= src` | `dst.Size = src.Size; dst.KeySpace = src.KeySpace;`（**无条件覆盖**） | **否** |
| `dst &= src` | 同上，且 `src.Size = 0; src.KeySpace = 0;`（**转移，源被置空**） | **否** |
| `ZeroElementFunction(e)` | `e.Size = 0; e.KeySpace = nullptr;` | **否** |
| `ReleaseElementFunction(e)` | `delete` 缓冲 + 清零 | **是** |
| `CopyElementFunction(s, d)` | 浅拷描述符，两者**共享**同一块 KeySpace | 否 |
| `SwapElementFunction(a, b)` | 用 `midEle` 三步 `\|=` 交换 | **否**（安全） |

### 四条推论

1. **`|=` 不是"目标空时才赋值"，它永远覆盖。** 一度按"空才赋值"理解，
   据此写的注释与判断全错。
2. **`ZeroElementFunction` 不释放。** 曾据此把 `SwapElementFunction`
   误判成悬空，差点改一处没坏的地方。
3. **`&=` 会置空源。** 任何用源作循环条件的写法都在赌"这期间没人扰动它" ——
   必须**先取值、再循环**（真实事故：页扩容丢页）。
4. **浅绑定 + `Release` = 打死对方。** `ParaPair[1] |= 语境字典` 之后
   对它 `Release`，释放的是**语境字典本身**。清临时槽只能用 `Zero`，
   而且最好连 `Zero` 都不要，直接 `|=` 覆盖。

### 必做验算

改任何赋值前，先在 `E_S_M/h.cpp/E_S_M.cpp` 里读一眼对应 `operator` 的实现。
**不读实现不下结论。**

---

## 5. 命名对齐（key / context name / mangled name）

### 强制要求

`.pi` 里语境列写 `Unlimited` 的参数，部署期会被 `[CTXALLOC]`
改名成 `<参数名>#0`，**且参数行的 `SLPD_ContextInformation` 同步改成加工名**。

因此：

- **写入语境字典**用**加工名**（`Engine#0`）
- **查语境字典**用该参数行的 `SLPD_ContextInformation`（也是加工名）
- **查参数字典**用**原始参数名**（`Engine`）
- `.lan` 节点里引用的永远是**原始参数名**

### 为什么（真实事故）

拿原始参数名 `Engine` 去二分查找语境字典，`hit` 恒为 `UINT_MAX`；
两端"看起来都在说 Engine"，实际一个是 `Engine`、一个是 `Engine#0`。

### 必做验算

三路对照探针必须是**三个不同字面量**：

```cpp
Probe("Engine");     // 参数名
Probe("Engine#0");   // 加工名
Probe("<语境列名>");  // .pi 第三列
```

任何一个为 0，就是"写在一处、读在另一处"。

---

## 6. 触发行对齐（谁改了这个字段）

### 强制要求

**任何"读到垃圾值/空值"的结论，必须先证明容器自身的不变式成立，
再谈字段级原因。**

顺序固定为：

1. **容器不变式**：页 `Size == PageSize * OrderSize * sizeof(Element)`
2. **元素形状**：行是否 `OrderSize` 槽、名字槽在不在
3. **字段语义**：目标槽 `Size` 是否符合写入函数的定义

第 1 步不成立时，第 2、3 步读数全部不可信。

### 为什么（真实事故）

页 `Size` 在 22 次读取里有 15 次是垃圾值，而 `GetEleOrderSize` 仍算出 32
（因为两者不是同一次取值）。在这个前提下反复查"槽号换算""`Sort` 搬移"，
全是无效功。修好页之后，问题一次就收窄到"写入端已正确、读侧仍空"。

### 必做验算

用**同一不变式**在每一层函数入口各打一次，靠"哪一层开始不对"逐层收窄：

```
[CTXNEW]  建库末尾
[CTXPOST] 调用返回后
[CTXTAIL] 所在函数末尾
[CTXIN]   .lan 图解析入口
[CTXPAR]  参数行解析入口   ← 到这里还好
[CTXB]    参数登录前        ← 到这里已坏
```

**打点必须用同一个不变量、同一个表达式**，换表达式跨层读数不可比。

---

## 7. 时序对齐（同一份数据在不同时刻不是同一份）

### 强制要求

**凡是"登录进有序容器后再按序号回填"的写法，一律视为错误。**

容器在 `Login`/`Sort` 后会重排行序，写入时记下的序号与之后按名命中的
序号不是同一个数（实测同一行写入侧 `row=6`、绑定侧 `hit=4`）。

正确做法二选一：

- **同一次写入带全字段**（名字 + 值一起进，由 `Sort` 整行搬移）
- **回填前按名字重新定位**

### 附带条款

`LoginSolutionLanguageContextDictionaries` 写名字时，必须**同时**写
`SLCD_SuperIndex`。只写名字会让"查得到行、读不出值"——
这个形态与"查不到行"在日志上一模一样，极难区分。

---

## 8. 验证对齐（判据必须可比）

### 强制要求

1. **改代码前先测基线。** 同一环境、同一时刻跑一次 HEAD，
   记录耗时分布与 `ok`。沙盒单轮耗时在 12s–180s 波动，
   没有基线就无法区分"改动变慢"与"环境抖动"。
2. **二进制必须确认生效。** 改 `Solution` 项目要先 `-t:Solution`
   再 `-t:Service_Base`；并同步到**所有**被读取的副本
   （`x64/Release/`、`_dbgcase/x64/Release/`），用 md5 对齐。
   `tools/dbg_converge_probe.py` 的 `find_exe()` **优先读根 `x64/Release/`**。
3. **日志文件确认对。** daemon 会把 stderr 重定向到
   `x64/Release/daemon_err.log`，不是启动器传入的 fd。
4. **`strings` 不能用来判断非 ASCII 探针是否进二进制**，直接查原始字节。
5. **单次 `ok=False` 不等于回退**：先排除残留 daemon 占用交换目录。

---

## 附一：可自动检查的部分

**每次提交前必须跑一次**（本仓库唯一强制性静态检查）：

```bash
python -X utf8 tools/align_check.py       # 只报问题；退出码 0=通过 1=有问题
python -X utf8 tools/align_check.py -v    # 附带 INFO 统计
```

不接入 `.git/hooks`（hook 不入版本控制、无法共享），
而是写在这里作为流程要求：**提交前跑、结果贴进汇报**。

| 条款 | 脚本能查什么 | 覆盖度 |
|---|---|---|
| 3 单位对齐 | `GetEleOrderSize(...) / sizeof(Element)` 重复换算 | **完全** |
| 4 赋值语义 | 同函数内「浅绑定后 `Release`」候选 | 提示级（函数边界靠正则推断，可能误报） |
| 1 结构槽位 | `Domain[<数字>]` 字面量下标（INFO） | 提示级 |

脚本**查不到**的（必须人工验算）：

- 坐标系是否两端同源（扁平槽 vs 行）
- 时序（登录后行号漂移）
- 命名（参数名 vs 加工名）
- 容器不变式是否成立
- 基线耗时、二进制是否真的生效

**"脚本 0 WARN" 不等于"对齐完成"**，它只证明历史踩过的那几个文本特征不再出现。

首次运行即发现一处真实缺陷：某注册路径把 `GetEleOrderSize` 的返回值
又除了一次 `sizeof(Element)`，元素数塌成 0，`count >= N` 恒真、
每次都在守卫处 return，路由项从未写入。注释当时还写着
"`GetEleOrderSize` 返回字节数"——**注释与宏定义直接矛盾**，
这类矛盾是排查时最该优先质疑的点。

---

## 附二：本文件与 Skill 的分工

- **本文件**：跨领域的**对齐契约**，改代码前必须过一遍的验算清单。
- **Skill**（`kernel-runtime-logic` 等）：**具体领域**的机制、
  踩过的坑、症状 → 定位 → 根因 → 修复 → 验证。

新增一条对齐类经验时：**先判断它属于哪一条契约**，
把它补进本文件对应章节的"真实事故"里；
只有在涉及新机制时才新开 Skill 条目。
---

## 9. 容器元素是"行描述符"还是"扁平槽"（本条已造成长期故障）

### 强制要求

**访问页内的子槽之前，必须先确认页里放的是什么：**
是**行的描述符**（行自己有一块 2 槽子序），还是**行槽扁平铺开的数组**。

判据只有一条：**两者都必须能读到同一个值。读不到就是取法错了。**

### 真实事故

语境字典的页，`PageSize=16` 行、每行 `SLCD_OrderSize=2` 槽。
访问超索引写成了**一步**：

```cpp
GetEleOrder(GetEleOrder(GetEleOrder(Domain,1), SLCD_Order), Address / PageSize)
    [(Address % PageSize) * SLCD_OrderSize + SLCD_SuperIndex]
```

数学上 `行偏移*2 + 1` 与"先取行、再取第 1 槽"等价，
**实测不等价**：

```
[CMP] adr=12 off=24 one=0/0000000000000000
      twoRow=32/000002290DE16260   two=2/000002290DD7E320   eq=0
```

- 一步取：**0 字节**
- 两步取：行 `Size=32`（正常的 2 槽子序），行内第 1 槽 **2 字节**

而在同一进程里逐行 dump（两步）25 行全部 `supsz=2`。

### 根因

页里存的是**行描述符**（每个 16 字节，指向自己那块 2 槽缓冲），
不是"行的槽摊平在页里"。一步取法把"行描述符"当成了"行内子槽"，
读到的是行描述符之后的下一行描述符位置，永远是空。

### 修复

```cpp
Element& Pg = GetEleOrder(GetEleOrder(GetEleOrder(Domain,1), SLCD_Order), Address / PageSize);
Element& Rw = GetEleOrder(Pg, (Address % PageSize) * SLCD_OrderSize);
Range |= GetEleOrder(Rw, SLCD_SuperIndex);      // 先取行，再取子槽
```

同一公式在 `Read` / `Get` / `Put` 三处都存在，必须一起改。

### 验证

```
[PDLS] tree node=0 mi=DbgCatchKeyedPending i=0 it(0B) l0(2B) l1(1B)
```

参数叶子 `l0` 由 **0B → 2B**，每轮耗时由 19–25s 降到 10–12s。

### 教训

**"数学等价"不等于"内存等价"。**
只要涉及"容器里装的是描述符还是元素"，就必须用两种取法各读一次比对，
`eq=1` 才算对。这条判据成本只有一行探针，却能一次性否证整条假设链。

**这个缺陷的形态是"到处都空、每个环节单独看都正常"**，
因为它不破坏任何数据，只是**永远读不对位置**。
凡是这种形态，优先怀疑"寻址"，而不是"数据"。
