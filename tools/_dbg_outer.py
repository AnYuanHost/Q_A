f = r'Solution/h.cpp/SolutionFactory.cpp'
raw = open(f, 'rb').read()
bom = raw[:3] == b'\xef\xbb\xbf'
s = raw.decode('utf-8-sig')
crlf = '\r\n' in s
s = s.replace('\r\n', '\n')

# 外层 ConstructRealityInformation：两次递归前后打点 + 节点树规模
old = '''        GetEleOrder(ParaOrder, Domain_NodeParameter) |= GetEleOrder(GetEleOrder(Domain, 0), DomainTree);

        RecursionSolutionFactoryConstructRealityInformationFunction(ParaOrder, GetEleOrder(Range, DomainTree));

        GetEleOrder(ParaOrder, Domain_NodeParameter) |= GetEleOrder(GetEleOrder(Domain, 0), RangeTree);

        RecursionSolutionFactoryConstructRealityInformationFunction(ParaOrder, GetEleOrder(Range, RangeTree));'''
new = '''        {
            Element& OneN = GetEleOrder(Domain, 0);
            char Buf[256];
            _snprintf_s(Buf, sizeof(Buf), _TRUNCATE,
                "[CRI] onenode size=%u aim size=%u dt=%u rt=%u\\n",
                (unsigned int)GetEleOrderSize(OneN),
                (unsigned int)GetEleOrderSize(Range),
                (unsigned int)GetEleOrderSize(GetEleOrder(OneN, DomainTree)),
                (unsigned int)GetEleOrderSize(GetEleOrder(OneN, RangeTree)));
            fputs(Buf, stderr); fflush(stderr);
        }
        GetEleOrder(ParaOrder, Domain_NodeParameter) |= GetEleOrder(GetEleOrder(Domain, 0), DomainTree);

        fputs("[CRI] dt begin\\n", stderr); fflush(stderr);
        RecursionSolutionFactoryConstructRealityInformationFunction(ParaOrder, GetEleOrder(Range, DomainTree));
        fputs("[CRI] dt end\\n", stderr); fflush(stderr);

        GetEleOrder(ParaOrder, Domain_NodeParameter) |= GetEleOrder(GetEleOrder(Domain, 0), RangeTree);

        fputs("[CRI] rt begin\\n", stderr); fflush(stderr);
        RecursionSolutionFactoryConstructRealityInformationFunction(ParaOrder, GetEleOrder(Range, RangeTree));
        fputs("[CRI] rt end\\n", stderr); fflush(stderr);'''
assert s.count(old) == 1, 'outer %d' % s.count(old)
s = s.replace(old, new, 1)

# else 分支（非叶子）也打一行
old2 = '''        else {
            GetUIntElement(GetEleOrder(Domain, Domain_UInt)) = GetEleOrderSize(GetEleOrder(Domain, Domain_NodeParameter));
            UIntNewElementOrderFunction(GetEleOrder(Domain, Domain_UInt), Range);

            Element NodeParameter;
            NodeParameter |= GetEleOrder(Domain, Domain_NodeParameter);

            for (unsigned int midI = 0; midI < GetEleOrderSize(Range); midI++) {'''
new2 = '''        else {
            {
                Element& NP = GetEleOrder(Domain, Domain_NodeParameter);
                char Buf[256];
                _snprintf_s(Buf, sizeof(Buf), _TRUNCATE,
                    "[RSF] branch size=%u\\n", (unsigned int)GetEleOrderSize(NP));
                fputs(Buf, stderr); fflush(stderr);
            }
            GetUIntElement(GetEleOrder(Domain, Domain_UInt)) = GetEleOrderSize(GetEleOrder(Domain, Domain_NodeParameter));
            UIntNewElementOrderFunction(GetEleOrder(Domain, Domain_UInt), Range);

            Element NodeParameter;
            NodeParameter |= GetEleOrder(Domain, Domain_NodeParameter);

            for (unsigned int midI = 0; midI < GetEleOrderSize(Range); midI++) {'''
assert s.count(old2) == 1, 'else %d' % s.count(old2)
s = s.replace(old2, new2, 1)

if crlf:
    s = s.replace('\n', '\r\n')
open(f, 'wb').write((b'\xef\xbb\xbf' if bom else b'') + s.encode('utf-8'))
print('outer instrumented')
