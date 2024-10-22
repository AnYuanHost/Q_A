#pragma once
#include"ElementEnvironment.h"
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
			#define		SubEESLogin			0
			#define		SubEESSelect		1
			#define		SubEESLogout		2
#define 	SISOrder			2
#define 	EESParameter		3
	#define 	SISParameter		0
		#define 	SISPageSize			0
		#define 	SISExpand			1
		#define 	SISRetain			2
#define 	EESMap				4
	#define		SISTest				0
	#define		SISNext				1
	#define		SISSelect			2
	#define		SISLogin			3
	#define		SISLogout			4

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

}