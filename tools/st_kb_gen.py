# -*- coding: utf-8 -*-
"""基础集合论 / 庞杂系统集合论 知识库 spec 生成器（epi_lib 兼容声明格式）。

用法：
  python -X utf8 tools/st_kb_gen.py            # 产出两个 spec JSON
  python tools/epi_lib.py tools/st_spec.json   # 建库1
  python tools/epi_lib.py tools/esm_spec.json  # 建库2（先跑 st 拿 manifest 再生成）

两阶段：build_st() 独立可用；build_esm(manifest_path) 读 st 的 manifest
解析跨库 xref（dataXref = "<entry> <si>"）。
"""
import json, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))

# 复用 Epi_Schema 通用质性（SI 稳定）：localize() 认 display-zh=786464
Q_OF_TYPE = 786462
Q_STABLE_ID = 786463
Q_DISPLAY_ZH = 786464
Q_DOC = 786466

# ═══════════════ KB1：基础集合论知识库 ═══════════════

ST_TYPES = [
    ('schema-type', '模式类型', '全部类型对象的元类型'),
    ('quality-type', '质性类型', '关系/质性对象的类型'),
    ('concept', '基本概念', '集合论基本概念条目'),
    ('operation', '运算', '集合并/交/差/补/积等运算'),
    ('relation', '关系', '属于/子集/等价/序等关系概念'),
    ('structure', '结构', '序偶/关系/映射/基数等复合构造'),
    ('axiom', '公理', '集合论公理与基本假定'),
    ('theorem', '定理', '集合恒等式、定理与原理'),
    ('method', '方法', '集合论表示、推理与证明方法'),
    ('paradox', '悖论', '朴素集合论引发的悖论'),
]

# 域内质性：(id, 中文名, 说明)
ST_QUALS = [
    ('symbol', '符号', '概念的数学记号'),
    ('formula', '公式', '形式化定义或恒等式'),
    ('example', '例', '典型实例'),
    ('member-of', '属于', '元素-集合成员关系'),
    ('subset-of', '子集于', 'A⊆B 包含关系'),
    ('operation-of', '运算于', '运算的作用对象'),
    ('property-of', '性质于', '关系满足的性质类型'),
    ('domain-of', '定义域于', '映射/关系的定义域'),
    ('range-of', '值域于', '映射/关系的值域'),
    ('compose-of', '复合于', '映射复合关系'),
    ('inverse-of', '逆于', '互逆运算/映射'),
    ('dual-of', '对偶于', '对偶定律配对'),
    ('part-of', '部分于', '所属概念域'),
    ('prerequisite', '前置于', '概念依赖的前置概念'),
    ('proves', '证明', '由公理/方法推出'),
    ('motivates', '促成', '悖论/问题推动的方法或公理化'),
    ('adapted-into', '被调整为', '基础概念在庞杂系统集合论中的对应物'),
]

# 概念对象：(id后缀, 类型, 中文名, doc, 附加puts)
# 附加puts: (质性id, kind, 值)  kind: ref=本库对象名, str=文本
ST_CONCEPTS = [
    # ── 基本概念 ──
    ('set', 'concept', '集合', '具有确定性质的对象的总体；集合论最基本的未定义概念，由外延性公理刻画：两集合相等当且仅当元素完全相同。', [('symbol', 'str', 'A, B, C…'), ('example', 'str', '{1,2,3}、自然数集 ℕ')]),
    ('element', 'concept', '元素', '构成集合的个体对象。元素自身也可以是集合（集合的集合）。', [('symbol', 'str', 'a, b, x…'), ('member-of', 'ref', 'st:c:set')]),
    ('membership', 'relation', '属于关系', '元素与集合之间的基本关系 a∈A：a 是 A 的元素。其否定为 a∉A。', [('symbol', 'str', '∈'), ('part-of', 'ref', 'st:c:set')]),
    ('empty-set', 'concept', '空集', '不含任何元素的集合，记 ∅。空集是任何集合的子集，且唯一（外延性）。', [('symbol', 'str', '∅'), ('subset-of', 'ref', 'st:c:set'), ('example', 'str', '{x | x≠x}')]),
    ('universal-set', 'concept', '全集', '当前讨论域内全部元素构成的集合，记 U 或 E；补运算相对全集定义。', [('symbol', 'str', 'U')]),
    ('singleton', 'concept', '单元素集', '恰含一个元素的集合 {a}。注意 a 与 {a} 层次不同。', [('subset-of', 'ref', 'st:c:set')]),
    ('finite-set', 'concept', '有限集', '元素个数为有限自然数的集合；|A|∈ℕ。', [('subset-of', 'ref', 'st:c:set'), ('inverse-of', 'ref', 'st:c:infinite-set')]),
    ('infinite-set', 'concept', '无限集', '非有限的集合；可与自身真子集等势（Dedekind 无穷）。', [('inverse-of', 'ref', 'st:c:finite-set')]),
    ('set-equality', 'concept', '集合相等', 'A=B 当且仅当 A⊆B 且 B⊆A——外延性的直接推论，集合证明的基本范式。', [('formula', 'str', 'A=B ⟺ A⊆B ∧ B⊆A')]),
    ('set-builder', 'method', '描述法', '以性质刻画集合 {x | P(x)}；与列举法互补。朴素描述法不加限制会引发罗素悖论。', [('motivates', 'ref', 'st:c:axiomatic-method')]),
    ('roster', 'method', '列举法', '把集合元素逐一列出 {a₁,a₂,…}；仅适用于有限集或规律明显的可数集。', []),

    # ── 包含与幂集 ──
    ('subset', 'relation', '子集', 'A⊆B：A 的每个元素都是 B 的元素。子集关系是自反、反对称、传递的偏序。', [('symbol', 'str', '⊆'), ('property-of', 'ref', 'st:c:partial-order')]),
    ('proper-subset', 'relation', '真子集', 'A⊂B：A⊆B 且 A≠B。', [('symbol', 'str', '⊂'), ('subset-of', 'ref', 'st:c:subset')]),
    ('power-set', 'structure', '幂集', 'A 的全体子集构成的集合 P(A)={S|S⊆A}；|P(A)|=2^|A|。', [('symbol', 'str', 'P(A), 2^A'), ('formula', 'str', '|P(A)| = 2^|A|'), ('part-of', 'ref', 'st:c:set')]),
    ('family', 'concept', '集族', '元素本身为集合的集合；常用指标集标记 {A_i | i∈I}。', [('subset-of', 'ref', 'st:c:set')]),

    # ── 运算 ──
    ('union', 'operation', '并集', 'A∪B={x|x∈A∨x∈B}。', [('symbol', 'str', '∪'), ('dual-of', 'ref', 'st:c:intersection')]),
    ('intersection', 'operation', '交集', 'A∩B={x|x∈A∧x∈B}。', [('symbol', 'str', '∩'), ('dual-of', 'ref', 'st:c:union')]),
    ('difference', 'operation', '差集', 'A\\B={x|x∈A∧x∉B}，亦记 A−B。', [('symbol', 'str', '\\, −')]),
    ('complement', 'operation', '补集', 'Ā=U\\A={x|x∉A}，相对全集取补。', [('symbol', 'str', '∁, ¯'), ('operation-of', 'ref', 'st:c:universal-set')]),
    ('symmetric-difference', 'operation', '对称差', 'A⊕B=(A\\B)∪(B\\A)={x|x∈A⊕x∈B}。', [('symbol', 'str', '⊕, △'), ('formula', 'str', 'A⊕B=(A∪B)\\(A∩B)')]),
    ('cartesian-product', 'operation', '笛卡尔积', 'A×B={⟨a,b⟩|a∈A∧b∈B}，全体序偶的集合；关系与映射的载体。', [('symbol', 'str', '×'), ('operation-of', 'ref', 'st:c:ordered-pair')]),

    # ── 序偶与结构 ──
    ('ordered-pair', 'structure', '序偶', '⟨a,b⟩：有顺序的二元组，⟨a,b⟩=⟨c,d⟩ ⟺ a=c∧b=d。Kuratowski 定义 {{a},{a,b}} 将其归约为集合。', [('formula', 'str', '⟨a,b⟩ ≜ {{a},{a,b}}'), ('part-of', 'ref', 'st:c:cartesian-product')]),
    ('n-tuple', 'structure', 'n元组', '序偶的递归推广 ⟨a₁,…,aₙ⟩；A₁×…×Aₙ 的元素。', [('prerequisite', 'ref', 'st:c:ordered-pair')]),
    ('binary-relation', 'structure', '二元关系', 'R⊆A×B：序偶的集合；⟨a,b⟩∈R 记 aRb。含定义域 dom(R) 与值域 ran(R)。', [('subset-of', 'ref', 'st:c:cartesian-product')]),
    ('equivalence-relation', 'structure', '等价关系', '满足自反、对称、传递的关系；把集合分割成互不相交的等价类。', [('property-of', 'ref', 'st:c:binary-relation'), ('proves', 'ref', 'st:c:partition')]),
    ('equivalence-class', 'structure', '等价类', '[a]={x|xRa}：与 a 等价的所有元素；两等价类或等或交空。', [('part-of', 'ref', 'st:c:equivalence-relation')]),
    ('partition', 'structure', '划分', '把集合分成非空、两两不交、并为全集的子集族；与等价关系一一对应（基本定理）。', [('proves', 'ref', 'st:c:equivalence-relation')]),
    ('partial-order', 'structure', '偏序关系', '自反、反对称、传递的关系（≤, ⊆）；偏序集中可有不可比元素。', [('property-of', 'ref', 'st:c:binary-relation')]),
    ('total-order', 'structure', '全序关系', '任意两元可比的偏序；良序是其任意非空子集有最小元的特例。', [('subset-of', 'ref', 'st:c:partial-order')]),
    ('hasse-diagram', 'method', '哈斯图', '偏序关系的无环简图：省自反边与传递边，仅画覆盖关系。', [('part-of', 'ref', 'st:c:partial-order')]),
    ('function', 'structure', '映射（函数）', 'f:A→B 是单值关系：每个定义域元素恰映一个值域元素。含定义域、陪域、像 f(A)、原像 f⁻¹(B)。', [('subset-of', 'ref', 'st:c:binary-relation'), ('domain-of', 'ref', 'st:c:set'), ('range-of', 'ref', 'st:c:set')]),
    ('injection', 'structure', '单射', 'x₁≠x₂ ⟹ f(x₁)≠f(x₂)；定义域元素与像一一对应。', [('property-of', 'ref', 'st:c:function')]),
    ('surjection', 'structure', '满射', 'f(A)=B：陪域每个元素都有原像。', [('property-of', 'ref', 'st:c:function')]),
    ('bijection', 'structure', '双射', '既单且满的映射；存在逆映射 ⟺ 双射，建立两集合等势。', [('property-of', 'ref', 'st:c:function'), ('proves', 'ref', 'st:c:equipotent')]),
    ('composition', 'operation', '映射复合', '(g∘f)(x)=g(f(x))：先 f 后 g；复合保持单射/满射/双射性。', [('symbol', 'str', '∘'), ('operation-of', 'ref', 'st:c:function')]),
    ('inverse-map', 'structure', '逆映射', 'f⁻¹:B→A 满足 f⁻¹∘f=id；存在当且仅当 f 双射。', [('inverse-of', 'ref', 'st:c:function')]),
    ('characteristic-function', 'structure', '特征函数', 'χ_A(x)=1 当 x∈A 否则 0；子集与 {0,1} 值映射一一对应，把集合运算代数化。', [('domain-of', 'ref', 'st:c:universal-set')]),
    ('sequence', 'structure', '序列', '定义域为 ℕ（或其前段）的映射 a:ℕ→A；有限长序列即 n 元组的推广。', [('subset-of', 'ref', 'st:c:function'), ('prerequisite', 'ref', 'st:c:n-tuple')]),

    # ── 基数 ──
    ('cardinality', 'structure', '基数（势）', '|A|：集合元素个数的抽象；经双射比较大小而非计数。', [('symbol', 'str', '|A|, card A')]),
    ('equipotent', 'relation', '等势', '|A|=|B| ⟺ 存在双射 A↔B；无限集可与真子集等势。', [('property-of', 'ref', 'st:c:bijection')]),
    ('countable-set', 'concept', '可数集', '与 ℕ 的某子集等势的集合；可数无限=ℵ₀，ℕ×ℕ、ℚ 均可数。', [('subset-of', 'ref', 'st:c:infinite-set'), ('symbol', 'str', 'ℵ₀')]),
    ('uncountable-set', 'concept', '不可数集', '基数大于 ℵ₀ 的集合；ℝ 不可数（Cantor 对角线法），|ℝ|=2^ℵ₀。', [('proves', 'ref', 'st:c:power-set')]),

    # ── 公理与定律 ──
    ('extensionality', 'axiom', '外延性公理', '∀x(x∈A⟺x∈B) ⟹ A=B：集合完全由元素决定，无关构造方式。', [('proves', 'ref', 'st:c:set-equality')]),
    ('idempotent-law', 'theorem', '幂等律', 'A∪A=A，A∩A=A。', [('formula', 'str', 'A∪A=A；A∩A=A')]),
    ('commutative-law', 'theorem', '交换律', 'A∪B=B∪A，A∩B=B∩A，A⊕B=B⊕A。', []),
    ('associative-law', 'theorem', '结合律', '(A∪B)∪C=A∪(B∪C)，交与对称差同理——可无括号连写。', []),
    ('distributive-law', 'theorem', '分配律', 'A∪(B∩C)=(A∪B)∩(A∪C)，A∩(B∪C)=(A∩B)∪(A∩C)。', [('dual-of', 'ref', 'st:c:distributive-law')]),
    ('identity-law', 'theorem', '同一律', 'A∪∅=A，A∩U=A：∅ 是并的单位元，U 是交的单位元。', []),
    ('domination-law', 'theorem', '零律', 'A∪U=U，A∩∅=∅。', []),
    ('complement-law', 'theorem', '补律', 'A∪Ā=U，A∩Ā=∅；Ā 的唯一性由外延性保证。', [('operation-of', 'ref', 'st:c:complement')]),
    ('involution-law', 'theorem', '对合律', 'Ā=A：补的补还原（双重否定）。', [('operation-of', 'ref', 'st:c:complement')]),
    ('de-morgan-law', 'theorem', '德摩根律', '(A∪B)̄=Ā∩B̄，(A∩B)̄=Ā∪B̄；并对偶为交。', [('dual-of', 'ref', 'st:c:de-morgan-law'), ('operation-of', 'ref', 'st:c:complement')]),
    ('absorption-law', 'theorem', '吸收律', 'A∪(A∩B)=A，A∩(A∪B)=A。', []),
    ('inclusion-exclusion', 'theorem', '容斥原理', '|A∪B|=|A|+|B|−|A∩B|；有限集计数的基本工具，可推广至 n 集。', [('formula', 'str', '|A∪B|=|A|+|B|−|A∩B|'), ('part-of', 'ref', 'st:c:cardinality')]),

    # ── 方法与悖论 ──
    ('venn-diagram', 'method', '文氏图', '以闭合曲线图示集合及运算关系；验证恒等式的直观工具（≤3 集实用）。', []),
    ('induction', 'method', '数学归纳法', 'P(0)∧(P(k)⟹P(k+1)) ⟹ ∀n P(n)；自然数上证明的基本模式。', []),
    ('recursive-definition', 'method', '递归定义', '基例+递归步定义集合/序列；结构归纳法的对偶。', [('prerequisite', 'ref', 'st:c:induction')]),
    ('axiomatic-method', 'method', '公理化方法', 'ZFC 等公理系统限定"集合"的合法构造，规避朴素概括的悖论。', [('motivates', 'ref', 'st:c:russell-paradox')]),
    ('russell-paradox', 'paradox', '罗素悖论', 'R={x|x∉x}：R∈R⟺R∉R，暴露朴素描述法的自相矛盾，直接促成公理化集合论。', [('motivates', 'ref', 'st:c:axiomatic-method')]),
]

# ═══════════════ KB2：庞杂系统集合论知识库 ═══════════════

ESM_TYPES = [
    ('schema-type', '模式类型', '全部类型对象的元类型'),
    ('quality-type', '质性类型', '关系/质性对象的类型'),
    ('primitive', 'ESM原语', 'Element/Set/Map 三基元及其特化'),
    ('collection', '集合类', '内核集合类型（UniversalSet/UIntSet/…）'),
    ('composite', '复合构造', '序偶/序列/序偶表等组合结构'),
    ('map-entity', '映射实体', '内核映射与可执行映射'),
    ('intentionality', '意向性结构', '质性/质料/意向性对象/网络'),
    ('environment', '环境', '语境/检索器/超索引环境设施'),
    ('knowledge', '知识组织', '知识库登记/挂载/符号表'),
    ('solution', '解决方案', '脚本节点/流图/参数/档案'),
    ('runtime', '运行时', '零轮询机/守护/交换/自举'),
    ('adaptation', '调整规则', '基础集合论→ESM 的概念调整条目'),
]

ESM_QUALS = [
    ('adapted-from', '调整自', '本概念调整自基础集合论知识库中的哪个概念（跨库引用）'),
    ('adjustment', '调整说明', '相对基础概念的具体改动：维度/载体/语义侧重'),
    ('kernel-symbol', '内核符号', '内核 C++ 实体/服务 op 名'),
    ('esm-role', 'ESM角色', '在 ESM 架构中的角色（原语/容器/质性/质料/执行体…）'),
    ('binds-set', '绑定集合', '该映射的定义域/值域绑定的内核集合'),
    ('executes', '执行', '该运行实体执行的脚本/服务操作'),
    ('persists-as', '持久化为', '对象落盘形态（<SI>.txt / merged.txt / CannedData 流）'),
    ('segment-of', '段属', '所属语境段/超索引区间'),
]

# (id, 类型, 中文名, doc, adapted_from(st 对象 id 或 None), adjustment, kernel符号, 附加puts)
ESM_CONCEPTS = [
    # ── 三基元 ──
    ('element', 'primitive', '元素 Element', 'ESM 第一基元：带类型封装的通用数据载体（UInt/Char/Bool/Bytes/序偶/集合/映射均可封入），所有信息与结构的最终落脚点。', 'element', '从"集合的成员"调整为"自成一体的通用数据单元"：元素先于集合存在，集合只是元素的类型谓词归属。', 'Q_A::Element', [('esm-role', 'str', '原语·载体')]),
    ('set', 'primitive', '集合 Set', 'ESM 第二基元：以类型谓词圈定元素的归属范围，本质=元素封装信息的类型判定，而非外延列举。', 'set', '从"元素的外延总体"调整为"类型谓词"：成员资格由元素封装类型决定（ElementSetTest），非逐一列举。', 'Q_A::Set / ElementSetTest', [('esm-role', 'str', '原语·类型谓词')]),
    ('map', 'primitive', '映射 Map', 'ESM 第三基元：Map(&DomainSet,&RangeSet,Fn) 三件套——定义域集合、值域集合、函数体；一切可执行操作的抽象。', 'function', '从"单值关系"调整为"绑定双集合+函数体的可执行实体"：定义域/值域不是任意集合而是内核集合类型，执行即元素级变换。', 'Q_A::Map', [('esm-role', 'str', '原语·执行体'), ('binds-set', 'ref', 'esm:c:map-set')]),
    ('empty-element', 'primitive', '空元素 EmptyElement', '成员清零的静态空元素：映射槽位的标准填充物，"无输入/无输出"的统一表达。', 'empty-set', '从"没有元素的集合"调整为"元素层的零值常元"：空元素是元素不是集合，与空集 NullSet 分属两层。', 'EmptyElement', [('esm-role', 'str', '常元·占位')]),
    ('empty-map', 'primitive', '空映射 EmptyMap', '不执行任何操作的占位映射，用于填充映射槽。', None, 'ESM 新增：基础集合论无对应，相当于映射层的空元素。', 'EmptyMap', []),

    # ── 集合类 ──
    ('universal-set', 'collection', '全集集合 UniversalSet', '被所有元素属于的集合：任何元素均为其成员，是"任意元素"的类型签名。', 'universal-set', '沿用全集语义，但成员资格=无类型限制（一切元素属于它）。', 'UniversalSet', []),
    ('null-set', 'collection', '空集 NullSet', '不被任何元素属于的集合：映射槽中表达"无可接收类型"。', 'empty-set', '沿用空集语义，用作类型谓词而非容器。', 'NullSet', []),
    ('null-element-set', 'collection', '空元素集合 NullElementSet', '仅被空元素 EmptyElement 属于的集合：定义域写 EmptyElement 的映射即绑定它。', 'singleton', '从"恰含一元的集合"特化为"恰含空元素一元的集合"。', 'NullElementSet', []),
    ('uint-set', 'collection', '无符号整型集合 UIntSet', '全体封装 unsigned int 的元素；Math 运算的定义域/值域签名。', None, '对应离散数学的自然数/整数集，限定为机器无符号整型。', 'UIntSet', []),
    ('bool-set', 'collection', '布尔类型集合 BoolSet', '全体封装布尔值的元素。', None, '对应 {0,1} 值集/真值集。', 'BoolSet', []),
    ('char-set', 'collection', '字符类型集合 CharSet', '全体封装字符值的元素。', None, '对应字符集/字母表。', 'CharSet', []),
    ('fstream-set', 'collection', '文件流集合 FstreamSet', '全体封装文件流的元素；持久化读写的类型签名。', None, 'ESM 新增：把 IO 资源提升为集合类型参与映射签名。', 'FstreamSet', []),
    ('set-set', 'collection', '集合集合 SetSet', '全体封装集合信息的元素；"集合本身作为元素"的入口，使集合可再入集合。', 'family', '从"集族"调整为"集合型元素的总类"：集合被封装为元素后再被归类。', 'SetSet', []),
    ('map-set', 'collection', '映射集合 MapSet', '全体封装映射信息的元素；映射因此可被集合收纳、被映射操作（映射的映射可行）。', 'function', '函数集概念的类型化：映射被封装为元素后可作为定义域/值域成员。', 'MapSet', []),
    ('active-map-set', 'collection', '可执行映射集合 ActiveMapSet', '全体可执行映射元素：待执行映射的三元序列封装，交由 ActiveMapExecute 展开执行。', 'function', '从映射集再细化：不仅可枚举，且带执行语义（映射+参数+上下文）。', 'ActiveMapSet', []),
    ('ordered-pair-set', 'collection', '序偶集合 OrderedPairSet', '全体序偶元素；二元关系/双参数映射定义域的类型签名。', 'cartesian-product', '从"全体序偶的笛卡尔积"调整为"序偶元素的类型类"：不关心来自哪个 A×B，只看是不是序偶。', 'OrderedPairSet', []),
    ('element-order-set', 'collection', '元素序列集合 ElementOrderSet', '全体元素序列元素；变长参数表/记录的类型签名。', 'sequence', '从"ℕ 上的映射"调整为"定长元素数组"：序列即元素槽位组，下标访问。', 'ElementOrderSet', []),
    ('eoindex-pair-set', 'collection', '元素序列索引序偶集合 ElementOrderIndexPairSet', '全体 <元素序列, UInt> 序偶；按下标取/存元素的操作签名。', 'ordered-pair', '序偶特化：左位固定为元素序列、右位固定为无符号整型地址。', 'ElementOrderIndexPairSet', []),

    # ── 复合构造 ──
    ('ordered-pair', 'composite', '序偶 OrderedPair', '第一/第二元素两槽位的元素；序偶的读取/写入经 Get/PutPairElement 映射。', 'ordered-pair', '沿用序偶语义，但实现为元素内的双槽位而非 Kuratowski 集合归约。', 'OrderedPair', []),
    ('element-order', 'composite', '元素序列 ElementOrder', '定长元素槽位组；承载参数表、序偶表、对象槽序列，是内核最通用的复合结构。', 'n-tuple', '从 n元组推广为"地址可寻的元素槽数组"，长度即槽数，靠 ElementOrderIndexPair 访问。', 'ElementOrder', []),
    ('eoindex-pair', 'composite', '元素序列索引序偶 ElementOrderIndexPair', '<序列, 地址> 序偶：序列元素随机访问的请求结构。', 'ordered-pair', '序偶的领域特化实例。', 'ElementOrderIndexPair', []),
    ('super-index', 'composite', '超索引 SuperIndex', '对象/槽位的全局地址：段基<<16|槽号，知识库内对象与槽的唯一标识。', None, '对应"索引函数/键"，但编码为 UInt 地址参与一切持久化与跨语境引用。', 'SuperIndex', []),
    ('quality-matter-pair', 'composite', '质性质料序偶', '<质性, 质料> 对：意向性对象信息的基本单元——左位语义角色（这是什么关系），右位值（值是什么）。', 'ordered-pair', '序偶的语义化分工：左位固定为质性（关系类型）、右位固定为质料（值）。', 'Q/M pair', [('esm-role', 'str', '质性|质料')]),
    ('isid-record', 'composite', 'ISID 区间记录', '占用区间表 [区间数,{起,末}×n]：库内已注册超索引的位图化清单。', None, '集合的区间表示：用区间族压缩表达已占用 SI 集合。', 'ISID', []),

    # ── 意向性结构 ──
    ('quality', 'intentionality', '质性 Quality', '序偶左位的语义角色对象："这是什么关系/属性"；任意对象 SI 都可充任质性——对象即质性是网络生成的机制。', 'binary-relation', '从"关系"降维为"关系类型的标记位"：质性自身也是意向性对象，可再发起意向性。', 'quality super-index', []),
    ('matter', 'intentionality', '质料 Matter', '序偶右位的值位：文本流/数值/SI 引用/序列化数据等一切信息的统一落点。', 'function', '从"值域"调整为"值的具体载体"：信息永远落质料位，不落质性位。', 'matter / CannedData', []),
    ('intentionality-object', 'intentionality', '意向性对象 IntentionalityObject', '<意向性类型超索引, 信息元素> 序偶表：知识库持久化的基本单元，全部知识以此形态存取。', 'binary-relation', '从"序偶集合"调整为"质性质料序偶表"：对象即其全部槽对的聚合。', 'IntentionalityObject', [('persists-as', 'str', 'KRS/<Lib>_KRS/<SI>.txt')]),
    ('intentionality', 'intentionality', '意向性 Intentionality', '对象经质性发起指向的递归关系：知识的本质是"关于某物的某断言"的链式指向。', 'binary-relation', '从静态关系提升为"递归发起的指向动作"——网络由发起构成而非堆积。', 'Intentionality', []),
    ('intentionality-network', 'intentionality', '意向性网络', '全体意向性对象经质性质料链相互指向形成的有向图；知识库的目的=足够庞大复杂的意向性网络。', None, '对应有向图：顶点=对象，边=质性，边端值=质料。', 'intentionality network', []),
    ('canned-data', 'intentionality', '数据质料 CannedData', '通用数据载荷质性（槽位 2）：序列化字节流的标准落点，符号表/档案都经它承载。', None, '', 'CannedData=2', []),
    ('show-stream', 'intentionality', '显示名 ShowStream', '显示名质性（槽位 4）：对象名称的标准落点，中文化改写即作用此槽。', None, '', 'ShowStream=4', []),

    # ── 环境 ──
    ('context', 'environment', '语境 Context', '一套元素环境与挂载关系的运行域：每知识库挂载为一个语境段，对象是语境内元素。', 'universal-set', '从"全集/论域"调整为"运行期论域"：语境圈定讨论范围，跨语境引用须显式 xref。', 'Context', []),
    ('ees', 'environment', '元素环境检索器 EES', 'ElementEnvironmentSearcher：语境内元素的检索结构，Login/Put/Get/Remove 的对象级存取接口。', 'function', '从"索引函数"调整为"活的检索环境"：随增删改维护，非静态查表。', 'ElementEnvironmentSearcher', []),
    ('sub-ees', 'environment', '子检索器 SubEES', '知识库语境下的存储检索分支：库对象实际落在 SubEES 超索引空间。', 'subset', '检索器的子结构对应子集。', 'SubEES', []),
    ('environment-order', 'environment', '环境序 Environment Order', '语境内核心设施的固定槽位序列（CoreKRSDictionaries/CoreKRSManager 等命名位）。', 'n-tuple', '元素序列的固定语义化：槽位号=设施角色。', 'Environment::Order', []),

    # ── 知识组织 ──
    ('krs', 'knowledge', '知识库 KRS', '经登记挂载的意向性对象集合：每库一目录、一段超索引空间、一张字典登记项，自身即插件。', 'family', '从"集族"调整为"带登记/挂载语义的持久化对象域"：库=有生命周期的知识容器。', 'KRS', []),
    ('krs-entry', 'knowledge', '知识库登记项', 'CoreKRSDictionaries 中的一行：名称/目录/偏移/语境/依赖序/基础信息槽，库的系统级档案。', None, '库的"登记表单元"，类似映射表条目。', 'CoreKRSDictionaries entry', []),
    ('krs-mount', 'knowledge', '知识库挂载', '登记项→语境段的装入动作：构建语境分支、扫基础信息、绑定符号表，使库对象可被检索。', 'function', '对应"装载/实例化映射"：登记是声明，挂载是生效。', 'CoreKRSMountServiceFunction', []),
    ('depend-order', 'knowledge', '依赖序 DependOrder', '登记项声明的挂载前置序：保证依赖库先挂（自举先于使用者），偏序的拓扑执行。', 'partial-order', '偏序的工程化：依赖偏序决定挂载拓扑序。', 'CoreKRSD_DependOrder', []),
    ('base-information', 'knowledge', '知识库基础信息实例', '库内标记 E_Belong_S→CoreKRSBaseInformation 的对象：挂载时被扫描装填进登记项，库对外能力的锚点。', None, '库的"能力声明对象"。', 'CoreKRSBaseInformation=77', []),
    ('map-table', 'knowledge', '通用映射检索符号表', '基础信息实例挂接的符号表（质性 76）：映射键→CannedData 条目，库对外映射能力的检索面。', 'function', '对应"键→映射"的函数表。', 'CoreKRSMapTable=76', []),
    ('manual', 'knowledge', '意向性对象手册', '库目录下的手册文件：|SI|名称|描述| 全量表与库内对象一一对应，人工修订以 * 锁定。', None, '库的可读镜像文档。', 'krs_manual_gen.py', []),

    # ── 解决方案 ──
    ('solution-node', 'solution', '解决方案节点', '.lan 四段式语句（映射/定义域/值域/状态）：对映射的一次调用描述。', 'function', '从"函数调用"调整为"声明式节点"：不直接执行，由引擎按状态推进兑现。', '.lan node', []),
    ('node-domain', 'solution', '节点定义域段', '节点第二段：EmptyElement / 单名 / ( A B … ) 集合字面量，按定义域集合形状绑定输入。', 'function', '定义域段=定义域集合元素的构造描述：PairSet 可 1/2、OrderSet 变长。', 'domain segment', []),
    ('node-range', 'solution', '节点值域段', '节点第三段：接收输出的元素名（NullElementSet 值域恰一名）或 EmptyElement 丢弃。', 'function', '值域段=值域集合元素的接收名绑定。', 'range segment', []),
    ('node-state', 'solution', '节点状态', '第四段状态词：Tractable/Pending/Untractable/TraUntractable——可解/待定/不可解/已处理不可解，驱动执行序。', None, '对应命题真值的四值扩充：可解性+处理态。', 'Tractable/Pending/Untractable/TraUntractable', []),
    ('graph-pair', 'solution', '前后图对', '.lan 顶层 { 前图 } { 后图 } 结构：声明区与执行区的配对。', 'ordered-pair', '两图即序偶：前图声明、后图执行。', '{ } { }', []),
    ('parallel-block', 'solution', '并行块', '[ ] 内的兄弟节点组：同波次可并行兑现的节点集合，连续 [] 段合并同层。', 'subset', '并行块=无先后的子集（集合的无序性即并行性）。', '[ ]', []),
    ('pi-param', 'solution', '参数表 .pi', '五字段参数登记（名/类型/基础信息/语境/状态）；Login 参数只生成注册名不初始化值。', 'characteristic-function', '参数表=节点引用的全部元素的登记函数：名字→类型属性。', '.pi', []),
    ('question-flow', 'solution', '问答流图', '节点经前置链/状态推进形成的有向执行图：QAFMSMI/NSI/ILI/DI 四件套持久化。', None, '对应有向图+偏序推进：状态词刻画节点序。', 'QuestionFlow', []),
    ('solution-archive', 'solution', '解决方案档案', '编译后的解决方案经 SolutionArchive 序列化入库存档，可跨语境读回执行。', None, '对应序列化函数：图结构→字节流→图结构。', 'SolutionArchiveReadFromFolder', []),

    # ── 运行时 ──
    ('polling-driven-zero', 'runtime', '零轮询机 KRSPollingDrivenZero', '主循环按波次推进问答流图的执行引擎：每轮扫描可解节点派单执行，空轮收敛。', None, '对应有限状态转移系统：状态=节点状态集，转移=映射兑现。', 'KRSPollingDrivenZero', [('executes', 'str', '波次推进 step')]),
    ('service-daemon', 'runtime', '服务守护 ServiceDaemon', '--daemon 常驻进程：初始化内核环境、挂载知识库、认领服务交换请求。', None, '环境的常驻化：把内核语境变成可寻址服务。', 'Service_Base.exe --daemon', []),
    ('service-exchange', 'runtime', '服务交换 Service_Exchange', 'requests/<seq>.req ↔ responses/<seq>.rsp 文件对：宿主与内核的异步消息通道。', 'ordered-pair', '请求-响应即序偶：一一配对的消息结构。', 'KRS/Service_Exchange', []),
    ('bootstrap', 'runtime', '自举构建 Bootstrap', '以已有映射构造新能力的引导过程：启发性父任务挂起→字典捕获→解法替换→再入。', 'recursive-definition', '从递归定义提升为"运行时自我构造"：基例=内核原语，递归步=解法替换。', 'Bootstrap_Base', []),
    ('workshop', 'runtime', '工作坊 Workshop', '解决方案的构建/调试环境：沙盒语境、步进调试、变量侧栏的宿主。', None, '对应"构造环境"：解决方案在此被装配而非仅执行。', 'Workshop_KRS', []),
    ('ums', 'runtime', '统一映射检索 UMS', 'SvcUMSCall/UMS 注册面：按名解析已登记映射（SvcPMapTable + 各库字典挂接）。', 'function', '映射名→映射体的检索函数。', 'SvcUMSCall', []),
]

# 对应规则总表对象（adaptation 类型）：每个调整条目=一个对象
ESM_ADAPT_RULES = [
    ('rule-element', '元素→元素 Element', '元素从集合成员升格为独立数据单元：先元素后集合。'),
    ('rule-set', '集合→集合 Set', '集合从外延总体变为类型谓词：成员资格=封装类型判定。'),
    ('rule-map', '映射→映射 Map', '映射三件套实体化：DomainSet+RangeSet+Function 绑定后才是可执行体。'),
    ('rule-pair', '序偶→序偶 OrderedPair', '序偶从 Kuratowski 集合归约变为元素双槽位实现。'),
    ('rule-order', 'n元组→元素序列 ElementOrder', '序列从 ℕ 上映射变为定长槽位数组，索引序偶寻址。'),
    ('rule-empty', '空集→空元素/空集/空元素集三层', '空的概念分裂为三层：元素层 EmptyElement、集合层 NullSet、单例层 NullElementSet。'),
    ('rule-product', '笛卡尔积→序偶集合 OrderedPairSet', '积集失去因子信息：OrderedPairSet 是所有序偶的类型类，不再区分 A×B。'),
    ('rule-family', '集族/函数集→SetSet/MapSet', '集合与映射被封装为元素后重新入集：一切皆可元素化再归类。'),
    ('rule-context', '全集→语境 Context', '全集从静态论域变为可挂载的运行语境：多语境并存，跨语境走 xref。'),
    ('rule-partition', '划分→语境段/超索引区间', 'SI 空间按 64K 段划分，每库占一段；占用区间以 ISID 区间族表示。'),
    ('rule-intentionality', '关系→意向性（质性质料）', '二元关系语义化为 <质性,质料>：左位角色右位值，对象=序偶表、对象即质性。'),
    ('rule-exec', '函数调用→节点+状态机', '调用不再即时：四段节点声明+状态词，由零轮询机按波次兑现。'),
]

# ═══════════════ 生成逻辑 ═══════════════

def std_puts(name, zh, doc, type_name):
    return [
        {'obj': name, 'q': Q_OF_TYPE, 'dataSI': type_name},
        {'obj': name, 'q': Q_DISPLAY_ZH, 'data': zh},
        {'obj': name, 'q': Q_DOC, 'data': doc},
        {'obj': name, 'q': Q_STABLE_ID, 'data': name},
    ]

def build_st(path=None):
    spec = {'lib': {'name': '基础集合论知识库',
                    'folder': '..\\..\\KRS\\SetTheory_KRS',
                    'offset': 0x260000},
            'objects': [], 'puts': []}
    objs, puts = spec['objects'], spec['puts']
    for tid, zh, doc in ST_TYPES:
        n = 'st:type:%s' % tid
        objs.append({'id': tid, 'name': n})
        puts += std_puts(n, zh, doc, 'st:type:schema-type')
    for qid, zh, doc in ST_QUALS:
        n = 'st:q:%s' % qid
        objs.append({'id': qid, 'name': n})
        puts += std_puts(n, zh, doc, 'st:type:quality-type')
    for cid, typ, zh, doc, extra in ST_CONCEPTS:
        n = 'st:c:%s' % cid
        objs.append({'id': cid, 'name': n})
        puts += std_puts(n, zh, doc, 'st:type:%s' % typ)
        for qid, kind, val in extra:
            p = {'obj': n, 'q': 'st:q:%s' % qid}
            if kind == 'ref':
                p['dataSI'] = 'st:c:%s' % val if not val.startswith('st:') else val
            else:
                p['data'] = val
            puts.append(p)
    if path:
        json.dump(spec, open(path, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
        print('wrote %s objects=%d puts=%d' % (path, len(objs), len(puts)))
    return spec

def build_esm(st_manifest_path, path=None):
    m = json.load(open(st_manifest_path, encoding='utf-8'))
    st_entry, st_si = m['entry'], m['si']
    xref = lambda sid: '%s %s' % (st_entry, st_si[sid])
    spec = {'lib': {'name': '庞杂系统集合论知识库',
                    'folder': '..\\..\\KRS\\MiscSetTheory_KRS',
                    'offset': 0x270000},
            'objects': [], 'puts': []}
    objs, puts = spec['objects'], spec['puts']
    for tid, zh, doc in ESM_TYPES:
        n = 'esm:type:%s' % tid
        objs.append({'id': tid, 'name': n})
        puts += std_puts(n, zh, doc, 'esm:type:schema-type')
    for qid, zh, doc in ESM_QUALS:
        n = 'esm:q:%s' % qid
        objs.append({'id': qid, 'name': n})
        puts += std_puts(n, zh, doc, 'esm:type:quality-type')
    for cid, typ, zh, doc, ref_id, adj, ksym, extra in ESM_CONCEPTS:
        n = 'esm:c:%s' % cid
        objs.append({'id': cid, 'name': n})
        puts += std_puts(n, zh, doc, 'esm:type:%s' % typ)
        if ref_id:
            puts.append({'obj': n, 'q': 'esm:q:adapted-from', 'dataXref': xref(ref_id)})
        if adj:
            puts.append({'obj': n, 'q': 'esm:q:adjustment', 'data': adj})
        if ksym:
            puts.append({'obj': n, 'q': 'esm:q:kernel-symbol', 'data': ksym})
        for qid, kind, val in extra:
            p = {'obj': n, 'q': 'esm:q:%s' % qid}
            if kind == 'ref':
                p['dataSI'] = 'esm:c:%s' % val if not val.startswith('esm:') else val
            else:
                p['data'] = val
            puts.append(p)
    for rid, zh, doc in ESM_ADAPT_RULES:
        n = 'esm:rule:%s' % rid
        objs.append({'id': rid, 'name': n})
        puts += std_puts(n, zh, doc, 'esm:type:adaptation')
    if path:
        json.dump(spec, open(path, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
        print('wrote %s objects=%d puts=%d' % (path, len(objs), len(puts)))
    return spec

if __name__ == '__main__':
    mode = sys.argv[1] if len(sys.argv) > 1 else 'all'
    if mode in ('st', 'all'):
        build_st(os.path.join(HERE, 'st_spec.json'))
    if mode in ('esm', 'all'):
        mp = os.path.join(HERE, 'st_spec.json.manifest.json')
        if not os.path.exists(mp):
            print('manifest 缺失，先构建 st：python tools/epi_lib.py tools/st_spec.json')
            sys.exit(2)
        build_esm(mp, os.path.join(HERE, 'esm_spec.json'))
