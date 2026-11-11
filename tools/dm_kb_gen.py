# -*- coding: utf-8 -*-
"""文档管理知识库 spec 生成器（epi_lib 兼容声明格式）。

用法：
  python -X utf8 tools/dm_kb_gen.py            # 产出 tools/dm_spec.json
  python tools/epi_lib.py tools/dm_spec.json   # 建库（幂等）

库定位：文档文件的登记/追踪注册表 + 管理方法契约库。
  - dm:type:*  模式对象（文档记录/集合/状态/方法/登记表类型）
  - dm:q:*     质性对象（路径/指纹/大小/mtime/状态/绑定…）
  - dm:state:* 追踪状态枚举（在册/一致/已变更/缺失/已注销/未登记）
  - dm:col:*   文档集合（与 docs-index 集合一一对应）
  - dm:method:* 管理方法契约（domain/range/binding → tools/doc_mgr.py、doc-manager 插件）
  - dm:c:*     概念对象（追踪/指纹/生命周期/对账…）
  - doc:<col>:<path> 文档记录对象（运行时由 doc_mgr / doc-manager 登记，不在 spec 中）

跨库 xref：doc-collection→st:c:family，doc-record→st:c:element，registry→st:c:binary-relation。
"""
import json, os

HERE = os.path.dirname(os.path.abspath(__file__))

# Epi_Schema 通用质性（localize 认 display-zh=786464）
Q_OF_TYPE = 786462
Q_STABLE_ID = 786463
Q_DISPLAY_ZH = 786464
Q_DOC = 786466

DM_TYPES = [
    ('schema-type', '模式类型', '全部类型对象的元类型'),
    ('quality-type', '质性类型', '追踪字段质性对象的类型'),
    ('doc-record', '文档记录', '一个在册文档文件的追踪记录：路径/指纹/时间戳/状态的载体，每篇被管理文档一个实例'),
    ('doc-collection', '文档集合', '文档的来源划分（内核文档/知识库手册/知识域笔记/生态侧/项目/知识条目），与 docs-index 集合对齐'),
    ('doc-state', '追踪状态', '记录在其生命周期中所处的状态枚举'),
    ('doc-method', '管理方法', '文档管理操作契约：定义域参数→值域结果，绑定到具体实现'),
    ('concept', '管理概念', '追踪/指纹/生命周期等管理域概念'),
    ('registry', '登记表', '全部文档记录的汇总根：集合/状态计数与索引锚点'),
]

# (id, 中文名, 说明, 材质类型标注)  type: text=文本质料 uint=UInt xref=对象引用
DM_QUALS = [
    ('doc-path', '文档路径', '相对展示路径（docs-index 的 file 字段一致）', 'text'),
    ('doc-collection', '所属集合', '记录归属的文档集合对象（xref dm:col:*）', 'xref'),
    ('doc-title', '文档标题', '文档首行 # 标题或文件名', 'text'),
    ('doc-dir', '所在目录', '文档的目录部分', 'text'),
    ('doc-ext', '扩展名', '文件扩展名（当前恒 .md）', 'text'),
    ('doc-hash', '内容指纹', '文件内容的 SHA-1（16进制），变更检查的基线', 'text'),
    ('doc-size', '字节数', '文件字节大小（UInt）', 'uint'),
    ('doc-mtime', '修改时间', '文件修改时间 epoch 秒（UInt）', 'uint'),
    ('doc-status', '追踪状态', '当前追踪状态对象（xref dm:state:*）', 'xref'),
    ('tracked-since', '登记时间', '记录建立时间 epoch 秒（UInt）', 'uint'),
    ('last-check', '最近检查', '最近一次一致性检查时间 epoch 秒（UInt）', 'uint'),
    ('managed-by', '管理器', '最后写入该记录的管理实现（tools/doc_mgr.py / doc-manager 插件）', 'text'),
    ('method-domain', '方法定义域', '管理方法的参数签名（文本描述）', 'text'),
    ('method-range', '方法值域', '管理方法的结果签名（文本描述）', 'text'),
    ('method-binding', '方法绑定', '方法的实现绑定（tool:doc_mgr.py <cmd> / plugin:doc-manager.<cmd>）', 'text'),
    ('doc-count', '文档计数', '集合/登记表上的文档数量（UInt）', 'uint'),
    ('adapted-from', '调整自', '跨库引用：本概念在基础集合论知识库中的原型（dataXref）', 'xref'),
    ('note', '备注', '附加说明（如未追踪文件数、对账摘要）', 'text'),
]

DM_STATES = [
    ('tracked', '在册', '已建立记录、尚未完成一致性检查（新登记初始态）'),
    ('ok', '一致', '文件存在且内容指纹与基线相同'),
    ('changed', '已变更', '文件存在但指纹与基线不同——发生了修改'),
    ('missing', '缺失', '记录所指向的文件在磁盘上已不存在'),
    ('removed', '已注销', '记录已从追踪中移除（注销语义；物理上对应 kb.obj.remove）'),
    ('untracked', '未登记', '磁盘可见但没有记录在册的文档（对账报告的输出态，不落在记录上）'),
]

# 与 docs-index 集合一一对应（root 由实现层多候选探测）
DM_COLS = [
    ('kernel', '内核文档', 'Doc/MD/** —— 内核库手册文档'),
    ('krs', '知识库手册', 'KRS/<库>/*.md —— 各知识库意向性对象手册'),
    ('obsidian', '知识域笔记', 'KRS/Data/Obsidian/** —— Obsidian 知识域文档'),
    ('app', '生态侧文档', '前端（webapp）目录下的手册/docs/交付说明'),
    ('project', '项目文档', '仓库根/包根的 README·AGENTS·INSTALL 与各项目 md'),
    ('entries', '知识条目', 'app/data/knowledge —— kbase-write 沉淀的条目'),
]

# (id, 中文名, doc, domain→range 签名, binding)
DM_METHODS = [
    ('DocRegister', '登记文档', '把单个文档文件建立/更新为在册记录：计算指纹、写入基线、状态置为一致。幂等——重复登记只刷新基线。', '{path | id} → {si, status}', 'tool:doc_mgr.py register <path> / plugin:doc-manager.register'),
    ('DocScan', '同步扫描', '按集合扫描文件系统：新文档建立记录（基线=当前态），在册记录做一致性检查并更新状态，已消失文件标记缺失。', '{collection?} → {scanned, created, ok, changed, missing, untracked}', 'tool:doc_mgr.py scan / plugin:doc-manager.sync'),
    ('DocCheck', '变更检查', '对全部（或指定集合）在册记录逐一重算指纹与基线比对，只更新状态与最近检查时间、不改写基线。', '{collection?} → {checked, ok, changed, missing}', 'tool:doc_mgr.py check / plugin:doc-manager.check'),
    ('DocList', '文档列表', '按集合/状态过滤列出文档记录。', '{collection?, status?, offset?, limit?} → {items, total}', 'tool:doc_mgr.py list / plugin:doc-manager.list'),
    ('DocSearch', '文档检索', '按关键词在记录的路径/标题/目录上检索。', '{q, collection?, limit?} → {results, total}', 'tool:doc_mgr.py search <q> / plugin:doc-manager.search'),
    ('DocStats', '追踪统计', '汇总在册文档总数、按集合与按状态的分布。', '{} → {total, byCollection, byStatus}', 'tool:doc_mgr.py stats / plugin:doc-manager.stats'),
    ('DocRead', '文档读取', '按记录读取文档全文（经 docs-index.read；记录 doc-path 可回推 docs-index id）。', '{id} → {title, file, text}', 'plugin:doc-manager.read → docs-index.read'),
    ('DocDeregister', '注销文档', '把文档记录从注册表中移除（kb.obj.remove），文件本身不受影响。', '{id} → {done}', 'tool:doc_mgr.py deregister <id> / plugin:doc-manager.deregister'),
    ('DocRebaseline', '基线重置', '接受当前文件状态为新基线：重算指纹、状态置为一致（用于"已变更"确认后的采纳）。', '{id | collection} → {rebaselined}', 'tool:doc_mgr.py rebaseline / plugin:doc-manager.rebaseline'),
    ('DocLocate', '路径定位', '把记录解析为绝对路径并报告文件是否存在——定位丢失/迁移文档。', '{id} → {collection, abs, exists}', 'tool:doc_mgr.py locate <id>'),
    ('DocPrune', '缺失清理', '批量注销状态为"缺失"的记录，保持注册表与磁盘对账干净。', '{collection?} → {pruned}', 'tool:doc_mgr.py prune / plugin:doc-manager.prune'),
    ('DocReport', '追踪报告', '输出对账摘要：各状态记录清单、未登记文件清单、集合覆盖度。', '{} → {records, untrackedFiles, coverage}', 'tool:doc_mgr.py report'),
]

DM_CONCEPTS = [
    ('doc-tracking', '文档追踪', '对文档文件的登记-校验-状态生命周期管理：记录基线指纹，周期性对账发现变更与缺失。'),
    ('content-fingerprint', '内容指纹', '文件内容的 SHA-1 摘要，作为变更检查的基线——指纹不同即内容有变。'),
    ('baseline', '基线', '登记/重置时刻记录的文件指纹与时间戳；后续检查只比对不改写，直到显式重置。'),
    ('lifecycle', '生命周期', '记录在册→一致→（已变更|缺失）→（基线重置|注销）的状态迁移闭环。'),
    ('reconcile', '增量对账', '文件系统现状与注册表的双向核对：新文件建记录、记录校验状态、消失文件标记缺失。'),
    ('read-only-contract', '只读契约', '管理方法只读文件系统、只写注册表——绝不修改被追踪的文档本身。'),
    ('registry', '登记表', '全部文档记录的根对象：承载总计数与各集合/状态分布的汇总。'),
]

# 跨库 xref（SetTheory_KRS manifest）：概念→基础集合论原型
DM_XREFS = {
    'doc-collection': 'family',      # 文档集合 adapted-from 集族
    'doc-record': 'element',         # 文档记录 adapted-from 元素
    'registry': 'binary-relation',   # 登记表 adapted-from 二元关系（doc↦meta）
    'reconcile': 'difference',       # 增量对账 adapted-from 差集（在册∖磁盘 / 磁盘∖在册）
}


def std_puts(name, zh, doc, type_name):
    return [
        {'obj': name, 'q': Q_OF_TYPE, 'dataSI': type_name},
        {'obj': name, 'q': Q_DISPLAY_ZH, 'data': zh},
        {'obj': name, 'q': Q_DOC, 'data': doc},
        {'obj': name, 'q': Q_STABLE_ID, 'data': name},
    ]


def build(path=None):
    # SetTheory 跨库 xref（manifest 缺失则跳过——不阻塞建库）
    st_xref = {}
    mp = os.path.join(HERE, 'st_spec.json.manifest.json')
    if os.path.exists(mp):
        m = json.load(open(mp, encoding='utf-8'))
        st_xref = {k: '%s %s' % (m['entry'], m['si'][v])
                   for k, v in DM_XREFS.items() if v in m['si']}
    else:
        print('st manifest 缺失，跳过跨库 xref（可先跑 st_kb_gen 构建）')

    spec = {'lib': {'name': '文档管理知识库',
                    'folder': '..\\..\\KRS\\DocManage_KRS',
                    'offset': 0x280000},
            'objects': [], 'puts': []}
    objs, puts = spec['objects'], spec['puts']

    for tid, zh, doc in DM_TYPES:
        n = 'dm:type:%s' % tid
        objs.append({'id': tid, 'name': n})
        puts += std_puts(n, zh, doc, 'dm:type:schema-type')
        if tid in st_xref:
            puts.append({'obj': n, 'q': 'dm:q:adapted-from', 'dataXref': st_xref[tid]})

    for qid, zh, doc, mt in DM_QUALS:
        n = 'dm:q:%s' % qid
        objs.append({'id': qid, 'name': n})
        puts += std_puts(n, zh, doc, 'dm:type:quality-type')
        puts.append({'obj': n, 'q': 'dm:q:managed-by', 'data': 'material:%s' % mt})

    for sid, zh, doc in DM_STATES:
        n = 'dm:state:%s' % sid
        objs.append({'id': sid, 'name': n})
        puts += std_puts(n, zh, doc, 'dm:type:doc-state')

    for cid, zh, doc in DM_COLS:
        n = 'dm:col:%s' % cid
        objs.append({'id': cid, 'name': n})
        puts += std_puts(n, zh, doc, 'dm:type:doc-collection')
        if 'doc-collection' in st_xref:
            puts.append({'obj': n, 'q': 'dm:q:adapted-from', 'dataXref': st_xref['doc-collection']})

    for mid, zh, doc, sig, binding in DM_METHODS:
        n = 'dm:method:%s' % mid
        objs.append({'id': mid, 'name': n})
        puts += std_puts(n, zh, doc, 'dm:type:doc-method')
        dom, rng = sig.split('→', 1)
        puts.append({'obj': n, 'q': 'dm:q:method-domain', 'data': dom.strip()})
        puts.append({'obj': n, 'q': 'dm:q:method-range', 'data': rng.strip()})
        puts.append({'obj': n, 'q': 'dm:q:method-binding', 'data': binding})

    for cid, zh, doc in DM_CONCEPTS:
        n = 'dm:c:%s' % cid
        objs.append({'id': cid, 'name': n})
        puts += std_puts(n, zh, doc, 'dm:type:concept')
        if cid in st_xref:
            puts.append({'obj': n, 'q': 'dm:q:adapted-from', 'dataXref': st_xref[cid]})

    # 登记表根对象
    n = 'dm:registry'
    objs.append({'id': 'registry', 'name': n})
    puts += std_puts(n, '文档登记表', '全部文档记录的汇总根对象：doc-count 承载在册总数，各集合对象 doc-count 承载分类计数。', 'dm:type:registry')

    if path:
        json.dump(spec, open(path, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
        print('wrote %s objects=%d puts=%d' % (path, len(objs), len(puts)))
    return spec


if __name__ == '__main__':
    build(os.path.join(HERE, 'dm_spec.json'))
