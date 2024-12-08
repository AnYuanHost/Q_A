#include "Old_StandedTernaryForm.h"

namespace Q_A {
    StandedTernaryFormInterpreter::StandedTernaryFormInterpreter() :
        midMap(sizeof(Element) * 3, new char[sizeof(Element) * 3]),
        EleParameter(sizeof(Element) * 3, new char[sizeof(Element) * 3]),
        midUInt1(sizeof(unsigned int), new char[sizeof(unsigned int)]),
        midUInt2(sizeof(unsigned int), new char[sizeof(unsigned int)]),
        LoginPair(sizeof(Element) * 2, new char[sizeof(Element) * 2]),
        SuperIndex(),
        SubEESIndex()
    {
        EleOrder = nullptr;
        OrderLength = InterpreterIndex = 0;

        EENode = nullptr;

        State1 = State2 = false;
    }

    bool StandedTernaryFormInterpreter::SetElementEnvironmentNode(Element& EE)
    {
        EENode = &EE;
        GetEleOrder(EleParameter, 0) |= *EENode;
        return true;
    }

    bool StandedTernaryFormInterpreter::SetSubEES(Element& SubEES)
    {
        return CopyElementFunction(SubEES, SubEESIndex);
    }

    bool StandedTernaryFormInterpreter::SetEleOrder(Element& ElementOrder)
    {
        EleOrder = &ElementOrder;
        OrderLength = ElementOrder.Size / sizeof(Element);
        InterpreterIndex = 0;
        return true;
    }

    bool StandedTernaryFormInterpreter::InterpretStep()
    {
#ifdef _DEBUG
        Element* EleTest1 = &GetEleOrder(GetEleOrder(*EleOrder, InterpreterIndex), 2);
#endif

        ElementNameToSuperIndexRQFunction(GetEleOrder(GetEleOrder(*EleOrder, InterpreterIndex), 0), SuperIndex);
        SuperIndexToElementRQFunction(SuperIndex, GetEleOrder(midMap, 2));

        if (GetEleOrder(*EleOrder, InterpreterIndex).Size == sizeof(Element) * 3) {

            GetEleOrder(EleParameter, 1) |= SubEESIndex;
            GetEleOrder(EleParameter, 2) |= GetEleOrder(GetEleOrder(*EleOrder, InterpreterIndex), 1);
            SelectElementEnvironmentFunction(EleParameter, midUInt1);
            if (GetUIntElement(midUInt1) == UINT_MAX) {
                ElementNameToSuperIndexRQFunction(GetEleOrder(GetEleOrder(*EleOrder, InterpreterIndex), 1), SuperIndex);
                if (SuperIndex.Size == 0) {
                    GetEleOrder(LoginPair, 0) |= GetEleOrder(EleParameter, 1);
                    GetEleOrder(LoginPair, 1) |= GetEleOrder(EleParameter, 2);
#ifdef _DEBUG
                    Element* EleTest1 = &GetEleOrder(LoginPair, 0);
                    Element* EleTest2 = &GetEleOrder(LoginPair, 1);
#endif

                    LoginElementIndexInElementEnvironmentFunction(LoginPair, *EENode);
                    SortElementEnvironmentNodeFunction(EmptyElement, *EENode);
                    SelectElementEnvironmentFunction(EleParameter, midUInt1);
                    GetEleOrder(midMap, 0) &= GetEleOrder(GetEleOrder(*EENode, 0), GetUIntElement(midUInt1));
                    State1 = true;
                }
                else {
                    SuperIndexToElementRQFunction(SuperIndex, midEle);
                    ReleaseElementFunction(EmptyElement, SuperIndex);
                    GetEleOrder(midMap, 0) |= GetEleOrder(midEle, 0);
                    State1 = false;
                }
            }
            else {
                GetEleOrder(midMap, 0) &= GetEleOrder(GetEleOrder(*EENode, 0), GetUIntElement(midUInt1));
                State1 = true;
            }

            GetEleOrder(EleParameter, 2) |= GetEleOrder(GetEleOrder(*EleOrder, InterpreterIndex), 2);
            
#ifdef _DEUBG
            EleTest1 = &GetEleOrder(EleParameter, 2);
#endif

            SelectElementEnvironmentFunction(EleParameter, midUInt2);
            if (GetUIntElement(midUInt2) == UINT_MAX) {
                ElementNameToSuperIndexRQFunction(GetEleOrder(GetEleOrder(*EleOrder, InterpreterIndex), 2), SuperIndex);
                if (SuperIndex.Size == 0) {
                    GetEleOrder(LoginPair, 0) |= GetEleOrder(EleParameter, 1);
                    GetEleOrder(LoginPair, 1) |= GetEleOrder(EleParameter, 2);
#ifdef _DEBUG
                    Element* EleTest1 = &GetEleOrder(LoginPair, 0);
                    Element* EleTest2 = &GetEleOrder(LoginPair, 1);
#endif
                    LoginElementIndexInElementEnvironmentFunction(LoginPair, *EENode);
                    SortElementEnvironmentNodeFunction(EmptyElement, *EENode);
                    SelectElementEnvironmentFunction(EleParameter, midUInt2);
                    GetEleOrder(midMap, 1) &= GetEleOrder(GetEleOrder(*EENode, 0), GetUIntElement(midUInt2));
                    State2 = true;
                }
                else {
                    SuperIndexToElementRQFunction(SuperIndex, midEle);
                    ReleaseElementFunction(EmptyElement, SuperIndex);
                    GetEleOrder(midMap, 1) |= GetEleOrder(midEle, 0);
                    State2 = false;
                }
            }
            else {
                GetEleOrder(midMap, 1) &= GetEleOrder(GetEleOrder(*EENode, 0), GetUIntElement(midUInt2));
                State2 = true;
            }

            if (!ActiveMapExecuteFunction(EmptyElement, midMap)) {
                return false;
            }

            if (State1) {
                GetEleOrder(GetEleOrder(*EENode, 0), GetUIntElement(midUInt1)) &= GetEleOrder(midMap, 0);
            }
            if (State2) {
                GetEleOrder(GetEleOrder(*EENode, 0), GetUIntElement(midUInt2)) &= GetEleOrder(midMap, 1);
            }
        }
        else {
            return false;
        }
        InterpreterIndex++;
        return true;
    }

    bool StandedTernaryFormTest(Element& Ele, Set& S)
    {
        if (ElementOrderSetTest(Ele, ElementOrderSet)) {
            if (Ele.Size == sizeof(Element) * 5) {
                if (StreamSetTest(GetEleOrder(Ele, 0), StreamSet) &&
                    StreamSetTest(GetEleOrder(Ele, 1), StreamSet) &&
                    StreamSetTest(GetEleOrder(Ele, 2), StreamSet) &&
                    StreamSetTest(GetEleOrder(Ele, 3), StreamSet) &&
                    StreamSetTest(GetEleOrder(Ele, 4), StreamSet)) {
                    return true;
                }
            }
        }
        return false;
    }

    Set StandedTernaryForm(EmptyElement, StandedTernaryFormTest);

    bool StandedTernaryFormInterTest(Element& Ele, Set& S)
    {
        if (Ele.Size == sizeof(StandedTernaryFormInter)) {
            return true;
        }
        else {
            return false;
        }
    }

    Set StandedTernaryFormInter(EmptyElement, StandedTernaryFormInterTest);

    bool NewStandedTernaryFormInterFunction(Element& Domain, Element& Range)
    {
        StandedTernaryFormInterpreter* midSTFI = new StandedTernaryFormInterpreter;
        Range.Size = sizeof(StandedTernaryFormInterpreter);
        Range.KeySpace = (char*)midSTFI;
        return true;
    }

    Map NewStandedTernaryFormInter(&NullElementSet, &NullElementSet, NewStandedTernaryFormInterFunction);

    bool SetStandedTernaryFormEENodeFunction(Element& Domain, Element& Range)
    {
        return GetSTFInterElement(Range).SetElementEnvironmentNode(Domain);
    }

    Map SetStandedTernaryFormEENode(&ElementEnvironmentNode, &StandedTernaryFormInter, SetStandedTernaryFormEENodeFunction);

    bool SetStandedTernaryFormSubEESFunction(Element& Domain, Element& Range)
    {
        return GetSTFInterElement(Range).SetSubEES(Domain);
    }

    Map SetStandedTernaryFormSubEES(&SuperIndexSet, &StandedTernaryFormInter, SetStandedTernaryFormSubEESFunction);

    bool SetStandedTernaryFormEESOrderFunction(Element& Domain, Element& Range)
    {
        return GetSTFInterElement(Range).SetEleOrder(Domain);
    }

    Map SetStandedTernaryFormEESOrder(&ElementOrderSet, &StandedTernaryFormInter, SetStandedTernaryFormEESOrderFunction);

    bool StandedTernaryFormExecuteFunction(Element& Domain, Element& Range)
    {
        unsigned int UIntTest;
        GetSTFInterElement(Range).InterpreterIndex = 0;
        while (GetSTFInterElement(Range).InterpreterIndex != GetSTFInterElement(Range).OrderLength) {
#ifdef _DEBUG
            UIntTest = GetSTFInterElement(Range).InterpreterIndex;
#endif
            GetSTFInterElement(Range).InterpretStep();
        }
        return true;
    }

    Map StandedTernaryFormExecute(&NullElementSet, &OrderedPairSet, StandedTernaryFormExecuteFunction);

}
