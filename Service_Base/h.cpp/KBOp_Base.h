// Script-facing knowledge-base access (KBOp_Base).
//
// The design defect this module removes: a .lan node could not ask the
// running kernel "what does object X in library Y record in slot Z?". Domain
// data therefore had to be baked into .pi literals, which meant a "test
// fixture library" could describe its samples but never hand them to a
// solution. The three Maps below close that loop with plain values only:
//
//   KBOpFindLibrary {Engine, folder}             -> {CtxSI}
//   KBOpFindObject  {Engine, CtxSI, objectName}  -> {ObjSI}
//   KBOpFetch       {Engine, CtxSI, ObjSI, quality, kind} -> {value}
//
// Together they let a solution do init -> compute -> retrieve: locate the
// library once, compute which object it needs, then pull the slot. Every step
// is one node with exactly one output, so no value ever gets two consumers.
//
// The heavy lifting is delegated to ServiceKBaseObjectFunction, which already
// walks the object, resolves each quality SuperIndex to its display name and
// tags the payload. Re-implementing that here would duplicate the reference
// detection rules and drift from the daemon's /api kbase.object output.
#pragma once
#include"E_S_M/h.cpp/E_S_M.h"

namespace Q_A {
	namespace KBOp_Struct {
		// KBOpFindLibrary {Engine, folder}
		constexpr unsigned int KBOp_FindLibrary_Engine	= 0;
		constexpr unsigned int KBOp_FindLibrary_Folder	= 1;

		// KBOpFindObject {Engine, CtxSI, objectName}
		constexpr unsigned int KBOp_FindObject_Engine	= 0;
		constexpr unsigned int KBOp_FindObject_Ctx		= 1;
		constexpr unsigned int KBOp_FindObject_Name		= 2;

		// KBOpFetch {Engine, CtxSI, ObjSI, qualityName[, kind]}
		constexpr unsigned int KBOp_Fetch_Engine		= 0;
		constexpr unsigned int KBOp_Fetch_Ctx			= 1;
		constexpr unsigned int KBOp_Fetch_Object		= 2;
		constexpr unsigned int KBOp_Fetch_Quality		= 3;
		constexpr unsigned int KBOp_Fetch_Kind			= 4;
	}

	bool KBOpFindLibraryFunction(Element& Domain, Element& Range);
	extern Map KBOpFindLibrary;
	// Script-visible: also re-exported as a DLL symbol in ServiceEngine.cpp
	// primitives resolve through the DLL export table.

	extern Map KBOpFindObject;
	bool KBOpFindObjectFunction(Element& Domain, Element& Range);

	extern Map KBOpFetch;
	bool KBOpFetchFunction(Element& Domain, Element& Range);
}