# -*- coding: utf-8 -*-
"""P2 spec generator: T/D tradition+theme libs (phase A) and X/A0 bridge/app
libs (phase B, reads sibling manifests for xref targets).

Usage:
  python -X utf8 tools/epi_p2_gen.py            # phase A: emit T/D specs
  python -X utf8 tools/epi_p2_gen.py --phase-b  # emit X01/X02/A0 specs
"""
import json, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))

B0, B1, B2, B3, Q0 = 65791, 65796, 65913, 65807, 65997

# B0 quality SIs
QT = dict(oftype=786462, sid=786463, dzh=786464, den=786465, doc=786466,
          oterm=786467, inlang=786468, senseof=786469, defas=786470,
          appto=786471, heldby=786472, supp=786473, opp=786474,
          resp=786476, assum=786477, cites=786478, otext=786479,
          ttext=786480, prem=786481, concl=786482, rsub=786483,
          rpred=786484, robj=786485, rnote=786486, status=786487,
          alias=786489, period=786490, region=786491, ver=786492,
          solves=786493, fbof=786494, uncause=786495, authorof=786496,
          infby=786497, corr=786498, cdim=786499, rcode=786500)
# B0 type SIs
TY = dict(sense=786443, trad=786444, person=786445, work=786446, pos=786447,
          arg=786448, prop=786449, ques=786450, meth=786451, comp=786454,
          rres=786455, rel=786456, concept=786442)
ST = dict(draft=786501, verified=786503, published=786504)
LG = dict(zh=786506, en=786507, sa=786508, pi=786509, bo=786510, grc=786511,
          la=786512, de=786517, fr=786518, ja=786520)
# B2 concept-entry SIs (rebuilt entry 65829)
C2 = dict(knowledge=917512, belief=917514, justification=917515, truth=917516,
          perception=917517, inference=917518, testimony=917519,
          understanding=917520, skepticism=917521, introspection=917522,
          memory=917523, reason=917524, evidence=917525, certainty=917526,
          wisdom=917527, zhi=917528, gewu=917529, liangzhi=917530,
          pramana=917531, pratyaksa=917532, anumana=917533, sabda=917534,
          mingshi=917535, episteme=917536, doxa=917537)
# B1 persons/works
P1 = dict(hume=851974, kant=851975, descartes=851976, gautama=851977,
          plato=851978, treatise=851979, enquiry=851980, cpr=851981,
          meditations=851982, nyayasutra=851983, theaetetus=851984)
# B3 arguments
A3 = dict(jtb=983046, gettier=983050, agrippa=983051, dream=983052,
          smoke=983053)
# Q0 contracts / result codes
QQ = dict(resolve=1048582, findpos=1048583, trace=1048584, cmp=1048585,
          assess=1048586, counter=1048587, unresolved=1048588,
          RESOLVED=1048589, PARTIAL=1048590, NO_PROVIDER=1048591,
          NO_MATCH=1048592, SOURCE_MISSING=1048593, AMBIGUOUS=1048594)


def xref(e, si):
    return {'dataXref': '%d %d' % (e, si)}


class Spec:
    def __init__(self, name, folder, offset):
        # daemon CWD=x64/Release：folder 用相对仓库根的 ..\\..\\KRS\\ 前缀
        if not folder.startswith('..'):
            folder = '..\\..\\KRS\\' + folder
        self.d = {'lib': {'name': name, 'folder': folder, 'offset': offset},
                  'objects': [], 'puts': []}

    def obj(self, oid):
        self.d['objects'].append({'id': oid, 'name': oid})
        return oid

    def put(self, obj, q, **kw):
        p = {'obj': obj, 'q': q}
        p.update(kw)
        self.d['puts'].append(p)

    def base(self, oid, tysi, sid, zh, en='', doc=''):
        self.put(oid, QT['oftype'], **xref(B0, tysi))
        self.put(oid, QT['sid'], data=sid)
        self.put(oid, QT['dzh'], data=zh)
        if en:
            self.put(oid, QT['den'], data=en)
        if doc:
            self.put(oid, QT['doc'], data=doc)
        self.put(oid, QT['status'], **xref(B0, ST['draft']))

    def tradition(self, oid, sid, zh, en, doc):
        self.obj(oid)
        self.base(oid, TY['trad'], sid, zh, en, doc)

    def person(self, oid, sid, zh, en, doc='', lang='en', b1si=None):
        self.obj(oid)
        self.base(oid, TY['person'], sid, zh, en, doc)
        if b1si:
            self.put(oid, QT['corr'], **xref(B1, b1si))
        return oid

    def work(self, oid, sid, zh, en, doc='', author=None, b1si=None,
             lang='la'):
        self.obj(oid)
        self.base(oid, TY['work'], sid, zh, en, doc)
        if author:
            if isinstance(author, int):
                self.put(oid, QT['authorof'], **xref(B1, author))
            else:
                self.put(oid, QT['authorof'], dataSI=author)
        if b1si:
            self.put(oid, QT['corr'], **xref(B1, b1si))
        self.put(oid, QT['inlang'], **xref(B0, LG[lang]))

    def sense(self, oid, sid, zh, en, doc, b2key=None, oterm='', lang='en',
              applies=None):
        self.obj(oid)
        self.base(oid, TY['sense'], sid, zh, en, doc)
        if b2key:
            self.put(oid, QT['senseof'], **xref(B2, C2[b2key]))
        if oterm:
            self.put(oid, QT['oterm'], data=oterm)
            self.put(oid, QT['inlang'], **xref(B0, LG[lang]))
        if applies:
            self.put(oid, QT['appto'], data=applies)

    def position(self, oid, sid, zh, en, doc, holders=None, supp=None,
                 opp=None, resp=None):
        self.obj(oid)
        self.base(oid, TY['pos'], sid, zh, en, doc)
        for h in holders or []:
            if isinstance(h, tuple):
                self.put(oid, QT['heldby'], **xref(h[0], h[1]))
            else:
                self.put(oid, QT['heldby'], dataSI=h)
        for s2 in supp or []:
            self._link(oid, QT['supp'], s2)
        for s2 in opp or []:
            self._link(oid, QT['opp'], s2)
        for s2 in resp or []:
            self._link(oid, QT['resp'], s2)

    def prop(self, oid, sid, zh, en, doc):
        self.obj(oid)
        self.base(oid, TY['prop'], sid, zh, en, doc)

    def argument(self, oid, sid, zh, en, doc, premises, conclusion,
                 corr=None):
        self.obj(oid)
        self.base(oid, TY['arg'], sid, zh, en, doc)
        for p in premises:
            self.put(oid, QT['prem'], dataSI=p)
        self.put(oid, QT['concl'], dataSI=conclusion)
        if corr:
            self.put(oid, QT['corr'], **xref(corr[0], corr[1]))

    def _link(self, oid, q, target):
        if isinstance(target, tuple):
            self.put(oid, q, **xref(target[0], target[1]))
        else:
            self.put(oid, q, dataSI=target)

    def write(self, fname):
        p = os.path.join(HERE, fname)
        json.dump(self.d, open(p, 'w', encoding='utf-8'),
                  ensure_ascii=False, indent=1)
        print('wrote %s objects=%d puts=%d'
              % (fname, len(self.d['objects']), len(self.d['puts'])))


# ---------------- T05 理性主义 ----------------
def gen_t05():
    s = Spec('认识论理性主义知识库', 'Epi_Rationalism_KRS', 0x110000)
    s.tradition('epi:trad:rationalism', 'epi:trad:rationalism', '理性主义',
                'Rationalism',
                '近代欧洲强调理性、先天要素与演绎为知识核心的路线；'
                '“理性主义”作为史学归类有争议，各作者理论差异分别记录。')
    s.person('epi:person:descartes', 'epi:person:descartes', '笛卡尔',
             'René Descartes', '近代哲学奠基者之一；方法论怀疑与直观演绎。',
             'fr', P1['descartes'])
    s.person('epi:person:spinoza', 'epi:person:spinoza', '斯宾诺莎',
             'Baruch Spinoza', '实体一元论；知识三种等级。', 'la')
    s.person('epi:person:leibniz', 'epi:person:leibniz', '莱布尼茨',
             'G.W. Leibniz', '单子论；必然真理与事实真理区分。', 'de')
    s.work('epi:work:meditations', 'epi:work:meditations', '第一哲学沉思集',
           'Meditations on First Philosophy', author=P1['descartes'],
           b1si=P1['meditations'], lang='la')
    s.work('epi:work:ethics', 'epi:work:ethics', '伦理学',
           'Ethica ordine geometrico demonstrata', lang='la')
    s.sense('epi:sense:innate-idea', 'epi:sense:innate-idea', '天赋观念',
            'innate idea', '不依赖经验而存在于理智中的观念来源主张。')
    s.sense('epi:sense:intuition', 'epi:sense:intuition', '理性直观',
            'rational intuition', '对自明真理的直接理智把握。',
            b2key='reason')
    s.sense('epi:sense:deduction', 'epi:sense:deduction', '演绎',
            'deduction', '从自明前提必然推出结论的推理。',
            b2key='inference')
    s.sense('epi:sense:necessary-truth', 'epi:sense:necessary-truth',
            '必然真理', 'necessary truth',
            '莱布尼茨：其否定蕴含矛盾的真理，依矛盾律可知。',
            b2key='truth')
    s.prop('epi:prop:cogito-p', 'epi:prop:cogito-p', '我在怀疑这一活动不可怀疑',
           'the act of doubting cannot itself be doubted',
           '笛卡尔第一沉思的结论前提。')
    s.prop('epi:prop:cogito-c', 'epi:prop:cogito-c', '我思故我在',
           'cogito ergo sum', '作为思考主体存在不可怀疑。')
    s.position('epi:pos:cogito', 'epi:pos:cogito', '我思作为第一确定点',
               'cogito as first certainty',
               '普遍怀疑后剩余的自明起点；直观而非推论。',
               holders=[(B1, P1['descartes'])])
    s.position('epi:pos:innate', 'epi:pos:innate', '天赋观念论',
               'innate ideas doctrine',
               '部分观念与原则为理智固有，非全部来自感觉经验。',
               holders=[(B1, P1['descartes']), 'epi:person:leibniz'])
    s.position('epi:pos:three-knowledge', 'epi:pos:three-knowledge',
               '知识三等级', 'three kinds of knowledge',
               '斯宾诺莎：想象/意见、理性、直观知识逐级提高确定性。',
               holders=['epi:person:spinoza'])
    s.position('epi:pos:necessary-vs-factual', 'epi:pos:necessary-vs-factual',
               '必然真理与事实真理二分', 'necessary vs factual truths',
               '莱布尼茨：推理真理依矛盾律、事实真理依充足理由律。',
               holders=['epi:person:leibniz'])
    s.argument('epi:arg:cogito', 'epi:arg:cogito', '我思论证', 'cogito argument',
               '由怀疑活动的不可怀疑性推出主体存在。',
               ['epi:prop:cogito-p'], 'epi:prop:cogito-c',
               corr=(B3, A3['dream']))
    s.write('epi_t05_spec.json')


# ---------------- T06 经验主义 ----------------
def gen_t06():
    s = Spec('认识论经验主义知识库', 'Epi_Empiricism_KRS', 0x120000)
    s.tradition('epi:trad:empiricism', 'epi:trad:empiricism', '经验主义',
                'Empiricism',
                '主张知识主要来源于经验；不简化为“只信感觉”：'
                '洛克/贝克莱/休谟在观念来源、抽象、因果上立场各异。')
    s.person('epi:person:locke', 'epi:person:locke', '洛克', 'John Locke',
             '白板说与观念二来源（感觉/反省）。')
    s.person('epi:person:berkeley', 'epi:person:berkeley', '贝克莱',
             'George Berkeley', '存在即被感知；非物质论。')
    s.person('epi:person:hume', 'epi:person:hume', '休谟', 'David Hume',
             '印象/观念区分；因果与归纳怀疑。', 'en', P1['hume'])
    s.work('epi:work:essay', 'epi:work:essay', '人类理解论',
           'An Essay Concerning Human Understanding', lang='en')
    s.work('epi:work:treatise', 'epi:work:treatise', '人性论',
           'A Treatise of Human Nature', author=P1['hume'],
           b1si=P1['treatise'], lang='en')
    s.work('epi:work:enquiry', 'epi:work:enquiry', '人类理解研究',
           'An Enquiry Concerning Human Understanding', author=P1['hume'],
           b1si=P1['enquiry'], lang='en')
    s.sense('epi:sense:impression', 'epi:sense:impression', '印象',
            'impression', '休谟：强烈生动的直接知觉材料，观念的来源。',
            b2key='perception')
    s.sense('epi:sense:idea', 'epi:sense:idea', '观念', 'idea',
            '印象在思维中的较弱摹本；亦指洛克意义上一切意识对象。',
            b2key='belief')
    s.sense('epi:sense:tabula-rasa', 'epi:sense:tabula-rasa', '白板',
            'tabula rasa', '洛克：心灵初始无内容，经验提供全部材料。',
            oterm='tabula rasa', lang='la')
    s.sense('epi:sense:causal-inference', 'epi:sense:causal-inference',
            '因果推断', 'causal inference',
            '由经验恒常联结形成的超出当下知觉的推断。', b2key='inference')
    s.sense('epi:sense:induction', 'epi:sense:induction', '归纳',
            'induction', '从已观察事例推向未观察事例的推理形式。',
            b2key='inference')
    s.position('epi:pos:tabula-rasa', 'epi:pos:tabula-rasa', '白板论',
               'mind as blank slate', '一切观念源于经验；反对天赋观念。',
               holders=['epi:person:locke'],
               opp=['epi:pos:innate-opp'])
    s.prop('epi:prop:esse-p', 'epi:prop:esse-p',
           '被感知是感性事物存在的全部含义', 'esse est percipi',
           '贝克莱核心命题。')
    s.prop('epi:prop:esse-c', 'epi:prop:esse-c',
           '无物质实体承担感性性质', 'no material substratum needed',
           '贝克莱对物质实体的拒斥。')
    s.position('epi:pos:esse-percipi', 'epi:pos:esse-percipi',
               '存在即被感知', 'esse est percipi',
               '感性事物的存在即其被感知；否认物质实体。',
               holders=['epi:person:berkeley'])
    s.position('epi:pos:impression-origin', 'epi:pos:impression-origin',
               '观念源于印象', 'ideas copy impressions',
               '休谟：一切观念皆可追溯到在先的印象。',
               holders=[(B1, P1['hume'])])
    s.position('epi:pos:induction-skepticism', 'epi:pos:induction-skepticism',
               '归纳问题', 'problem of induction',
               '归纳推理无法由理性或经验非循环地证成；'
               '因果推断基于习惯而非洞见必然性。',
               holders=[(B1, P1['hume'])])
    s.position('epi:pos:innate-opp', 'epi:pos:innate-opp',
               '对天赋观念论的经验主义拒斥', 'empiricist denial of innate ideas',
               '经验主义各派以不同方式否认天赋观念。',
               holders=['epi:person:locke'])
    s.argument('epi:arg:esse', 'epi:arg:esse', '存在即被感知论证',
               'esse est percipi argument',
               '由感性性质不可离知存在推出无需物质基底。',
               ['epi:prop:esse-p'], 'epi:prop:esse-c')
    s.write('epi_t06_spec.json')


# ---------------- T08 康德 ----------------
def gen_t08():
    s = Spec('认识论康德知识库', 'Epi_Kant_KRS', 0x130000)
    s.tradition('epi:trad:kant', 'epi:trad:kant', '康德批判哲学',
                'Kantian critical philosophy',
                '批判哲学：考察认识能力之条件与界限；'
                '区分先验/超验、现象/物自身与不同解释路线。')
    s.person('epi:person:kant', 'epi:person:kant', '康德', 'Immanuel Kant',
             '三大批判作者；哥白尼式革命。', 'de', P1['kant'])
    s.work('epi:work:cpr', 'epi:work:cpr', '纯粹理性批判',
           'Kritik der reinen Vernunft', author=P1['kant'],
           b1si=P1['cpr'], lang='de')
    s.sense('epi:sense:sensibility', 'epi:sense:sensibility', '感性',
            'sensibility (Sinnlichkeit)',
            '接受对象给予的认识能力；其形式为时空。',
            oterm='Sinnlichkeit', lang='de')
    s.sense('epi:sense:understanding', 'epi:sense:understanding', '知性',
            'understanding (Verstand)',
            '以概念与范畴思维对象的能力。', oterm='Verstand', lang='de')
    s.sense('epi:sense:category', 'epi:sense:category', '范畴',
            'category (Kategorie)', '知性的纯粹概念，对象思维的形式条件。',
            oterm='Kategorie', lang='de')
    s.sense('epi:sense:transcendental', 'epi:sense:transcendental', '先验',
            'transcendental', '关乎经验可能条件的；不可混同超验。',
            oterm='transzendental', lang='de')
    s.sense('epi:sense:synthetic-apriori', 'epi:sense:synthetic-apriori',
            '先天综合判断', 'synthetic a priori judgment',
            '谓词超出主词概念却又不依赖经验而必然有效的判断。',
            oterm='synthetisches Urteil a priori', lang='de')
    s.sense('epi:sense:phenomena', 'epi:sense:phenomena', '现象',
            'phenomena', '对象如其所显现于感性形式之下者。',
            oterm='Erscheinung', lang='de')
    s.sense('epi:sense:noumena', 'epi:sense:noumena', '物自身',
            'thing in itself (Ding an sich)',
            '对象独立于我们接受形式之自身；不可知但可思。',
            oterm='Ding an sich', lang='de')
    s.position('epi:pos:copernican', 'epi:pos:copernican', '哥白尼式革命',
               'Copernican revolution in epistemology',
               '对象须符合我们的认识形式，而非认识一味符合对象。',
               holders=[(B1, P1['kant'])])
    s.position('epi:pos:synthetic-apriori', 'epi:pos:synthetic-apriori',
               '先天综合判断可能', 'synthetic a priori is possible',
               '数学与纯粹自然科学的判断扩大知识且具必然性。',
               holders=[(B1, P1['kant'])])
    s.position('epi:pos:knowledge-bounds', 'epi:pos:knowledge-bounds',
               '知识限于现象', 'knowledge bounded to phenomena',
               '知识要求直观与概念结合；物自身不可知。',
               holders=[(B1, P1['kant'])])
    s.write('epi_t08_spec.json')


# ---------------- T18 先秦 ----------------
def gen_t18():
    s = Spec('认识论先秦知识库', 'Epi_ChineseClassical_KRS', 0x140000)
    for oid, zh, en, doc in [
        ('epi:trad:confucian', '先秦儒家',
         'Classical Confucianism', '孔子、孟子、荀子一系；知行与正名问题。'),
        ('epi:trad:mohist', '墨家与后期墨家',
         'Mohism and Later Mohists', '三表法、《墨经》知/名/辩理论。'),
        ('epi:trad:names', '名家', 'School of Names',
         '惠施、公孙龙；名实与指称论题。'),
        ('epi:trad:daoist', '道家',
         'Daoism', '老庄；对知与言的限度、成心与齐物的反思。')]:
        s.tradition(oid, oid, zh, en, doc)
    for oid, zh, en, doc in [
        ('epi:person:confucius', '孔子', 'Confucius', '知之为知之；学思关系。'),
        ('epi:person:mencius', '孟子', 'Mencius', '良知良能；心之官则思。'),
        ('epi:person:xunzi', '荀子', 'Xunzi', '解蔽；心知道然后可道。'),
        ('epi:person:mozi', '墨子', 'Mozi', '三表法；言必立仪。'),
        ('epi:person:gongsunlong', '公孙龙', 'Gongsun Long', '白马非马；指物论。'),
        ('epi:person:zhuangzi', '庄子', 'Zhuangzi', '成心、齐物与知无涯。')]:
        s.person(oid, oid, zh, en, doc, 'zh')
    s.sense('epi:sense:zhi-xing', 'epi:sense:zhi-xing', '知与行',
            'knowing and acting', '知识来源及其与行为关系的先秦问题。',
            b2key='zhi', oterm='知 行', lang='zh')
    s.sense('epi:sense:ming-shi', 'epi:sense:ming-shi', '名实',
            'names and actualities', '名称与其所指对象之关系问题。',
            b2key='mingshi', oterm='名 實', lang='zh')
    s.sense('epi:sense:bian', 'epi:sense:bian', '辩',
            'disputation (bian)', '《墨经》：辩者争彼，明是非之分。',
            oterm='辯', lang='zh')
    s.sense('epi:sense:chengxin', 'epi:sense:chengxin', '成心',
            'formed mind (chengxin)', '庄子：先固之见使是非随立场而生。',
            oterm='成心', lang='zh')
    s.sense('epi:sense:sanbiao', 'epi:sense:sanbiao', '三表',
            'three tests (san biao)',
            '墨子：立言三标准——本（先王之事）、原（耳目之实）、'
            '用（国家百姓之利）。', oterm='三表', lang='zh')
    s.position('epi:pos:zheng-ming', 'epi:pos:zheng-ming', '正名',
               'rectification of names', '名不符实则言行不顺；孔子政教纲领。',
               holders=['epi:person:confucius'])
    s.position('epi:pos:sanbiao', 'epi:pos:sanbiao', '言立三表',
               'speech requires three tests',
               '判断言说真伪以历史、经验与效用三重依据为准。',
               holders=['epi:person:mozi'])
    s.position('epi:pos:chengxin-relativism', 'epi:pos:chengxin-relativism',
               '是非随成心', 'right/wrong depend on formed mind',
               '庄子：无先无成心则无以判是非，齐物视角消解独断。',
               holders=['epi:person:zhuangzi'])
    s.position('epi:pos:baima', 'epi:pos:baima', '白马非马',
               'a white horse is not a horse',
               '公孙龙：名之指谓依限定成分而别，揭示名实的构成性差异。',
               holders=['epi:person:gongsunlong'])
    s.write('epi_t18_spec.json')


# ---------------- T21 正理 ----------------
def gen_t21():
    s = Spec('认识论正理知识库', 'Epi_Nyaya_KRS', 0x150000)
    s.tradition('epi:trad:nyaya', 'epi:trad:nyaya', '正理派', 'Nyāya',
                '印度正理传统：以量论为组织核心的实在论认识论；'
                '不预设与现代逻辑等价。')
    s.tradition('epi:trad:navya-nyaya', 'epi:trad:navya-nyaya', '新正理',
                'Navya-Nyāya', '甘格霞以后形式化发展的正理支脉。')
    s.person('epi:person:gautama', 'epi:person:gautama', '乔答摩',
             'Gautama Akṣapāda', '《正理经》归名作者。', 'sa', P1['gautama'])
    s.person('epi:person:vatsyayana', 'epi:person:vatsyayana', '伐兹耶雅那',
             'Vātsyāyana', '《正理经疏》作者。', 'sa')
    s.person('epi:person:gangesa', 'epi:person:gangesa', '甘格霞',
             'Gaṅgeśa', '新正理奠基者，《真理宝鬘》作者。', 'sa')
    s.work('epi:work:nyayasutra', 'epi:work:nyayasutra', '正理经',
           'Nyāya-sūtra', author=P1['gautama'], b1si=P1['nyayasutra'],
           lang='sa')
    for oid, zh, en, doc, b2k, ot in [
        ('epi:sense:pramana', '量', 'pramāṇa',
         '有效认识之工具/来源，正理量论总纲。', 'pramana', 'pramāṇa'),
        ('epi:sense:pratyaksa', '现量', 'pratyakṣa',
         '知觉之量：根境相合而生的不错乱、不可言表的直接认识。',
         'pratyaksa', 'pratyakṣa'),
        ('epi:sense:anumana', '比量', 'anumāna',
         '推理之量：由中项与谓词的遍充关系（vyāpti）推知。',
         'anumana', 'anumāna'),
        ('epi:sense:upamana', '喻量', 'upamāna',
         '类比之量：依相似性识得前所未知者。', None, 'upamāna'),
        ('epi:sense:sabda', '声量', 'śabda',
         '证言/语词之量：可信者语词所生之认识。', 'sabda', 'śabda'),
        ('epi:sense:prameya', '所量', 'prameya',
         '量所成立之认识对象全体。', None, 'prameya'),
        ('epi:sense:anyathakhyati', '非彼误现', 'anyathākhyāti',
         '正理错觉论：错误是把别处的真实性质误置于此。', None, 'anyathākhyāti')]:
        s.sense(oid, oid, zh, en, doc, b2k, ot, 'sa')
    s.position('epi:pos:four-pramanas', 'epi:pos:four-pramanas', '四量说',
               'four pramāṇas', '正理：现量、比量、喻量、声量为四种独立量。',
               holders=[(B1, P1['gautama'])])
    s.position('epi:pos:realism', 'epi:pos:realism', '正理实在论',
               'Nyāya realism',
               '认识对象为心外实有之范畴（所量）；错觉属误置而非对象虚无。',
               holders=['epi:person:vatsyayana'])
    s.position('epi:pos:navya-analysis', 'epi:pos:navya-analysis',
               '新正理形式分析', 'Navya-Nyāya formal analysis',
               '以限定词（限素/所限定）精细分析认识结构，发展严格术语体系。',
               holders=['epi:person:gangesa'])
    s.prop('epi:prop:smoke-p', 'epi:prop:smoke-p', '山有烟',
           'the hill has smoke', '中项在宗之有法上出现。')
    s.prop('epi:prop:fire-c', 'epi:prop:fire-c', '山有火',
           'the hill has fire', '由遍充关系推出。')
    s.argument('epi:arg:smoke-fire', 'epi:arg:smoke-fire', '烟山火论证',
               'smoke-fire inference',
               '由烟（中项）遍充于火推出山有火；比量标准式。',
               ['epi:prop:smoke-p'], 'epi:prop:fire-c',
               corr=(B3, A3['smoke']))
    s.write('epi_t21_spec.json')


# ---------------- T23 佛教 ----------------
def gen_t23():
    s = Spec('认识论佛教知识库', 'Epi_Buddhist_KRS', 0x160000)
    for oid, zh, en, doc in [
        ('epi:trad:madhyamaka', '中观', 'Madhyamaka',
         '龙树一系；二谛与缘起视角下的认识问题。'),
        ('epi:trad:yogacara', '瑜伽行', 'Yogācāra',
         '世亲一系；识、自证与所认识对象的构造。'),
        ('epi:trad:pramanavada', '量论学派', 'Pramāṇavāda',
         '陈那—法称一系；现量/比量、自证与遮诠。'),
        ('epi:trad:tibetan', '藏传量学', 'Tibetan pramāṇa tradition',
         '藏地对法称量论的诠释与争论。')]:
        s.tradition(oid, oid, zh, en, doc)
    for oid, zh, en, doc in [
        ('epi:person:nagarjuna', '龙树', 'Nāgārjuna', '中观开宗；缘起性空。'),
        ('epi:person:vasubandhu', '世亲', 'Vasubandhu', '瑜伽行派要师。'),
        ('epi:person:dignaga', '陈那', 'Dignāga', '量论奠基；集量论。'),
        ('epi:person:dharmakirti', '法称', 'Dharmakīrti',
         '量评释论诸品；佛教认识论体系化。')]:
        s.person(oid, oid, zh, en, doc, 'sa')
    for oid, zh, en, doc, b2k, ot, lg in [
        ('epi:sense:pramana-b', '量', 'pramāṇa',
         '佛教量论：量者不欺诳之识，指向未曾认识之对象。',
         'pramana', 'pramāṇa', 'sa'),
        ('epi:sense:pratyaksa-b', '现量', 'pratyakṣa',
         '离分别、无错乱之直接认识（法称定义）。',
         'pratyaksa', 'pratyakṣa', 'sa'),
        ('epi:sense:svasamvitti', '自证', 'svasamvitti',
         '识自体同时自明：认识与自知不二。', None, 'svasamvitti', 'sa'),
        ('epi:sense:apoha', '遮诠', 'apoha',
         '概念依排除他者而得义，不直指实在个体。', None, 'anyāpoha', 'sa'),
        ('epi:sense:two-truths', '二谛', 'two truths',
         '世俗谛与胜义谛的区分；不同传统释义不同。',
         'truth', 'satya-dvaya', 'sa')]:
        s.sense(oid, oid, zh, en, doc, b2k, ot, lg)
    s.position('epi:pos:two-pramanas', 'epi:pos:two-pramanas', '二量说',
               'only two pramāṇas',
               '陈那—法称：唯现量与比量为量，喻量并入比量、声量同。'
               '（与正理四量说对立）',
               holders=['epi:person:dignaga', 'epi:person:dharmakirti'])
    s.position('epi:pos:svasamvitti', 'epi:pos:svasamvitti', '自证说',
               'self-awareness (svasamvitti)',
               '每识必带自知之相，不然认识不能成立记忆与作用。',
               holders=['epi:person:dignaga', 'epi:person:dharmakirti'])
    s.position('epi:pos:two-truths', 'epi:pos:two-truths', '依二谛说法',
               'teaching relies on two truths',
               '龙树：不依世俗谛不得说胜义；对“一切法空”作层次化理解。',
               holders=['epi:person:nagarjuna'])
    s.write('epi_t23_spec.json')


# ---------------- D01 知识分析 ----------------
def gen_d01():
    s = Spec('认识论知识分析知识库', 'Epi_Knowledge_KRS', 0x170000)
    s.sense('epi:sense:jtb', 'epi:sense:jtb', 'JTB 分析',
            'justified true belief analysis',
            '知识=有证成的真信念之三元分析。', b2key='knowledge')
    s.sense('epi:sense:gettier-problem', 'epi:sense:gettier-problem',
            '盖梯尔问题', 'Gettier problem',
            'JTB 反例：满足三条件却因认知运气而非知识。', b2key='knowledge')
    s.sense('epi:sense:safety', 'epi:sense:safety', '安全性条件',
            'safety condition', '反运气条件：信念不易为假。',
            b2key='knowledge')
    s.sense('epi:sense:sensitivity', 'epi:sense:sensitivity', '敏感性条件',
            'sensitivity condition', '若 p 为假则不会相信 p。',
            b2key='knowledge')
    s.sense('epi:sense:know-how', 'epi:sense:know-how', '知道如何',
            'knowing how', '能力性知识与命题知识的区分问题。',
            b2key='knowledge')
    s.sense('epi:sense:understanding-d', 'epi:sense:understanding-d', '理解',
            'understanding', '把握对象间依赖关系的状态；'
            '是否可还原为知识有争议。', b2key='understanding')
    s.position('epi:pos:jtb', 'epi:pos:jtb', 'JTB 三元分析',
               'knowledge as JTB',
               'S 知道 p 当且仅当 p 真、S 信 p 且此信有证成。')
    s.position('epi:pos:gettier', 'epi:pos:gettier', 'JTB 不充分',
               'JTB insufficient (Gettier)',
               '三条件非充分：可构造满足全部条件的非知识情形。',
               opp=['epi:pos:jtb'])
    s.position('epi:pos:no-false-lemma', 'epi:pos:no-false-lemma',
               '无假引理条件', 'no false lemma',
               '第四条件路线：证成不得经过假命题。',
               resp=['epi:pos:gettier'])
    s.position('epi:pos:safety', 'epi:pos:safety', '安全性理论',
               'safety theory', '邻近可能世界中信念不易为假。')
    s.position('epi:pos:sensitivity', 'epi:pos:sensitivity', '敏感性理论',
               'sensitivity theory', '若 p 假则 S 不信 p。')
    s.position('epi:pos:knowledge-first', 'epi:pos:knowledge-first',
               '知识优先', 'knowledge first',
               '威廉姆森：知识不可分析且为证成/断定的规范起点。')
    s.position('epi:pos:intellectualism', 'epi:pos:intellectualism',
               '理智主义', 'intellectualism about know-how',
               '赖尔反对：知道如何不可还原为知道命题。')
    s.prop('epi:prop:gettier-p', 'epi:prop:gettier-p',
           '存在满足 JTB 三条件的情形', 'cases satisfy all JTB conditions',
           '以合取/析取构造。')
    s.prop('epi:prop:gettier-c', 'epi:prop:gettier-c',
           '该情形直觉上不是知识', 'yet intuitively not knowledge',
           '认知运气排除知识归属。')
    s.argument('epi:arg:gettier', 'epi:arg:gettier', '盖梯尔反例模式',
               'Gettier counterexample schema',
               '构造有证成的真信念但凭运气为真的情形。',
               ['epi:prop:gettier-p'], 'epi:prop:gettier-c',
               corr=(B3, A3['gettier']))
    s.obj('epi:cap:knowledge-analysis')
    s.base('epi:cap:knowledge-analysis', TY['meth'],
           'epi:cap:knowledge-analysis',
           '知识分析能力', 'capability: knowledge analysis',
           '声明本库可回应知识分析类问题。')
    s.put('epi:cap:knowledge-analysis', QT['solves'], **xref(Q0, QQ['findpos']))
    s.put('epi:cap:knowledge-analysis', QT['solves'], **xref(Q0, QQ['assess']))
    s.write('epi_d01_spec.json')


# ---------------- D02 证成 ----------------
def gen_d02():
    s = Spec('认识论证成知识库', 'Epi_Justification_KRS', 0x180000)
    for oid, zh, en, doc in [
        ('epi:sense:foundationalism', '基础主义', 'foundationalism',
         '证成结构有非推论性基础信念。'),
        ('epi:sense:coherentism', '融贯论', 'coherentism',
         '证成来自信念系统内部融贯。'),
        ('epi:sense:infinitism', '无穷主义', 'infinitism',
         '证成链条原则上不终止。'),
        ('epi:sense:evidentialism', '证据主义', 'evidentialism',
         '证成取决于主体拥有的证据。'),
        ('epi:sense:reliabilism', '可靠论', 'reliabilism',
         '证成取决于信念形成过程的可靠性。'),
        ('epi:sense:internalism', '内在论', 'internalism',
         '证成要素须为主体可内在通达。'),
        ('epi:sense:externalism', '外在论', 'externalism',
         '证成要素可含主体不可通达的外在条件。'),
        ('epi:sense:virtue', '德性认识论', 'virtue epistemology',
         '以理智德性为中心解释证成与知识。')]:
        s.sense(oid, oid, zh, en, doc, 'justification')
    s.position('epi:pos:foundationalism', 'epi:pos:foundationalism',
               '基础主义', 'foundationalism', '基础信念无需进一步证成。',
               opp=['epi:pos:coherentism'])
    s.position('epi:pos:coherentism', 'epi:pos:coherentism', '融贯论',
               'coherentism', '无特权基础；相互支撑成网。',
               opp=['epi:pos:foundationalism'])
    s.position('epi:pos:infinitism', 'epi:pos:infinitism', '无穷主义',
               'infinitism', '理由链条不终止亦非循环。')
    s.position('epi:pos:evidentialism', 'epi:pos:evidentialism', '证据主义',
               'evidentialism', '相信程度应与证据相符。')
    s.position('epi:pos:reliabilism', 'epi:pos:reliabilism', '可靠论',
               'reliabilism', '可靠过程产出证成；外在论代表。')
    s.position('epi:pos:internalism', 'epi:pos:internalism', '内在论',
               'internalism', '证成要素须在认知可达范围内。',
               opp=['epi:pos:reliabilism'])
    s.position('epi:pos:externalism', 'epi:pos:externalism', '外在论',
               'externalism', '可靠环境条件即可证成。',
               opp=['epi:pos:internalism'])
    s.position('epi:pos:virtue', 'epi:pos:virtue', '德性认识论',
               'virtue epistemology', '知识为理智德性之成果。')
    s.prop('epi:prop:regress-p', 'epi:prop:regress-p',
           '每一理由都需进一步理由',
           'every reason demands a further reason', '倒退的触发条件。')
    s.prop('epi:prop:regress-c', 'epi:prop:regress-c',
           '只能在基础/循环/无穷间选择',
           'foundations, circle, or regress', '阿格里帕三难结构。')
    s.argument('epi:arg:regress', 'epi:arg:regress', '证成倒退论证',
               'epistemic regress argument',
               '理由之理由的追问只能终止于基础、循环或无穷。',
               ['epi:prop:regress-p'], 'epi:prop:regress-c',
               corr=(B3, A3['agrippa']))
    s.obj('epi:cap:justification')
    s.base('epi:cap:justification', TY['meth'], 'epi:cap:justification',
           '证成评估能力', 'capability: justification assessment',
           '声明可回应证成结构类问题。')
    s.put('epi:cap:justification', QT['solves'], **xref(Q0, QQ['assess']))
    s.put('epi:cap:justification', QT['solves'], **xref(Q0, QQ['counter']))
    s.write('epi_d02_spec.json')


# ---------------- D03 认识来源 ----------------
def gen_d03():
    s = Spec('认识论认识来源知识库', 'Epi_SourcesOfKnowing_KRS', 0x190000)
    for oid, zh, en, doc, b2k in [
        ('epi:sense:perception-d', '知觉', 'perception',
         '通过感觉通道获取关于环境的认识。', 'perception'),
        ('epi:sense:memory-d', '记忆', 'memory',
         '保存既有认识与经验的来源。', 'memory'),
        ('epi:sense:introspection-d', '内省', 'introspection',
         '对自身心灵状态的直接觉察。', 'introspection'),
        ('epi:sense:testimony-d', '证言', 'testimony',
         '经他人言语传递的认识来源。', 'testimony'),
        ('epi:sense:apriori', '先验', 'a priori knowledge',
         '独立于具体经验的知识与证成方式。', 'reason')]:
        s.sense(oid, oid, zh, en, doc, b2k)
    s.position('epi:pos:direct-realism', 'epi:pos:direct-realism',
               '直接实在论', 'direct realism',
               '知觉直接呈现外部对象，无需中介观念。')
    s.position('epi:pos:representationalism', 'epi:pos:representationalism',
               '间接实在论', 'indirect/representative realism',
               '知觉经观念表征中介对象。', opp=['epi:pos:direct-realism'])
    s.position('epi:pos:disjunctivism', 'epi:pos:disjunctivism', '析取论',
               'disjunctivism', '真知觉与幻觉无共同心灵要素。')
    s.position('epi:pos:testimony-reduction', 'epi:pos:testimony-reduction',
               '证言还原论', 'testimonial reductionism',
               '证言证成须还原为知觉/记忆/推理等来源。')
    s.position('epi:pos:testimony-antireduction',
               'epi:pos:testimony-antireduction',
               '证言非还原论', 'testimonial anti-reductionism',
               '证言可为独立证成来源。',
               opp=['epi:pos:testimony-reduction'])
    s.obj('epi:cap:sources')
    s.base('epi:cap:sources', TY['meth'], 'epi:cap:sources', '来源评估能力',
           'capability: source assessment', '声明可回应认识来源类问题。')
    s.put('epi:cap:sources', QT['solves'], **xref(Q0, QQ['assess']))
    s.put('epi:cap:sources', QT['solves'], **xref(Q0, QQ['resolve']))
    s.write('epi_d03_spec.json')


# ---------------- D07 自然化 ----------------
def gen_d07():
    s = Spec('认识论自然化知识库', 'Epi_Naturalized_KRS', 0x1A0000)
    s.person('epi:person:quine', 'epi:person:quine', '奎因', 'W.V.O. Quine',
             '自然化认识论纲领提出者。')
    for oid, zh, en, doc in [
        ('epi:sense:naturalized', '自然化认识论', 'naturalized epistemology',
         '把认识论作为经验科学的分支来研究。'),
        ('epi:sense:evolutionary', '演化认识论', 'evolutionary epistemology',
         '以选择机制解释认知能力与知识增长。'),
        ('epi:sense:embodied', '具身认知', 'embodied cognition',
         '认知依赖身体与环境耦合，不限于颅内表征。'),
        ('epi:sense:enactive', '生成进路', 'enactive approach',
         '认知在感知—行动循环中生成。'),
        ('epi:sense:xphi', '实验哲学', 'experimental philosophy',
         '以经验调查检验哲学直觉。')]:
        s.sense(oid, oid, zh, en, doc, 'knowledge')
    s.position('epi:pos:naturalized', 'epi:pos:naturalized', '认识论自然化',
               'epistemology naturalized',
               '奎因：规范认识论转为对输入—输出关系的经验研究。',
               holders=['epi:person:quine'])
    s.position('epi:pos:evolutionary', 'epi:pos:evolutionary', '演化认识论',
               'evolutionary epistemology',
               '认知机制为自然选择产物；其可靠性有演化解释。')
    s.position('epi:pos:embodied', 'epi:pos:embodied', '具身/生成认知',
               'embodied/enactive cognition',
               '知觉与知识在与环境的行动耦合中构成。')
    s.position('epi:pos:xphi', 'epi:pos:xphi', '实验哲学方法',
               'experimental philosophy',
               '直觉证据的地位应由经验研究检验。')
    s.obj('epi:cap:naturalized')
    s.base('epi:cap:naturalized', TY['meth'], 'epi:cap:naturalized',
           '认知证据关联能力', 'capability: cognition-evidence',
           '声明可回应认知科学证据与认识论关联问题。')
    s.put('epi:cap:naturalized', QT['solves'], **xref(Q0, QQ['assess']))
    s.write('epi_d07_spec.json')


PHASE_A = [gen_t05, gen_t06, gen_t08, gen_t18, gen_t21, gen_t23,
           gen_d01, gen_d02, gen_d03, gen_d07]


def load_si(manifest_path):
    m = json.load(open(manifest_path, encoding='utf-8'))
    si = m.get('si', {})
    return {k: v for k, v in si.items()
            if k not in ('entry', 'context', 'offset', 'si')}


def _ents(names):
    out = {}
    for n in names:
        m = json.load(open(os.path.join(HERE, n), encoding='utf-8'))
        out[n.split('_')[1]] = m['entry']
    return out


def gen_x01():
    names = ['epi_t05_spec.json.manifest.json',
             'epi_t06_spec.json.manifest.json',
             'epi_t08_spec.json.manifest.json',
             'epi_d01_spec.json.manifest.json',
             'epi_d02_spec.json.manifest.json']
    ent = _ents(names)
    sid = {n.split('_')[1]: load_si(os.path.join(HERE, n)) for n in names}

    s = Spec('认识论证成比较知识库', 'Epi_CompareJustification_KRS', 0x1B0000)

    def cmp(oid, zh, en, doc, dim, subj, objs, note=None):
        s.obj(oid)
        s.base(oid, TY['comp'], oid, zh, en, doc)
        s.put(oid, QT['cdim'], data=dim)
        if note:
            s.put(oid, QT['rnote'], data=note)
        e, si = subj
        s.put(oid, QT['rsub'], **xref(ent[e], si))
        for e2, si2 in objs:
            s.put(oid, QT['robj'], **xref(ent[e2], si2))

    cmp('epi:cmp:knowledge-analysis', '知识观比较：JTB/直观/印象/先验',
        'comparing knowledge accounts',
        '就“何为知识”比较分析传统与三大近代路线。',
        '知识的标准与来源',
        ('d01', sid['d01']['epi:pos:jtb']),
        [('t05', sid['t05']['epi:pos:cogito']),
         ('t06', sid['t06']['epi:pos:impression-origin']),
         ('t08', sid['t08']['epi:pos:synthetic-apriori'])])
    cmp('epi:cmp:foundations', '证成结构比较：基础/融贯/我思',
        'comparing justification structures',
        '近代基础寻求与现代证成结构立场之对应与差异。',
        '证成是否有基础',
        ('d02', sid['d02']['epi:pos:foundationalism']),
        [('d02', sid['d02']['epi:pos:coherentism']),
         ('t05', sid['t05']['epi:pos:cogito'])])
    cmp('epi:cmp:innate-vs-tabula', '天赋观念 vs 白板',
        'innateness vs experience',
        '理性主义天赋论与经验主义白板说的经典对立。',
        '观念与原则的来源',
        ('t05', sid['t05']['epi:pos:innate']),
        [('t06', sid['t06']['epi:pos:tabula-rasa'])])
    cmp('epi:cmp:skepticism-limits', '认识界限：休谟归纳/康德界限/盖梯尔',
        'comparing epistemic limits',
        '三种“知识受挑战”形态：方法怀疑、来源怀疑与分析反例。',
        '挑战类型',
        ('t06', sid['t06']['epi:pos:induction-skepticism']),
        [('t08', sid['t08']['epi:pos:knowledge-bounds']),
         ('d01', sid['d01']['epi:pos:gettier'])])
    s.write('epi_x01_spec.json')


def gen_x02():
    names = ['epi_t18_spec.json.manifest.json',
             'epi_t21_spec.json.manifest.json',
             'epi_t23_spec.json.manifest.json',
             'epi_d03_spec.json.manifest.json',
             'epi_d07_spec.json.manifest.json']
    ent = _ents(names)
    sid = {n.split('_')[1]: load_si(os.path.join(HERE, n)) for n in names}

    s = Spec('认识论来源比较知识库', 'Epi_CompareSources_KRS', 0x1C0000)

    def cmp(oid, zh, en, doc, dim, subj, objs, note=None):
        s.obj(oid)
        s.base(oid, TY['comp'], oid, zh, en, doc)
        s.put(oid, QT['cdim'], data=dim)
        if note:
            s.put(oid, QT['rnote'], data=note)
        e, si = subj
        s.put(oid, QT['rsub'], **xref(ent[e], si))
        for e2, si2 in objs:
            s.put(oid, QT['robj'], **xref(ent[e2], si2))

    cmp('epi:cmp:pramana-vs-sources', '量与西方认识来源',
        'pramāṇa vs western sources',
        '正理四量与当代知觉/推理/证言来源论的对应与错位。',
        '认识来源的分类',
        ('t21', sid['t21']['epi:pos:four-pramanas']),
        [('d03', sid['d03']['epi:pos:direct-realism']),
         ('d03', sid['d03']['epi:pos:testimony-antireduction'])],
        note='upamāna 在西方来源清单中无直接对应；翻译限度须保留。')
    cmp('epi:cmp:buddhist-vs-nyaya', '佛教二量 vs 正理四量',
        'Buddhist vs Nyāya pramāṇa lists',
        '量的数量与喻量/声量地位之争。',
        '量的数目与独立性',
        ('t23', sid['t23']['epi:pos:two-pramanas']),
        [('t21', sid['t21']['epi:pos:four-pramanas'])])
    cmp('epi:cmp:sanbiao-vs-sources', '墨家三表与认识来源',
        'Mohist three tests vs sources',
        '历史/经验/效用三重标准与来源论、证言论的对读。',
        '检验标准构成',
        ('t18', sid['t18']['epi:pos:sanbiao']),
        [('d03', sid['d03']['epi:pos:testimony-antireduction'])],
        note='三表兼含效用判准，非纯来源分类；注意结构差异。')
    cmp('epi:cmp:naturalized-vs-classical', '自然化 vs 经典来源论',
        'naturalized vs classical sources',
        '奎因纲领与规范来源论（直接实在论等）的关系。',
        '规范问题的存留',
        ('d07', sid['d07']['epi:pos:naturalized']),
        [('d03', sid['d03']['epi:pos:direct-realism'])])
    s.write('epi_x02_spec.json')


def gen_a0():
    s = Spec('认识论探索知识库', 'Epi_Explorer_KRS', 0x1D0000)
    for oid, zh, en, qkey, doc in [
        ('epi:route:resolve-concept', '概念解析路由', 'resolve concept',
         'resolve', '将术语解析请求路由到 B2 及义项提供者。'),
        ('epi:route:find-position', '立场查找路由', 'find position',
         'findpos', '向已装 T/D 库请求某议题的立场记录。'),
        ('epi:route:trace-argument', '论证追踪路由', 'trace argument',
         'trace', '沿 premise/conclusion 链展开论证结构。'),
        ('epi:route:compare-positions', '立场比较路由', 'compare positions',
         'cmp', '委托 X 桥接库做多方立场对照。'),
        ('epi:route:assess-evidence', '证据评估路由', 'assess evidence',
         'assess', '向 D 库请求证成/来源评估。'),
        ('epi:route:find-counter', '反例查找路由', 'find counterargument',
         'counter', '查找与给定立场相反对的论证。')]:
        s.obj(oid)
        s.base(oid, TY['meth'], oid, zh, en, doc)
        s.put(oid, QT['solves'], **xref(Q0, QQ[qkey]))
    s.obj('epi:cap:explorer')
    s.base('epi:cap:explorer', TY['meth'], 'epi:cap:explorer', '探索器主能力',
           'capability: query decomposition and routing',
           '把用户问题分解为 Q0 公开键并向可用提供者分发；'
           '缺提供者时走未解决收尾。')
    s.put('epi:cap:explorer', QT['solves'], **xref(Q0, QQ['resolve']))
    s.obj('epi:fallback:unresolved')
    s.base('epi:fallback:unresolved', TY['rres'], 'epi:fallback:unresolved',
           '未解决汇报模板', 'unresolved-report template',
           '无解法提供库时把问题未解决信息反馈内核知识库；'
           '按技能规则此解法须为最低匹配优先级。')
    s.put('epi:fallback:unresolved', QT['fbof'], **xref(Q0, QQ['unresolved']))
    s.put('epi:fallback:unresolved', QT['rcode'], **xref(Q0, QQ['NO_PROVIDER']))
    s.put('epi:fallback:unresolved', QT['uncause'],
          data='no provider library mounted for the emitted heuristic task')
    s.write('epi_a0_spec.json')


if __name__ == '__main__':
    if '--phase-b' in sys.argv:
        gen_x01(); gen_x02(); gen_a0()
    else:
        for f in PHASE_A:
            f()
