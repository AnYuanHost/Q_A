# -*- coding: utf-8 -*-
# W1-4: KRSWriteMutex —— 超索引语境字典写互斥（写原语与宿主读 op 共用）
import io, sys

ROOT = r'D:\AGI\Q_A\AI0001\Q_A'
LOCK = '\tstd::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);\n'

def patch(path, repls, must=True):
    p = ROOT + '\\' + path
    s = io.open(p, encoding='utf-8-sig').read()
    orig = s
    for old, new in repls:
        if old not in s:
            print('MISS:', path, '|', old[:70].replace('\n', '\\n'))
            if must: sys.exit(1)
            continue
        s = s.replace(old, new, 1)
    if s != orig:
        io.open(p, 'w', encoding='utf-8', newline='').write('\ufeff' + s.lstrip('\ufeff'))
        print('patched:', path)

# ---- 1) SubEES_SuperIndex.h：extern 声明 ----
patch(r'ESM_Manage\h.cpp\SubEES_SuperIndex.h', [
    ('#include"E_S_M/h.cpp/E_S_M.h"\n\nnamespace Q_A {',
     '#include"E_S_M/h.cpp/E_S_M.h"\n#include<mutex>\n\nnamespace Q_A {'),
    ('namespace Q_A {\n\tnamespace SuperIndexSubEES_Struct {',
     'namespace Q_A {\n'
     '\t// KRS 写互斥：超索引语境（SuperIndexSubEES）字典增删改的全局串行点——\n'
     '\t// 写原语（Login/Logout/Put*/Retain/Defragment）与宿主读 op（如\n'
     '\t// kbase.objects 页表枚举）共用，防止写线程与枚举线程并发遍历页表。\n'
     '\textern std::recursive_mutex KRSWriteMutex;\n\n'
     '\tnamespace SuperIndexSubEES_Struct {'),
])

# ---- 2) SubEES_SuperIndex.cpp：定义 + 六个写函数加锁 ----
repls = [
    ('\tSet SuperIndexSubEES(EmptyElement, SuperIndexSubEESTest);',
     '\tSet SuperIndexSubEES(EmptyElement, SuperIndexSubEESTest);\n\n'
     '\t// KRS 写互斥定义（声明见 SubEES_SuperIndex.h）\n'
     '\tstd::recursive_mutex KRSWriteMutex;'),
]
for fn in ['PutInformationSuperIndexSubEESFunction',
           'PutSuperIndexSuperIndexSubEESFunction',
           'LoginSuperIndexSubEESFunction',
           'LogoutSuperIndexSubEESFunction',
           'DefragmentSuperIndexSubEESFunction',
           'RetainSuperIndexSubEESFunction']:
    repls.append(('\tbool %s(Element& Domain, Element& Range)\n\t{\n' % fn,
                  '\tbool %s(Element& Domain, Element& Range)\n\t{\n%s' % (fn, LOCK)))
patch(r'ESM_Manage\h.cpp\SubEES_SuperIndex.cpp', repls)

# ---- 3) Service.cpp：两个宿主读 op 加锁（页表枚举需与写互斥） ----
patch(r'Service_Base\h.cpp\Service.cpp', [
    ('\tbool ServiceKBaseListFunction(Element& Domain, Element& Range)\n\t{\n',
     '\tbool ServiceKBaseListFunction(Element& Domain, Element& Range)\n\t{\n' + LOCK),
    ('\tbool ServiceKBaseObjectsFunction(Element& Domain, Element& Range)\n\t{\n',
     '\tbool ServiceKBaseObjectsFunction(Element& Domain, Element& Range)\n\t{\n' + LOCK),
])
print('done')
