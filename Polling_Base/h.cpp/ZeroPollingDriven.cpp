#include"ZeroPollingDriven.h"

namespace Q_A {
    bool LoginEESMapFunction(Element& Domain, Element& Range)
    {
        return true;
    }

    Map LoginEESMap(&NullElementSet, &NullElementSet, LoginEESMapFunction);

    bool NewZeroPollingDrivenZeroFunction(Element& Domain, Element& Range)
    {
        Element ZeroElement;

        Element EESElement;

        Element ParameterOrder;

        Element UIntElement;
        NewUIntElementFunction(EmptyElement, UIntElement);
        Element BoolElement;
        NewBoolElementFunction(EmptyElement, BoolElement);

        Element _8BitTemplate;
        New8BitElementFunction(EmptyElement, _8BitTemplate);
        Element _8BitSuperIndex;

        GetUIntElement(UIntElement) = 3;
        UIntNewElementOrderFunction(UIntElement, ParameterOrder);

        NewElementEnvironmentSearcherFunction(EmptyElement, EESElement);

        GetUIntElement(UIntElement) = 3;
        UIntNewElementOrderFunction(UIntElement, ZeroElement);

        GetUIntElement(UIntElement) = 0;
        UIntToSuperIndexFunction(EmptyElement, _8BitSuperIndex);
        CopyElementFunction(_8BitSuperIndex, GetEleOrder(ZeroElement, 0));
        New8BitSearcherFunction(EmptyElement, GetEleOrder(ZeroElement, 1));
        LoginMap8BitSearcherFunction(EmptyElement, GetEleOrder(ZeroElement, 2));

        LoginSubEESEESFunction(ZeroElement, EESElement);

        NewElementEnvironmentFunction(EmptyElement, GetEleOrder(ParameterOrder, 0));
        ElementEnvironmentLoginMapFunction(EmptyElement, GetEleOrder(ParameterOrder, 1));

        PutEESEnvironmentFunction(ParameterOrder, EESElement);

        Get8BitElement(_8BitTemplate) = 1;
        GetEleOrder(ParameterOrder, 0) |= _8BitSuperIndex;
        GetEleOrder(ParameterOrder, 1) |= _8BitTemplate;

        LoginElementEnvironmentSearcherFunction(ParameterOrder, EESElement);

        ZeroElement |= EESElement;

        GetEleOrder(ParameterOrder, 0) |= _8BitSuperIndex;
        GetEleOrder(ParameterOrder, 1) |= _8BitTemplate;
        GetEleOrder(ParameterOrder, 2) &= ZeroElement;
        PutElementEnvironmentSearcherFunction(ParameterOrder, EESElement);

        Get8BitElement(_8BitTemplate) = 2;
        GetEleOrder(ParameterOrder, 0) |= _8BitSuperIndex;
        GetEleOrder(ParameterOrder, 1) |= _8BitTemplate;

        LoginElementEnvironmentSearcherFunction(ParameterOrder, EESElement);

        ZeroElement |= GetEleOrder(EESElement, EES_Base_Struct::EESEnvironment);

        GetEleOrder(ParameterOrder, 0) |= _8BitSuperIndex;
        GetEleOrder(ParameterOrder, 1) |= _8BitTemplate;
        GetEleOrder(ParameterOrder, 2) &= ZeroElement;

        PutElementEnvironmentSearcherFunction(ParameterOrder, EESElement);

        NewPollingDrivenZeroFunction(EmptyElement, Range);

        SetPollingDrivenZeroEESFunction(EESElement, Range);

        return true;
    }

    Map NewZeroPollingDrivenZero(&NullElementSet, &NullElementSet, &NewZeroPollingDrivenZeroFunction);
}