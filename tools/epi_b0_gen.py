# -*- coding: utf-8 -*-
"""Generate B0 Epi_Schema_KRS spec: schema types, relation qualities, enums."""
import json, os

OFF = 0xC0000  # 786432

# (id, ShowStream名, 中文显示, 英文/doc)
TYPES = [
    ('schema-type', 'epi:type:schema-type', '模式类型', 'Meta-type of all schema type objects'),
    ('quality-type', 'epi:type:quality-type', '质性类型', 'Type of relation/quality objects'),
    ('enum', 'epi:type:enum', '枚举标记', 'Enumeration marker object'),
    ('concept-entry', 'epi:type:concept-entry', '概念入口', 'Concept entry (index across senses)'),
    ('concept-sense', 'epi:type:concept-sense', '概念义项', 'One sourced sense of a concept'),
    ('tradition', 'epi:type:tradition', '传统学派', 'Tradition / school node'),
    ('person', 'epi:type:person', '人物作者', 'Person / author / collective'),
    ('work', 'epi:type:work', '作品文献', 'Work / text / edition'),
    ('position', 'epi:type:position', '主张', 'Attributed claim/position'),
    ('argument', 'epi:type:argument', '论证', 'Argument with premises/conclusion'),
    ('proposition', 'epi:type:proposition', '命题', 'Content proposition used inside arguments'),
    ('question', 'epi:type:question', '问题', 'Question / parent-task contract'),
    ('method', 'epi:type:method', '方法解法契约', 'Solution contract for a question key'),
    ('source-loc', 'epi:type:source-loc', '来源定位', 'Source locator (edition/chapter/page)'),
    ('citation', 'epi:type:citation', '引文', 'Citation record'),
    ('comparison', 'epi:type:comparison', '比较', 'Comparison record'),
    ('run-result', 'epi:type:run-result', '执行结果', 'Execution/result record'),
    ('relation-instance', 'epi:type:relation-instance', '关系实例', 'N-ary relation instance'),
    ('language', 'epi:type:language', '语言代码', 'Language code object'),
    ('status', 'epi:type:status', '状态标记', 'Editorial status marker'),
    ('type-period', 'epi:type:period', '时期', 'Period marker'),
    ('type-region', 'epi:type:region', '地域', 'Region marker'),
]

# (id, ShowStream名, 中文, 说明) — relation objects (usable as qualities)
QUALITIES = [
    ('of-type', 'epi:q:of-type', '类型归属', 'instance -> type object (SI)'),
    ('stable-id', 'epi:q:stable-id', '稳定标识', 'logical id (stream)'),
    ('display-zh', 'epi:q:display-zh', '中文显示名', 'Chinese display name (stream)'),
    ('display-en', 'epi:q:display-en', '英文显示名', 'English display name (stream)'),
    ('doc', 'epi:q:doc', '说明', 'Documentation text (stream)'),
    ('original-term', 'epi:q:original-term', '原文术语', 'Term in original language (stream)'),
    ('in-lang', 'epi:q:in-lang', '语言', 'language of material/term (SI -> language obj)'),
    ('sense-of', 'epi:q:sense-of', '义项归属', 'sense -> concept entry (SI)'),
    ('defined-as', 'epi:q:defined-as', '定义为', 'Definition text (stream)'),
    ('applies-to', 'epi:q:applies-to', '适用语境', 'Applicable context/tradition (SI)'),
    ('held-by', 'epi:q:held-by', '主张者', 'position -> holder (SI)'),
    ('supports', 'epi:q:supports', '支持', 'argument -> supported claim (SI)'),
    ('opposes', 'epi:q:opposes', '反驳', 'argument -> opposed claim (SI)'),
    ('responds-to', 'epi:q:responds-to', '回应', 'response -> target (SI)'),
    ('assumes', 'epi:q:assumes', '依赖假设', '-> assumed proposition (SI)'),
    ('cites', 'epi:q:cites', '引自', '-> source locator (SI)'),
    ('original-text', 'epi:q:original-text', '原文', 'Original passage (stream)'),
    ('translated-text', 'epi:q:translated-text', '译文', 'Translation (stream)'),
    ('premise', 'epi:q:premise', '前提', 'argument -> premise proposition (SI, multi via rel-instance)'),
    ('conclusion', 'epi:q:conclusion', '结论', 'argument -> conclusion (SI)'),
    ('rel-subj', 'epi:q:rel-subj', '关系主体', 'relation-instance subject (SI)'),
    ('rel-pred', 'epi:q:rel-pred', '关系谓词', 'relation-instance predicate/rel-type (SI)'),
    ('rel-obj', 'epi:q:rel-obj', '关系客体', 'relation-instance object (SI)'),
    ('rel-note', 'epi:q:rel-note', '关系注释', 'relation-instance note (stream)'),
    ('has-status', 'epi:q:has-status', '编辑状态', '-> status enum (SI)'),
    ('maintained-by', 'epi:q:maintained-by', '维护库', '-> owning KB registry entry or lib id (SI/stream)'),
    ('has-alias', 'epi:q:has-alias', '别名', 'alias (stream, multi via rel-instance)'),
    ('q-period', 'epi:q:period', '时期', '-> period marker (SI)'),
    ('q-region', 'epi:q:region', '地域', '-> region marker (SI)'),
    ('version', 'epi:q:version', '版本', 'version tag (stream)'),
    ('solves', 'epi:q:solves', '可解问题', 'method -> question contract (SI)'),
    ('fallback-of', 'epi:q:fallback-of', '兜底方案', 'fallback solution for question (SI)'),
    ('unresolved-cause', 'epi:q:unresolved-cause', '未解原因', 'unresolved reason code (stream)'),
    ('author-of', 'epi:q:author-of', '作者', 'work -> person (SI)'),
    ('influenced-by', 'epi:q:influenced-by', '受影响于', 'intellectual influence (SI, via rel-instance)'),
    ('corresponds-to', 'epi:q:corresponds-to', '对应于', 'cross-tradition correspondence (SI, via rel-instance)'),
    ('compare-dim', 'epi:q:compare-dim', '比较维度', 'comparison dimension (stream)'),
    ('result-code', 'epi:q:result-code', '结果码', 'execution result code (stream)'),
]

STATUS = [
    ('draft', 'epi:status:draft', '草稿', 'AI/draft, unverified'),
    ('verified', 'epi:status:verified', '已核对', 'Human/editor verified'),
    ('published', 'epi:status:published', '已发布', 'Published content'),
    ('deprecated', 'epi:status:deprecated', '已弃用', 'Deprecated, kept for history'),
]

LANGS = [
    ('zh', 'epi:lang:zh', '中文', 'Chinese'),
    ('en', 'epi:lang:en', '英文', 'English'),
    ('sa', 'epi:lang:sa', '梵文', 'Sanskrit'),
    ('pi', 'epi:lang:pi', '巴利文', 'Pali'),
    ('bo', 'epi:lang:bo', '藏文', 'Tibetan'),
    ('grc', 'epi:lang:grc', '古希腊文', 'Ancient Greek'),
    ('la', 'epi:lang:la', '拉丁文', 'Latin'),
    ('ar', 'epi:lang:ar', '阿拉伯文', 'Arabic'),
    ('he', 'epi:lang:he', '希伯来文', 'Hebrew'),
    ('fa', 'epi:lang:fa', '波斯文', 'Persian'),
    ('de', 'epi:lang:de', '德文', 'German'),
    ('fr', 'epi:lang:fr', '法文', 'French'),
    ('ja', 'epi:lang:ja', '日文', 'Japanese'),
    ('ko', 'epi:lang:ko', '朝鲜文', 'Korean'),
    ('ru', 'epi:lang:ru', '俄文', 'Russian'),
    ('es', 'epi:lang:es', '西班牙文', 'Spanish'),
    ('pt', 'epi:lang:pt', '葡萄牙文', 'Portuguese'),
]


def qname(x):  # id -> stream name
    return x[1]


def main():
    objects, puts = [], []
    for gid, name, zh, doc in TYPES:
        objects.append({'id': gid, 'name': name})
        puts += [
            {'obj': name, 'q': 'epi:q:of-type', 'dataSI': 'epi:type:schema-type'},
            {'obj': name, 'q': 'epi:q:display-zh', 'data': zh},
            {'obj': name, 'q': 'epi:q:doc', 'data': doc},
            {'obj': name, 'q': 'epi:q:stable-id', 'data': name},
        ]
    for gid, name, zh, doc in QUALITIES:
        objects.append({'id': gid, 'name': name})
        puts += [
            {'obj': name, 'q': 'epi:q:of-type', 'dataSI': 'epi:type:quality-type'},
            {'obj': name, 'q': 'epi:q:display-zh', 'data': zh},
            {'obj': name, 'q': 'epi:q:doc', 'data': doc},
            {'obj': name, 'q': 'epi:q:stable-id', 'data': name},
        ]
    for gid, name, zh, doc in STATUS + LANGS:
        objects.append({'id': gid, 'name': name})
        puts += [
            {'obj': name, 'q': 'epi:q:of-type', 'dataSI': 'epi:type:enum'},
            {'obj': name, 'q': 'epi:q:display-zh', 'data': zh},
            {'obj': name, 'q': 'epi:q:doc', 'data': doc},
            {'obj': name, 'q': 'epi:q:stable-id', 'data': name},
        ]
    spec = {
        'lib': {'name': '认识论模式知识库',
                'folder': '..\\..\\KRS\\Epi_Schema_KRS', 'offset': OFF},
        'objects': objects,
        'puts': puts,
    }
    out = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                       'epi_b0_spec.json')
    json.dump(spec, open(out, 'w', encoding='utf-8'),
              ensure_ascii=False, indent=1)
    print('%s objects=%d puts=%d' % (out, len(objects), len(puts)))


if __name__ == '__main__':
    main()
