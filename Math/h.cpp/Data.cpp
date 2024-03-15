#include"Data.h"

namespace Q_A {
    bool MinkowskiDistanceParameterOrderTest(Element& Ele, Set& S)
    {
        if (Ele.Size == sizeof(Element) * 3) {
            if(DoubleVectorSetTest(GetEleOrder(Ele,0),DoubleVectorSet) &&
                DoubleVectorSetTest(GetEleOrder(Ele,1),DoubleVectorSet) &&
                UIntSetTest(GetEleOrder(Ele, 2),UIntSet)) {
                if (GetUIntElement(GetEleOrder(Ele, 2)) > 0 &&
                    GetEleOrder(Ele, 0).Size == GetEleOrder(Ele, 1).Size) {
                    return true;
                }
            }
        }
        return false;
    }

    Set MinkowskiDistanceParameterOrder(EmptyElement, MinkowskiDistanceParameterOrderTest);

    bool MinkowskiDistanceEvaluationFunction(Element& Domain, Element& Range)
    {
        double* P = (double*)GetEleOrder(Domain, 0).KeySpace;
        double* Q = (double*)GetEleOrder(Domain, 1).KeySpace;
        unsigned int Power = GetUIntElement(GetEleOrder(Domain,2));
        unsigned int VectorLength = GetEleOrder(Domain, 0).Size / sizeof(double);
        double Answer = 0;
        for (unsigned int midI = 0; midI < VectorLength; midI++) {
            Answer += pow(abs(P[midI] - Q[midI]), Power);
        }
        GetDoubleElement(Range) = pow(Answer, 1.0 / (double)Power);
        return true;
    }

    Map MinkowskiDistanceEvaluation(&MinkowskiDistanceParameterOrder, &DoubleSet, MinkowskiDistanceEvaluationFunction);

    bool K_MeansEvaluationParameterOrderTest(Element& Ele, Set& S)
    {
        if (Ele.Size == sizeof(Element) * 4) {
            if (UIntSetTest(GetEleOrder(Ele, 0), UIntSet) &&
                DoubleMatrixSetTest(GetEleOrder(Ele,1), DoubleMatrixSet) &&
                UIntOrderOrderSetTest(GetEleOrder(Ele, 2), UIntOrderOrderSet)&&
                DoubleMatrixSetTest(GetEleOrder(Ele,3),DoubleMatrixSet)) {
                unsigned int SPower = GetUIntElement(GetEleOrder(Ele, 0));
                if (SPower == GetUIntElement(GetEleOrder(Ele, 1)) &&
                    SPower == GetEleOrder(Ele, 2).Size / sizeof(Element)) {
                    unsigned int DataNumber = 0;
                    for (unsigned int midI = 0; midI < SPower; midI++) {
                        DataNumber += GetEleOrder(GetEleOrder(Ele, 2), midI).Size / sizeof(unsigned int);
                    }
                    if(GetUIntOrder(GetEleOrder(Ele,1),1) == GetUIntOrder(GetEleOrder(Ele,3),1) &&
                        DataNumber == GetUIntElement(GetEleOrder(Ele, 2))) {
                        return true;
                    }
                }
            }
        }
        return false;
    }

    Set K_MeansEvaluationParameterOrder(EmptyElement, K_MeansEvaluationParameterOrderTest);

    bool K_MeansEvaluationFunction(Element& Domain, Element& Range)
    {
        double Answer = 0;
        unsigned int DataLength = GetUIntOrder(GetEleOrder(Domain, 1), 1);
        unsigned int DataNumber = GetUIntElement(GetEleOrder(Domain, 3));
        unsigned int PPower = GetUIntElement(GetEleOrder(Domain, 0));
        unsigned int PiPower;
        unsigned int Index;
        double* MeansMatrixStart = (double*)(GetEleOrder(Domain, 1).KeySpace + sizeof(unsigned int) * 2);
        double* DataMatrixStart = (double*)(GetEleOrder(Domain, 3).KeySpace + sizeof(unsigned int) * 2);

        Element MinkowskiDistance(sizeof(Element) * 3, new char[sizeof(Element) * 3]);
        Element DoubleAnswer(sizeof(double), (char*)new double);

        GetEleOrder(MinkowskiDistance, 2).Size = sizeof(unsigned int);
        GetEleOrder(MinkowskiDistance, 2).KeySpace = new char[sizeof(unsigned int)];
        GetUIntElement(GetEleOrder(MinkowskiDistance, 2)) = 2;
        GetEleOrder(MinkowskiDistance,0).Size = GetEleOrder(MinkowskiDistance,1).Size = sizeof(double) * DataLength;

        for (unsigned int midI = 0; midI < PPower; midI++) {
            PiPower = GetEleOrder(GetEleOrder(Domain, 2), midI).Size / sizeof(unsigned int);
            GetEleOrder(MinkowskiDistance,0).KeySpace = (char*)(MeansMatrixStart + midI * DataLength);
            for (unsigned int midJ = 0; midJ < PiPower; midJ++) {
                Index = GetUIntOrder(GetEleOrder(GetEleOrder(Domain, 2), midI), midJ);
                GetEleOrder(MinkowskiDistance,1).KeySpace = (char*)(DataMatrixStart + Index * DataLength);
                MinkowskiDistanceEvaluationFunction(MinkowskiDistance, DoubleAnswer);
                Answer += GetDoubleElement(DoubleAnswer);
            }
        }

        ReleaseElementFun(EmptyElement, GetEleOrder(MinkowskiDistance, 2));
        ReleaseElementFun(EmptyElement, MinkowskiDistance);
        ReleaseElementFun(EmptyElement, DoubleAnswer);

        GetDoubleElement(Range) = Answer;
        return true;
    }

    Map K_MeansEvaluation(&K_MeansEvaluationParameterOrder, &DoubleSet, K_MeansEvaluationFunction);

    bool K_MeansRandomMeansFunction(Element& Domain, Element& Range)
    {

        return false;
    }

    Map K_MeansRandomMeans(&NullElementSet, &ElementOrderSet, K_MeansRandomMeansFunction);

}