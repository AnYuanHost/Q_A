#include"E_S_M.h"
#include"ESM_Base.h"
#include<Windows.h>
#include<cstdio>

namespace Q_A {
	void* gESMWatchedBuf = nullptr;

	static unsigned int gESMAliasN = 0;
	static void ESMWatchAlias(const char* Op, void* Ks, void* This)
	{
		if (Ks != nullptr && Ks == gESMWatchedBuf && gESMAliasN < 4) {
			gESMAliasN++;
			void* Fr[8];
			USHORT N = CaptureStackBackTrace(1, 8, Fr, nullptr);
			fprintf(stderr, "[ENGVIEW] %s this=%p ks=%p base=%p n=%u",
				Op, This, Ks, (void*)GetModuleHandleA(nullptr), (unsigned int)N);
			for (USHORT I = 0; I < N; I++) fprintf(stderr, " %p", Fr[I]);
			fprintf(stderr, "%c", 10);
			fflush(stderr);
		}
	}

	Element::Element()
	{
		Size = 0;
		KeySpace = nullptr;
	}

	Element::Element(unsigned int S, char* keySpace) : Size(S), KeySpace(keySpace)
	{

	}
	
	Element::Element(const Element& Ele)
	{
		Size = Ele.Size;
		if (Ele.KeySpace == nullptr) {
			KeySpace = nullptr;
		}
		else {
			KeySpace = new char[Size];
			for (unsigned int midI = 0; midI < Size; midI++) {
				KeySpace[midI] = Ele.KeySpace[midI];
			}
		}
	}

	Element::~Element() noexcept
	{
		if (Size != 0 && KeySpace != nullptr) {
			if (KeySpace == gESMWatchedBuf) {
				// Watched engine buffer released by a destructor - capture the
				// caller frame (frame 0) for offline symbolization.
				void* Fr[8];
				USHORT N = CaptureStackBackTrace(1, 8, Fr, nullptr);
				fprintf(stderr, "[ENGREL-dtor] this=%p ks=%p sz=%u base=%p n=%u",
					(void*)this, (void*)KeySpace, Size,
					(void*)GetModuleHandleA(nullptr), (unsigned int)N);
				for (USHORT I = 0; I < N; I++) fprintf(stderr, " %p", Fr[I]);
				fprintf(stderr, "%c", 10);
				fflush(stderr);
			}
			delete[] KeySpace;
		}
	}

	void Element::operator&=(Element& Ele)
	{
		/*
		if (!NullElementSetTest(*this, NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}
		*/

		Size = Ele.Size;
		KeySpace = Ele.KeySpace;
		Ele.Size = 0;
		Ele.KeySpace = 0;
		ESMWatchAlias("&=", KeySpace, this);
	}

	void Element::operator=(const Element& Ele)
	{
		if (Size != 0 &&
			KeySpace != nullptr) {
			delete[] KeySpace;
		}
		Size = Ele.Size;
		KeySpace = new char[Size];
		for (unsigned int midI = 0; midI < Size; midI++) {
			KeySpace[midI] = Ele.KeySpace[midI];
		}
	}

	void Element::operator|=(const Element& Ele)
	{
		Size = Ele.Size;
		KeySpace = Ele.KeySpace;
		ESMWatchAlias("|=", (void*)KeySpace, this);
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