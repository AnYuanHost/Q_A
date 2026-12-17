#include"MapOverview_Base.h"
#include"KBLifecycle_Base.h"
#include"ESM_Manage/h.cpp/All_ESM_Manage.h"
#include"ESM_Manage/h.cpp/ESM_Manage_Lib.h"
#include"Intentionality/h.cpp/All_Intentionality.h"
#include"KRS_Base/h.cpp/All_KRS_Base.h"
#include"KRS_Lib/h.cpp/All_KRS_Lib.h"
#include"MapSearcher/h.cpp/All_MapSearcher.h"
#include"Math/h.cpp/All_Math.h"
#include"Bootstrap_Base/h.cpp/SolutionBootstrap.h"

#include<Windows.h>
#include<algorithm>
#include<cstring>
#include<fstream>
#include<map>
#include<mutex>
#include<set>
#include<sstream>
#include<unordered_map>

extern "C" bool MemProbeLiveQuery(const void* P);

namespace Q_A {

	extern Element KRSPollingDrivenZero_MapSearcher;

	namespace {

		enum MoSlotIndex : unsigned int {
			MoSlot_0 = 0,
			MoSlot_1 = 1,
			MoSlot_2 = 2,
			MoSlot_3 = 3,
			MoSlot_4 = 4,
			MoSlot_5 = 5,
			MoSlot_6 = 6,
			MoSlot_7 = 7,
		};

		constexpr unsigned int kQStableId = 786463u;
		constexpr unsigned int kQDisplayZh = 786464u;
		constexpr unsigned int kQDoc = 786466u;

		struct MoSchemaQualities {
			bool Ready = false;
			unsigned int RegisteredInSearcher = 0;
			unsigned int ProvidedByKB = 0;
			unsigned int HasOverview = 0;
			unsigned int OverviewOfMap = 0;
			unsigned int DocumentedByManual = 0;
			unsigned int ManualCoversMap = 0;
			unsigned int MapSymbol = 0;
			unsigned int SearcherChannels = 0;
			unsigned int DomainSet = 0;
			unsigned int RangeSet = 0;
			unsigned int DomainElements = 0;
			unsigned int RangeElements = 0;
			unsigned int TaskSummary = 0;
			unsigned int TaskMechanism = 0;
			unsigned int LanTemplate = 0;
			unsigned int ManualPath = 0;
			unsigned int ManualTitle = 0;
		};

		std::recursive_mutex gMoMtx;
		bool gMoIndexLoaded = false;
		MoSchemaQualities gMoQuals;
		std::unordered_map<std::string, MapOverviewRecordView> gMoByMapName;
		unsigned int gMoIndexedOverviewKBs = 0;

		static bool MoIsTrueElementOrder(Element& Ele)
		{
			if (Ele.KeySpace == nullptr || Ele.Size < sizeof(Element) || (Ele.Size % sizeof(Element)) != 0) {
				return false;
			}
			unsigned int N = (unsigned int)GetEleOrderSize(Ele);
			if (N == 0 || N > 65536u) return false;
			for (unsigned int I = 0; I < N; ++I) {
				const Element& Child = GetEleOrder(Ele, I);
				if (Child.Size == 0 && Child.KeySpace == nullptr) continue;
				if (Child.KeySpace == nullptr) return false;
				if (!MemProbeLiveQuery(Child.KeySpace)) return false;
			}
			return true;
		}

		static Element& MoArgAt(Element& Dom, unsigned int Idx)
		{
			if (MoIsTrueElementOrder(Dom) && GetEleOrderSize(Dom) > Idx) {
				return GetEleOrder(Dom, Idx);
			}
			return (Idx == 0) ? Dom : EmptyElement;
		}

		static std::string MoReadStream(const Element& E)
		{
			if (E.KeySpace == nullptr || E.Size == 0) return std::string();
			size_t Len = E.Size;
			while (Len > 0 && E.KeySpace[Len - 1] == '\0') --Len;
			return std::string(E.KeySpace, Len);
		}

		static void MoMakeStream(const std::string& S, Element& Out)
		{
			ZeroElementFunction(EmptyElement, Out);
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = (unsigned int)(S.size() + 1);
			ResizeElementFunction(U, Out);
			ReleaseElementFunction(EmptyElement, U);
			if (!S.empty()) memcpy(Out.KeySpace, S.data(), S.size());
			Out.KeySpace[S.size()] = '\0';
		}

		static void MoMakeUInt(unsigned int V, Element& Out)
		{
			ZeroElementFunction(EmptyElement, Out);
			NewUIntElementFunction(EmptyElement, Out);
			GetUIntElement(Out) = V;
		}

		static std::string MoJsonEscape(const std::string& S)
		{
			std::string Out;
			Out.reserve(S.size() + 16);
			for (size_t I = 0; I < S.size(); ++I) {
				unsigned char C = (unsigned char)S[I];
				switch (C) {
				case '\"': Out += "\\\""; break;
				case '\\': Out += "\\\\"; break;
				case '\b': Out += "\\b"; break;
				case '\f': Out += "\\f"; break;
				case '\n': Out += "\\n"; break;
				case '\r': Out += "\\r"; break;
				case '\t': Out += "\\t"; break;
				default:
					if (C < 0x20) {
						char Buf[8];
						sprintf_s(Buf, "\\u%04x", (unsigned int)C);
						Out += Buf;
					}
					else {
						Out.push_back((char)C);
					}
					break;
				}
			}
			return Out;
		}

		static std::string MoResolveWorkspaceRoot()
		{
			char Buf[MAX_PATH] = { 0 };
			GetCurrentDirectoryA(MAX_PATH, Buf);
			std::string Cwd(Buf);
			const char* RelCandidates[] = { "..\\..", "..\\..\\..", "." };
			for (size_t I = 0; I < 3; ++I) {
				std::string Cand = Cwd + "\\" + RelCandidates[I];
				char Full[MAX_PATH] = { 0 };
				if (_fullpath(Full, Cand.c_str(), MAX_PATH) != nullptr) {
					std::string Root(Full);
					if (GetFileAttributesA((Root + "\\KRS\\KRS_Base").c_str()) != INVALID_FILE_ATTRIBUTES) {
						return Root;
					}
				}
			}
			return Cwd;
		}

		static std::string MoResolveKrsDir()
		{
			return MoResolveWorkspaceRoot() + "\\KRS";
		}

		static std::string MoResolveDocMdRoot()
		{
			std::string Ws = MoResolveWorkspaceRoot();
			std::string Cand1 = Ws + "\\Doc\\MD";
			if (GetFileAttributesA(Cand1.c_str()) != INVALID_FILE_ATTRIBUTES) return Cand1;
			std::string Cand2 = Ws + "\\webapp\\app\\docs";
			if (GetFileAttributesA(Cand2.c_str()) != INVALID_FILE_ATTRIBUTES) return Cand2;

			// Fallback via executable location (handles --sandbox temp CWD & dist layout)
			char ExeBuf[MAX_PATH] = { 0 };
			if (GetModuleFileNameA(NULL, ExeBuf, MAX_PATH) > 0) {
				std::string ExeDir(ExeBuf);
				size_t Slash = ExeDir.find_last_of("\\/");
				if (Slash != std::string::npos) ExeDir.resize(Slash);
				const char* ExeRels[] = {
					"..\\..\\Doc\\MD",
					"..\\..\\..\\Doc\\MD",
					"..\\docs",
					"..\\..\\webapp\\app\\docs",
				};
				for (size_t I = 0; I < 4; ++I) {
					std::string TryP = ExeDir + "\\" + ExeRels[I];
					char Full[MAX_PATH] = { 0 };
					if (_fullpath(Full, TryP.c_str(), MAX_PATH) != nullptr) {
						if (GetFileAttributesA(Full) != INVALID_FILE_ATTRIBUTES) {
							return std::string(Full);
						}
					}
				}
			}
			return Cand1;
		}

		static bool MoManualExists(const std::string& RelManualPath)
		{
			if (RelManualPath.empty()) return false;
			std::string Norm = RelManualPath;
			for (size_t I = 0; I < Norm.size(); ++I) {
				if (Norm[I] == '/') Norm[I] = '\\';
			}
			std::string Full1 = MoResolveDocMdRoot() + "\\" + Norm;
			if (GetFileAttributesA(Full1.c_str()) != INVALID_FILE_ATTRIBUTES) return true;
			std::string Full2 = MoResolveWorkspaceRoot() + "\\" + Norm;
			return GetFileAttributesA(Full2.c_str()) != INVALID_FILE_ATTRIBUTES;
		}

		static unsigned int MoDecodeBijectiveSI(const unsigned char* B, size_t Len)
		{
			if (Len == 0 || Len > 4) return 0;
			unsigned int R = 0;
			unsigned int Base = 1;
			for (size_t I = 0; I < Len; ++I) {
				unsigned int Shift = (unsigned int)((Len - 1 - I) * 8);
				R += ((unsigned int)B[I] << Shift) + Base - 1u;
				Base <<= 8;
			}
			return R;
		}

		static std::string MoEncodeBijectiveSI(unsigned int N)
		{
			unsigned long long Mid = N;
			unsigned long long Base = 256ull;
			size_t Length = 1;
			while (Mid >= Base) {
				Mid = Mid + 1ull - Base;
				Base <<= 8;
				++Length;
			}
			std::string Out(Length, '\0');
			for (size_t I = 0; I < Length; ++I) {
				Base >>= 8;
				Out[I] = (char)(unsigned char)(Mid / Base);
				Mid %= Base;
			}
			return Out;
		}

		static uint32_t MoReadU32LE(const char* P)
		{
			uint32_t V = 0;
			memcpy(&V, P, 4);
			return V;
		}

		static void MoAppendU32LE(std::string& Out, uint32_t V)
		{
			char B[4];
			memcpy(B, &V, 4);
			Out.append(B, 4);
		}

		struct MoParsedObj {
			unsigned int SI = 0;
			std::map<unsigned int, std::string> Slots;
		};

		static bool MoParseMergedObjects(const std::string& MergedPath, std::map<unsigned int, MoParsedObj>& OutObjs)
		{
			OutObjs.clear();
			std::ifstream In(MergedPath.c_str(), std::ios::in | std::ios::binary);
			if (!In.is_open()) return false;
			std::string Buf((std::istreambuf_iterator<char>(In)), std::istreambuf_iterator<char>());
			In.close();

			size_t Pos = 0;
			const size_t N = Buf.size();
			while (Pos + 8 <= N) {
				uint32_t SiSz = MoReadU32LE(Buf.data() + Pos);
				Pos += 4;
				if (SiSz == 0 || SiSz > 8 || Pos + SiSz + 8 > N) break;
				unsigned int ObjSI = MoDecodeBijectiveSI((const unsigned char*)(Buf.data() + Pos), SiSz);
				Pos += SiSz;

				uint32_t CntSz = MoReadU32LE(Buf.data() + Pos);
				if (CntSz != 4 || Pos + 8 > N) break;
				uint32_t Pairs = MoReadU32LE(Buf.data() + Pos + 4);
				Pos += 8;

				MoParsedObj Obj;
				Obj.SI = ObjSI;
				bool Ok = true;
				for (uint32_t K = 0; K < Pairs; ++K) {
					if (Pos + 4 > N) { Ok = false; break; }
					uint32_t QSz = MoReadU32LE(Buf.data() + Pos);
					Pos += 4;
					if (Pos + QSz + 4 > N) { Ok = false; break; }
					unsigned int QSI = MoDecodeBijectiveSI((const unsigned char*)(Buf.data() + Pos), QSz);
					Pos += QSz;

					uint32_t MSz = MoReadU32LE(Buf.data() + Pos);
					Pos += 4;
					if (Pos + MSz > N) { Ok = false; break; }
					if (QSI != 0) {
						Obj.Slots[QSI] = std::string(Buf.data() + Pos, MSz);
					}
					Pos += MSz;
				}
				if (!Ok) break;
				if (ObjSI != 0) {
					OutObjs[ObjSI] = std::move(Obj);
				}
			}
			return !OutObjs.empty();
		}

		static std::string MoSlotStr(const MoParsedObj& Obj, unsigned int Q)
		{
			if (Q == 0) return std::string();
			auto It = Obj.Slots.find(Q);
			if (It == Obj.Slots.end()) return std::string();
			std::string S = It->second;
			while (!S.empty() && S.back() == '\0') S.pop_back();
			return S;
		}

		static unsigned int MoSlotSI(const MoParsedObj& Obj, unsigned int Q)
		{
			if (Q == 0) return 0;
			auto It = Obj.Slots.find(Q);
			if (It == Obj.Slots.end() || It->second.empty() || It->second.size() > 4) return 0;
			return MoDecodeBijectiveSI((const unsigned char*)It->second.data(), It->second.size());
		}

		static std::string MoEsmNameAt(unsigned int Idx)
		{
			if (ESM_Lib_NameOrder.KeySpace != nullptr && GetEleOrderSize(ESM_Lib_NameOrder) > Idx) {
				const Element& NE = GetEleOrder(ESM_Lib_NameOrder, Idx);
				if (NE.KeySpace != nullptr && NE.Size > 0 && NE.KeySpace[0] != '\0') {
					size_t L = 0;
					while (L < NE.Size && NE.KeySpace[L] != '\0') ++L;
					if (L > 0) return std::string(NE.KeySpace, L);
				}
			}
			switch (Idx) {
			case 1039u: return "ListContextSlots";
			case 1040u: return "ReadContextSlot";
			case 1041u: return "SelectContextSubEES";
			case 1042u: return "TestContextSlotOccupied";
			default: break;
			}
			return std::string();
		}

		static bool MoIsEsmSetSlot(unsigned int Slot, const Element& E)
		{
			if (E.KeySpace == nullptr || E.Size != sizeof(Set)) return false;
			static const unsigned short kKnownSetSlots[] = {
				1, 5, 6, 9, 10, 12, 15, 18, 33, 34, 38, 42, 46, 80, 82, 93,
				108, 109, 110, 112, 113, 114, 115, 116, 121, 131, 132, 136, 139, 141, 147, 149,
				150, 152, 165, 179, 279, 282, 285, 292, 293, 295, 296, 298, 306, 309, 327, 334,
				351, 383, 390, 491, 492, 497, 501, 507, 509, 512, 513, 514, 518, 522, 523, 577,
				578, 584, 585, 588, 589, 748, 791, 815, 833, 851, 853, 865, 867, 869, 871, 875,
				876, 881, 910, 936, 937, 939, 946, 956, 960, 966, 968, 972, 974, 988, 994, 995,
				997, 998, 1002, 1019, 1026, 1028
			};
			if (std::binary_search(
				std::begin(kKnownSetSlots),
				std::end(kKnownSetSlots),
				(unsigned short)Slot)) {
				return true;
			}
			// Runtime layout check for any future slots (> 1042):
			// Set has { uint32 Size (+4B zero pad), char* KeySpace, SetTestFunction }
			// Map has { Set* Domain, Set* Range, MapFunction }
			const Map* AsMap = (const Map*)E.KeySpace;
			if (AsMap->MapActive != nullptr && (uintptr_t)AsMap->Domain <= 0xFFFFu) {
				return true;
			}
			return false;
		}

		static void MoBuildSetAddressDictionary(std::unordered_map<const Set*, std::string>& SetNames)
		{
			SetNames.clear();
			SetNames[&UniversalSet] = "UniversalSet";
			SetNames[&NullElementSet] = "NullElementSet";
			SetNames[&NullSet] = "NullSet";
			SetNames[&OrderedPairSet] = "OrderedPairSet";
			SetNames[&ElementOrderSet] = "ElementOrderSet";
			SetNames[&UIntSet] = "UIntSet";
			SetNames[&BoolSet] = "BoolSet";
			SetNames[&SuperIndexSet] = "SuperIndexSet";
			SetNames[&IntentionalityObjectSet] = "IntentionalityObjectSet";
			SetNames[&KRSPollingDrivenZero] = "KRSPollingDrivenZero";
			SetNames[&MapSet] = "MapSet";
			SetNames[&SetSet] = "SetSet";

			if (ESM_Lib_Manage.KeySpace == nullptr) {
				InitializeESMLibOrderFunction(EmptyElement, EmptyElement);
			}
			if (ESM_Lib_NameOrder.KeySpace == nullptr) {
				InitializeESMLibNameOrderFunction(EmptyElement, EmptyElement);
			}
			if (ESM_Lib_Manage.KeySpace != nullptr) {
				unsigned int Lim = (unsigned int)GetEleOrderSize(ESM_Lib_Manage);
				if (Lim > LibElementNumber) Lim = LibElementNumber;
				for (unsigned int I = 0; I < Lim; ++I) {
					const Element& E = GetEleOrder(ESM_Lib_Manage, I);
					if (MoIsEsmSetSlot(I, E)) {
						std::string Nm = MoEsmNameAt(I);
						if (!Nm.empty()) {
							SetNames[(const Set*)E.KeySpace] = Nm;
						}
					}
				}
			}
		}

		static void MoResolveMapPtrSignature(
			const Map* MPtr,
			const std::unordered_map<const Set*, std::string>& SetNames,
			std::string& DomOut,
			std::string& RngOut,
			bool AllowOverwriteNonGeneric)
		{
			if (MPtr == nullptr) return;
			auto ItD = SetNames.find(MPtr->Domain);
			auto ItR = SetNames.find(MPtr->Range);
			std::string D = (ItD != SetNames.end()) ? ItD->second : std::string();
			std::string R = (ItR != SetNames.end()) ? ItR->second : std::string();
			if (!D.empty() && (DomOut.empty() || AllowOverwriteNonGeneric)) DomOut = D;
			if (!R.empty() && (RngOut.empty() || AllowOverwriteNonGeneric)) RngOut = R;
		}

		static void MoEnsureBootstrapPMapPopulated()
		{
			using namespace KRSPollingDrivenZero_Struct;
			if (!NullElementSetTest(BootstrapScriptPMapSet, NullElementSet)) return;
			Element TmpEng;
			NewKRSPollingDrivenZeroFunction(EmptyElement, TmpEng);
			BootstrapInstallScriptMapSetFunction(EmptyElement, TmpEng);
			if (GetEleOrderSize(TmpEng) > KRSPDZ_PMapSet) {
				ZeroElementFunction(EmptyElement, GetEleOrder(TmpEng, KRSPDZ_PMapSet));
			}
			ReleaseKRSPollingDrivenZeroFunction(EmptyElement, TmpEng);
		}

		static void MoFormatSearcherChannels(KernelRegisteredMapInfo& Info)
		{
			std::string Ch;
			auto Add = [&](const char* Tag) {
				if (!Ch.empty()) Ch += "|";
				Ch += Tag;
			};
			if (Info.InKRSPDZBuiltin) Add("KRSPDZ_MapSearcher");
			if (Info.InPMapSet) Add("KRSPDZ_PMapSet");
			if (Info.InUMapSet) Add("KRSPDZ_UMapSet");
			if (Info.InESMLib) Add("ESM_Lib_Manage");
			Info.SearcherChannels = Ch;
		}

		static bool MoLoadSchemaVocabularyLocked()
		{
			gMoQuals = MoSchemaQualities();
			std::string SchemaMerged = MoResolveKrsDir() + "\\MapOverview_KRS\\merged.txt";
			std::map<unsigned int, MoParsedObj> Objs;
			if (!MoParseMergedObjects(SchemaMerged, Objs)) return false;

			for (auto It = Objs.begin(); It != Objs.end(); ++It) {
				std::string Sid = MoSlotStr(It->second, kQStableId);
				if (Sid.empty()) continue;
				unsigned int SI = It->first;
				if (Sid == "mov:q:registered-in-searcher") gMoQuals.RegisteredInSearcher = SI;
				else if (Sid == "mov:q:provided-by-kb") gMoQuals.ProvidedByKB = SI;
				else if (Sid == "mov:q:has-overview") gMoQuals.HasOverview = SI;
				else if (Sid == "mov:q:overview-of-map") gMoQuals.OverviewOfMap = SI;
				else if (Sid == "mov:q:documented-by-manual") gMoQuals.DocumentedByManual = SI;
				else if (Sid == "mov:q:manual-covers-map") gMoQuals.ManualCoversMap = SI;
				else if (Sid == "mov:q:map-symbol") gMoQuals.MapSymbol = SI;
				else if (Sid == "mov:q:searcher-channels") gMoQuals.SearcherChannels = SI;
				else if (Sid == "mov:q:domain-set") gMoQuals.DomainSet = SI;
				else if (Sid == "mov:q:range-set") gMoQuals.RangeSet = SI;
				else if (Sid == "mov:q:domain-elements") gMoQuals.DomainElements = SI;
				else if (Sid == "mov:q:range-elements") gMoQuals.RangeElements = SI;
				else if (Sid == "mov:q:task-summary") gMoQuals.TaskSummary = SI;
				else if (Sid == "mov:q:task-mechanism") gMoQuals.TaskMechanism = SI;
				else if (Sid == "mov:q:lan-template") gMoQuals.LanTemplate = SI;
				else if (Sid == "mov:q:manual-path") gMoQuals.ManualPath = SI;
				else if (Sid == "mov:q:manual-title") gMoQuals.ManualTitle = SI;
			}
			gMoQuals.Ready = (gMoQuals.MapSymbol != 0 && gMoQuals.HasOverview != 0 && gMoQuals.DocumentedByManual != 0);
			return gMoQuals.Ready;
		}

		static bool MoIsMapOverviewKBId(const std::string& KBId)
		{
			if (KBId == "MapOverview_KRS") return true;
			const std::string Suf = "_MapOverview_KRS";
			return KBId.size() > Suf.size() &&
				KBId.compare(KBId.size() - Suf.size(), Suf.size(), Suf) == 0;
		}

		static std::string MoDeriveProviderKBId(const std::string& OverviewKBId)
		{
			if (OverviewKBId == "MapOverview_KRS") return "MapOverview_KRS";
			if (OverviewKBId == "KRS_Base_MapOverview_KRS") return "KRS_Base";
			const std::string Suf = "_MapOverview_KRS";
			if (OverviewKBId.size() > Suf.size() &&
				OverviewKBId.compare(OverviewKBId.size() - Suf.size(), Suf.size(), Suf) == 0) {
				return OverviewKBId.substr(0, OverviewKBId.size() - Suf.size()) + "_KRS";
			}
			return OverviewKBId;
		}

		static void MoEnsureNetworkIndexedLocked(bool ForceReload)
		{
			if (gMoIndexLoaded && !ForceReload) return;
			gMoByMapName.clear();
			gMoIndexedOverviewKBs = 0;
			gMoIndexLoaded = true;

			if (!MoLoadSchemaVocabularyLocked()) return;

			std::vector<KBCatalogEntryView> Cat;
			KBLifecycleListCatalogImpl(Cat);
			std::map<std::string, KBCatalogEntryView> CatById;
			for (size_t I = 0; I < Cat.size(); ++I) {
				CatById[Cat[I].KBId] = Cat[I];
			}

			std::string KrsRoot = MoResolveKrsDir();
			std::vector<std::string> TargetOverviewKBs;
			TargetOverviewKBs.push_back("MapOverview_KRS");
			for (size_t I = 0; I < Cat.size(); ++I) {
				if (Cat[I].KBId != "MapOverview_KRS" && MoIsMapOverviewKBId(Cat[I].KBId)) {
					TargetOverviewKBs.push_back(Cat[I].KBId);
				}
			}

			for (size_t K = 0; K < TargetOverviewKBs.size(); ++K) {
				const std::string& OvKBId = TargetOverviewKBs[K];
				std::string MergedP = KrsRoot + "\\" + OvKBId + "\\merged.txt";
				std::map<unsigned int, MoParsedObj> Objs;
				if (!MoParseMergedObjects(MergedP, Objs)) continue;
				++gMoIndexedOverviewKBs;

				std::string ProvId = MoDeriveProviderKBId(OvKBId);
				std::string ProvName = (ProvId == "KRS_Base")
					? "\xE7\xB3\xBB\xE7\xBB\x9F\xE5\x86\x85\xE6\xA0\xB8\xE7\x9F\xA5\xE8\xAF\x86\xE5\xBA\x93"
					: ProvId;
				auto ItProv = CatById.find(ProvId);
				if (ItProv != CatById.end() && !ItProv->second.Name.empty()) {
					ProvName = ItProv->second.Name;
				}
				std::string OvName = OvKBId;
				bool OvMounted = false;
				auto ItOv = CatById.find(OvKBId);
				if (ItOv != CatById.end()) {
					if (!ItOv->second.Name.empty()) OvName = ItOv->second.Name;
					OvMounted = ItOv->second.IsMounted;
				}

				// Traverse Intentionality Triad: MapEntity -> [HasOverview] -> OverviewEntity -> [DocumentedByManual] -> ManualEntity
				for (auto It = Objs.begin(); It != Objs.end(); ++It) {
					const MoParsedObj& MapObj = It->second;
					std::string Sym = MoSlotStr(MapObj, gMoQuals.MapSymbol);
					unsigned int OvSI = MoSlotSI(MapObj, gMoQuals.HasOverview);
					if (Sym.empty() || OvSI == 0) continue;

					auto ItOvObj = Objs.find(OvSI);
					if (ItOvObj == Objs.end()) continue;
					const MoParsedObj& OvObj = ItOvObj->second;

					unsigned int ManSI = MoSlotSI(OvObj, gMoQuals.DocumentedByManual);
					if (ManSI == 0) ManSI = MoSlotSI(MapObj, gMoQuals.DocumentedByManual);
					const MoParsedObj* ManObjPtr = nullptr;
					if (ManSI != 0) {
						auto ItMan = Objs.find(ManSI);
						if (ItMan != Objs.end()) ManObjPtr = &ItMan->second;
					}

					MapOverviewRecordView Rec;
					Rec.FoundInIntentionality = true;
					Rec.Name = Sym;
					Rec.Title = MoSlotStr(OvObj, kQDisplayZh);
					if (Rec.Title.empty()) Rec.Title = MoSlotStr(MapObj, kQDisplayZh);
					if (Rec.Title.empty()) Rec.Title = Sym;
					Rec.ProviderKBId = ProvId;
					Rec.ProviderKBName = ProvName;
					Rec.OverviewKBId = OvKBId;
					Rec.OverviewKBName = OvName;
					Rec.OverviewKBMounted = OvMounted;
					Rec.MapEntitySI = MapObj.SI;
					Rec.OverviewEntitySI = OvSI;
					Rec.ManualEntitySI = ManSI;
					Rec.SearcherInstanceSI = MoSlotSI(MapObj, gMoQuals.RegisteredInSearcher);
					Rec.ProviderAnchorSI = MoSlotSI(MapObj, gMoQuals.ProvidedByKB);
					Rec.SearcherChannels = MoSlotStr(MapObj, gMoQuals.SearcherChannels);
					Rec.DomainSet = MoSlotStr(MapObj, gMoQuals.DomainSet);
					Rec.RangeSet = MoSlotStr(MapObj, gMoQuals.RangeSet);
					Rec.DomainElements = MoSlotStr(OvObj, gMoQuals.DomainElements);
					Rec.RangeElements = MoSlotStr(OvObj, gMoQuals.RangeElements);
					Rec.TaskSummary = MoSlotStr(OvObj, gMoQuals.TaskSummary);
					if (Rec.TaskSummary.empty()) Rec.TaskSummary = MoSlotStr(OvObj, kQDoc);
					Rec.TaskMechanism = MoSlotStr(OvObj, gMoQuals.TaskMechanism);
					Rec.LanTemplate = MoSlotStr(OvObj, gMoQuals.LanTemplate);
					if (ManObjPtr != nullptr) {
						Rec.ManualPath = MoSlotStr(*ManObjPtr, gMoQuals.ManualPath);
						Rec.ManualTitle = MoSlotStr(*ManObjPtr, gMoQuals.ManualTitle);
						if (Rec.LanTemplate.empty()) {
							Rec.LanTemplate = MoSlotStr(*ManObjPtr, gMoQuals.LanTemplate);
						}
					}
					Rec.ManualExistsOnDisk = MoManualExists(Rec.ManualPath);
					gMoByMapName[Sym] = std::move(Rec);
				}
			}
		}

		static std::string MoSerializeObjRecord(const MoParsedObj& Obj)
		{
			std::string SiBytes = MoEncodeBijectiveSI(Obj.SI);
			std::string Body;
			MoAppendU32LE(Body, 4u);
			MoAppendU32LE(Body, (uint32_t)Obj.Slots.size());
			for (auto It = Obj.Slots.begin(); It != Obj.Slots.end(); ++It) {
				std::string QB = MoEncodeBijectiveSI(It->first);
				MoAppendU32LE(Body, (uint32_t)QB.size());
				Body.append(QB);
				MoAppendU32LE(Body, (uint32_t)It->second.size());
				Body.append(It->second);
			}
			std::string Out;
			MoAppendU32LE(Out, (uint32_t)SiBytes.size());
			Out.append(SiBytes);
			Out.append(Body);
			return Out;
		}

	} // anonymous namespace

	void MapOverviewInvalidateCache()
	{
		std::lock_guard<std::recursive_mutex> L(gMoMtx);
		gMoIndexLoaded = false;
	}

	void MapOverviewEnumKernelSearchers(const std::string& FilterSearcher, std::vector<KernelRegisteredMapInfo>& Out)
	{
		Out.clear();
		std::unordered_map<const Set*, std::string> SetNames;
		MoBuildSetAddressDictionary(SetNames);

		std::map<std::string, KernelRegisteredMapInfo> ByName;

		// 1) Tier 0: KRSPollingDrivenZero_MapSearcher (5 built-in zero-polling orchestration maps)
		if (KRSPollingDrivenZero_MapSearcher.KeySpace == nullptr) {
			InitializeKRSPollingDrivenZero_MapSearcherFunction(EmptyElement, EmptyElement);
		}
		if (KRSPollingDrivenZero_MapSearcher.KeySpace != nullptr) {
			unsigned int PN = (unsigned int)GetEleOrderSize(KRSPollingDrivenZero_MapSearcher);
			for (unsigned int I = 0; I < PN; ++I) {
				std::string Nm = MoReadStream(GetEleOrder(KRSPollingDrivenZero_MapSearcher, I));
				if (Nm.empty()) continue;
				KernelRegisteredMapInfo& Info = ByName[Nm];
				Info.Name = Nm;
				Info.InKRSPDZBuiltin = true;
				if (Info.DomainSet.empty()) Info.DomainSet = "KRSPollingDrivenZero";
				if (Info.RangeSet.empty()) Info.RangeSet = "KRSPollingDrivenZero";
			}
		}

		// 2) Tier 3 (scan first for ground-truth Set* addresses, flags kept orthogonal): ESM_Lib_Manage
		if (ESM_Lib_Manage.KeySpace != nullptr) {
			unsigned int Lim = (unsigned int)GetEleOrderSize(ESM_Lib_Manage);
			if (Lim > LibElementNumber) Lim = LibElementNumber;
			for (unsigned int I = 0; I < Lim; ++I) {
				const Element& E = GetEleOrder(ESM_Lib_Manage, I);
				if (E.KeySpace == nullptr || E.Size != sizeof(Map)) continue;
				if (MoIsEsmSetSlot(I, E)) continue;
				std::string Nm = MoEsmNameAt(I);
				if (Nm.empty()) continue;
				KernelRegisteredMapInfo& Info = ByName[Nm];
				Info.Name = Nm;
				Info.InESMLib = true;
				Info.ESMSlot = I;
				const Map* MPtr = (const Map*)E.KeySpace;
				if (MPtr->Domain == nullptr && MPtr->Range == nullptr && MPtr->MapActive == nullptr) {
					Info.DomainSet = "NullSet";
					Info.RangeSet = "NullSet";
				}
				else {
					MoResolveMapPtrSignature(MPtr, SetNames, Info.DomainSet, Info.RangeSet, true);
				}
			}
		}

		// 3) Tier 1: KRSPDZ_PMapSet (Service_Base SvcPMapTable + SvcUmsFwdTable & BootstrapScriptPMapSet)
		{
			std::vector<SvcRegisteredMapEntry> PrivMaps;
			SvcEnumAllPrivateAndFwdMaps(PrivMaps);
			for (size_t I = 0; I < PrivMaps.size(); ++I) {
				const SvcRegisteredMapEntry& PM = PrivMaps[I];
				if (PM.Name.empty()) continue;
				KernelRegisteredMapInfo& Info = ByName[PM.Name];
				Info.Name = PM.Name;
				Info.InPMapSet = true;
				MoResolveMapPtrSignature(PM.Ptr, SetNames, Info.DomainSet, Info.RangeSet, !PM.IsFwd);
			}
			MoEnsureBootstrapPMapPopulated();
			if (BootstrapScriptPMapSet.KeySpace != nullptr) {
				unsigned int BN = (unsigned int)GetEleOrderSize(BootstrapScriptPMapSet);
				for (unsigned int I = 0; I + 1 < BN; I += 2) {
					std::string Nm = MoReadStream(GetEleOrder(BootstrapScriptPMapSet, I));
					const Element& ME = GetEleOrder(BootstrapScriptPMapSet, I + 1);
					if (Nm.empty()) continue;
					KernelRegisteredMapInfo& Info = ByName[Nm];
					Info.Name = Nm;
					Info.InPMapSet = true;
					if (ME.KeySpace != nullptr && ME.Size == sizeof(Map)) {
						MoResolveMapPtrSignature((const Map*)ME.KeySpace, SetNames, Info.DomainSet, Info.RangeSet, true);
					}
				}
			}
		}

		// 4) Tier 2: KRSPDZ_UMapSet (UniversalMapSearcherElement)
		{
			using namespace UniversalMapSearcher_Struct;
			using namespace UniversalMapSearcherOrder_Struct;
			if (UniversalMapSearcherElement.KeySpace != nullptr &&
				GetEleOrderSize(UniversalMapSearcherElement) >= 1 &&
				GetEleOrder(UniversalMapSearcherElement, UMSO_Order).KeySpace != nullptr) {
				Element& UOrder = GetEleOrder(UniversalMapSearcherElement, UMSO_Order);
				unsigned int UN = (unsigned int)GetEleOrderSize(UOrder);
				for (unsigned int U = 0; U < UN; ++U) {
					Element& UMS = GetEleOrder(UOrder, U);
					if (UMS.KeySpace == nullptr || GetEleOrderSize(UMS) < 3) continue;
					unsigned int TableSI = 0;
					const Element& TblE = GetEleOrder(UMS, UMS_SuperIndex);
					if (TblE.KeySpace != nullptr && TblE.Size > 0 && TblE.Size <= 4) {
						TableSI = MoDecodeBijectiveSI((const unsigned char*)TblE.KeySpace, TblE.Size);
					}
					Element& Pairs = GetEleOrder(UMS, UMS_Order);
					unsigned int PairElems = (Pairs.KeySpace != nullptr) ? (unsigned int)GetEleOrderSize(Pairs) : 0u;
					for (unsigned int P = 0; P + 1 < PairElems; P += 2) {
						std::string Nm = MoReadStream(GetEleOrder(Pairs, P));
						if (Nm.empty()) continue;
						KernelRegisteredMapInfo& Info = ByName[Nm];
						Info.Name = Nm;
						Info.InUMapSet = true;
						if (TableSI != 0) Info.UMSTableSI = TableSI;
					}
				}
			}
		}

		std::string LowFilter = FilterSearcher;
		for (size_t I = 0; I < LowFilter.size(); ++I) {
			if (LowFilter[I] >= 'A' && LowFilter[I] <= 'Z') LowFilter[I] = (char)(LowFilter[I] - 'A' + 'a');
		}
		const bool FilterAll = LowFilter.empty() || LowFilter == "all" || LowFilter == "*";

		for (auto It = ByName.begin(); It != ByName.end(); ++It) {
			MoFormatSearcherChannels(It->second);
			if (!FilterAll) {
				bool Keep = false;
				if ((LowFilter.find("krspdz") != std::string::npos || LowFilter.find("builtin") != std::string::npos) && It->second.InKRSPDZBuiltin) Keep = true;
				if (LowFilter.find("pmap") != std::string::npos && It->second.InPMapSet) Keep = true;
				if ((LowFilter.find("umap") != std::string::npos || LowFilter.find("ums") != std::string::npos) && It->second.InUMapSet) Keep = true;
				if (LowFilter.find("esm") != std::string::npos && It->second.InESMLib) Keep = true;
				if (!Keep) continue;
			}
			Out.push_back(std::move(It->second));
		}
	}

	bool MapOverviewQueryImpl(const std::string& MapName, MapOverviewRecordView& Out)
	{
		Out = MapOverviewRecordView();
		if (MapName.empty()) return false;
		Out.Name = MapName;

		std::vector<KernelRegisteredMapInfo> RegList;
		MapOverviewEnumKernelSearchers("all", RegList);
		const KernelRegisteredMapInfo* LiveHit = nullptr;
		for (size_t I = 0; I < RegList.size(); ++I) {
			if (RegList[I].Name == MapName) {
				LiveHit = &RegList[I];
				break;
			}
		}

		{
			std::lock_guard<std::recursive_mutex> L(gMoMtx);
			MoEnsureNetworkIndexedLocked(false);
			auto It = gMoByMapName.find(MapName);
			if (It != gMoByMapName.end()) {
				Out = It->second;
			}
		}

		if (!Out.OverviewKBId.empty()) {
			std::vector<KBCatalogEntryView> LiveCat;
			KBLifecycleListCatalogImpl(LiveCat);
			for (size_t I = 0; I < LiveCat.size(); ++I) {
				if (LiveCat[I].KBId == Out.OverviewKBId) {
					Out.OverviewKBMounted = LiveCat[I].IsMounted;
					break;
				}
			}
		}

		if (LiveHit != nullptr) {
			Out.FoundInSearchers = true;
			if (!LiveHit->SearcherChannels.empty()) {
				if (Out.SearcherChannels.empty()) Out.SearcherChannels = LiveHit->SearcherChannels;
				else {
					// Merge live UMS channel if plugin was mounted dynamically at runtime
					if (LiveHit->InUMapSet && Out.SearcherChannels.find("KRSPDZ_UMapSet") == std::string::npos) {
						Out.SearcherChannels += "|KRSPDZ_UMapSet";
					}
				}
			}
			if (Out.DomainSet.empty() && !LiveHit->DomainSet.empty()) Out.DomainSet = LiveHit->DomainSet;
			if (Out.RangeSet.empty() && !LiveHit->RangeSet.empty()) Out.RangeSet = LiveHit->RangeSet;
		}
		return Out.FoundInIntentionality || Out.FoundInSearchers;
	}

	std::string MapOverviewRecordToJson(const MapOverviewRecordView& R)
	{
		std::ostringstream Os;
		Os << "{"
			<< "\"ok\":" << ((R.FoundInIntentionality || R.FoundInSearchers) ? "true" : "false") << ","
			<< "\"foundInSearchers\":" << (R.FoundInSearchers ? "true" : "false") << ","
			<< "\"foundInIntentionality\":" << (R.FoundInIntentionality ? "true" : "false") << ","
			<< "\"name\":\"" << MoJsonEscape(R.Name) << "\","
			<< "\"title\":\"" << MoJsonEscape(R.Title) << "\","
			<< "\"providerKBId\":\"" << MoJsonEscape(R.ProviderKBId) << "\","
			<< "\"providerKBName\":\"" << MoJsonEscape(R.ProviderKBName) << "\","
			<< "\"overviewKBId\":\"" << MoJsonEscape(R.OverviewKBId) << "\","
			<< "\"overviewKBName\":\"" << MoJsonEscape(R.OverviewKBName) << "\","
			<< "\"overviewKBMounted\":" << (R.OverviewKBMounted ? "true" : "false") << ","
			<< "\"mapEntitySI\":" << R.MapEntitySI << ","
			<< "\"overviewEntitySI\":" << R.OverviewEntitySI << ","
			<< "\"manualEntitySI\":" << R.ManualEntitySI << ","
			<< "\"searcherInstanceSI\":" << R.SearcherInstanceSI << ","
			<< "\"providerAnchorSI\":" << R.ProviderAnchorSI << ","
			<< "\"searcherChannels\":\"" << MoJsonEscape(R.SearcherChannels) << "\","
			<< "\"domainSet\":\"" << MoJsonEscape(R.DomainSet) << "\","
			<< "\"rangeSet\":\"" << MoJsonEscape(R.RangeSet) << "\","
			<< "\"domainElements\":\"" << MoJsonEscape(R.DomainElements) << "\","
			<< "\"rangeElements\":\"" << MoJsonEscape(R.RangeElements) << "\","
			<< "\"taskSummary\":\"" << MoJsonEscape(R.TaskSummary) << "\","
			<< "\"taskMechanism\":\"" << MoJsonEscape(R.TaskMechanism) << "\","
			<< "\"lanTemplate\":\"" << MoJsonEscape(R.LanTemplate) << "\","
			<< "\"manualPath\":\"" << MoJsonEscape(R.ManualPath) << "\","
			<< "\"manualTitle\":\"" << MoJsonEscape(R.ManualTitle) << "\","
			<< "\"manualExistsOnDisk\":" << (R.ManualExistsOnDisk ? "true" : "false")
			<< "}";
		return Os.str();
	}

	bool MapOverviewAuditImpl(const std::string& ScopeFilter, MapOverviewAuditSummary& Out)
	{
		Out = MapOverviewAuditSummary();
		std::vector<KernelRegisteredMapInfo> RegList;
		MapOverviewEnumKernelSearchers(ScopeFilter, RegList);

		std::lock_guard<std::recursive_mutex> L(gMoMtx);
		MoEnsureNetworkIndexedLocked(true);
		Out.OverviewKBCount = gMoIndexedOverviewKBs;
		Out.TotalRegisteredMaps = (unsigned int)RegList.size();

		for (size_t I = 0; I < RegList.size(); ++I) {
			const KernelRegisteredMapInfo& M = RegList[I];
			if (M.InKRSPDZBuiltin) ++Out.CountKRSPDZBuiltin;
			if (M.InPMapSet) ++Out.CountPMapSet;
			if (M.InUMapSet) ++Out.CountUMapSet;
			if (M.InESMLib) ++Out.CountESMLib;

			auto It = gMoByMapName.find(M.Name);
			if (It == gMoByMapName.end() || !It->second.FoundInIntentionality || It->second.TaskSummary.empty()) {
				++Out.MissingOverviewCount;
				if (Out.MissingMaps.size() < 50) Out.MissingMaps.push_back(M.Name);
				continue;
			}
			++Out.CoveredInIntentionality;
			if (It->second.ManualExistsOnDisk) {
				++Out.CoveredManualOnDisk;
			}
			else {
				++Out.BrokenManualCount;
				if (Out.BrokenManualMaps.size() < 50) Out.BrokenManualMaps.push_back(M.Name + " -> " + It->second.ManualPath);
			}
		}

		Out.Ok = (Out.TotalRegisteredMaps > 0 && Out.MissingOverviewCount == 0 && Out.BrokenManualCount == 0);
		return Out.Ok;
	}

	// =========================================================================
	// Q_A Map Primitives for MapOverview_KRS (0x5F0000)
	// =========================================================================

	bool MapSearcherEnumFunction(Element& Domain, Element& Range)
	{
		std::string Filter = MoReadStream(MoArgAt(Domain, MoSlot_0));
		std::vector<KernelRegisteredMapInfo> Items;
		MapOverviewEnumKernelSearchers(Filter, Items);

		std::ostringstream Os;
		Os << "{\"total\":" << Items.size() << ",\"items\":[";
		size_t Limit = Items.size();
		for (size_t I = 0; I < Limit; ++I) {
			if (I > 0) Os << ",";
			Os << "{\"name\":\"" << MoJsonEscape(Items[I].Name) << "\","
				<< "\"domainSet\":\"" << MoJsonEscape(Items[I].DomainSet) << "\","
				<< "\"rangeSet\":\"" << MoJsonEscape(Items[I].RangeSet) << "\","
				<< "\"searchers\":\"" << MoJsonEscape(Items[I].SearcherChannels) << "\"}";
		}
		Os << "]}";

		ZeroElementFunction(EmptyElement, Range);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 3u;
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		MoMakeUInt(Items.empty() ? 0u : 1u, GetEleOrder(Range, MoSlot_0));
		MoMakeUInt((unsigned int)Items.size(), GetEleOrder(Range, MoSlot_1));
		MoMakeStream(Os.str(), GetEleOrder(Range, MoSlot_2));
		return true;
	}

	bool MapOverviewQueryFunction(Element& Domain, Element& Range)
	{
		std::string MapName = MoReadStream(MoArgAt(Domain, MoSlot_0));
		MapOverviewRecordView Rec;
		bool Hit = MapOverviewQueryImpl(MapName, Rec);

		ZeroElementFunction(EmptyElement, Range);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 5u;
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		MoMakeUInt((Hit && Rec.FoundInIntentionality) ? 1u : 0u, GetEleOrder(Range, MoSlot_0));
		MoMakeUInt(Rec.MapEntitySI, GetEleOrder(Range, MoSlot_1));
		MoMakeUInt(Rec.OverviewEntitySI, GetEleOrder(Range, MoSlot_2));
		MoMakeUInt(Rec.ManualEntitySI, GetEleOrder(Range, MoSlot_3));
		MoMakeStream(MapOverviewRecordToJson(Rec), GetEleOrder(Range, MoSlot_4));
		return true;
	}

	bool MapOverviewSyncFunction(Element& Domain, Element& Range)
	{
		std::string OvKBId = MoReadStream(MoArgAt(Domain, MoSlot_0));
		std::string MapName = MoReadStream(MoArgAt(Domain, MoSlot_1));
		std::string Searchers = MoReadStream(MoArgAt(Domain, MoSlot_2));
		std::string DomSet = MoReadStream(MoArgAt(Domain, MoSlot_3));
		std::string RngSet = MoReadStream(MoArgAt(Domain, MoSlot_4));
		std::string DomElems = MoReadStream(MoArgAt(Domain, MoSlot_5));
		std::string RngElems = MoReadStream(MoArgAt(Domain, MoSlot_6));
		std::string Summary = MoReadStream(MoArgAt(Domain, MoSlot_7));

		unsigned int OutMapSI = 0, OutOvSI = 0, OutManSI = 0;
		bool Ok = false;

		if (!OvKBId.empty() && !MapName.empty()) {
			std::lock_guard<std::recursive_mutex> L(gMoMtx);
			if (MoLoadSchemaVocabularyLocked()) {
				std::string MergedP = MoResolveKrsDir() + "\\" + OvKBId + "\\merged.txt";
				std::map<unsigned int, MoParsedObj> Objs;
				if (MoParseMergedObjects(MergedP, Objs)) {
					for (auto It = Objs.begin(); It != Objs.end(); ++It) {
						if (MoSlotStr(It->second, gMoQuals.MapSymbol) == MapName) {
							OutMapSI = It->first;
							OutOvSI = MoSlotSI(It->second, gMoQuals.HasOverview);
							if (OutOvSI != 0 && Objs.count(OutOvSI)) {
								OutManSI = MoSlotSI(Objs[OutOvSI], gMoQuals.DocumentedByManual);
							}
							break;
						}
					}
					if (OutMapSI != 0 && OutOvSI != 0 && Objs.count(OutOvSI)) {
						MoParsedObj& MapObj = Objs[OutMapSI];
						MoParsedObj& OvObj = Objs[OutOvSI];
						if (!Searchers.empty() && gMoQuals.SearcherChannels != 0)
							MapObj.Slots[gMoQuals.SearcherChannels] = Searchers + std::string(1, '\0');
						if (!DomSet.empty() && gMoQuals.DomainSet != 0)
							MapObj.Slots[gMoQuals.DomainSet] = DomSet + std::string(1, '\0');
						if (!RngSet.empty() && gMoQuals.RangeSet != 0)
							MapObj.Slots[gMoQuals.RangeSet] = RngSet + std::string(1, '\0');
						if (!DomElems.empty() && gMoQuals.DomainElements != 0)
							OvObj.Slots[gMoQuals.DomainElements] = DomElems + std::string(1, '\0');
						if (!RngElems.empty() && gMoQuals.RangeElements != 0)
							OvObj.Slots[gMoQuals.RangeElements] = RngElems + std::string(1, '\0');
						if (!Summary.empty() && gMoQuals.TaskSummary != 0)
							OvObj.Slots[gMoQuals.TaskSummary] = Summary + std::string(1, '\0');

						std::string RawOut;
						for (auto It = Objs.begin(); It != Objs.end(); ++It) {
							RawOut.append(MoSerializeObjRecord(It->second));
						}
						std::string TmpP = MergedP + ".tmp";
						std::ofstream OutF(TmpP.c_str(), std::ios::out | std::ios::binary | std::ios::trunc);
						if (OutF.is_open()) {
							OutF.write(RawOut.data(), (std::streamsize)RawOut.size());
							OutF.flush();
							bool Good = OutF.good();
							OutF.close();
							if (Good && MoveFileExA(TmpP.c_str(), MergedP.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != FALSE) {
								gMoIndexLoaded = false;
								Ok = true;
							}
						}
					}
				}
			}
		}

		ZeroElementFunction(EmptyElement, Range);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 4u;
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		MoMakeUInt(Ok ? 1u : 0u, GetEleOrder(Range, MoSlot_0));
		MoMakeUInt(OutMapSI, GetEleOrder(Range, MoSlot_1));
		MoMakeUInt(OutOvSI, GetEleOrder(Range, MoSlot_2));
		MoMakeUInt(OutManSI, GetEleOrder(Range, MoSlot_3));
		return true;
	}

	bool MapOverviewAuditFunction(Element& Domain, Element& Range)
	{
		std::string Scope = MoReadStream(MoArgAt(Domain, MoSlot_0));
		MapOverviewAuditSummary Sum;
		MapOverviewAuditImpl(Scope, Sum);

		std::ostringstream Os;
		Os << "{"
			<< "\"ok\":" << (Sum.Ok ? "true" : "false") << ","
			<< "\"totalRegisteredMaps\":" << Sum.TotalRegisteredMaps << ","
			<< "\"coveredInIntentionality\":" << Sum.CoveredInIntentionality << ","
			<< "\"coveredManualOnDisk\":" << Sum.CoveredManualOnDisk << ","
			<< "\"missingOverviewCount\":" << Sum.MissingOverviewCount << ","
			<< "\"brokenManualCount\":" << Sum.BrokenManualCount << ","
			<< "\"overviewKBCount\":" << Sum.OverviewKBCount << ","
			<< "\"bySearcher\":{"
			<< "\"KRSPDZ_MapSearcher\":" << Sum.CountKRSPDZBuiltin << ","
			<< "\"KRSPDZ_PMapSet\":" << Sum.CountPMapSet << ","
			<< "\"KRSPDZ_UMapSet\":" << Sum.CountUMapSet << ","
			<< "\"ESM_Lib_Manage\":" << Sum.CountESMLib
			<< "},"
			<< "\"missingSample\":[";
		for (size_t I = 0; I < Sum.MissingMaps.size(); ++I) {
			if (I > 0) Os << ",";
			Os << "\"" << MoJsonEscape(Sum.MissingMaps[I]) << "\"";
		}
		Os << "],\"brokenManualSample\":[";
		for (size_t I = 0; I < Sum.BrokenManualMaps.size(); ++I) {
			if (I > 0) Os << ",";
			Os << "\"" << MoJsonEscape(Sum.BrokenManualMaps[I]) << "\"";
		}
		Os << "]}";

		ZeroElementFunction(EmptyElement, Range);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 4u;
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		MoMakeUInt(Sum.Ok ? 1u : 0u, GetEleOrder(Range, MoSlot_0));
		MoMakeUInt(Sum.TotalRegisteredMaps, GetEleOrder(Range, MoSlot_1));
		MoMakeUInt(Sum.CoveredInIntentionality, GetEleOrder(Range, MoSlot_2));
		MoMakeStream(Os.str(), GetEleOrder(Range, MoSlot_3));
		return true;
	}

}

extern "C" {
	__declspec(dllexport) Q_A::Map MapSearcherEnum(&Q_A::UniversalSet, &Q_A::ElementOrderSet, Q_A::MapSearcherEnumFunction);
	__declspec(dllexport) Q_A::Map MapOverviewQuery(&Q_A::UniversalSet, &Q_A::ElementOrderSet, Q_A::MapOverviewQueryFunction);
	__declspec(dllexport) Q_A::Map MapOverviewSync(&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::MapOverviewSyncFunction);
	__declspec(dllexport) Q_A::Map MapOverviewAudit(&Q_A::UniversalSet, &Q_A::ElementOrderSet, Q_A::MapOverviewAuditFunction);
}
