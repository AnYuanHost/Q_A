#include"E_S_M.h"

namespace Q_A {
	Element::Element()
	{
		Size = 0;
		KeySpace = nullptr;
	}

	Element::Element(unsigned int S, char* keySpace) : Size(S), KeySpace(keySpace)
	{

	}

	Element::~Element()
	{
		if (Size != 0 && KeySpace != nullptr) {
			delete[] KeySpace;
		}
	}

	void Element::operator&=(Element& Ele)
	{
		Size = Ele.Size;
		KeySpace = Ele.KeySpace;
		Ele.Size = 0;
		Ele.KeySpace = 0;
	}

	void Element::operator=(const Element& Ele)
	{
		if (Size) {
			delete[] KeySpace;
		}
		Size = Ele.Size;
		KeySpace = new char[Size];
		for (unsigned int midI = 0; midI < Size; midI++) {
			KeySpace[midI] = Ele.KeySpace[midI];
		}
	}

	void Element::operator|=(Element& Ele)
	{
		Size = Ele.Size;
		KeySpace = Ele.KeySpace;
	}

	Set::Set() : SetParameter()
	{
		TestFunction = nullptr;

	}
	Set::Set(const Element& Ele, const SetTestFunction& Fun)
	{
		SetParameter = Ele;
		TestFunction = Fun;
	}
	Set::~Set()
	{

	}
	Map::Map()
	{
		Domain = Range = nullptr;
		MapActive = nullptr;

	}
	Map::Map(Set* domain, Set* range, MapFunction mapActive):Domain(domain),Range(range),MapActive(mapActive)
	{

	}
	Map::~Map()
	{

	}
}