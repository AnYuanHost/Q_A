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
}