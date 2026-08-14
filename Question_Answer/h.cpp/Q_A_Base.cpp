#include"Q_A_Base.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"ESM_Manage/h.cpp/All_ESM_Manage.h"
#include"Math/h.cpp/All_Math.h"
#include"Language/h.cpp/All_Language.h"

namespace Q_A {
    bool SuperIndexToElementRQFunction(Element& Domain, Element& Range)
    {
        Element midUInt;
        NewUIntElementFunction(EmptyElement, midUInt);
        if (SuperIndexToUIntFunction(Domain, midUInt)) {

            unsigned int UIntTest = GetUIntElement(midUInt);

            if (GetElementFromESMLibFunction(midUInt, Range)) {
                return true;
            }
        }
        return true;
    }

    Map SuperIndexToElementRQ(&SuperIndexSet, &NullElementSet, SuperIndexToElementRQFunction);

    bool ElementNameToSuperIndexRQFunction(Element& Domain, Element& Range)
    {
        Element midUInt;
        NewUIntElementFunction(EmptyElement, midUInt);
        if (GetUIntFromESMLibFunction(Domain, midUInt)) {
            UIntToSuperIndexFunction(midUInt, Range);
            unsigned int UIntTest = GetUIntElement(midUInt);
            return true;
        }
        Range |= EmptyElement;
        return true;
    }

    Map ElementNameToSuperIndexRQ(&StreamSet, &NullElementSet, ElementNameToSuperIndexRQFunction);
}