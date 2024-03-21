#include"WinFile.h"

namespace Q_A {
	bool FstreamSetTest(Element& Ele, Set& S)
	{
		return Ele.Size == sizeof(std::fstream);
	}

	Set FstreamSet(EmptyElement, FstreamSetTest);
}