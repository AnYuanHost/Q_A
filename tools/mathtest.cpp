#include "Math/h.cpp/All_Math.h"
#include "E_S_M/h.cpp/All_E_S_M.h"
#include <cstdio>
using namespace Q_A;

static Element MakeU(unsigned int v) {
    Element e; NewUIntElementFunction(EmptyElement, e); GetUIntElement(e) = v; return e;
}
static Element MakeI(int v) {
    Element e; e.Size = sizeof(int); e.KeySpace = new char[sizeof(int)];
    GetIntElement(e) = v; return e;
}
static Element MakeD(double v) {
    Element e; e.Size = sizeof(double); e.KeySpace = new char[sizeof(double)];
    GetDoubleElement(e) = v; return e;
}
static Element MakePair(Element a, Element b) {
    Element p; NewOrderedPairFunction(EmptyElement, p);
    GetEleOrder(p, 0) &= a; GetEleOrder(p, 1) &= b; return p;
}
static int fail = 0;
static void CU(const char* n, Map* m, unsigned int a, unsigned int b, unsigned int want) {
    Element A = MakeU(a), B = MakeU(b), P = MakePair(A, B), R = MakeU(0);
    m->MapActive(P, R);
    unsigned int got = GetUIntElement(R);
    printf("%s(%u,%u)=%u want=%u %s\n", n, a, b, got, want, got==want?"OK":"FAIL");
    if (got != want) fail++;
}
static void CD(const char* n, Map* m, double a, double b, double want) {
    Element A = MakeD(a), B = MakeD(b), P = MakePair(A, B), R = MakeD(0);
    m->MapActive(P, R);
    double got = GetDoubleElement(R);
    printf("%s(%g,%g)=%g want=%g %s\n", n, a, b, got, want, got==want?"OK":"FAIL");
    if (got != want) fail++;
}
int main() {
    CU("UIntAdd", &UIntAdd, 7, 5, 12);
    CU("UIntSub", &UIntSub, 7, 5, 2);
    CU("UIntMul", &UIntMul, 7, 5, 35);
    CU("UIntDiv", &UIntDiv, 7, 5, 1);
    CU("UIntMod", &UIntMod, 7, 5, 2);
    CU("UIntPow", &UIntPow, 2, 10, 1024);
    {
        Element A = MakeI(-7), B = MakeI(3), P = MakePair(A, B), R = MakeI(0);
        IntMod.MapActive(P, R);
        printf("IntMod(-7,3)=%d want=-1 %s\n", GetIntElement(R), GetIntElement(R)==-1?"OK":"FAIL");
        if (GetIntElement(R) != -1) fail++;
        Element A2 = MakeI(2), B2 = MakeI(10), P2 = MakePair(A2, B2), R2 = MakeI(0);
        IntPow.MapActive(P2, R2);
        printf("IntPow(2,10)=%d want=1024 %s\n", GetIntElement(R2), GetIntElement(R2)==1024?"OK":"FAIL");
        if (GetIntElement(R2) != 1024) fail++;
    }
    CD("DoubleAdd", &DoubleAdd, 1.5, 2.25, 3.75);
    CD("DoubleSub", &DoubleSub, 5.0, 2.5, 2.5);
    CD("DoubleMul", &DoubleMul, 1.5, 4.0, 6.0);
    CD("DoubleDiv", &DoubleDiv, 9.0, 2.0, 4.5);
    CD("DoublePow", &DoublePow, 2.0, 8.0, 256.0);
    CD("DoubleMod", &DoubleMod, 7.5, 2.0, 1.5);
    printf("FAILS=%d\n", fail);
    return fail ? 1 : 0;
}
