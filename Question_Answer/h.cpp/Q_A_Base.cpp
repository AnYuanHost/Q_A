#include"Q_A_Base.h"

namespace Q_A {
    bool SuperIndexToElementRQFunction(Element& Domain, Element& Range)
    {
        Element midUInt(sizeof(unsigned int), new char[sizeof(unsigned int)]);
        if (SuperIndexToUIntFunction(Domain, midUInt)) {
            if (GetElementFromESMLibFunction(midUInt,Range)) {
                return true;
            }
        }
        return false;
    }

    Map SuperIndexToElementRQ(&SuperIndexSet, &NullElementSet, SuperIndexToElementRQFunction);

    bool ElementNameToSuperIndexRQFunction(Element& Domain, Element& Range)
    {
        Element midUInt(sizeof(unsigned int), new char[sizeof(unsigned int)]);
        if (GetUIntFromESMLibFunction(Domain, midUInt)) {
            UIntToSuperIndexFunction(midUInt, Range);
            return true;
        }
        Range |= EmptyElement;
        return false;
    }

    Map ElementNameToSuperIndexRQ(&StreamSet, &NullElementSet, ElementNameToSuperIndexRQFunction);
}