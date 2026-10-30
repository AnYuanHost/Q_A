# -*- coding: utf-8 -*-
"""Generate B2/B3/Q0 specs: concepts, arguments, question contracts."""
import json, os

B0E = 65791  # B0 entry
# B0 quality SIs
Q = {'of-type': 786462, 'stable-id': 786463, 'display-zh': 786464,
     'display-en': 786465, 'doc': 786466, 'original-term': 786467,
     'in-lang': 786468, 'sense-of': 786469, 'defined-as': 786470,
     'applies-to': 786471, 'supports': 786473, 'opposes': 786474,
     'responds-to': 786476, 'assumes': 786477, 'premise': 786481,
     'conclusion': 786482, 'has-status': 786487, 'has-alias': 786489,
     'solves': 786493, 'fallback-of': 786494, 'unresolved-cause': 786495,
     'compare-dim': 786499, 'result-code': 786500}
# B0 type SIs
T = {'concept-entry': 786442, 'concept-sense': 786443, 'position': 786447,
     'argument': 786448, 'proposition': 786449, 'question': 786450,
     'method': 786451}
L = {'zh': 786506, 'en': 786507, 'sa': 786508}
ST = {'draft': 786501}
B1E = 65796  # B1 entry (for cites to works later)


def base(objects, puts, gid, name, t_si, zh, en='', status='draft'):
    objects.append({'id': gid, 'name': name})
    puts.append({'obj': name, 'q': Q['of-type'],
                 'dataXref': '%d %d' % (B0E, t_si)})
    puts.append({'obj': name, 'q': Q['display-zh'], 'data': zh})
    if en:
        puts.append({'obj': name, 'q': Q['original-term'], 'data': en})
    puts.append({'obj': name, 'q': Q['stable-id'], 'data': name})
    puts.append({'obj': name, 'q': Q['has-status'],
                 'dataXref': '%d %d' % (B0E, ST[status])})


def gen_b2():
    objects, puts = [], []
    CONCEPTS = [
        ('knowledge', 'epi:concept:knowledge', '知识', 'knowledge'),
        ('belief', 'epi:concept:belief', '信念', 'belief'),
        ('justification', 'epi:concept:justification', '证成', 'justification'),
        ('truth', 'epi:concept:truth', '真理', 'truth'),
        ('perception', 'epi:concept:perception', '知觉', 'perception'),
        ('inference', 'epi:concept:inference', '推理', 'inference'),
        ('testimony', 'epi:concept:testimony', '证言', 'testimony'),
        ('understanding', 'epi:concept:understanding', '理解', 'understanding'),
        ('skepticism', 'epi:concept:skepticism', '怀疑', 'skepticism'),
        ('introspection', 'epi:concept:introspection', '内省', 'introspection'),
        ('memory', 'epi:concept:memory', '记忆', 'memory'),
        ('reason', 'epi:concept:reason', '理性', 'reason'),
        ('evidence', 'epi:concept:evidence', '证据', 'evidence'),
        ('certainty', 'epi:concept:certainty', '确定性', 'certainty'),
        ('wisdom', 'epi:concept:wisdom', '智慧', 'wisdom'),
        ('zhi', 'epi:concept:zhi', '知', 'zhī'),
        ('gewu-zhizhi', 'epi:concept:gewu-zhizhi', '格物致知', 'géwù zhìzhī'),
        ('liangzhi', 'epi:concept:liangzhi', '良知', 'liángzhī'),
        ('pramana', 'epi:concept:pramana', '量', 'pramāṇa'),
        ('pratyaksa', 'epi:concept:pratyaksa', '现量', 'pratyakṣa'),
        ('anumana', 'epi:concept:anumana', '比量', 'anumāna'),
        ('sabda', 'epi:concept:sabda', '声量', 'śabda'),
        ('ming-shi', 'epi:concept:ming-shi', '名实', 'míng shí'),
        ('episteme', 'epi:concept:episteme', '知识（希腊）', 'epistēmē'),
        ('doxa', 'epi:concept:doxa', '意见（希腊）', 'doxa'),
    ]
    for gid, name, zh, en in CONCEPTS:
        base(objects, puts, gid, name, T['concept-entry'], zh, en)
    # a few seed senses demonstrating the sense-of model
    SENSES = [
        ('knowledge-jtb', 'epi:sense:knowledge-jtb', 'knowledge',
         '知识作为有证成的真信念（JTB 分析）',
         'Knowledge as justified true belief (JTB analysis)'),
        ('knowledge-pramana', 'epi:sense:knowledge-pramana', 'knowledge',
         '由正量所生的知识（印度量论语境）',
         'Knowledge produced by a pramāṇa (Indian pramāṇa context)'),
        ('belief-doxa', 'epi:sense:belief-doxa', 'belief',
         '作为命题态度的信念（希腊 doxa 语境）',
         'Belief as propositional attitude (Greek doxa context)'),
    ]
    for gid, name, concept, zh, en in SENSES:
        base(objects, puts, gid, name, T['concept-sense'], zh, en)
        puts.append({'obj': name, 'q': Q['sense-of'],
                     'dataSI': 'epi:concept:%s' % concept})
        puts.append({'obj': name, 'q': Q['defined-as'], 'data': zh})
    return {'lib': {'name': '认识论概念知识库',
                    'folder': '..\\..\\KRS\\Epi_Concepts_KRS',
                    'offset': 0xE0000},
            'objects': objects, 'puts': puts}


def gen_b3():
    objects, puts = [], []
    PROPS = [
        ('jtb', 'epi:prop:jtb', '知识=有证成的真信念',
         'Knowledge is justified true belief'),
        ('exp-source', 'epi:prop:exp-source', '经验是一切知识的来源',
         'Experience is the source of all knowledge'),
        ('perception-pramana', 'epi:prop:perception-pramana',
         '知觉是一种量（认识来源）',
         'Perception is a pramāṇa (source of knowledge)'),
        ('regress-stop', 'epi:prop:regress-stop', '证成链条必须在某处终止',
         'The justificatory regress must terminate somewhere'),
    ]
    for gid, name, zh, en in PROPS:
        base(objects, puts, gid, name, T['proposition'], zh, en)
    ARGS = [
        ('gettier', 'epi:arg:gettier', '盖梯尔反例',
         'Gettier counterexamples: JTB can be true by luck'),
        ('agrippa', 'epi:arg:agrippa', '阿格里帕三难',
         'Agrippa trilemma: regress, circularity, or dogma'),
        ('dream', 'epi:arg:dream', '梦境论证',
         'Dream argument: perceptual experience is indistinguishable from dreaming'),
        ('smoke-fire', 'epi:arg:smoke-fire', '烟山火推理',
         'Smoke-fire inference: wherever smoke, there fire (Nyāya stock example)'),
    ]
    for gid, name, zh, en in ARGS:
        base(objects, puts, gid, name, T['argument'], zh, en)
    # links
    puts.append({'obj': 'epi:arg:gettier', 'q': Q['opposes'],
                 'dataSI': 'epi:prop:jtb'})
    puts.append({'obj': 'epi:arg:agrippa', 'q': Q['conclusion'],
                 'dataSI': 'epi:prop:regress-stop'})
    puts.append({'obj': 'epi:arg:dream', 'q': Q['opposes'],
                 'dataSI': 'epi:prop:exp-source'})
    puts.append({'obj': 'epi:arg:smoke-fire', 'q': Q['supports'],
                 'dataSI': 'epi:prop:perception-pramana'})
    return {'lib': {'name': '认识论论证知识库',
                    'folder': '..\\..\\KRS\\Epi_Arguments_KRS',
                    'offset': 0xF0000},
            'objects': objects, 'puts': puts}


def gen_q0():
    objects, puts = [], []
    QUESTIONS = [
        ('resolve-concept', 'epi:q:resolve-concept', '概念解析',
         'Epi.ResolveConcept {term, lang?, tradition?} -> senses+disambiguation'),
        ('find-position', 'epi:q:find-position', '立场检索',
         'Epi.FindPosition {question, holder?, context?} -> attributed positions'),
        ('trace-argument', 'epi:q:trace-argument', '论证追踪',
         'Epi.TraceArgument {claim, depth?} -> premises/conclusion/objections'),
        ('compare-positions', 'epi:q:compare-positions', '立场比较',
         'Epi.ComparePositions {positions, dims} -> agreements/differences'),
        ('assess-evidence', 'epi:q:assess-evidence', '证据评价',
         'Epi.AssessEvidence {claim, evidence, perspective} -> evaluation'),
        ('find-counterargument', 'epi:q:find-counterargument', '反论证检索',
         'Epi.FindCounterargument {argument, scope?} -> counterexamples'),
        ('report-unresolved', 'epi:q:report-unresolved', '未解上报',
         'Epi.ReportUnresolved {task, cause, context} -> kernel unresolved record'),
    ]
    for gid, name, zh, en in QUESTIONS:
        base(objects, puts, gid, name, T['question'], zh, en)
    # result-code enum objects (unresolved causes, per plan §7.3)
    CODES = [
        ('RESOLVED', 'epi:rc:resolved', '已解决'),
        ('PARTIAL', 'epi:rc:partial', '部分解决'),
        ('NO_PROVIDER', 'epi:rc:no-provider', '无解法提供库'),
        ('NO_MATCH', 'epi:rc:no-match', '无匹配解法'),
        ('SOURCE_MISSING', 'epi:rc:source-missing', '来源缺失'),
        ('AMBIGUOUS', 'epi:rc:ambiguous', '歧义未消'),
        ('LIMIT', 'epi:rc:limit', '预算耗尽'),
        ('ERROR', 'epi:rc:error', '执行错误'),
    ]
    for gid, name, zh in CODES:
        objects.append({'id': gid, 'name': name})
        puts.append({'obj': name, 'q': Q['of-type'],
                     'dataXref': '%d %d' % (B0E, 786441)})  # enum
        puts.append({'obj': name, 'q': Q['display-zh'], 'data': zh})
        puts.append({'obj': name, 'q': Q['stable-id'], 'data': gid})
    return {'lib': {'name': '认识论问题知识库',
                    'folder': '..\\..\\KRS\\Epi_Questions_KRS',
                    'offset': 0x100000},
            'objects': objects, 'puts': puts}


if __name__ == '__main__':
    here = os.path.dirname(os.path.abspath(__file__))
    for tag, gen in (('b2', gen_b2), ('b3', gen_b3), ('q0', gen_q0)):
        spec = gen()
        out = os.path.join(here, 'epi_%s_spec.json' % tag)
        json.dump(spec, open(out, 'w', encoding='utf-8'),
                  ensure_ascii=False, indent=1)
        print('%s objects=%d puts=%d'
              % (out, len(spec['objects']), len(spec['puts'])))
