// Script-facing knowledge-base access (KBOp_Base).
//
// The design defect this module removes: a .lan node could not ask the
// running kernel "what does object X in library Y record in slot Z?". Domain
// data therefore had to be baked into .pi literals, which meant a "test
// fixture library" could describe its samples but never hand them to a
// solution. The three Maps below close that loop with plain values only:
//
//   KBOpFindLibrary {Engine, scope}              -> {CtxSI}
//   KBOpFindObject  {Engine, CtxSI, objectName}  -> {ObjSI}
//   KBOpFetch       {Engine, CtxSI, ObjSI, qualitySI} -> {Kind, Size, UInt, Text, Src}
//
// Together they let a solution do init -> compute -> retrieve: locate the
// library once, compute which object it needs, then pull the slot. Every step
// is one node, and each result slot has exactly one consumer.
//
// Two rules decide the shape of this module, both learned the hard way:
//
//  1. Every script-visible value is either a UInt or a text stream. A slot
//     that sometimes holds a 1-2 byte intent and sometimes a SuperIndex cannot
//     be consumed by UIntNumericCode/ServiceUIntStr without guessing, so the
//     quality argument is a NUMBER (the SI itself, which a .pi can carry as
//     `SuperIndex <SI>` or as a computed UInt) and the payload is flattened
//     into Kind/Size/UInt/Text.
//  2. Read the element the kernel actually stores. Going through
//     ServiceKBaseObjectFunction works but re-encodes each payload as a TLV
//     package, which loses the distinguished element kinds (UInt vs stream vs
//     SuperIndex vs nested order) the caller needs to interpret. KBOpFetch
//     reads the mounted SubEES directly instead, and mirrors the library's
//     reference rule so `Src` reports whether a small payload is an intent or
//     a SuperIndex (the daemon's /api kbase.object infers this from width and
//     gets it wrong for values < 0x10000 - see FetchNote in KBOp_Base.cpp).
#pragma once
#include"E_S_M/h.cpp/E_S_M.h"

namespace Q_A {
	namespace KBOp_Struct {
		// KBOpFindLibrary {Engine, scope}
		//
		// scope = 0 asks for "the library this solution belongs to"; any other
		// value is the library's SuperIndex to resolve directly.
		//
		// Resolving by FOLDER NAME does not work and must not be reintroduced.
		// The folder string lives in the kernel's registration dictionary
		// (KRS/KRS_Base, KRIR field 0x02), not in the SubEES parameter block -
		// tracing every parameter slot of every mounted library shows only
		// counters and page geometry there, no path text at all. Worse, the
		// strings a solution declares as `String <folder>` and the dictionary's
		// own copy share one buffer, and placing that constant carves the
		// buffer into the two SuperIndex pieces the CoreKRS layer needs - so
		// the solution's literal is released and reads back as a 16-byte order
		// whose only surviving bytes are the first four ("Case"). Both halves
		// of that story cost a full debugging cycle each.
		constexpr unsigned int KBOp_FindLibrary_Engine	= 0;
		constexpr unsigned int KBOp_FindLibrary_Scope	= 1;

		// KBOpFindObject {Engine, CtxSI, objectName}
		constexpr unsigned int KBOp_FindObject_Engine	= 0;
		constexpr unsigned int KBOp_FindObject_Ctx		= 1;
		constexpr unsigned int KBOp_FindObject_Name		= 2;

		// KBOpFetch {Engine, CtxSI, ObjSI, qualitySI[, outOrder]}
		//
		// qualitySI is the quality's SuperIndex as a plain UInt. outOrder, when
		// present, is a 5-slot order the caller pre-allocated with
		// NewUIntElement x4 + NewTextElement: the outputs are written THROUGH
		// it, which is the only way a single node can produce more than one
		// value without racing the engine's one-slot Range assignment.
		constexpr unsigned int KBOp_Fetch_Engine		= 0;
		constexpr unsigned int KBOp_Fetch_Ctx			= 1;
		constexpr unsigned int KBOp_Fetch_Object		= 2;
		constexpr unsigned int KBOp_Fetch_Quality		= 3;
		constexpr unsigned int KBOp_Fetch_Out			= 4;

		// Layout of the out order (also the layout of the Range when outOrder
		// is omitted, in which case only Kind is meaningful).
		constexpr unsigned int KBOp_Out_Kind	= 0;	// 1 intent 2 uint 3 text 4 order 5 si 6 empty
		constexpr unsigned int KBOp_Out_Size	= 1;	// payload width in bytes
		constexpr unsigned int KBOp_Out_UInt	= 2;	// value for kind 1/2/5
		constexpr unsigned int KBOp_Out_Text	= 3;	// payload text for kind 3
		constexpr unsigned int KBOp_Out_Src		= 4;	// 1 = the UInt is a SuperIndex, 0 = plain value

		// Kind codes.
		constexpr unsigned int KBOp_Kind_Intent		= 1;
		constexpr unsigned int KBOp_Kind_UInt		= 2;
		constexpr unsigned int KBOp_Kind_Text		= 3;
		constexpr unsigned int KBOp_Kind_Order		= 4;
		constexpr unsigned int KBOp_Kind_SI			= 5;
		constexpr unsigned int KBOp_Kind_Empty		= 6;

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