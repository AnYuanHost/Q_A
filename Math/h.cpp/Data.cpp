#include"Data.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math_Base.h"
#include"Linear_Algebra.h"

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
                Answer += GetDoubleElement(DoubleAnswer) * GetDoubleElement(DoubleAnswer);
            }
        }

        ReleaseElementFunction(EmptyElement, GetEleOrder(MinkowskiDistance, 2));
        ReleaseElementFunction(EmptyElement, MinkowskiDistance);
        ReleaseElementFunction(EmptyElement, DoubleAnswer);

        GetDoubleElement(Range) = Answer;
        return true;
    }

    Map K_MeansEvaluation(&K_MeansEvaluationParameterOrder, &DoubleSet, K_MeansEvaluationFunction);

    bool K_MeansRandomMeansFunction(Element& Domain, Element& Range)
    {
        unsigned int K_Number = GetUIntElement(GetEleOrder(Range, 0));
        unsigned int DataLength = GetUIntOrder(GetEleOrder(Range, 3), 1);
        unsigned int RandomIndex;
        unsigned int midI, midJ, midK;
        double* MeansData, * DataMatrix;

        Element RandomDouble(sizeof(double), (char*)new double[1]);

        Element K_Section(sizeof(double) * 2, new char[sizeof(double) * 2]);
        ((double*)(K_Section.KeySpace))[0] = 0;
        ((double*)(K_Section.KeySpace))[1] = GetUIntElement(GetEleOrder(Range, 3));

        GetEleOrder(Range, 1).Size = sizeof(unsigned int) * 2 + sizeof(double) * K_Number * DataLength;
        GetEleOrder(Range, 1).KeySpace = new char[GetEleOrder(Range, 1).Size];

        GetUIntOrder(GetEleOrder(Range, 1), 0) = K_Number;
        GetUIntOrder(GetEleOrder(Range, 1), 1) = DataLength;

        MeansData = (double*)(GetEleOrder(Range, 1).KeySpace + sizeof(unsigned int) * 2);
        DataMatrix = (double*)(GetEleOrder(Range, 3).KeySpace + sizeof(unsigned int) * 2);

        for (midI = 0; midI < K_Number; midI++) {
            RandomUniformRealInRangeFunction(K_Section, RandomDouble);
            RandomIndex = GetDoubleElement(RandomDouble);
            for (midJ = 0; midJ < midI; midJ++) {
                for (midK = 0; midK < DataLength; midK++) {
                    if (MeansData[midJ * DataLength + midK] != DataMatrix[RandomIndex * DataLength + midK]) {
                        break;
                    }
                }
                if (midK == DataLength) {
                    break;
                }
            }
            if (midJ != midI && midI != 0) {
                midI--;
                continue;
            }
            for (midJ = 0; midJ < DataLength; midJ++) {
                MeansData[midI * DataLength + midJ] = DataMatrix[RandomIndex * DataLength + midJ];
            }
        }

        ReleaseElementFunction(EmptyElement, RandomDouble);
        ReleaseElementFunction(EmptyElement, K_Section);
        return true;
    }

    Map K_MeansRandomMeans(&NullElementSet, &ElementOrderSet, K_MeansRandomMeansFunction);

    bool K_MeansGetNewMeansGeneralFunction(Element& Domain, Element& Range)
    {
        unsigned int midI, midJ, midK;
        unsigned int K_MeansNumber = GetUIntElement(GetEleOrder(Range, 0));
        unsigned int DataNumber = GetUIntElement(GetEleOrder(Range, 3));
        unsigned int DataLength = GetUIntOrder(GetEleOrder(Range, 3), 1);
        unsigned int MemoryStep = sizeof(unsigned int) * 4;
        double MinDistance;
        unsigned int MeansIndex;
        unsigned int IndexVectorIndex;
        bool End = true;

        double* MeansMatrixStart = (double*)(GetEleOrder(Range, 1).KeySpace + sizeof(unsigned int) * 2);
        double* DataMatrixStart = (double*)(GetEleOrder(Range, 3).KeySpace + sizeof(unsigned int) * 2);

        Element midUIntVector;
        Element Distance(sizeof(double), (char*)new double[1]);
        Element MinkowskiDistance(sizeof(Element) * 3, new char[sizeof(Element) * 3]);

        GetEleOrder(MinkowskiDistance, 2).Size = sizeof(unsigned int);
        GetEleOrder(MinkowskiDistance, 2).KeySpace = new char[sizeof(unsigned int)];
        GetUIntElement(GetEleOrder(MinkowskiDistance, 2)) = 2;
        GetEleOrder(MinkowskiDistance, 0).Size = GetEleOrder(MinkowskiDistance, 1).Size = sizeof(double) * DataLength;

        if (GetEleOrder(Range, 2).Size != 0) {
            for (midI = 0; midI < K_MeansNumber; midI++) {
                ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, 2), midI));
            }
        }
        else {
            GetEleOrder(Range, 2).Size = GetUIntElement(GetEleOrder(Range, 0)) * sizeof(Element);
            GetEleOrder(Range, 2).KeySpace = new char[GetEleOrder(Range, 2).Size];
            for (midI = 0; midI < GetEleOrder(Range, 2).Size; midI++) {
                GetEleOrder(Range, 2).KeySpace[midI] = 0;
            }
        }
        for (midI = 0; midI < DataNumber; midI++) {
            MinDistance = DBL_MAX;
            GetEleOrder(MinkowskiDistance, 0).KeySpace = (char*)(DataMatrixStart + midI * DataLength);
            for (midJ = 0; midJ < K_MeansNumber; midJ++) {
                GetEleOrder(MinkowskiDistance, 1).KeySpace = (char*)(MeansMatrixStart + midJ * DataLength);
                MinkowskiDistanceEvaluationFunction(MinkowskiDistance, Distance);
                GetDoubleElement(Distance) = GetDoubleElement(Distance) * GetDoubleElement(Distance);
                if (GetDoubleElement(Distance) < MinDistance) {
                    MinDistance = GetDoubleElement(Distance);
                    MeansIndex = midJ;
                }
            }
            if (GetEleOrder(GetEleOrder(Range, 2), MeansIndex).Size % MemoryStep == 0) {
                midUIntVector.Size = GetEleOrder(GetEleOrder(Range, 2), MeansIndex).Size + MemoryStep;
                midUIntVector.KeySpace = new char[midUIntVector.Size];
                for (midK = 0; midK < GetEleOrder(GetEleOrder(Range, 2), MeansIndex).Size / MemoryStep;midK++) {
                    unsigned int Start = midK * 4;
                    GetUIntOrder(midUIntVector, Start) = GetUIntOrder(GetEleOrder(GetEleOrder(Range, 2), MeansIndex), Start);
                    GetUIntOrder(midUIntVector, Start + 1) = GetUIntOrder(GetEleOrder(GetEleOrder(Range, 2), MeansIndex), Start + 1);
                    GetUIntOrder(midUIntVector, Start + 2) = GetUIntOrder(GetEleOrder(GetEleOrder(Range, 2), MeansIndex), Start + 2);
                    GetUIntOrder(midUIntVector, Start + 3) = GetUIntOrder(GetEleOrder(GetEleOrder(Range, 2), MeansIndex), Start + 3);
                }
                ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, 2), MeansIndex));
                midUIntVector.Size -= sizeof(unsigned int) * 3;
                GetUIntOrder(midUIntVector, midK * 4) = midI;
                GetEleOrder(GetEleOrder(Range, 2), MeansIndex) &= midUIntVector;
            }
            else {
                IndexVectorIndex = GetEleOrder(GetEleOrder(Range, 2), MeansIndex).Size / sizeof(unsigned int);
                GetEleOrder(GetEleOrder(Range, 2), MeansIndex).Size += sizeof(unsigned int);
                GetUIntOrder(GetEleOrder(GetEleOrder(Range, 2), MeansIndex), IndexVectorIndex) = midI;
            }
        }
        /*
        unsigned int** VectorIndex = new unsigned int* [K_MeansNumber];
        for (midI = 0; midI < K_MeansNumber; midI++) {
            VectorIndex[midI] = (unsigned int*)GetEleOrder(GetEleOrder(Range, 2), midI).KeySpace;
        }
        */
        return true;
    }

    Map K_MeansGetNewMeansGeneral(&NullElementSet, &ElementOrderSet, K_MeansGetNewMeansGeneralFunction);

    bool K_MeansGetNewMeansPointFunction(Element& Domain, Element& Range)
    {
        bool K_MeansUpdateStatus = true;
        unsigned int midI, midJ, midK;
        unsigned int K_MeansNumber = GetUIntElement(GetEleOrder(Domain, 0));
        unsigned int DataLength = GetUIntOrder(GetEleOrder(Domain, 3), 1);

        double* MeansMatrixStart = (double*)(GetEleOrder(Domain, 1).KeySpace + sizeof(unsigned int) * 2);
        double* DataMatrixStart = (double*)(GetEleOrder(Domain, 3).KeySpace + sizeof(unsigned int) * 2);

        unsigned int IndexVectorLength;
        unsigned int Index;

        Element midDoubleVector(sizeof(double) * DataLength, new char[sizeof(double) * DataLength]);
        double* NewMeansStart = ((double*)midDoubleVector.KeySpace);

        for (midI = 0; midI < K_MeansNumber; midI++) {
            for (midJ = 0; midJ < DataLength; midJ++) {
                NewMeansStart[midJ] = 0.0f;
            }
            IndexVectorLength = GetEleOrder(GetEleOrder(Domain, 2), midI).Size / sizeof(unsigned int);
            for (midJ = 0; midJ < IndexVectorLength; midJ++) {
                Index = GetUIntOrder(GetEleOrder(GetEleOrder(Domain, 2), midI), midJ);
                for (midK = 0; midK < DataLength; midK++) {
                    NewMeansStart[midK] += DataMatrixStart[Index * DataLength + midK] / IndexVectorLength;
                }
            }
            for (midJ = 0; midJ < DataLength; midJ++) {
                if (NewMeansStart[midJ] !=
                    MeansMatrixStart[midI * DataLength + midJ]) {
                    MeansMatrixStart[midI * DataLength + midJ] = NewMeansStart[midJ];
                    K_MeansUpdateStatus = false;
                }
            }
        }
        GetBoolElement(Range) = K_MeansUpdateStatus;
        ReleaseElementFunction(EmptyElement, midDoubleVector);
        return true;
    }

    Map K_MeansGetNewMeansPoint(&ElementOrderSet, &BoolSet, K_MeansGetNewMeansPointFunction);

    bool ReleaseK_MeansOrderFunction(Element& Domain, Element& Range)
    {
        unsigned int K_Number = GetUIntElement(GetEleOrder(Range, 0));

        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, 0));
        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, 1));
        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, 3));

        for (unsigned int midI = 0; midI < K_Number; midI++) {
            ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, 2), midI));
        }

        ReleaseElementFunction(EmptyElement, GetEleOrder(Range, 2));

        ReleaseElementFunction(EmptyElement, Range);

        return true;
    }

    Map ReleaseK_MeansOrder(&NullElementSet, &K_MeansEvaluationParameterOrder, ReleaseK_MeansOrderFunction);
}