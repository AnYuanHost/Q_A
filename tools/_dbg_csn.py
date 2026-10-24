f = r'Solution/h.cpp/SolutionFactory.cpp'
raw = open(f, 'rb').read()
bom = raw[:3] == b'\xef\xbb\xbf'
s = raw.decode('utf-8-sig')
crlf = '\r\n' in s
s = s.replace('\r\n', '\n')

old = '''        unsigned int midI;
        for (midI = 0; midI < GetEleOrderSize(GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_AddNode)); midI++) {
            CopyElementFunction(GetEleOrder(GetEleOrder(Range, SF_AddressOrder), midI), 
                GetEleOrder(GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_AddNode), midI));

            GetEleOrder(ParaOrder, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_AddNode), midI);
            GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SF_QuestionFlowMap);
            ReadQuestionFlowMapFunction(ParaOrder, AimNode);

            GetUIntElement(UIntElement) = midI;
            GetEleOrder(ParaOrder, 0) |= UIntElement;
            GetEleOrder(ParaOrder, 1) |= GetEleOrder(GetEleOrder(Range, SF_SolutionInformation), SL_SecoundMap);
            ReadSolutionLanguageNodeOrderFunction(ParaOrder, OneNode);

            SolutionFactoryConstructRealityMapInformationFunction(OneNode, AimNode);

            SolutionFactorySecoundNodeStateConstructFunction(OneNode, AimNode);

            GetEleOrder(ParaOrder, 0) |= OneNode;
            GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SF_AddressOrder);
            SolutionFactorySecoundNodeOrderInlinkConstructFunction(ParaOrder, AimNode);

            GetEleOrder(ParaOrder, 0) |= OneNode;
            GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SF_ParameterDictionaries);
            GetEleOrder(ParaOrder, 2) |= GetEleOrder(Range, SF_ContextDictionaries);
            SolutionFactoryConstructRealityInformationFunction(ParaOrder, AimNode);

            ZeroElementFunction(EmptyElement, OneNode);
            ZeroElementFunction(EmptyElement, AimNode);
        }'''

new = '''        unsigned int midI;
        {
            char Buf[256];
            _snprintf_s(Buf, sizeof(Buf), _TRUNCATE,
                "[CSN] end=%u add=%u addr=%u qfm=%u pd=%u cd=%u\\n",
                End,
                (unsigned int)GetEleOrderSize(GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_AddNode)),
                (unsigned int)GetEleOrderSize(GetEleOrder(Range, SF_AddressOrder)),
                (unsigned int)GetEleOrderSize(GetEleOrder(Range, SF_QuestionFlowMap)),
                (unsigned int)GetEleOrderSize(GetEleOrder(Range, SF_ParameterDictionaries)),
                (unsigned int)GetEleOrderSize(GetEleOrder(Range, SF_ContextDictionaries)));
            fputs(Buf, stderr); fflush(stderr);
        }
        for (midI = 0; midI < GetEleOrderSize(GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_AddNode)); midI++) {
            fputs("[CSN] step1 copy addr", stderr); fflush(stderr);
            CopyElementFunction(GetEleOrder(GetEleOrder(Range, SF_AddressOrder), midI), 
                GetEleOrder(GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_AddNode), midI));

            fputs("[CSN] step2 read qfm", stderr); fflush(stderr);
            GetEleOrder(ParaOrder, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_AddNode), midI);
            GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SF_QuestionFlowMap);
            ReadQuestionFlowMapFunction(ParaOrder, AimNode);
            fputs("[CSN] step2 ok", stderr); fflush(stderr);

            fputs("[CSN] step3 read slm node", stderr); fflush(stderr);
            GetUIntElement(UIntElement) = midI;
            GetEleOrder(ParaOrder, 0) |= UIntElement;
            GetEleOrder(ParaOrder, 1) |= GetEleOrder(GetEleOrder(Range, SF_SolutionInformation), SL_SecoundMap);
            ReadSolutionLanguageNodeOrderFunction(ParaOrder, OneNode);
            fputs("[CSN] step3 ok", stderr); fflush(stderr);

            fputs("[CSN] step4 mapinfo", stderr); fflush(stderr);
            SolutionFactoryConstructRealityMapInformationFunction(OneNode, AimNode);
            fputs("[CSN] step4 ok", stderr); fflush(stderr);

            fputs("[CSN] step5 state", stderr); fflush(stderr);
            SolutionFactorySecoundNodeStateConstructFunction(OneNode, AimNode);
            fputs("[CSN] step5 ok", stderr); fflush(stderr);

            fputs("[CSN] step6 inlink", stderr); fflush(stderr);
            GetEleOrder(ParaOrder, 0) |= OneNode;
            GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SF_AddressOrder);
            SolutionFactorySecoundNodeOrderInlinkConstructFunction(ParaOrder, AimNode);
            fputs("[CSN] step6 ok", stderr); fflush(stderr);

            fputs("[CSN] step7 reality", stderr); fflush(stderr);
            GetEleOrder(ParaOrder, 0) |= OneNode;
            GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SF_ParameterDictionaries);
            GetEleOrder(ParaOrder, 2) |= GetEleOrder(Range, SF_ContextDictionaries);
            SolutionFactoryConstructRealityInformationFunction(ParaOrder, AimNode);
            fputs("[CSN] step7 ok", stderr); fflush(stderr);

            ZeroElementFunction(EmptyElement, OneNode);
            ZeroElementFunction(EmptyElement, AimNode);
        }
        fputs("[CSN] all nodes done", stderr); fflush(stderr);'''

assert s.count(old) == 1, 'anchor %d' % s.count(old)
s = s.replace(old, new, 1)

if crlf:
    s = s.replace('\n', '\r\n')
open(f, 'wb').write((b'\xef\xbb\xbf' if bom else b'') + s.encode('utf-8'))
print('csn instrumented, crlf=%s' % crlf)
