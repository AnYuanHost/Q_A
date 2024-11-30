#pragma once
#include"../../E_S_M/h.cpp/All_E_S_M.h"
#include"../../Math/h.cpp/Math_Base.h"
#include"ESM_Exception.h"

namespace Q_A {
	namespace EES_Struct {
#define EES_Sub_IS 10

#define 	EESEnvironment		0
#define 	EESSubEES			1
	//Index
		#define 	SubEESSuperIndex	0
		#define 	SubEESEle			1
		#define 	SubEESMap			2
			constexpr unsigned int SubEESMapSize = 16;
			#define		SubEESLogin			0
			#define		SubEESSelect		1
			#define		SubEESLogout		2
			#define		SubEESSort			3
			#define		SubEESGetInf		4
			#define		SubEESGetSuperIndex	5
			#define		SubEESPutInf		6
			#define		SubEESPutSuperIndex	7
			#define		SubEESReadInf		8
			#define		SubEESReadSuperIndex	9
			#define		NewSubEESAddress	10
			#define		ZeroSubEESAddress	11
			#define		ReleaseSubEESAddress	12
			#define		FESubEESAddress		13
			#define		NextSubEESAddress	14
			#define		SubEESRetain		15

#define 	SISOrder			2
#define 	EESParameter		3
	#define 	SISParameter		0
		#define 	SISPageSize			0
		#define 	SISExpandSize		1
		#define 	SISRatainSize		2
		#define		SISNextAddress		3
#define 	EESMap				4
	#define		SISMap				0
		#define		SISTest				0
		#define		SISNext				1
		#define		SISSelect			2
		#define		SISLogin			3
		#define		SISLogout			4
		#define		SISSort				5
		#define		SISGetLeastSI		6
		#define		SISRetain			7
		#define		SISNewAddress		8
		#define		SISFirstAddress		9
		#define		SISNextAddress		10
		#define		SISReleaseAddress	11
		#define		SISDefragment		12
		#define		SISGetSuperIndex	13
		#define		SISGetUInt			14
		#define		SISPutSuperIndex	15
		#define		SISPutUInt			16
	#define		EEMap				1
		#define		EEExpand			0
		#define		EEGetElement		1
		#define		EEPutElement		2
		#define		EERatain			3
		#define		EENewAddress		4
		#define		EEReleaseAddress	5
		#define		EENextAddress		6
	}

	bool ElementEnvironmentSearcherTest(Element& Ele, Set& S);

	extern Set ElementEnvironmentSearcher;

	bool SuperIndexSearcherTestFunction(Element& Domain, Element& Range);

	extern Map SuperIndexSearcherTest;

	bool NewElementEnvironmentSearcherFunction(Element& Domain, Element& Range);

	extern Map NewElementEnvironmentSearcher;

	bool NewEES_SISParameterFunction(Element& Domain, Element& Range);

	extern Map NewEES_SISParameter;

	bool PutEESEnvironmentFunction(Element& Domain, Element& Range);

	extern Map PutEESEnvironment;

	bool GetEESEnvironmentFunction(Element& Domain, Element& Range);

	extern Map GetEESEnvironment;

	bool LoginSubEESEESFunction(Element& Domain, Element& Range);

	extern Map LoginSubEESEES;

	bool LogoutSubEESEESFunction(Element& Domain, Element& Range);

	extern Map LogoutSubEESEES;

	bool LoginElementEnvironmentSearcherFunction(Element& Domain, Element& Range);

	extern Map LoginElementEnvironmentSearcher;

	bool LogoutElementEnvironmentSearcherFunction(Element& Domain, Element& Range);

	extern Map LogoutElementEnvironmentSearcher;

	bool SortElementEnvironmentSearcherFunction(Element& Domain, Element& Range);

	extern Map SortElementEnvironmentSearcher;

	bool DefragmentElementEnvironmentSearcherFunction(Element& Domain, Element& Range);

	extern Map DefragmentElementEnvironmentSearcher;

	bool RetainElementEnvironmentSearcherFunction(Element& Domain, Element& Range);

	extern Map RetainElementEnvironmentSearcher;

	bool SelectEES_SISFunction(Element& Domain, Element& Range);

	extern Map SelectEES_SIS;

	bool NextEES_SISFunction(Element& Domain, Element& Range);

	extern Map NextEES_SIS;

	bool LoginEES_SISFunction(Element& Domain, Element& Range);

	extern Map LoginEES_SIS;

	bool LogoutEES_SISFunction(Element& Domain, Element& Range);

	extern Map LogoutEES_SIS;

	bool SortEES_SISFunction(Element& Domain, Element& Range);

	extern Map SortEES_SIS;

	bool DefragmentEES_SISFunction(Element& Domain, Element& Range);

	extern Map DefragmentEES_SIS;

	bool GetSuperIndexEES_SISFunction(Element& Domain, Element& Range);

	extern Map GetSuperIndexEES_SIS;

	bool GetUIntEES_SISFunction(Element& Domain, Element& Range);

	extern Map GetUIntEES_SIS;

	bool PutSuperIndexEES_SISFunction(Element& Domain, Element& Range);

	extern Map PutSuperIndexEES_SIS;

	bool PutUIntEES_SISFunction(Element& Domain, Element& Range);

	extern Map PutUIntEES_SIS;

	bool EES_SISGetLeastSuperIndexFunction(Element& Domain, Element& Range);

	extern Map EES_SISGetLeasetSuperIndex;

	bool EES_SISRetainFunction(Element& Domain, Element& Range);

	extern Map EES_SISRetain;

}