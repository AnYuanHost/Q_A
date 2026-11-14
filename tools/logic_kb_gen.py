# -*- coding: utf-8 -*-
"""演绎推理知识库群（L01–L04）spec 生成器。

用法：
  python -X utf8 tools/logic_kb_gen.py            # 产出四份 spec JSON
  python tools/epi_lib.py tools/logic_l01_spec.json   # 依次建库（幂等）
  python tools/epi_lib.py tools/logic_l02_spec.json
  python tools/epi_lib.py tools/logic_l03_spec.json
  python tools/epi_lib.py tools/logic_l04_spec.json

设计依据见 Doc/项目资料/演绎推理知识库群-设计方案.md；
规则法判定期望值见 tools/logic_ref.py。
跨库质料一律 dataXref "<目标entry> <目标SI>"，不复制被依赖库对象。
"""
import json, os

HERE = os.path.dirname(os.path.abspath(__file__))

# ── 认识论模式库（Epi_Schema, entry 65791）通用质性/类型 ──
Q_OF_TYPE = 786462
Q_STABLE_ID = 786463
Q_DISPLAY_ZH = 786464
Q_DISPLAY_EN = 786465
Q_DOC = 786466
Q_GREEK = 786467
Q_DEFINES = 786470
Q_CITES = 786478
Q_PREMISE = 786481
Q_CONCLUSION = 786482
T_ARGUMENT = 786448
T_PROPOSITION = 786449
T_METHOD_CONTRACT = 786451
T_SOURCE_LOCATOR = 786452

EPI_SCHEMA_ENTRY = 65791


def std_puts(name, zh, doc, type_name, en=None, greek=None):
    p = [
        {'obj': name, 'q': Q_OF_TYPE, 'dataSI': type_name},
        {'obj': name, 'q': Q_DISPLAY_ZH, 'data': zh},
        {'obj': name, 'q': Q_DOC, 'data': doc},
        {'obj': name, 'q': Q_STABLE_ID, 'data': name},
    ]
    if en:
        p.append({'obj': name, 'q': Q_DISPLAY_EN, 'data': en})
    if greek:
        p.append({'obj': name, 'q': Q_GREEK, 'data': greek})
    return p


def new_spec(name, folder, offset, depends=None):
    lib = {'name': name, 'folder': folder, 'offset': offset}
    if depends:
        lib['depends'] = list(depends)
    return {'lib': lib, 'objects': [], 'puts': []}


def add_type(spec, pfx, tid, zh, doc):
    n = '%s:type:%s' % (pfx, tid)
    spec['objects'].append({'id': tid, 'name': n})
    spec['puts'] += std_puts(n, zh, doc, '%s:type:logic-type' % pfx)
    return n


def add_qual(spec, pfx, qid, zh, doc):
    n = '%s:q:%s' % (pfx, qid)
    spec['objects'].append({'id': qid, 'name': n})
    spec['puts'] += std_puts(n, zh, doc, '%s:type:quality-type' % pfx)
    return n


def add_obj(spec, pfx, oid, typ, zh, doc, extra=(), en=None, greek=None):
    n = '%s:c:%s' % (pfx, oid)
    spec['objects'].append({'id': oid, 'name': n})
    spec['puts'] += std_puts(n, zh, doc, '%s:type:%s' % (pfx, typ), en, greek)
    for qid, kind, val in extra:
        p = {'obj': n, 'q': '%s:q:%s' % (pfx, qid)}
        if kind == 'ref':
            p['dataSI'] = '%s:c:%s' % (pfx, val)
        elif kind == 'xref':
            p['dataXref'] = val
        elif kind == 'uint':
            p['dataUInt'] = val
        else:
            p['data'] = val
        spec['puts'].append(p)
    return n


# ═══════════════ L01 词项逻辑知识库 ═══════════════

L01_TYPES = [
    ('logic-type', '逻辑类型', '逻辑知识库群的类型元类型：一切逻辑类型对象的归属类型。'),
    ('quality-type', '质性类型', '以本库模式登记的质性对象所归属的类型。'),
    ('term-type', '词项类型', '词项相关对象的类型（词项、普遍词项、个体词项）。'),
    ('category-type', '范畴类型', '范畴与十范畴对象的类型（《范畴篇》第 4 章）。'),
    ('predicable-type', '谓词类型', '四谓词对象的类型：定义、属、种差、固有属性、偶性。'),
    ('definition-type', '定义与划分类型', '定义、划分、二分法等构造方法的类型。'),
]

L01_QUALS = [
    ('is-a', '属于', '词项与范畴/属种之间的归类关系。'),
    ('has-extension', '外延为', '词项所适用的对象总体。'),
    ('has-intension', '内涵为', '词项所表达的性质或定义内容。'),
    ('is-distributed-in', '在该命题中周延', '词项在给定直言命题与位置上的周延性。'),
    ('genus-of', '为属', '上位词项关系。'),
    ('differentia-of', '为种差', '限定属以构成种的性质。'),
    ('defined-by', '被定义为', '定义项与被定义项的关系。'),
    ('divided-into', '划分为', '划分方法所分的子类。'),
    ('predicated-as', '谓述方式', '按四谓词划分的谓述方式。'),
    ('part-of-category', '属于范畴', '词项所属的范畴。'),
    ('associated-with', '关联于', '思想史/术语关联，不构成硬依赖。'),
    ('example', '例', '典型实例。'),
    ('greek-term', '希腊术语', '亚里士多德原文术语。'),
    ('note', '注释', '补充说明与解释学提示。'),
]

L01_CONCEPTS = [
    ('term', 'term-type', '词项',
     '断言的主词或谓词（horos）。词项可以是个体（苏格拉底）或普遍（人、动物），'
     '但谓词只能是普遍词项——《前分析篇》I.1。', 'Term', 'horos'),
    ('universal-term', 'term-type', '普遍词项',
     '能充当谓词的词项，指示普遍物（katholou，"就整体而言"）。', 'Universal term', 'katholou'),
    ('individual-term', 'term-type', '个体词项',
     '指示个体物的词项（如"苏格拉底"），不能充当真正的谓词。', 'Individual term', 'kath\' hekaston'),
    ('category', 'category-type', '范畴',
     '存在的最一般分类，共十类（《范畴篇》第 4 章）；范畴约束了什么能被述说。', 'Category', 'kategoria'),
    ('cat-substance', 'category-type', '实体',
     '十范畴之一：这是什么（人、马）。其他范畴皆依存于实体。', 'Substance', 'ousia'),
    ('cat-quantity', 'category-type', '数量',
     '十范畴之一：多大、多少（两尺长、三个）。', 'Quantity', 'poson'),
    ('cat-quality', 'category-type', '性质',
     '十范畴之一：何种（白的、通文法的）。', 'Quality', 'poion'),
    ('cat-relation', 'category-type', '关系',
     '十范畴之一：相对于什么（一倍、较大）。', 'Relation', 'pros ti'),
    ('cat-place', 'category-type', '地点',
     '十范畴之一：在哪里（在市场上）。', 'Place', 'pou'),
    ('cat-time', 'category-type', '时间',
     '十范畴之一：何时（昨天、去年）。', 'Time', 'pote'),
    ('cat-posture', 'category-type', '姿态',
     '十范畴之一：处于何种姿势（躺着、坐着）。', 'Posture', 'keisthai'),
    ('cat-having', 'category-type', '所有',
     '十范畴之一：拥有什么（穿鞋、持剑）。', 'Having', 'echein'),
    ('cat-action', 'category-type', '动作',
     '十范畴之一：做什么（切、烧）。', 'Action', 'poiein'),
    ('cat-affection', 'category-type', '承受',
     '十范畴之一：遭受什么（被切、被烧）。', 'Affection', 'paschein'),
    ('predicable', 'predicable-type', '四谓词',
     '谓述一个主词的四种方式：定义、属、种差、固有属性、偶性（《论题篇》I.4–5、I.8）。',
     'Predicable', 'predicabilia'),
    ('definition-predicable', 'predicable-type', '定义（谓述）',
     '四谓词之一：说出事物本质的短语，等价于属加种差。', 'Definition (predicable)', 'horismos'),
    ('genus', 'predicable-type', '属',
     '四谓词之一：在"是什么"上述说多个不同种的普遍者（动物之于人、马）。', 'Genus', 'genos'),
    ('differentia', 'predicable-type', '种差',
     '四谓词之一：在"何种"上把种从同属其他种区分开的性质（理性之于人）。',
     'Differentia', 'diaphora'),
    ('property', 'predicable-type', '固有属性',
     '四谓词之一：不属于本质但为该种独有并可换位谓述的性质（能学习文法之于人）。',
     'Property', 'idion'),
    ('accident', 'predicable-type', '偶性',
     '四谓词之一：既可属于也可不属于同一主体的性质（坐着之于人）。', 'Accident', 'sumbebekos'),
    ('extension', 'term-type', '外延',
     '词项所适用的对象总体；外延决定全称/特称命题的真值条件。', 'Extension', None),
    ('intension', 'term-type', '内涵',
     '词项表达的性质内容；属加种差定义即以外延与内涵的对应构造。', 'Intension', None),
    ('distribution', 'term-type', '周延',
     '词项在命题中是否指称其全部外延。全称命题主词周延、否定命题谓词周延；'
     '周延性是三段论有效性判定的核心量。', 'Distribution', None),
    ('dist-rule-universal-subject', 'term-type', '周延规则：全称主词',
     '全称命题（A/E）的主词周延——该命题对整个外延作出断言。', 'Distribution rule: universal subject', None),
    ('dist-rule-negative-predicate', 'term-type', '周延规则：否定谓词',
     '否定命题（E/O）的谓词周延——否定把整个谓词外延排除在外。',
     'Distribution rule: negative predicate', None),
    ('definition', 'definition-type', '定义',
     '以属加种差说出事物本质的陈述；既是四谓词之一，也是一种知识构造方法。',
     'Definition', 'horismos'),
    ('definition-by-genus-differentia', 'definition-type', '属加种差定义法',
     '把被定义项放入属、再以种差限定，得到等价于本质的短语。',
     'Definition by genus and differentia', None),
    ('division', 'definition-type', '划分',
     '按单一标准把属分为若干种；划分与定义互为补充（《后分析篇》II.13）。', 'Division', 'diairesis'),
    ('dichotomy', 'definition-type', '二分法',
     '划分的特例：按有无某性质把属分为两支，逐层下分直至不可分。',
     'Dichotomous division', None),
    ('said-of', 'term-type', '述说主体',
     '《范畴篇》第 2 章的述说关系：普遍者述说主体（人述说苏格拉底）。', 'Said of a subject', 'kath\' hypokeimenou'),
    ('in-subject', 'term-type', '在主体中',
     '《范畴篇》第 2 章：不存在于主体中而不可分离者（知识在灵魂中）。', 'In a subject', 'en hypokeimenoi'),
    ('ex-socrates-human', 'term-type', '例：苏格拉底是人',
     '个体词项作主词、普遍词项作谓词的典型单称断言。', None, None),
    ('ex-human-animal', 'term-type', '例：人是动物',
     '属（动物）述说种（人）的典型全称断言，构成属加种差定义的属项。', None, None),
    ('source-categories', 'term-type', '来源：《范畴篇》1–4',
     '十范畴与述说/在主体中关系的文本依据。', None, None),
    ('source-topics', 'term-type', '来源：《论题篇》I.4–5、I.8',
     '四谓词体系及其与范畴交叉的文本依据。', None, None),
    ('source-de-interpretation', 'term-type', '来源：《解释篇》6–7',
     '肯定/否定与矛盾关系的文本依据。', None, None),
]


def build_l01(path=None):
    spec = new_spec('词项逻辑知识库', '..\\..\\KRS\\Logic_Term_KRS', 0x300000, [65791, 65913])
    pfx = 'lt'
    for tid, zh, doc in L01_TYPES:
        add_type(spec, pfx, tid, zh, doc)
    for qid, zh, doc in L01_QUALS:
        add_qual(spec, pfx, qid, zh, doc)
    extra_map = {
        'term': [('greek-term', 'str', 'horos'), ('note', 'str', '谓词只能是普遍词项；个体词项不能作真正谓词。')],
        'genus': [('is-a', 'ref', 'predicable')],
        'differentia': [('is-a', 'ref', 'predicable')],
        'property': [('is-a', 'ref', 'predicable')],
        'accident': [('is-a', 'ref', 'predicable')],
        'definition-predicable': [('is-a', 'ref', 'predicable')],
        'distribution': [('note', 'str', 'A 主词周延；E 主谓皆周延；I 皆不周延；O 谓词周延。')],
        'definition-by-genus-differentia': [('defined-by', 'ref', 'genus'), ('depends-on' if False else 'associated-with', 'ref', 'differentia')],
        'ex-socrates-human': [('example', 'str', '苏格拉底是人（个体 + 普遍谓词）')],
        'ex-human-animal': [('example', 'str', '人是动物（种 + 属）')],
        'source-categories': [('is-a', 'ref', 'category')],
        'source-topics': [('is-a', 'ref', 'predicable')],
    }
    for oid, typ, zh, doc, en, greek in L01_CONCEPTS:
        add_obj(spec, pfx, oid, typ, zh, doc, extra_map.get(oid, ()), en, greek)
    if path:
        json.dump(spec, open(path, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
        print('wrote %s objects=%d puts=%d' % (path, len(spec['objects']), len(spec['puts'])))
    return spec


# ═══════════════ L02 直言命题逻辑知识库 ═══════════════

L02_TYPES = [
    ('logic-type', '逻辑类型', '本库类型元类型：一切本库类型对象的归属类型。'),
    ('quality-type', '质性类型', '以本库模式登记的质性对象所归属的类型。'),
    ('proposition-type', '命题类型', '直言命题及其构成部分的类型。'),
    ('quantity-type', '量类型', '全称/特称/不定三种述说方式的类型。'),
    ('quality-type-own', '质类型', '肯定/否定两种质的类型（本库自有，区别于 Epi 的质性框架类型）。'),
    ('opposition-type', '对当关系类型', '矛盾/反对/下反对/差等四种对当关系的类型。'),
    ('immediate-inference-type', '直接推理类型', '换位、换质、换质位等单前提推理的类型。'),
]

L02_QUALS = [
    ('has-quantity', '量为', '命题的量化方式。'),
    ('has-quality', '质为', '命题的肯定/否定。'),
    ('has-code', '编码为', '命题的 UInt 编码（2×量+质：A=3 E=2 I=1 O=0）。'),
    ('subject-of', '主词为', '命题的主词项。'),
    ('predicate-of', '谓词为', '命题的谓词项。'),
    ('opposed-to', '对当于', '对当方阵上的对应命题。'),
    ('opposition-kind', '对当类型为', '对当关系的种类。'),
    ('converts-to', '换位为', '换位推理的结果命题。'),
    ('obverts-to', '换质为', '换质推理的结果命题。'),
    ('contraposes-to', '换质位为', '换质位推理的结果命题。'),
    ('requires-assumption', '需要假定', '该推理成立所依赖的预设（如存在预设）。'),
    ('depends-on', '依赖于', '内容硬依赖的库对象。'),
    ('depends-on-set', '依赖集合为', '多值依赖关系所指向的集合对象。'),
    ('member-0', '成员 0', '集合对象的有序成员槽 0（多值关系用有序编号槽区分）。'),
    ('member-1', '成员 1', '集合对象的有序成员槽 1。'),
    ('example', '例', '典型实例。'),
    ('greek-term', '希腊术语', '亚里士多德原文术语。'),
    ('note', '注释', '补充说明。'),
]

L02_CONCEPTS = [
    ('categorical-proposition', 'proposition-type', '直言命题',
     '断言某词项属于/不属于某词项的命题；由量与质两个维度确定形式（《解释篇》6–7）。',
     'Categorical proposition', 'protasis'),
    ('copula', 'proposition-type', '联词',
     '连接主词与谓词的"是/不是"；决定命题的质。', 'Copula', None),
    ('subject-term', 'proposition-type', '主词项',
     '命题中被述说的词项（S）。', 'Subject term', None),
    ('predicate-term', 'proposition-type', '谓词项',
     '命题中述说主词的词项（P）。', 'Predicate term', None),
    ('prop-A', 'proposition-type', 'A 命题（全称肯定）',
     'Every S is P。全称且肯定；主词周延、谓词不周延。编码 3。',
     'Universal affirmative (A)', None),
    ('prop-E', 'proposition-type', 'E 命题（全称否定）',
     'No S is P。全称且否定；主词与谓词皆周延。编码 2。',
     'Universal negative (E)', None),
    ('prop-I', 'proposition-type', 'I 命题（特称肯定）',
     'Some S is P。特称且肯定；两项皆不周延。编码 1。',
     'Particular affirmative (I)', None),
    ('prop-O', 'proposition-type', 'O 命题（特称否定）',
     'Some S is not P。特称且否定；主词不周延、谓词周延。编码 0。',
     'Particular negative (O)', None),
    ('quantity-universal', 'quantity-type', '全称',
     '谓词被断言属于主词的全部外延（kata pantos）。', 'Universal', 'katholou'),
    ('quantity-particular', 'quantity-type', '特称',
     '谓词被断言属于主词的部分外延（kata meros）。', 'Particular', 'kata meros'),
    ('quantity-indefinite', 'quantity-type', '不定',
     '未标明全称或特称的述说（adihoristos）；本组不单独编码，仅标注。',
     'Indefinite', 'adihoristos'),
    ('quality-affirmative', 'quality-type-own', '肯定',
     '把谓词归属于主词。', 'Affirmative', 'kataphasis'),
    ('quality-negative', 'quality-type-own', '否定',
     '把谓词从主词排除。', 'Negative', 'apophasis'),
    ('square-of-opposition', 'opposition-type', '对当方阵',
     'A/E/I/O 四形式之间的对当关系图式（《解释篇》6–7；后世整理为方阵）。',
     'Square of opposition', None),
    ('contradictory', 'opposition-type', '矛盾关系',
     'A–O、E–I：不能同真亦不能同假，恰有一真。', 'Contradictory', 'antiphasis'),
    ('contrary', 'opposition-type', '反对关系',
     'A–E：不能同真，可以同假。', 'Contrary', 'enantia'),
    ('subcontrary', 'opposition-type', '下反对关系',
     'I–O：不能同假，可以同真（依赖存在预设）。', 'Subcontrary', None),
    ('subalternation', 'opposition-type', '差等关系',
     'A→I、E→O：全称真则特称真（依赖存在预设）。', 'Subalternation', None),
    ('conversion', 'immediate-inference-type', '换位',
     '交换主词与谓词位置的直接推理（《前分析篇》I.2）。', 'Conversion', 'antistrophe'),
    ('simple-conversion', 'immediate-inference-type', '简单换位',
     'E→E、I→I：形式不变地交换主谓，两方向皆有效。', 'Simple conversion', None),
    ('conversion-per-accidens', 'immediate-inference-type', '限量换位',
     'A→I：全称肯定换位后降为特称肯定（依赖非空词项假定）。',
     'Conversion per accidens', None),
    ('obversion', 'immediate-inference-type', '换质',
     '改变命题的质并把谓词换成其矛盾概念，形式 A↔E、I↔O。', 'Obversion', None),
    ('contraposition', 'immediate-inference-type', '换质位',
     '先换质再换位（或反之）的复合直接推理；A 命题换质位得 A。',
     'Contraposition', None),
    ('existential-import', 'proposition-type', '存在预设',
     '全称命题是否蕴含相应特称命题的主词存在；亚里士多德默认词项非空，'
     '故 A→I、E→O 的弱化成立。', 'Existential import', None),
    ('nonempty-term-assumption', 'proposition-type', '非空词项假定',
     '三段论系统中所有词项外延非空的假定——弱式（Barbari 等）与限量换位的前提。',
     'Non-empty term assumption', None),
    ('proposition-code', 'proposition-type', '命题编码约定',
     'code = 2×量 + 质（全称=1 特称=0，肯定=1 否定=0）→ A=3 E=2 I=1 O=0；'
     '脚本解法 LogicPropAnalyze/LogicSyllogismCheck 使用该编码。', None, None),
    ('ex-every-s-p', 'proposition-type', '例：Every S is P', 'A 命题的自然语言实例。', None, None),
    ('ex-no-s-p', 'proposition-type', '例：No S is P', 'E 命题的自然语言实例。', None, None),
    ('ex-some-s-p', 'proposition-type', '例：Some S is P', 'I 命题的自然语言实例。', None, None),
    ('ex-some-s-not-p', 'proposition-type', '例：Some S is not P', 'O 命题的自然语言实例。', None, None),
    ('source-de-interpretation', 'proposition-type', '来源：《解释篇》6–7、17a–18a',
     '四形式与矛盾关系的文本依据。', None, None),
    ('set-contraposition-deps', 'proposition-type', '换质位所依赖的推理集合',
     '换质位（contraposition）的依赖集合：换质与换位两步（多值关系用集合对象）。', None, None),
    ('source-prior-analytics-i2', 'proposition-type', '来源：《前分析篇》I.2',
     '换位三式的文本依据（Eab→Eba、Iab→Iba、Aab→Iba）。', None, None),
]


def build_l02(path=None):
    spec = new_spec('直言命题逻辑知识库', '..\\..\\KRS\\Logic_Categorical_KRS', 0x310000, [65791, 65913])
    pfx = 'lc'
    for tid, zh, doc in L02_TYPES:
        add_type(spec, pfx, tid, zh, doc)
    for qid, zh, doc in L02_QUALS:
        add_qual(spec, pfx, qid, zh, doc)
    code = {'prop-A': 3, 'prop-E': 2, 'prop-I': 1, 'prop-O': 0}
    extra_map = {
        'prop-A': [('has-code', 'uint', 3), ('has-quantity', 'ref', 'quantity-universal'),
                   ('has-quality', 'ref', 'quality-affirmative')],
        'prop-E': [('has-code', 'uint', 2), ('has-quantity', 'ref', 'quantity-universal'),
                   ('has-quality', 'ref', 'quality-negative')],
        'prop-I': [('has-code', 'uint', 1), ('has-quantity', 'ref', 'quantity-particular'),
                   ('has-quality', 'ref', 'quality-affirmative')],
        'prop-O': [('has-code', 'uint', 0), ('has-quantity', 'ref', 'quantity-particular'),
                   ('has-quality', 'ref', 'quality-negative')],
        'conversion': [('depends-on', 'ref', 'prop-E'), ('note', 'str', 'E、I 可简单换位；A 限量换位为 I；O 不可换位。')],
        'simple-conversion': [('depends-on', 'ref', 'conversion')],
        'conversion-per-accidens': [('depends-on', 'ref', 'nonempty-term-assumption')],
        'subalternation': [('requires-assumption', 'ref', 'existential-import')],
        'subcontrary': [('requires-assumption', 'ref', 'existential-import')],
        'obversion': [('depends-on', 'ref', 'prop-E')],
        'contraposition': [('depends-on-set', 'ref', 'set-contraposition-deps')],
        'set-contraposition-deps': [('member-0', 'ref', 'obversion'), ('member-1', 'ref', 'conversion')],
        'square-of-opposition': [('note', 'str', 'A–O 与 E–I 矛盾；A–E 反对；I–O 下反对；A→I、E→O 差等。')],
    }
    for oid, typ, zh, doc, en, greek in L02_CONCEPTS:
        add_obj(spec, pfx, oid, typ, zh, doc, extra_map.get(oid, ()), en, greek)
    if path:
        json.dump(spec, open(path, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
        print('wrote %s objects=%d puts=%d' % (path, len(spec['objects']), len(spec['puts'])))
    return spec


# ═══════════════ L03 三段论逻辑知识库 ═══════════════

L03_TYPES = [
    ('logic-type', '逻辑类型', '本库类型元类型：一切本库类型对象的归属类型。'),
    ('quality-type', '质性类型', '以本库模式登记的质性对象所归属的类型。'),
    ('syllogism-type', '三段论类型', '三段论及其构成项（大/小/中项、前提、结论）的类型。'),
    ('figure-type', '格类型', '三个（及后世第四）格的类型。'),
    ('mood-type', '式类型', '式与式编码对象的类型。'),
    ('rule-type', '判定规则类型', '有效性判定规则对象的类型。'),
    ('fallacy-type', '谬误类型', '无效推理的典型谬误类型。'),
    ('validity-type', '有效性类型', '有效性/无效性判定的类型。'),
    ('reduction-type', '归约类型', '直接证明与归谬证明的归约类型。'),
]

L03_QUALS = [
    ('in-figure', '属于格', '三段论所属的格。'),
    ('has-mood', '式为', '三段论的式（三字母）。'),
    ('mood-letters', '式字母为', '式字母串（如 AAA）。'),
    ('mood-code', '式编码为', '式编码 c1×16+c2×4+c3。'),
    ('validity', '有效值为', '1=有效 0=无效（规则法判定结果）。'),
    ('violates-rule', '违反规则', '无效推理违反的规则。'),
    ('rule-code', '规则位为', '规则的违规位掩码（R1=1 … R6=32）。'),
    ('middle-term-position', '中项位置为', '中项在该前提中的位置（0=主词 1=谓词）。'),
    ('mnemonic', '记忆名为', '中世纪记忆名（Barbara 等）。'),
    ('native-or-extension', '类别为', 'native=亚里士多德原生；weak=弱式；fourth=第四格。'),
    ('reduces-to', '归约到', '归约目标式。'),
    ('proved-by', '证明方法为', '该式的证明方法。'),
    ('source-locator', '来源定位为', '文本依据（跨库引用 Epi_Schema 的来源定位类型）。'),
    ('example', '例', '实例。'),
    ('greek-term', '希腊术语', '亚里士多德原文术语。'),
    ('note', '注释', '补充说明。'),
]

# (id, 名称, 字母, 格, 类别, 证明方法, 说明)
L03_MOODS = [
    ('barbara', 'Barbara', 'AAA', 1, 'native', 'perfect', 'M–P, S–M ⊢ S–P；完全三段论，公理式。'),
    ('celarent', 'Celarent', 'EAE', 1, 'native', 'perfect', 'M–P(否), S–M ⊢ S–P(否)；完全三段论。'),
    ('darii', 'Darii', 'AII', 1, 'native', 'perfect', 'M–P, S–M(特称) ⊢ S–P(特称)；完全三段论。'),
    ('ferio', 'Ferio', 'EIO', 1, 'native', 'perfect', 'M–P(否), S–M(特称) ⊢ S–P(特称否)；完全三段论。'),
    ('cesare', 'Cesare', 'EAE', 2, 'native', 'conversion+Celarent', 'P–M(否), S–M ⊢ S–P(否)；E 换位归约。'),
    ('camestres', 'Camestres', 'AEE', 2, 'native', 'conversion+Celarent+conversion', 'P–M, S–M(否) ⊢ S–P(否)；两次 E 换位。'),
    ('festino', 'Festino', 'EIO', 2, 'native', 'conversion+Ferio', 'P–M(否), S–M(特称) ⊢ S–P(特称否)；E 换位归约。'),
    ('baroco', 'Baroco', 'AOO', 2, 'native', 'per-impossibile', 'P–M, S–M(特称否) ⊢ S–P(特称否)；归谬证明（27a36–b1）。'),
    ('darapti', 'Darapti', 'AAI', 3, 'native', 'conversion-per-accidens+Darii', 'M–P, M–S ⊢ S–P(特称)；依赖非空词项。'),
    ('felapton', 'Felapton', 'EAO', 3, 'native', 'conversion-per-accidens+Ferio', 'M–P(否), M–S ⊢ S–P(特称否)。'),
    ('disamis', 'Disamis', 'IAI', 3, 'native', 'conversion+Darii', 'M–P(特称), M–S ⊢ S–P(特称)。'),
    ('datisi', 'Datisi', 'AII', 3, 'native', 'conversion-per-accidens+Darii', 'M–P, M–S(特称) ⊢ S–P(特称)。'),
    ('bocardo', 'Bocardo', 'OAO', 3, 'native', 'per-impossibile', 'M–P(特称否), M–S ⊢ S–P(特称否)；归谬证明。'),
    ('ferison', 'Ferison', 'EIO', 3, 'native', 'conversion-per-accidens+Ferio', 'M–P(否), M–S(特称) ⊢ S–P(特称否)。'),
    ('barbari', 'Barbari', 'AAI', 1, 'weak', 'subalternation', 'Barbara 的结论弱化为特称（依赖非空词项）。'),
    ('celaront', 'Celaront', 'EAO', 1, 'weak', 'subalternation', 'Celarent 的结论弱化为特称。'),
    ('cesaro', 'Cesaro', 'EAO', 2, 'weak', 'subalternation', 'Cesare 的结论弱化为特称。'),
    ('camestros', 'Camestros', 'AEO', 2, 'weak', 'subalternation', 'Camestres 的结论弱化为特称。'),
    ('bramantip', 'Bramantip', 'AAI', 4, 'weak', 'subalternation', '第四格 Barbara 形态的弱化结论。'),
    ('camenes', 'Camenes', 'AEE', 4, 'fourth', 'conversion+Celarent', 'P–M, M–S(否) ⊢ S–P(否)；第四格（后世补充）。'),
    ('dimaris', 'Dimaris', 'IAI', 4, 'fourth', 'conversion+Darii', 'P–M(特称), M–S ⊢ S–P(特称)。'),
    ('fesapo', 'Fesapo', 'EAO', 4, 'fourth', 'conversion-per-accidens+Ferio', 'P–M(否), M–S ⊢ S–P(特称否)。'),
    ('fresison', 'Fresison', 'EIO', 4, 'fourth', 'conversion+Ferio', 'P–M(否), M–S(特称) ⊢ S–P(特称否)。'),
    ('aeo-4', '', 'AEO', 4, 'fourth', 'subalternation', '第四格 AEO：Camenes 的弱化形态，规则法判有效。'),
]

L03_RULES = [
    ('r1', '规则 1：中项至少周延一次',
     '中项必须至少在一个前提中周延，否则无法建立大项与小项的联系（中项不周延谬误）。', 1),
    ('r2', '规则 2：前提不周延项不得在结论周延',
     '结论中周延的项必须已在前提中周延，否则超出前提断定的范围（大项/小项不当周延）。', 2),
    ('r3', '规则 3：两否定前提不能得结论',
     '两个否定前提切断了中项与大小项的肯定联系，无法推出结论。', 4),
    ('r4', '规则 4：否定前提与否定结论必须对应',
     '前提之一否定则结论必须否定；结论否定则前提必有一否定。', 8),
    ('r5', '规则 5：两特称前提不能得结论',
     '两个特称前提无法覆盖中项的全部外延，不能推出结论。', 16),
    ('r6', '规则 6：前提特称则结论特称',
     '结论不能超出前提的量化范围；前提有特称则结论必须特称。', 32),
]

L03_FALLACIES = [
    ('fallacy-undistributed-middle', '中项不周延', '中项在两个前提中皆不周延（违反规则 1），如 AAA-2。'),
    ('fallacy-illicit-major', '大项不当周延', '大项在前提不周延而在结论周延（违反规则 2）。'),
    ('fallacy-illicit-minor', '小项不当周延', '小项在前提不周延而在结论周延（违反规则 2）。'),
    ('fallacy-two-negative', '两否定前提', '两前提皆否定（违反规则 3）。'),
    ('fallacy-two-particular', '两特称前提', '两前提皆特称（违反规则 5）。'),
    ('fallacy-negative-conclusion', '否定结论而无否定前提', '结论否定但两前提皆肯定（违反规则 4）。'),
]


def build_l03(path=None):
    spec = new_spec('三段论逻辑知识库', '..\\..\\KRS\\Logic_Syllogism_KRS', 0x320000, [65791, 65807, 65913])
    pfx = 'ls'
    for tid, zh, doc in L03_TYPES:
        add_type(spec, pfx, tid, zh, doc)
    for qid, zh, doc in L03_QUALS:
        add_qual(spec, pfx, qid, zh, doc)

    # 构成项
    base = [
        ('syllogism', '三段论', '由两个前提必然推出结论的演绎（《前分析篇》I.1–2）。', 'Syllogism', 'sullogismos'),
        ('major-term', '大项', '结论的谓词（P）。', 'Major term', None),
        ('minor-term', '小项', '结论的主词（S）。', 'Minor term', None),
        ('middle-term', '中项', '两前提共有而结论不出现的项（M）。', 'Middle term', None),
        ('major-premise', '大前提', '含大项的前提。', 'Major premise', None),
        ('minor-premise', '小前提', '含小项的前提。', 'Minor premise', None),
        ('conclusion', '结论', '由前提必然推出的命题。', 'Conclusion', 'sumperasma'),
    ]
    for oid, zh, doc, en, greek in base:
        add_obj(spec, pfx, oid, 'syllogism-type', zh, doc, (), en, greek)

    # 格
    figs = [
        ('figure-1', '第一格', 'M–P / S–M ⊢ S–P；中项大前提主词、小前提谓词。完全三段论的所在格。', 0, 1),
        ('figure-2', '第二格', 'P–M / S–M ⊢ S–P；中项在两前提皆为谓词。结论恒否定。', 1, 1),
        ('figure-3', '第三格', 'M–P / M–S ⊢ S–P；中项在两前提皆为主词。结论恒特称。', 0, 0),
        ('figure-4', '第四格', 'P–M / M–S ⊢ S–P；中项大前提谓词、小前提主词（后世补充）。', 1, 0),
    ]
    for oid, zh, doc, mp1, mp2 in figs:
        add_obj(spec, pfx, oid, 'figure-type', zh, doc,
                [('middle-term-position', 'uint', mp1 * 10 + mp2),
                 ('note', 'str', '中项位置：大前提 %d / 小前提 %d（0=主词 1=谓词）' % (mp1, mp2))])

    add_obj(spec, pfx, 'mood', 'mood-type', '式',
            '三段论三命题形式的字母序列（大前提-小前提-结论）；4³=64 式，与 4 格组合成 256 候选。',
            [('note', 'str', '记忆名的元音即式：Barbara=AAA。')], 'Mood', 'tropos')
    add_obj(spec, pfx, 'mood-code', 'mood-type', '式编码约定',
            'moodcode = c1×16 + c2×4 + c3（A=3 E=2 I=1 O=0）；脚本 LogicMood/LogicSyllogismCheck 使用。')

    # 24 有效式
    for mid, name, letters, fig, kind, method, doc in L03_MOODS:
        code = 0
        for ch in letters:
            code = code * 4 + 'OIEA'.index(ch)
        extra = [
            ('has-mood', 'str', letters),
            ('mood-letters', 'str', letters),
            ('mood-code', 'uint', code),
            ('in-figure', 'uint', fig),
            ('validity', 'uint', 1),
            ('native-or-extension', 'str', kind),
            ('proved-by', 'str', method),
            ('mnemonic', 'str', name),
            ('source-locator', 'xref', '%d %d' % (EPI_SCHEMA_ENTRY, T_SOURCE_LOCATOR)),
        ]
        display = '%s（%s-%d）' % (name, letters, fig) if name else '%s-%d' % (letters, fig)
        add_obj(spec, pfx, 'mood-%s' % mid, 'mood-type', display, doc, extra)

    # 规则
    for rid, zh, doc, bit in L03_RULES:
        add_obj(spec, pfx, 'rule-%s' % rid, 'rule-type', zh, doc,
                [('rule-code', 'uint', bit)])
    # 谬误
    for oid, zh, doc in L03_FALLACIES:
        add_obj(spec, pfx, oid, 'fallacy-type', zh, doc)
    # 归约
    for oid, zh, doc in [
        ('reduction-direct', '直接证明', '经换位把待证式归约为第一格完全三段论（deiktikos）。'),
        ('reduction-per-impossibile', '归谬证明', '把结论的矛盾命题作第三前提，导出与前提冲突的不可能（dia to adunaton）。'),
        ('conversion-step', '换位步骤', '直接证明中的换位环节：E→E、I→I、A→I。'),
    ]:
        add_obj(spec, pfx, oid, 'reduction-type', zh, doc)
    # 元定理
    meta = [
        ('metatheorem-1', '元定理 1：无两否定前提的演绎', '任何有效三段论不可能有两个否定前提。'),
        ('metatheorem-2', '元定理 2：无两特称前提的演绎', '任何有效三段论不可能有两个特称前提。'),
        ('metatheorem-3', '元定理 3：肯定结论需两肯定前提', '结论肯定则两前提皆肯定。'),
        ('metatheorem-4', '元定理 4：否定结论需一否定前提', '结论否定则前提之一否定。'),
        ('metatheorem-5', '元定理 5：全称结论需两全称前提', '结论全称则两前提皆全称。'),
    ]
    for oid, zh, doc in meta:
        add_obj(spec, pfx, oid, 'rule-type', zh, doc,
                [('source-locator', 'xref', '%d %d' % (EPI_SCHEMA_ENTRY, T_SOURCE_LOCATOR))])
    # 来源
    for oid, zh, doc in [
        ('source-prior-analytics', '来源：《前分析篇》I.4–6', '图与式、14 个原生有效式、归约证明的文本依据。'),
        ('source-sep', '来源：SEP《Aristotle\'s Logic》§5', '图/式表、换位、归谬与 5 条元定理的现代整理。'),
        ('source-smith', '来源：Smith《Aristotle\'s Syllogistic》§3–5', 'P/S/M 记法、256 候选、24 有效式清单。'),
    ]:
        add_obj(spec, pfx, oid, 'syllogism-type', zh, doc,
                [('source-locator', 'xref', '%d %d' % (EPI_SCHEMA_ENTRY, T_SOURCE_LOCATOR))])
    if path:
        json.dump(spec, open(path, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
        print('wrote %s objects=%d puts=%d' % (path, len(spec['objects']), len(spec['puts'])))
    return spec


# ═══════════════ L04 演绎推理知识库 ═══════════════

L04_TYPES = [
    ('logic-type', '逻辑类型', '本库类型元类型：一切本库类型对象的归属类型。'),
    ('quality-type', '质性类型', '以本库模式登记的质性对象所归属的类型。'),
    ('deduction-type', '演绎类型', '演绎、有效性、可靠性等元逻辑概念的类型。'),
    ('proof-type', '证明类型', '证明、证明方法、反例的类型。'),
    ('step-type', '推理步骤类型', '单个推理步骤及其理由的类型。'),
    ('chain-type', '证明链类型', '多步推理链（多段论、连锁推理）的类型。'),
    ('bridge-type', '桥接类型', '与认识论证成链/知识分析桥接对象的类型。'),
]

L04_QUALS = [
    ('has-step', '含步骤', '证明链包含的步骤。'),
    ('step-justification', '步骤理由为', '该步骤的推理依据（换位/图1式/前提引用）。'),
    ('step-from', '步骤由', '步骤的输入命题。'),
    ('step-to', '步骤得', '步骤的输出命题。'),
    ('proof-method', '证明方法为', '直接证明或归谬证明。'),
    ('refutes', '反驳', '反例反驳的结论形式。'),
    ('bridges-to', '桥接于', '与认识论库的桥接引用（跨库）。'),
    ('depends-on', '依赖于', '内容硬依赖的库对象。'),
    ('example', '例', '实例。'),
    ('greek-term', '希腊术语', '亚里士多德原文术语。'),
    ('note', '注释', '补充说明。'),
]

L04_CONCEPTS = [
    ('deduction', 'deduction-type', '演绎',
     '在某些东西被设定后，由它们必然得出与设定不同的东西的论说（《前分析篇》I.2, 24b18–20）。',
     'Deduction', 'sullogismos'),
    ('validity', 'deduction-type', '演绎有效性',
     '前提真时结论不可能假；亚里士多德以"必然得出"表述。', 'Validity', None),
    ('soundness', 'deduction-type', '可靠性',
     '有效且前提皆真的论证；本库只登记概念，不声称已完成可靠性证明。', 'Soundness', None),
    ('completeness', 'deduction-type', '完全性',
     '所有有效式都能由初始式经归约得到——亚里士多德以"全部三段论可归约为第一格两式"表述（I.45）。',
     'Completeness', None),
    ('proof', 'proof-type', '证明',
     '从前提经合法步骤到达结论的序列（本库指三段论式证明，区别于《后分析篇》的科学证明）。',
     'Proof', 'deixis'),
    ('proof-direct', 'proof-type', '直接证明',
     '经换位把待证式归约为第一格完全三段论（deiktikos）。', 'Direct proof', 'deiktikos'),
    ('proof-per-impossibile', 'proof-type', '归谬证明',
     '假设结论的矛盾命题，导出不可能，从而证明原结论（dia to adunaton）。',
     'Proof per impossibile', 'dia to adunaton'),
    ('counterexample', 'proof-type', '反例',
     '以真前提假结论的实例证明某式无效；亚里士多德用两组词项三元组系统给出（I.4–6）。',
     'Counterexample', None),
    ('counterexample-terms', 'proof-type', '反例词项三元组',
     '使前提为真而结论为假的具体词项代入（如 动物/人/马）。', 'Counterexample terms', None),
    ('proof-step', 'step-type', '推理步骤',
     '证明链中的单步：前提引用、换位、或由图1 式得出的中间结论。', 'Proof step', None),
    ('proof-chain', 'chain-type', '证明链',
     '多步推理的有序集合，每步标注理由；脚本以共享槽逐级传递命题编码。',
     'Proof chain', None),
    ('polysyllogism', 'chain-type', '多段论',
     '前一三段论的结论作为后一三段论的前提构成的链。', 'Polysyllogism', None),
    ('sorites', 'chain-type', '连锁推理',
     '多段论的特例：一串前提逐个结合，最终得出结论。', 'Sorites', None),
    ('enthymeme', 'chain-type', '省略式',
     '省略某个前提或结论的修辞三段论（《修辞学》I.2）。', 'Enthymeme', 'enthymema'),
    ('induction', 'deduction-type', '归纳（对照）',
     '从个别到普遍的论证，与演绎并列为亚里士多德承认的两种论证（《论题篇》I.12）。',
     'Induction', 'epagoge'),
    ('justification-chain', 'bridge-type', '证成链',
     '认识论中为信念提供理由的链条；演绎结论可作为其中一环（跨库桥接）。',
     'Justification chain', None),
    ('jtb-knowledge', 'bridge-type', '知识=有证成的真信念',
     '认识论的知识分析对象；演绎证明是证成的一种形式（跨库桥接）。',
     'Knowledge as justified true belief', None),
    ('first-principles', 'bridge-type', '第一原理与自明前提',
     '证明的起点不可再证，由理智直观把握（《后分析篇》I.1–3；对应证成回溯的终止）。',
     'First principles', 'archai'),
    ('rule-check-procedure', 'bridge-type', '规则法判定流程',
     '以 6 条规则判定 256 个候选式的算法流程；脚本任务键 LogicSyllogismCheck 的契约对象。',
     'Rule-check procedure', None),
    ('code-scheme', 'bridge-type', '编码约定',
     '命题码=2×量+质；式码=c1×16+c2×4+c3；违规掩码 R1..R6=1/2/4/8/16/32。',
     'Code scheme', None),
    ('ex-camestres-proof', 'chain-type', '例：Camestres 的证明链',
     'MaN, MeX ⊢ NeX：MeX→XeM（换位）→ XeN（Celarent）→ NeX（换位），共 7 步（I.5, 27a9–12）。',
     'Example: proof of Camestres', None),
    ('ex-baroco-proof', 'chain-type', '例：Baroco 的归谬证明',
     'MaN, MoX ⊢ NoX：假设 NaX，与 MaN 经 Barbara 得 MaX，与 MoX 冲突（27a36–b1）。',
     'Example: proof of Baroco', None),
    ('source-prior-analytics', 'bridge-type', '来源：《前分析篇》I.1–7、I.45',
     '演绎定义、图与式、归约与完全性的文本依据。', None, None),
    ('source-posterior-analytics', 'bridge-type', '来源：《后分析篇》I.1–3',
     '证明与第一原理、证成回溯终止的文本依据。', None, None),
]


def build_l04(path=None):
    spec = new_spec('演绎推理知识库', '..\\..\\KRS\\Logic_Deduction_KRS', 0x330000, [65791, 65807, 65961])
    pfx = 'ld'
    for tid, zh, doc in L04_TYPES:
        add_type(spec, pfx, tid, zh, doc)
    for qid, zh, doc in L04_QUALS:
        add_qual(spec, pfx, qid, zh, doc)
    extra_map = {
        'proof-direct': [('depends-on', 'ref', 'proof')],
        'proof-per-impossibile': [('depends-on', 'ref', 'proof')],
        'counterexample': [('refutes', 'str', '无效式：存在真前提假结论的实例')],
        'proof-chain': [('has-step', 'ref', 'proof-step')],
        'polysyllogism': [('depends-on', 'ref', 'proof-chain')],
        'sorites': [('depends-on', 'ref', 'polysyllogism')],
        'justification-chain': [('bridges-to', 'xref', '65961 1572870')],
        'jtb-knowledge': [('bridges-to', 'xref', '65807 983046')],
        'first-principles': [('bridges-to', 'xref', '65807 983049')],
        'rule-check-procedure': [('note', 'str', '期望值由 tools/logic_ref.py 穷举 256 候选得出：恰 24 个有效式。')],
        'ex-camestres-proof': [('proof-method', 'ref', 'proof-direct'), ('example', 'str', 'MaN, MeX ⊢ NeX')],
        'ex-baroco-proof': [('proof-method', 'ref', 'proof-per-impossibile'), ('example', 'str', 'MaN, MoX ⊢ NoX')],
    }
    for oid, typ, zh, doc, en, greek in L04_CONCEPTS:
        add_obj(spec, pfx, oid, typ, zh, doc, extra_map.get(oid, ()), en, greek)
    if path:
        json.dump(spec, open(path, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
        print('wrote %s objects=%d puts=%d' % (path, len(spec['objects']), len(spec['puts'])))
    return spec


if __name__ == '__main__':
    build_l01(os.path.join(HERE, 'logic_l01_spec.json'))
    build_l02(os.path.join(HERE, 'logic_l02_spec.json'))
    build_l03(os.path.join(HERE, 'logic_l03_spec.json'))
    build_l04(os.path.join(HERE, 'logic_l04_spec.json'))
