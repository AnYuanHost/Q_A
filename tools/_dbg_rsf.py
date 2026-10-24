f = r'Solution/h.cpp/SolutionFactory.cpp'
raw = open(f, 'rb').read()
bom = raw[:3] == b'\xef\xbb\xbf'
s = raw.decode('utf-8-sig')
crlf = '\r\n' in s
s = s.replace('\r\n', '\n')

# 在递归求值入口打印 NodeParameter 结构与 [0]/[1] 内容
old = '''        if (GetEleOrder(Domain, Domain_NodeParameter).Size == 0) {
            NewOrderedPairFunction(EmptyElement, Range);
            Range.Size = 0;

            //'''
new = '''        if (GetEleOrder(Domain, Domain_NodeParameter).Size == 0) {
            {
                Element& NP = GetEleOrder(Domain, Domain_NodeParameter);
                char Buf[512];
                unsigned int NPSize = GetEleOrderSize(NP);
                _snprintf_s(Buf, sizeof(Buf), _TRUNCATE,
                    "[RSF] np size=%u key=%p null=%d\\n", NPSize, (void*)NP.KeySpace,
                    (int)NullElementSetTest(NP, NullElementSet));
                fputs(Buf, stderr);
                for (unsigned int qi = 0; qi < NPSize && qi < 4; qi++) {
                    Element& Q = GetEleOrder(NP, qi);
                    if (Q.KeySpace != nullptr && Q.Size > 0) {
                        std::string Txt(Q.KeySpace, Q.Size);
                        while (!Txt.empty() && (Txt.back() == '\\0' || Txt.back() == ' ')) Txt.pop_back();
                        _snprintf_s(Buf, sizeof(Buf), _TRUNCATE, "[RSF]  np[%u]='%s'\\n", qi, Txt.c_str());
                    }
                    else {
                        _snprintf_s(Buf, sizeof(Buf), _TRUNCATE, "[RSF]  np[%u]=<empty size=%u>\\n", qi, Q.Size);
                    }
                    fputs(Buf, stderr);
                }
                fflush(stderr);
            }
            NewOrderedPairFunction(EmptyElement, Range);
            Range.Size = 0;

            //'''
assert s.count(old) == 1, 'anchor1 %d' % s.count(old)
s = s.replace(old, new, 1)

# 在语境查找失败处打印被查的名字 + 语境字典规模
old2 = '''                GetEleOrder(GetEleOrder(Domain, Domain_ParaPair), 0) |= GetEleOrder(GetEleOrder(Domain, Domain_NodeParameter), 1);
                GetEleOrder(GetEleOrder(Domain, Domain_ParaPair), 1) |= GetEleOrder(Domain, Domain_ContextDictionaries);
                SelectSolutionLanguageContextDictionariesFunction(GetEleOrder(Domain, Domain_ParaPair), GetEleOrder(Domain, Domain_UInt));

                if (GetUIntElement(GetEleOrder(Domain, Domain_UInt)) == UINT_MAX) {
                    Element ExcElement;
                    throw ExcElement;
                }'''
new2 = '''                GetEleOrder(GetEleOrder(Domain, Domain_ParaPair), 0) |= GetEleOrder(GetEleOrder(Domain, Domain_NodeParameter), 1);
                GetEleOrder(GetEleOrder(Domain, Domain_ParaPair), 1) |= GetEleOrder(Domain, Domain_ContextDictionaries);
                SelectSolutionLanguageContextDictionariesFunction(GetEleOrder(Domain, Domain_ParaPair), GetEleOrder(Domain, Domain_UInt));

                if (GetUIntElement(GetEleOrder(Domain, Domain_UInt)) == UINT_MAX) {
                    {
                        Element& Key = GetEleOrder(GetEleOrder(Domain, Domain_NodeParameter), 1);
                        Element& CD = GetEleOrder(Domain, Domain_ContextDictionaries);
                        char Buf[512];
                        std::string Txt = (Key.KeySpace != nullptr && Key.Size > 0)
                            ? std::string(Key.KeySpace, Key.Size) : std::string("<none>");
                        while (!Txt.empty() && (Txt.back() == '\\0' || Txt.back() == ' ')) Txt.pop_back();
                        _snprintf_s(Buf, sizeof(Buf), _TRUNCATE,
                            "[RSF] CTX MISS key='%s' cdPage=%u\\n", Txt.c_str(),
                            (unsigned int)GetEleOrderSize(CD));
                        fputs(Buf, stderr); fflush(stderr);
                    }
                    Element ExcElement;
                    throw ExcElement;
                }'''
assert s.count(old2) == 1, 'anchor2 %d' % s.count(old2)
s = s.replace(old2, new2, 1)

if crlf:
    s = s.replace('\n', '\r\n')
open(f, 'wb').write((b'\xef\xbb\xbf' if bom else b'') + s.encode('utf-8'))
print('rsf instrumented')
