#include"SolutionOverview_Base.h"
#include"ESM_Manage/h.cpp/All_ESM_Manage.h"
#include"Intentionality/h.cpp/All_Intentionality.h"
#include"KRS_Base/h.cpp/All_KRS_Base.h"
#include"KRS_Lib/h.cpp/All_KRS_Lib.h"

#include<Windows.h>
#include<algorithm>
#include<cctype>
#include<cstdint>
#include<cstring>
#include<fstream>
#include<map>
#include<mutex>
#include<set>
#include<sstream>
#include<unordered_map>

static bool SoIsReadablePtr(const void* P, size_t MinBytes = 1)
{
	if (P == nullptr || (uintptr_t)P < 0x10000u) return false;
	MEMORY_BASIC_INFORMATION Mbi = {};
	if (VirtualQuery(P, &Mbi, sizeof(Mbi)) == 0) return false;
	if (Mbi.State != MEM_COMMIT) return false;
	const DWORD BadProt = PAGE_NOACCESS | PAGE_GUARD;
	if ((Mbi.Protect & BadProt) != 0 || (Mbi.Protect & 0xFF) == 0) return false;
	return true;
}

namespace Q_A {

	namespace {

		enum SoSlotIndex : unsigned int {
			SoSlot_0 = 0,
			SoSlot_1 = 1,
			SoSlot_2 = 2,
			SoSlot_3 = 3,
			SoSlot_4 = 4,
			SoSlot_5 = 5,
			SoSlot_6 = 6,
			SoSlot_7 = 7,
		};

		constexpr unsigned int kSoQStableId = 786463u;
		constexpr unsigned int kSoQDisplayZh = 786464u;
		constexpr unsigned int kSoQDoc = 786466u;

		struct SoCatalogLite {
			std::string KBId;
			std::string Name;
			bool IsSeed = false;
			bool IsLocalized = false;
			bool IsMounted = false;
		};

		struct SoSchemaQualities {
			bool Ready = false;
			unsigned int RegisteredInDict = 0;
			unsigned int OwnedByKB = 0;
			unsigned int HasOverview = 0;
			unsigned int OverviewOfSolution = 0;
			unsigned int DocumentedByScript = 0;
			unsigned int ScriptCoversSolution = 0;
			unsigned int SolutionStem = 0;
			unsigned int SolutionRole = 0;
			unsigned int RegistryChannels = 0;
			unsigned int OwnerKBId = 0;
			unsigned int PreSignature = 0;
			unsigned int InputElements = 0;
			unsigned int OutputElements = 0;
			unsigned int TaskSummary = 0;
			unsigned int DecompositionFlow = 0;
			unsigned int AtomicMaps = 0;
			unsigned int SubSolutions = 0;
			unsigned int DbgReplaceStem = 0;
			unsigned int LanPath = 0;
			unsigned int PiPath = 0;
			unsigned int ManualPath = 0;
			unsigned int ManualTitle = 0;
			unsigned int ArchiveRootSI = 0;
		};

		std::recursive_mutex gSoMtx;
		const QaOverviewHostApi* gSoHostApi = nullptr;
		bool gSoIndexLoaded = false;
		SoSchemaQualities gSoQuals;
		std::unordered_map<std::string, SolutionOverviewRecordView> gSoByLowerStem;
		unsigned int gSoIndexedOverviewKBs = 0;

		static std::string SoToLower(const std::string& S)
		{
			std::string Out = S;
			for (size_t I = 0; I < Out.size(); ++I) {
				if (Out[I] >= 'A' && Out[I] <= 'Z') {
					Out[I] = (char)(Out[I] - 'A' + 'a');
				}
			}
			return Out;
		}

		static std::string SoNormalizeStem(const std::string& Raw)
		{
			std::string S = Raw;
			while (!S.empty() && (S.back() == '\0' || S.back() == ' ' || S.back() == '\r' || S.back() == '\n' || S.back() == '\t')) {
				S.pop_back();
			}
			size_t Slash = S.find_last_of("\\/");
			if (Slash != std::string::npos) S = S.substr(Slash + 1);
			std::string Low = SoToLower(S);
			if (Low.size() > 4 && Low.compare(Low.size() - 4, 4, ".lan") == 0) {
				S.resize(S.size() - 4);
			}
			else if (Low.size() > 3 && Low.compare(Low.size() - 3, 3, ".pi") == 0) {
				S.resize(S.size() - 3);
			}
			return S;
		}

		static bool SoIsTrueElementOrder(Element& Ele)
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
				if (!SoIsReadablePtr(Child.KeySpace)) return false;
			}
			return true;
		}

		static Element& SoArgAt(Element& Dom, unsigned int Idx)
		{
			if (SoIsTrueElementOrder(Dom) && GetEleOrderSize(Dom) > Idx) {
				return GetEleOrder(Dom, Idx);
			}
			return (Idx == 0) ? Dom : EmptyElement;
		}

		static std::string SoReadStream(const Element& E)
		{
			if (E.KeySpace == nullptr || E.Size == 0) return std::string();
			size_t Len = E.Size;
			while (Len > 0 && E.KeySpace[Len - 1] == '\0') --Len;
			return std::string(E.KeySpace, Len);
		}

		static void SoMakeStream(const std::string& S, Element& Out)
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

		static void SoMakeUInt(unsigned int V, Element& Out)
		{
			ZeroElementFunction(EmptyElement, Out);
			NewUIntElementFunction(EmptyElement, Out);
			GetUIntElement(Out) = V;
		}

		static std::string SoJsonEscape(const std::string& S)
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

		static std::string SoResolveWorkspaceRoot()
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
			char ExeBuf[MAX_PATH] = { 0 };
			if (GetModuleFileNameA(NULL, ExeBuf, MAX_PATH) > 0) {
				std::string ExeDir(ExeBuf);
				size_t Slash = ExeDir.find_last_of("\\/");
				if (Slash != std::string::npos) ExeDir.resize(Slash);
				const char* ExeRels[] = { "..\\..", "..\\..\\..", "..", "." };
				for (size_t I = 0; I < 4; ++I) {
					std::string TryP = ExeDir + "\\" + ExeRels[I];
					char Full[MAX_PATH] = { 0 };
					if (_fullpath(Full, TryP.c_str(), MAX_PATH) != nullptr) {
						std::string Root(Full);
						if (GetFileAttributesA((Root + "\\KRS\\KRS_Base").c_str()) != INVALID_FILE_ATTRIBUTES) {
							return Root;
						}
					}
				}
			}
			return Cwd;
		}

		static std::string SoResolveKrsDir()
		{
			return SoResolveWorkspaceRoot() + "\\KRS";
		}

		static std::string SoResolveDocMdRoot()
		{
			std::string Ws = SoResolveWorkspaceRoot();
			std::string Cand1 = Ws + "\\Doc\\MD";
			if (GetFileAttributesA(Cand1.c_str()) != INVALID_FILE_ATTRIBUTES) return Cand1;
			std::string Cand2 = Ws + "\\webapp\\app\\docs";
			if (GetFileAttributesA(Cand2.c_str()) != INVALID_FILE_ATTRIBUTES) return Cand2;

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

		static bool SoUtf8FileExists(const std::string& Utf8FullPath)
		{
			if (Utf8FullPath.empty()) return false;
			int WLen = MultiByteToWideChar(CP_UTF8, 0, Utf8FullPath.c_str(), -1, nullptr, 0);
			if (WLen > 0) {
				std::wstring WPath((size_t)WLen, L'\0');
				MultiByteToWideChar(CP_UTF8, 0, Utf8FullPath.c_str(), -1, &WPath[0], WLen);
				DWORD Attr = GetFileAttributesW(WPath.c_str());
				if (Attr != INVALID_FILE_ATTRIBUTES && (Attr & FILE_ATTRIBUTE_DIRECTORY) == 0) return true;
			}
			DWORD AttrA = GetFileAttributesA(Utf8FullPath.c_str());
			return AttrA != INVALID_FILE_ATTRIBUTES && (AttrA & FILE_ATTRIBUTE_DIRECTORY) == 0;
		}

		static bool SoRelPathExists(const std::string& RelPath)
		{
			if (RelPath.empty()) return false;
			std::string Norm = RelPath;
			for (size_t I = 0; I < Norm.size(); ++I) {
				if (Norm[I] == '/') Norm[I] = '\\';
			}
			std::string Ws = SoResolveWorkspaceRoot();
			if (SoUtf8FileExists(Ws + "\\" + Norm)) return true;
			if (SoUtf8FileExists(SoResolveDocMdRoot() + "\\" + Norm)) return true;
			if (SoUtf8FileExists(SoResolveKrsDir() + "\\" + Norm)) return true;
			char ExeBuf[MAX_PATH] = { 0 };
			if (GetModuleFileNameA(NULL, ExeBuf, MAX_PATH) > 0) {
				std::string ExeDir(ExeBuf);
				size_t Slash = ExeDir.find_last_of("\\/");
				if (Slash != std::string::npos) ExeDir.resize(Slash);
				const char* Bases[] = { "..\\..", "..\\..\\..", ".." };
				for (size_t B = 0; B < 3; ++B) {
					if (SoUtf8FileExists(ExeDir + "\\" + Bases[B] + "\\" + Norm)) return true;
				}
			}
			return false;
		}

		static void SoListCatalogEntries(std::vector<SoCatalogLite>& Out)
		{
			Out.clear();
			if (gSoHostApi != nullptr && gSoHostApi->EnumCatalog != nullptr) {
				gSoHostApi->EnumCatalog([](const QaOverviewCatalogItemC* Item, void* Ctx) {
					if (Item == nullptr || Ctx == nullptr) return;
					SoCatalogLite E;
					E.KBId = Item->KBId ? Item->KBId : "";
					E.Name = Item->Name ? Item->Name : "";
					E.IsSeed = (Item->IsSeed != 0);
					E.IsLocalized = (Item->IsLocalized != 0);
					E.IsMounted = (Item->IsMounted != 0);
					((std::vector<SoCatalogLite>*)Ctx)->push_back(std::move(E));
				}, &Out);
				if (!Out.empty()) return;
			}
			std::string KrsRoot = SoResolveKrsDir();
			WIN32_FIND_DATAA Fd;
			HANDLE H = FindFirstFileA((KrsRoot + "\\*_KRS").c_str(), &Fd);
			if (H != INVALID_HANDLE_VALUE) {
				do {
					if ((Fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) continue;
					SoCatalogLite E;
					E.KBId = Fd.cFileName;
					E.Name = Fd.cFileName;
					E.IsLocalized = true;
					E.IsMounted = true;
					Out.push_back(std::move(E));
				} while (FindNextFileA(H, &Fd));
				FindClose(H);
			}
		}

		static unsigned int SoDecodeBijectiveSI(const unsigned char* B, size_t Len)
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

		static std::string SoEncodeBijectiveSI(unsigned int N)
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

		static uint32_t SoReadU32LE(const char* P)
		{
			uint32_t V = 0;
			memcpy(&V, P, 4);
			return V;
		}

		static void SoAppendU32LE(std::string& Out, uint32_t V)
		{
			char B[4];
			memcpy(B, &V, 4);
			Out.append(B, 4);
		}

		struct SoParsedObj {
			unsigned int SI = 0;
			std::map<unsigned int, std::string> Slots;
		};

		static bool SoParseMergedObjects(const std::string& MergedPath, std::map<unsigned int, SoParsedObj>& OutObjs)
		{
			OutObjs.clear();
			std::ifstream In(MergedPath.c_str(), std::ios::in | std::ios::binary);
			if (!In.is_open()) return false;
			std::string Buf((std::istreambuf_iterator<char>(In)), std::istreambuf_iterator<char>());
			In.close();

			size_t Pos = 0;
			const size_t N = Buf.size();
			while (Pos + 8 <= N) {
				uint32_t SiSz = SoReadU32LE(Buf.data() + Pos);
				Pos += 4;
				if (SiSz == 0 || SiSz > 8 || Pos + SiSz + 8 > N) break;
				unsigned int ObjSI = SoDecodeBijectiveSI((const unsigned char*)(Buf.data() + Pos), SiSz);
				Pos += SiSz;

				uint32_t CntSz = SoReadU32LE(Buf.data() + Pos);
				if (CntSz != 4 || Pos + 8 > N) break;
				uint32_t Pairs = SoReadU32LE(Buf.data() + Pos + 4);
				Pos += 8;

				SoParsedObj Obj;
				Obj.SI = ObjSI;
				bool Ok = true;
				for (uint32_t K = 0; K < Pairs; ++K) {
					if (Pos + 4 > N) { Ok = false; break; }
					uint32_t QSz = SoReadU32LE(Buf.data() + Pos);
					Pos += 4;
					if (Pos + QSz + 4 > N) { Ok = false; break; }
					unsigned int QSI = SoDecodeBijectiveSI((const unsigned char*)(Buf.data() + Pos), QSz);
					Pos += QSz;

					uint32_t MSz = SoReadU32LE(Buf.data() + Pos);
					Pos += 4;
					if (Pos + MSz > N) { Ok = false; break; }
					if (QSI != 0) {
						Obj.Slots[QSI] = std::string(Buf.data() + Pos, MSz);
					}
					Pos += MSz;
				}
				if (!Ok) break;
				OutObjs[ObjSI] = std::move(Obj);
			}
			return !OutObjs.empty();
		}

		struct SoCrossSymTable {
			std::map<unsigned int, std::pair<unsigned int, unsigned int>> SymToTarget;
			std::map<std::pair<unsigned int, unsigned int>, unsigned int> TargetToSym;
			unsigned int Q(unsigned int SelfUid, unsigned int TargetUid, unsigned int TargetQ, unsigned int FallbackQ = 0) const {
				if (TargetQ == 0) return 0;
				if (SelfUid != 0 && SelfUid == TargetUid) return TargetQ;
				auto It = TargetToSym.find(std::make_pair(TargetUid, TargetQ));
				if (It != TargetToSym.end()) return It->second;
				return FallbackQ != 0 ? FallbackQ : TargetQ;
			}
			unsigned int DerefSI(unsigned int RawSI) const {
				auto It = SymToTarget.find(RawSI);
				return (It != SymToTarget.end()) ? It->second.second : RawSI;
			}
		};

		static void SoParseCrossSymTable(const std::map<unsigned int, SoParsedObj>& Objs, SoCrossSymTable& Out)
		{
			Out.SymToTarget.clear();
			Out.TargetToSym.clear();
			auto It4 = Objs.find(4u);
			if (It4 == Objs.end()) return;
			auto ItHook = It4->second.Slots.find(0x8100u);
			if (ItHook == It4->second.Slots.end() || ItHook->second.empty() || ItHook->second.size() > 4) return;
			unsigned int SymObjSI = SoDecodeBijectiveSI((const unsigned char*)ItHook->second.data(), ItHook->second.size());
			auto ItSym = Objs.find(SymObjSI);
			if (ItSym == Objs.end()) return;
			for (auto ItP = ItSym->second.Slots.begin(); ItP != ItSym->second.Slots.end(); ++ItP) {
				unsigned int LocalSym = ItP->first;
				const std::string& M = ItP->second;
				if (LocalSym == 4u || M.size() < 10u) continue;
				uint32_t L1 = SoReadU32LE(M.data());
				if (L1 < 1u || L1 > 4u || 8u + L1 > M.size()) continue;
				uint32_t L2 = SoReadU32LE(M.data() + 4u + L1);
				if (L2 < 1u || L2 > 4u || 8u + L1 + L2 != M.size()) continue;
				unsigned int KU = SoDecodeBijectiveSI((const unsigned char*)(M.data() + 4u), L1);
				unsigned int OU = SoDecodeBijectiveSI((const unsigned char*)(M.data() + 8u + L1), L2);
				Out.SymToTarget[LocalSym] = std::make_pair(KU, OU);
				Out.TargetToSym[std::make_pair(KU, OU)] = LocalSym;
			}
		}

		static std::string SoSlotStr(const SoParsedObj& Obj, unsigned int Q)
		{
			if (Q == 0) return std::string();
			auto It = Obj.Slots.find(Q);
			if (It == Obj.Slots.end()) return std::string();
			std::string S = It->second;
			while (!S.empty() && S.back() == '\0') S.pop_back();
			return S;
		}

		static unsigned int SoSlotSI(const SoParsedObj& Obj, unsigned int Q)
		{
			if (Q == 0) return 0;
			auto It = Obj.Slots.find(Q);
			if (It == Obj.Slots.end() || It->second.empty() || It->second.size() > 4) return 0;
			return SoDecodeBijectiveSI((const unsigned char*)It->second.data(), It->second.size());
		}

		static std::string SoSerializeObjRecord(const SoParsedObj& Obj)
		{
			std::string SiBytes = SoEncodeBijectiveSI(Obj.SI);
			std::string Body;
			SoAppendU32LE(Body, 4u);
			SoAppendU32LE(Body, (uint32_t)Obj.Slots.size());
			for (auto It = Obj.Slots.begin(); It != Obj.Slots.end(); ++It) {
				std::string QB = SoEncodeBijectiveSI(It->first);
				SoAppendU32LE(Body, (uint32_t)QB.size());
				Body.append(QB);
				SoAppendU32LE(Body, (uint32_t)It->second.size());
				Body.append(It->second);
			}
			std::string Out;
			SoAppendU32LE(Out, (uint32_t)SiBytes.size());
			Out.append(SiBytes);
			Out.append(Body);
			return Out;
		}

		static void SoInspectLanFile(const std::string& FullLanPath, bool& OutHasPre, bool& OutCallsBranchFilter)
		{
			OutHasPre = false;
			OutCallsBranchFilter = false;
			std::ifstream In(FullLanPath.c_str(), std::ios::in | std::ios::binary);
			if (!In.is_open()) return;
			std::string Content((std::istreambuf_iterator<char>(In)), std::istreambuf_iterator<char>());
			In.close();
			if (Content.find("FilterApplyAllowLoad") != std::string::npos) {
				OutCallsBranchFilter = true;
			}
			std::istringstream Iss(Content);
			std::string Line;
			int GraphIdx = -1;
			bool InFirstGraph = false;
			while (std::getline(Iss, Line)) {
				size_t A = 0;
				if (Line.size() >= 3 &&
					(unsigned char)Line[0] == 0xEF &&
					(unsigned char)Line[1] == 0xBB &&
					(unsigned char)Line[2] == 0xBF) {
					A = 3;
				}
				while (A < Line.size() && (Line[A] == ' ' || Line[A] == '\t' || Line[A] == '\r')) ++A;
				std::string Tr = Line.substr(A);
				while (!Tr.empty() && (Tr.back() == '\r' || Tr.back() == ' ' || Tr.back() == '\t')) Tr.pop_back();
				if (Tr.empty() || (Tr.size() >= 2 && Tr[0] == '/' && Tr[1] == '/')) continue;
				if (Tr.rfind("const ", 0) == 0) continue;
				if (Tr == "{") {
					++GraphIdx;
					InFirstGraph = (GraphIdx == 0);
					continue;
				}
				if (Tr == "}") {
					if (InFirstGraph) break;
					continue;
				}
				if (InFirstGraph && Tr != "-") {
					OutHasPre = true;
				}
			}
		}

		static void SoScanLanDir(
			const std::string& FullDir,
			const std::string& RelPrefix,
			bool PreferCasing,
			bool IsCaseDir,
			const std::set<std::string>& BranchFilterStems,
			std::map<std::string, CatalogSolutionInfo>& ByLower)
		{
			WIN32_FIND_DATAA Fd;
			HANDLE H = FindFirstFileA((FullDir + "\\*.lan").c_str(), &Fd);
			if (H == INVALID_HANDLE_VALUE) return;
			do {
				if ((Fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) continue;
				std::string FName(Fd.cFileName);
				if (FName.size() <= 4) continue;
				std::string Stem = FName.substr(0, FName.size() - 4);
				std::string Low = SoToLower(Stem);
				std::string FullLan = FullDir + "\\" + FName;
				std::string FullPi = FullDir + "\\" + Stem + ".pi";
				bool HasPi = GetFileAttributesA(FullPi.c_str()) != INVALID_FILE_ATTRIBUTES;

				auto It = ByLower.find(Low);
				const bool IsNew = (It == ByLower.end());
				CatalogSolutionInfo& Info = ByLower[Low];
				Info.LowerStem = Low;
				if (IsNew || PreferCasing) {
					Info.Stem = Stem;
					Info.LanRelPath = RelPrefix + "/" + FName;
					if (HasPi) Info.PiRelPath = RelPrefix + "/" + Stem + ".pi";
				}
				else {
					if (Info.PiRelPath.empty() && HasPi) {
						Info.PiRelPath = RelPrefix + "/" + Stem + ".pi";
					}
				}

				const bool IsDbgRep = (Low.size() > 11 && Low.compare(Low.size() - 11, 11, "_dbgreplace") == 0);
				bool HasPre = false;
				bool CallsBf = false;
				SoInspectLanFile(FullLan, HasPre, CallsBf);
				const bool IsBf = (BranchFilterStems.count(Low) > 0) || CallsBf;

				Info.InBootstrapDict = true;
				if (HasPre) Info.InMatchManager = true;
				if (IsBf) Info.InBranchFilter = true;
				if (IsDbgRep) Info.InDbgRoute = true;

				if (IsDbgRep) Info.InferredRole = "DbgReplace";
				else if (IsBf) Info.InferredRole = "BranchFilter";
				else if (IsCaseDir || (Low.size() > 5 && Low.compare(Low.size() - 5, 5, "_case") == 0)) Info.InferredRole = "Case";
				else if (!HasPre) Info.InferredRole = "Source";
				else Info.InferredRole = "Replace";
			} while (FindNextFileA(H, &Fd));
			FindClose(H);
		}

		static void SoFormatRegistryChannels(CatalogSolutionInfo& Info)
		{
			std::string Ch;
			auto Add = [&](const char* Tag) {
				if (!Ch.empty()) Ch += "|";
				Ch += Tag;
			};
			if (Info.InBootstrapDict) Add("BootstrapSolutionDictMap");
			if (Info.InMatchManager) Add("SolutionMatchInformationManagerDict");
			if (Info.InBranchFilter) Add("BranchFilterRegistry");
			if (Info.InDbgRoute) Add("SandboxDbgStubRouteTable");
			Info.RegistryChannels = Ch;
		}

		static bool SoLoadSchemaVocabularyLocked()
		{
			gSoQuals = SoSchemaQualities();
			std::string SchemaMerged = SoResolveKrsDir() + "\\SolutionOverview_KRS\\merged.txt";
			std::map<unsigned int, SoParsedObj> Objs;
			if (!SoParseMergedObjects(SchemaMerged, Objs)) return false;
			SoCrossSymTable SymTab;
			SoParseCrossSymTable(Objs, SymTab);
			const unsigned int QStable = SymTab.Q(68132u, 65791u, 31u, kSoQStableId);

			for (auto It = Objs.begin(); It != Objs.end(); ++It) {
				std::string Sid = SoSlotStr(It->second, QStable);
				if (Sid.empty() && QStable != kSoQStableId) Sid = SoSlotStr(It->second, kSoQStableId);
				if (Sid.empty()) continue;
				unsigned int SI = It->first;
				if (Sid == "sov:q:registered-in-dict") gSoQuals.RegisteredInDict = SI;
				else if (Sid == "sov:q:owned-by-kb") gSoQuals.OwnedByKB = SI;
				else if (Sid == "sov:q:has-overview") gSoQuals.HasOverview = SI;
				else if (Sid == "sov:q:overview-of-solution") gSoQuals.OverviewOfSolution = SI;
				else if (Sid == "sov:q:documented-by-script") gSoQuals.DocumentedByScript = SI;
				else if (Sid == "sov:q:script-covers-solution") gSoQuals.ScriptCoversSolution = SI;
				else if (Sid == "sov:q:solution-stem") gSoQuals.SolutionStem = SI;
				else if (Sid == "sov:q:solution-role") gSoQuals.SolutionRole = SI;
				else if (Sid == "sov:q:registry-channels") gSoQuals.RegistryChannels = SI;
				else if (Sid == "sov:q:owner-kb-id") gSoQuals.OwnerKBId = SI;
				else if (Sid == "sov:q:pre-signature") gSoQuals.PreSignature = SI;
				else if (Sid == "sov:q:input-elements") gSoQuals.InputElements = SI;
				else if (Sid == "sov:q:output-elements") gSoQuals.OutputElements = SI;
				else if (Sid == "sov:q:task-summary") gSoQuals.TaskSummary = SI;
				else if (Sid == "sov:q:decomposition-flow") gSoQuals.DecompositionFlow = SI;
				else if (Sid == "sov:q:atomic-maps") gSoQuals.AtomicMaps = SI;
				else if (Sid == "sov:q:sub-solutions") gSoQuals.SubSolutions = SI;
				else if (Sid == "sov:q:dbg-replace-stem") gSoQuals.DbgReplaceStem = SI;
				else if (Sid == "sov:q:lan-path") gSoQuals.LanPath = SI;
				else if (Sid == "sov:q:pi-path") gSoQuals.PiPath = SI;
				else if (Sid == "sov:q:manual-path") gSoQuals.ManualPath = SI;
				else if (Sid == "sov:q:manual-title") gSoQuals.ManualTitle = SI;
				else if (Sid == "sov:q:archive-root-si") gSoQuals.ArchiveRootSI = SI;
			}
			gSoQuals.Ready = (gSoQuals.SolutionStem != 0 && gSoQuals.HasOverview != 0 && gSoQuals.DocumentedByScript != 0);
			return gSoQuals.Ready;
		}

		static bool SoIsSolutionOverviewKBId(const std::string& KBId)
		{
			if (KBId == "SolutionOverview_KRS") return true;
			const std::string Suf = "_SolutionOverview_KRS";
			return KBId.size() > Suf.size() &&
				KBId.compare(KBId.size() - Suf.size(), Suf.size(), Suf) == 0;
		}

		static void SoEnsureNetworkIndexedLocked(bool ForceReload)
		{
			if (gSoIndexLoaded && !ForceReload) return;
			gSoByLowerStem.clear();
			gSoIndexedOverviewKBs = 0;
			gSoIndexLoaded = true;

			if (!SoLoadSchemaVocabularyLocked()) return;

			std::vector<SoCatalogLite> Cat;
			SoListCatalogEntries(Cat);
			std::map<std::string, SoCatalogLite> CatById;
			for (size_t I = 0; I < Cat.size(); ++I) {
				CatById[Cat[I].KBId] = Cat[I];
			}

			std::string KrsRoot = SoResolveKrsDir();
			std::set<std::string> SeenOv;
			std::vector<std::string> TargetOverviewKBs;
			auto PushOv = [&](const std::string& Id) {
				if (!Id.empty() && SeenOv.insert(Id).second) TargetOverviewKBs.push_back(Id);
			};
			PushOv("SolutionOverview_KRS");
			for (size_t I = 0; I < Cat.size(); ++I) {
				if (SoIsSolutionOverviewKBId(Cat[I].KBId)) {
					PushOv(Cat[I].KBId);
				}
			}

			for (size_t K = 0; K < TargetOverviewKBs.size(); ++K) {
				const std::string& OvKBId = TargetOverviewKBs[K];
				std::string MergedP = KrsRoot + "\\" + OvKBId + "\\merged.txt";
				std::map<unsigned int, SoParsedObj> Objs;
				if (!SoParseMergedObjects(MergedP, Objs)) continue;
				++gSoIndexedOverviewKBs;
				SoCrossSymTable SymTab;
				SoParseCrossSymTable(Objs, SymTab);
				const unsigned int SelfUid = (OvKBId == "SolutionOverview_KRS") ? 68132u : 0u;
				const unsigned int QDispZh = SymTab.Q(SelfUid, 65791u, 32u, kSoQDisplayZh);
				const unsigned int QDocLocal = SymTab.Q(SelfUid, 65791u, 34u, kSoQDoc);
				const unsigned int QRegInDict = SymTab.Q(SelfUid, 68132u, gSoQuals.RegisteredInDict);
				const unsigned int QOwnedByKB = SymTab.Q(SelfUid, 68132u, gSoQuals.OwnedByKB);
				const unsigned int QHasOverview = SymTab.Q(SelfUid, 68132u, gSoQuals.HasOverview);
				const unsigned int QDocByScript = SymTab.Q(SelfUid, 68132u, gSoQuals.DocumentedByScript);
				const unsigned int QSolStem = SymTab.Q(SelfUid, 68132u, gSoQuals.SolutionStem);
				const unsigned int QSolRole = SymTab.Q(SelfUid, 68132u, gSoQuals.SolutionRole);
				const unsigned int QRegCh = SymTab.Q(SelfUid, 68132u, gSoQuals.RegistryChannels);
				const unsigned int QOwnerKBId = SymTab.Q(SelfUid, 68132u, gSoQuals.OwnerKBId);
				const unsigned int QPreSig = SymTab.Q(SelfUid, 68132u, gSoQuals.PreSignature);
				const unsigned int QInElems = SymTab.Q(SelfUid, 68132u, gSoQuals.InputElements);
				const unsigned int QOutElems = SymTab.Q(SelfUid, 68132u, gSoQuals.OutputElements);
				const unsigned int QTaskSum = SymTab.Q(SelfUid, 68132u, gSoQuals.TaskSummary);
				const unsigned int QDecomp = SymTab.Q(SelfUid, 68132u, gSoQuals.DecompositionFlow);
				const unsigned int QAtomicMaps = SymTab.Q(SelfUid, 68132u, gSoQuals.AtomicMaps);
				const unsigned int QSubSols = SymTab.Q(SelfUid, 68132u, gSoQuals.SubSolutions);
				const unsigned int QDbgRep = SymTab.Q(SelfUid, 68132u, gSoQuals.DbgReplaceStem);
				const unsigned int QLanPath = SymTab.Q(SelfUid, 68132u, gSoQuals.LanPath);
				const unsigned int QPiPath = SymTab.Q(SelfUid, 68132u, gSoQuals.PiPath);
				const unsigned int QManPath = SymTab.Q(SelfUid, 68132u, gSoQuals.ManualPath);
				const unsigned int QManTitle = SymTab.Q(SelfUid, 68132u, gSoQuals.ManualTitle);
				const unsigned int QArchRoot = SymTab.Q(SelfUid, 68132u, gSoQuals.ArchiveRootSI);

				std::string OvName = OvKBId;
				bool OvMounted = false;
				auto ItOv = CatById.find(OvKBId);
				if (ItOv != CatById.end()) {
					if (!ItOv->second.Name.empty()) OvName = ItOv->second.Name;
					OvMounted = ItOv->second.IsMounted;
				}

				for (auto It = Objs.begin(); It != Objs.end(); ++It) {
					const SoParsedObj& SolObj = It->second;
					std::string Stem = SoSlotStr(SolObj, QSolStem);
					unsigned int OvSI = SoSlotSI(SolObj, QHasOverview);
					if (Stem.empty() || OvSI == 0) continue;

					auto ItOvObj = Objs.find(OvSI);
					if (ItOvObj == Objs.end()) continue;
					const SoParsedObj& OvObj = ItOvObj->second;

					unsigned int ScrSI = SoSlotSI(OvObj, QDocByScript);
					if (ScrSI == 0) ScrSI = SoSlotSI(SolObj, QDocByScript);
					const SoParsedObj* ScrObjPtr = nullptr;
					if (ScrSI != 0) {
						auto ItScr = Objs.find(ScrSI);
						if (ItScr != Objs.end()) ScrObjPtr = &ItScr->second;
					}

					SolutionOverviewRecordView Rec;
					Rec.FoundInIntentionality = true;
					Rec.Name = Stem;
					Rec.Title = SoSlotStr(OvObj, QDispZh);
					if (Rec.Title.empty()) Rec.Title = SoSlotStr(SolObj, QDispZh);
					if (Rec.Title.empty()) Rec.Title = Stem;
					Rec.SolutionRole = SoSlotStr(SolObj, QSolRole);
					Rec.OwnerKBId = SoSlotStr(SolObj, QOwnerKBId);
					Rec.OwnerKBName = (Rec.OwnerKBId == "KRS_Base")
						? "\xE7\xB3\xBB\xE7\xBB\x9F\xE5\x86\x85\xE6\xA0\xB8\xE7\x9F\xA5\xE8\xAF\x86\xE5\xBA\x93"
						: Rec.OwnerKBId;
					auto ItOwner = CatById.find(Rec.OwnerKBId);
					if (ItOwner != CatById.end() && !ItOwner->second.Name.empty()) {
						Rec.OwnerKBName = ItOwner->second.Name;
					}
					Rec.OverviewKBId = OvKBId;
					Rec.OverviewKBName = OvName;
					Rec.OverviewKBMounted = OvMounted;
					Rec.SolutionEntitySI = SolObj.SI;
					Rec.OverviewEntitySI = OvSI;
					Rec.ScriptEntitySI = ScrSI;
					Rec.RegistryInstanceSI = SymTab.DerefSI(SoSlotSI(SolObj, QRegInDict));
					Rec.OwnerAnchorSI = SymTab.DerefSI(SoSlotSI(SolObj, QOwnedByKB));
					Rec.ArchiveRootSI = SymTab.DerefSI(SoSlotSI(SolObj, QArchRoot));
					Rec.RegistryChannels = SoSlotStr(SolObj, QRegCh);
					Rec.PreSignature = SoSlotStr(OvObj, QPreSig);
					Rec.InputElements = SoSlotStr(OvObj, QInElems);
					Rec.OutputElements = SoSlotStr(OvObj, QOutElems);
					Rec.TaskSummary = SoSlotStr(OvObj, QTaskSum);
					if (Rec.TaskSummary.empty()) Rec.TaskSummary = SoSlotStr(OvObj, QDocLocal);
					Rec.DecompositionFlow = SoSlotStr(OvObj, QDecomp);
					Rec.AtomicMaps = SoSlotStr(OvObj, QAtomicMaps);
					Rec.SubSolutions = SoSlotStr(OvObj, QSubSols);
					Rec.DbgReplaceStem = SoSlotStr(OvObj, QDbgRep);
					if (ScrObjPtr != nullptr) {
						Rec.LanPath = SoSlotStr(*ScrObjPtr, QLanPath);
						Rec.PiPath = SoSlotStr(*ScrObjPtr, QPiPath);
						Rec.ManualPath = SoSlotStr(*ScrObjPtr, QManPath);
						Rec.ManualTitle = SoSlotStr(*ScrObjPtr, QManTitle);
						if (Rec.ArchiveRootSI == 0) {
							Rec.ArchiveRootSI = SymTab.DerefSI(SoSlotSI(*ScrObjPtr, QArchRoot));
						}
					}
					Rec.LanExistsOnDisk = SoRelPathExists(Rec.LanPath);
					Rec.ManualExistsOnDisk = Rec.ManualPath.empty()
						? true
						: (SoRelPathExists(Rec.ManualPath) || SoRelPathExists("KRS/" + OvKBId + "/\xE6\x84\x8F\xE5\x90\x91\xE6\x80\xA7\xE5\xAF\xB9\xE8\xB1\xA1\xE6\x89\x8B\xE5\x86\x8C.md"));
					gSoByLowerStem[SoToLower(Stem)] = std::move(Rec);
				}
			}
		}

	} // anonymous namespace

	void SolutionOverviewInvalidateCache()
	{
		std::lock_guard<std::recursive_mutex> L(gSoMtx);
		gSoIndexLoaded = false;
	}

	void SolutionOverviewEnumCatalog(const std::string& FilterRole, std::vector<CatalogSolutionInfo>& Out)
	{
		Out.clear();
		std::string KrsRoot = SoResolveKrsDir();
		std::set<std::string> BranchFilterStems;
		{
			WIN32_FIND_DATAA BfFd;
			HANDLE HBf = FindFirstFileA((KrsRoot + "\\*_KRS").c_str(), &BfFd);
			if (HBf != INVALID_HANDLE_VALUE) {
				do {
					if ((BfFd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) continue;
					std::ifstream BfIn((KrsRoot + "\\" + BfFd.cFileName + "\\branch_filters.txt").c_str());
					std::string Line;
					while (std::getline(BfIn, Line)) {
						size_t A = 0;
						while (A < Line.size() && (Line[A] == ' ' || Line[A] == '\t' || Line[A] == '\r')) ++A;
						if (A >= Line.size() || Line[A] == '#') continue;
						std::istringstream Iss(Line.substr(A));
						std::string ProbStem, FilterStem;
						if (Iss >> ProbStem >> FilterStem) {
							if (!FilterStem.empty() && FilterStem != "-") BranchFilterStems.insert(SoToLower(FilterStem));
						}
					}
				} while (FindNextFileA(HBf, &BfFd));
				FindClose(HBf);
			}
		}

		std::map<std::string, CatalogSolutionInfo> ByLower;
		SoScanLanDir(KrsRoot + "\\Data\\KRS_Solution", "KRS/Data/KRS_Solution", false, false, BranchFilterStems, ByLower);
		SoScanLanDir(KrsRoot + "\\Data\\KRS_Solution\\cases", "KRS/Data/KRS_Solution/cases", true, true, BranchFilterStems, ByLower);
		SoScanLanDir(KrsRoot + "\\ImGui_KRS\\examples", "KRS/ImGui_KRS/examples", true, false, BranchFilterStems, ByLower);

		WIN32_FIND_DATAA Kd;
		HANDLE HK = FindFirstFileA((KrsRoot + "\\*_KRS").c_str(), &Kd);
		if (HK != INVALID_HANDLE_VALUE) {
			do {
				if ((Kd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) continue;
				std::string KBDirName(Kd.cFileName);
				std::string SolSub = KrsRoot + "\\" + KBDirName + "\\solutions";
				if (GetFileAttributesA(SolSub.c_str()) != INVALID_FILE_ATTRIBUTES) {
					SoScanLanDir(SolSub, "KRS/" + KBDirName + "/solutions", true, false, BranchFilterStems, ByLower);
				}
			} while (FindNextFileA(HK, &Kd));
			FindClose(HK);
		}

		std::string LowFilter = SoToLower(FilterRole);
		const bool FilterAll = LowFilter.empty() || LowFilter == "all" || LowFilter == "*";

		for (auto It = ByLower.begin(); It != ByLower.end(); ++It) {
			SoFormatRegistryChannels(It->second);
			if (!FilterAll) {
				std::string LowRole = SoToLower(It->second.InferredRole);
				std::string LowCh = SoToLower(It->second.RegistryChannels);
				if (LowRole.find(LowFilter) == std::string::npos && LowCh.find(LowFilter) == std::string::npos) {
					continue;
				}
			}
			Out.push_back(std::move(It->second));
		}
	}

	bool SolutionOverviewQueryImpl(const std::string& SolutionName, SolutionOverviewRecordView& Out)
	{
		Out = SolutionOverviewRecordView();
		std::string Stem = SoNormalizeStem(SolutionName);
		if (Stem.empty()) return false;
		Out.Name = Stem;
		std::string Low = SoToLower(Stem);

		std::vector<CatalogSolutionInfo> CatList;
		SolutionOverviewEnumCatalog("all", CatList);
		const CatalogSolutionInfo* LiveHit = nullptr;
		for (size_t I = 0; I < CatList.size(); ++I) {
			if (CatList[I].LowerStem == Low) {
				LiveHit = &CatList[I];
				break;
			}
		}

		{
			std::lock_guard<std::recursive_mutex> L(gSoMtx);
			SoEnsureNetworkIndexedLocked(false);
			auto It = gSoByLowerStem.find(Low);
			if (It != gSoByLowerStem.end()) {
				Out = It->second;
			}
		}

		if (!Out.OverviewKBId.empty()) {
			std::vector<SoCatalogLite> LiveCat;
			SoListCatalogEntries(LiveCat);
			for (size_t I = 0; I < LiveCat.size(); ++I) {
				if (LiveCat[I].KBId == Out.OverviewKBId) {
					Out.OverviewKBMounted = LiveCat[I].IsMounted;
					break;
				}
			}
		}

		if (LiveHit != nullptr) {
			Out.FoundInCatalog = true;
			if (Out.Name == Stem && !LiveHit->Stem.empty() && !Out.FoundInIntentionality) {
				Out.Name = LiveHit->Stem;
			}
			if (Out.SolutionRole.empty()) Out.SolutionRole = LiveHit->InferredRole;
			if (Out.RegistryChannels.empty()) Out.RegistryChannels = LiveHit->RegistryChannels;
			if (Out.LanPath.empty() || !Out.LanExistsOnDisk) {
				Out.LanPath = LiveHit->LanRelPath;
				Out.LanExistsOnDisk = SoRelPathExists(Out.LanPath);
			}
			if (Out.PiPath.empty()) Out.PiPath = LiveHit->PiRelPath;
		}
		return Out.FoundInIntentionality || Out.FoundInCatalog;
	}

	std::string SolutionOverviewRecordToJson(const SolutionOverviewRecordView& R)
	{
		std::ostringstream Os;
		Os << "{"
			<< "\"ok\":" << ((R.FoundInIntentionality || R.FoundInCatalog) ? "true" : "false") << ","
			<< "\"foundInCatalog\":" << (R.FoundInCatalog ? "true" : "false") << ","
			<< "\"foundInIntentionality\":" << (R.FoundInIntentionality ? "true" : "false") << ","
			<< "\"name\":\"" << SoJsonEscape(R.Name) << "\","
			<< "\"title\":\"" << SoJsonEscape(R.Title) << "\","
			<< "\"solutionRole\":\"" << SoJsonEscape(R.SolutionRole) << "\","
			<< "\"ownerKBId\":\"" << SoJsonEscape(R.OwnerKBId) << "\","
			<< "\"ownerKBName\":\"" << SoJsonEscape(R.OwnerKBName) << "\","
			<< "\"overviewKBId\":\"" << SoJsonEscape(R.OverviewKBId) << "\","
			<< "\"overviewKBName\":\"" << SoJsonEscape(R.OverviewKBName) << "\","
			<< "\"overviewKBMounted\":" << (R.OverviewKBMounted ? "true" : "false") << ","
			<< "\"solutionEntitySI\":" << R.SolutionEntitySI << ","
			<< "\"overviewEntitySI\":" << R.OverviewEntitySI << ","
			<< "\"scriptEntitySI\":" << R.ScriptEntitySI << ","
			<< "\"registryInstanceSI\":" << R.RegistryInstanceSI << ","
			<< "\"ownerAnchorSI\":" << R.OwnerAnchorSI << ","
			<< "\"archiveRootSI\":" << R.ArchiveRootSI << ","
			<< "\"registryChannels\":\"" << SoJsonEscape(R.RegistryChannels) << "\","
			<< "\"preSignature\":\"" << SoJsonEscape(R.PreSignature) << "\","
			<< "\"inputElements\":\"" << SoJsonEscape(R.InputElements) << "\","
			<< "\"outputElements\":\"" << SoJsonEscape(R.OutputElements) << "\","
			<< "\"taskSummary\":\"" << SoJsonEscape(R.TaskSummary) << "\","
			<< "\"decompositionFlow\":\"" << SoJsonEscape(R.DecompositionFlow) << "\","
			<< "\"atomicMaps\":\"" << SoJsonEscape(R.AtomicMaps) << "\","
			<< "\"subSolutions\":\"" << SoJsonEscape(R.SubSolutions) << "\","
			<< "\"dbgReplaceStem\":\"" << SoJsonEscape(R.DbgReplaceStem) << "\","
			<< "\"lanPath\":\"" << SoJsonEscape(R.LanPath) << "\","
			<< "\"piPath\":\"" << SoJsonEscape(R.PiPath) << "\","
			<< "\"manualPath\":\"" << SoJsonEscape(R.ManualPath) << "\","
			<< "\"manualTitle\":\"" << SoJsonEscape(R.ManualTitle) << "\","
			<< "\"lanExistsOnDisk\":" << (R.LanExistsOnDisk ? "true" : "false") << ","
			<< "\"manualExistsOnDisk\":" << (R.ManualExistsOnDisk ? "true" : "false")
			<< "}";
		return Os.str();
	}

	bool SolutionOverviewAuditImpl(const std::string& ScopeFilter, SolutionOverviewAuditSummary& Out)
	{
		Out = SolutionOverviewAuditSummary();
		std::vector<CatalogSolutionInfo> CatList;
		SolutionOverviewEnumCatalog(ScopeFilter, CatList);

		std::lock_guard<std::recursive_mutex> L(gSoMtx);
		SoEnsureNetworkIndexedLocked(true);
		Out.OverviewKBCount = gSoIndexedOverviewKBs;
		Out.TotalCatalogSolutions = (unsigned int)CatList.size();

		for (size_t I = 0; I < CatList.size(); ++I) {
			const CatalogSolutionInfo& C = CatList[I];
			if (C.InBootstrapDict) ++Out.CountBootstrapDict;
			if (C.InMatchManager) ++Out.CountMatchManager;
			if (C.InBranchFilter) ++Out.CountBranchFilter;
			if (C.InDbgRoute) ++Out.CountDbgRoute;

			auto It = gSoByLowerStem.find(C.LowerStem);
			if (It == gSoByLowerStem.end() || !It->second.FoundInIntentionality || It->second.TaskSummary.empty()) {
				++Out.MissingOverviewCount;
				if (Out.MissingSolutions.size() < 50) Out.MissingSolutions.push_back(C.Stem);
				continue;
			}
			++Out.CoveredInIntentionality;
			bool ScriptOk = It->second.LanExistsOnDisk || SoRelPathExists(C.LanRelPath);
			if (ScriptOk) {
				++Out.CoveredScriptOnDisk;
			}
			else {
				++Out.BrokenScriptCount;
				if (Out.BrokenSolutions.size() < 50) Out.BrokenSolutions.push_back(C.Stem + " -> " + It->second.LanPath);
			}
			if (It->second.ManualExistsOnDisk) {
				++Out.CoveredManualOnDisk;
			}
			else {
				++Out.BrokenManualCount;
				if (Out.BrokenSolutions.size() < 50) Out.BrokenSolutions.push_back(C.Stem + " -> " + It->second.ManualPath);
			}
		}

		Out.Ok = (Out.TotalCatalogSolutions > 0 &&
			Out.MissingOverviewCount == 0 &&
			Out.BrokenScriptCount == 0 &&
			Out.BrokenManualCount == 0);
		return Out.Ok;
	}

	bool SolutionCatalogEnumFunction(Element& Domain, Element& Range)
	{
		std::string Filter = SoReadStream(SoArgAt(Domain, SoSlot_0));
		std::vector<CatalogSolutionInfo> Items;
		SolutionOverviewEnumCatalog(Filter, Items);

		std::ostringstream Os;
		Os << "{\"total\":" << Items.size() << ",\"items\":[";
		for (size_t I = 0; I < Items.size(); ++I) {
			if (I > 0) Os << ",";
			Os << "{\"name\":\"" << SoJsonEscape(Items[I].Stem) << "\","
				<< "\"role\":\"" << SoJsonEscape(Items[I].InferredRole) << "\","
				<< "\"lanPath\":\"" << SoJsonEscape(Items[I].LanRelPath) << "\","
				<< "\"piPath\":\"" << SoJsonEscape(Items[I].PiRelPath) << "\","
				<< "\"registries\":\"" << SoJsonEscape(Items[I].RegistryChannels) << "\"}";
		}
		Os << "]}";

		ZeroElementFunction(EmptyElement, Range);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 3u;
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		SoMakeUInt(Items.empty() ? 0u : 1u, GetEleOrder(Range, SoSlot_0));
		SoMakeUInt((unsigned int)Items.size(), GetEleOrder(Range, SoSlot_1));
		SoMakeStream(Os.str(), GetEleOrder(Range, SoSlot_2));
		return true;
	}

	bool SolutionOverviewQueryFunction(Element& Domain, Element& Range)
	{
		std::string SolName = SoReadStream(SoArgAt(Domain, SoSlot_0));
		SolutionOverviewRecordView Rec;
		bool Hit = SolutionOverviewQueryImpl(SolName, Rec);

		ZeroElementFunction(EmptyElement, Range);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 5u;
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		SoMakeUInt((Hit && Rec.FoundInIntentionality) ? 1u : 0u, GetEleOrder(Range, SoSlot_0));
		SoMakeUInt(Rec.SolutionEntitySI, GetEleOrder(Range, SoSlot_1));
		SoMakeUInt(Rec.OverviewEntitySI, GetEleOrder(Range, SoSlot_2));
		SoMakeUInt(Rec.ScriptEntitySI, GetEleOrder(Range, SoSlot_3));
		SoMakeStream(SolutionOverviewRecordToJson(Rec), GetEleOrder(Range, SoSlot_4));
		return true;
	}

	bool SolutionOverviewSyncFunction(Element& Domain, Element& Range)
	{
		std::string OvKBId = SoReadStream(SoArgAt(Domain, SoSlot_0));
		std::string SolStem = SoNormalizeStem(SoReadStream(SoArgAt(Domain, SoSlot_1)));
		std::string SolRole = SoReadStream(SoArgAt(Domain, SoSlot_2));
		std::string PreSig = SoReadStream(SoArgAt(Domain, SoSlot_3));
		std::string InElems = SoReadStream(SoArgAt(Domain, SoSlot_4));
		std::string OutElems = SoReadStream(SoArgAt(Domain, SoSlot_5));
		std::string Summary = SoReadStream(SoArgAt(Domain, SoSlot_6));
		std::string Decomp = SoReadStream(SoArgAt(Domain, SoSlot_7));

		unsigned int OutSolSI = 0, OutOvSI = 0, OutScrSI = 0;
		bool Ok = false;

		if (!OvKBId.empty() && !SolStem.empty()) {
			std::string LowTarget = SoToLower(SolStem);
			std::lock_guard<std::recursive_mutex> L(gSoMtx);
			if (SoLoadSchemaVocabularyLocked()) {
				std::string MergedP = SoResolveKrsDir() + "\\" + OvKBId + "\\merged.txt";
				std::map<unsigned int, SoParsedObj> Objs;
				if (SoParseMergedObjects(MergedP, Objs)) {
					SoCrossSymTable SymTab;
					SoParseCrossSymTable(Objs, SymTab);
					const unsigned int SelfUid = (OvKBId == "SolutionOverview_KRS") ? 68132u : 0u;
					const unsigned int QSolStem = SymTab.Q(SelfUid, 68132u, gSoQuals.SolutionStem);
					const unsigned int QHasOverview = SymTab.Q(SelfUid, 68132u, gSoQuals.HasOverview);
					const unsigned int QDocByScript = SymTab.Q(SelfUid, 68132u, gSoQuals.DocumentedByScript);
					const unsigned int QSolRole = SymTab.Q(SelfUid, 68132u, gSoQuals.SolutionRole);
					const unsigned int QPreSig = SymTab.Q(SelfUid, 68132u, gSoQuals.PreSignature);
					const unsigned int QInElems = SymTab.Q(SelfUid, 68132u, gSoQuals.InputElements);
					const unsigned int QOutElems = SymTab.Q(SelfUid, 68132u, gSoQuals.OutputElements);
					const unsigned int QTaskSum = SymTab.Q(SelfUid, 68132u, gSoQuals.TaskSummary);
					const unsigned int QDecomp = SymTab.Q(SelfUid, 68132u, gSoQuals.DecompositionFlow);
					for (auto It = Objs.begin(); It != Objs.end(); ++It) {
						std::string CurStem = SoSlotStr(It->second, QSolStem);
						if (!CurStem.empty() && SoToLower(CurStem) == LowTarget) {
							OutSolSI = It->first;
							OutOvSI = SoSlotSI(It->second, QHasOverview);
							if (OutOvSI != 0 && Objs.count(OutOvSI)) {
								OutScrSI = SoSlotSI(Objs[OutOvSI], QDocByScript);
							}
							break;
						}
					}
					if (OutSolSI != 0 && OutOvSI != 0 && Objs.count(OutOvSI)) {
						SoParsedObj& SolObj = Objs[OutSolSI];
						SoParsedObj& OvObj = Objs[OutOvSI];
						if (!SolRole.empty() && QSolRole != 0)
							SolObj.Slots[QSolRole] = SolRole + std::string(1, '\0');
						if (!PreSig.empty() && QPreSig != 0)
							OvObj.Slots[QPreSig] = PreSig + std::string(1, '\0');
						if (!InElems.empty() && QInElems != 0)
							OvObj.Slots[QInElems] = InElems + std::string(1, '\0');
						if (!OutElems.empty() && QOutElems != 0)
							OvObj.Slots[QOutElems] = OutElems + std::string(1, '\0');
						if (!Summary.empty() && QTaskSum != 0)
							OvObj.Slots[QTaskSum] = Summary + std::string(1, '\0');
						if (!Decomp.empty() && QDecomp != 0)
							OvObj.Slots[QDecomp] = Decomp + std::string(1, '\0');

						std::string RawOut;
						for (auto It = Objs.begin(); It != Objs.end(); ++It) {
							RawOut.append(SoSerializeObjRecord(It->second));
						}
						std::string TmpP = MergedP + ".tmp";
						std::ofstream OutF(TmpP.c_str(), std::ios::out | std::ios::binary | std::ios::trunc);
						if (OutF.is_open()) {
							OutF.write(RawOut.data(), (std::streamsize)RawOut.size());
							OutF.flush();
							bool Good = OutF.good();
							OutF.close();
							if (Good && MoveFileExA(TmpP.c_str(), MergedP.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != FALSE) {
								gSoIndexLoaded = false;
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
		SoMakeUInt(Ok ? 1u : 0u, GetEleOrder(Range, SoSlot_0));
		SoMakeUInt(OutSolSI, GetEleOrder(Range, SoSlot_1));
		SoMakeUInt(OutOvSI, GetEleOrder(Range, SoSlot_2));
		SoMakeUInt(OutScrSI, GetEleOrder(Range, SoSlot_3));
		return true;
	}

	bool SolutionOverviewAuditFunction(Element& Domain, Element& Range)
	{
		std::string Scope = SoReadStream(SoArgAt(Domain, SoSlot_0));
		SolutionOverviewAuditSummary Sum;
		SolutionOverviewAuditImpl(Scope, Sum);

		std::ostringstream Os;
		Os << "{"
			<< "\"ok\":" << (Sum.Ok ? "true" : "false") << ","
			<< "\"totalCatalogSolutions\":" << Sum.TotalCatalogSolutions << ","
			<< "\"coveredInIntentionality\":" << Sum.CoveredInIntentionality << ","
			<< "\"coveredScriptOnDisk\":" << Sum.CoveredScriptOnDisk << ","
			<< "\"coveredManualOnDisk\":" << Sum.CoveredManualOnDisk << ","
			<< "\"missingOverviewCount\":" << Sum.MissingOverviewCount << ","
			<< "\"brokenScriptCount\":" << Sum.BrokenScriptCount << ","
			<< "\"brokenManualCount\":" << Sum.BrokenManualCount << ","
			<< "\"overviewKBCount\":" << Sum.OverviewKBCount << ","
			<< "\"byRegistry\":{"
			<< "\"BootstrapSolutionDictMap\":" << Sum.CountBootstrapDict << ","
			<< "\"SolutionMatchInformationManagerDict\":" << Sum.CountMatchManager << ","
			<< "\"BranchFilterRegistry\":" << Sum.CountBranchFilter << ","
			<< "\"SandboxDbgStubRouteTable\":" << Sum.CountDbgRoute
			<< "},"
			<< "\"missingSample\":[";
		for (size_t I = 0; I < Sum.MissingSolutions.size(); ++I) {
			if (I > 0) Os << ",";
			Os << "\"" << SoJsonEscape(Sum.MissingSolutions[I]) << "\"";
		}
		Os << "],\"brokenSample\":[";
		for (size_t I = 0; I < Sum.BrokenSolutions.size(); ++I) {
			if (I > 0) Os << ",";
			Os << "\"" << SoJsonEscape(Sum.BrokenSolutions[I]) << "\"";
		}
		Os << "]}";

		ZeroElementFunction(EmptyElement, Range);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 4u;
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		SoMakeUInt(Sum.Ok ? 1u : 0u, GetEleOrder(Range, SoSlot_0));
		SoMakeUInt(Sum.TotalCatalogSolutions, GetEleOrder(Range, SoSlot_1));
		SoMakeUInt(Sum.CoveredInIntentionality, GetEleOrder(Range, SoSlot_2));
		SoMakeStream(Os.str(), GetEleOrder(Range, SoSlot_3));
		return true;
	}

}

extern "C" {
	__declspec(dllexport) Q_A::Map SolutionCatalogEnum(&Q_A::UniversalSet, &Q_A::ElementOrderSet, Q_A::SolutionCatalogEnumFunction);
	__declspec(dllexport) Q_A::Map SolutionOverviewQuery(&Q_A::UniversalSet, &Q_A::ElementOrderSet, Q_A::SolutionOverviewQueryFunction);
	__declspec(dllexport) Q_A::Map SolutionOverviewSync(&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::SolutionOverviewSyncFunction);
	__declspec(dllexport) Q_A::Map SolutionOverviewAudit(&Q_A::UniversalSet, &Q_A::ElementOrderSet, Q_A::SolutionOverviewAuditFunction);

	__declspec(dllexport) void QaSolutionOverviewAttachHost(const QaOverviewHostApi* Api)
	{
		std::lock_guard<std::recursive_mutex> L(Q_A::gSoMtx);
		Q_A::gSoHostApi = Api;
	}

	__declspec(dllexport) void QaSolutionOverviewInvalidateCache(void)
	{
		Q_A::SolutionOverviewInvalidateCache();
	}

	__declspec(dllexport) void QaSolutionOverviewEnumCatalogC(const char* RoleFilter, QaCatalogSolutionCb Cb, void* UserCtx)
	{
		if (Cb == nullptr) return;
		std::vector<Q_A::CatalogSolutionInfo> Items;
		Q_A::SolutionOverviewEnumCatalog(RoleFilter ? RoleFilter : "", Items);
		for (size_t I = 0; I < Items.size(); ++I) {
			const Q_A::CatalogSolutionInfo& M = Items[I];
			QaCatalogSolutionC C = {};
			C.Stem = M.Stem.c_str();
			C.InferredRole = M.InferredRole.c_str();
			C.LanRelPath = M.LanRelPath.c_str();
			C.PiRelPath = M.PiRelPath.c_str();
			C.RegistryChannels = M.RegistryChannels.c_str();
			Cb(&C, UserCtx);
		}
	}

	__declspec(dllexport) int QaSolutionOverviewQueryC(const char* SolName, QaSolutionOverviewRecordCb Cb, void* UserCtx)
	{
		Q_A::SolutionOverviewRecordView R;
		bool Hit = Q_A::SolutionOverviewQueryImpl(SolName ? SolName : "", R);
		if (Cb != nullptr) {
			QaSolutionOverviewRecordC C = {};
			C.FoundInCatalog = R.FoundInCatalog ? 1 : 0;
			C.FoundInIntentionality = R.FoundInIntentionality ? 1 : 0;
			C.Name = R.Name.c_str();
			C.Title = R.Title.c_str();
			C.SolutionRole = R.SolutionRole.c_str();
			C.OwnerKBId = R.OwnerKBId.c_str();
			C.OwnerKBName = R.OwnerKBName.c_str();
			C.OverviewKBId = R.OverviewKBId.c_str();
			C.OverviewKBName = R.OverviewKBName.c_str();
			C.OverviewKBMounted = R.OverviewKBMounted ? 1 : 0;
			C.SolutionEntitySI = R.SolutionEntitySI;
			C.OverviewEntitySI = R.OverviewEntitySI;
			C.ScriptEntitySI = R.ScriptEntitySI;
			C.RegistryInstanceSI = R.RegistryInstanceSI;
			C.OwnerAnchorSI = R.OwnerAnchorSI;
			C.ArchiveRootSI = R.ArchiveRootSI;
			C.RegistryChannels = R.RegistryChannels.c_str();
			C.PreSignature = R.PreSignature.c_str();
			C.InputElements = R.InputElements.c_str();
			C.OutputElements = R.OutputElements.c_str();
			C.TaskSummary = R.TaskSummary.c_str();
			C.DecompositionFlow = R.DecompositionFlow.c_str();
			C.AtomicMaps = R.AtomicMaps.c_str();
			C.SubSolutions = R.SubSolutions.c_str();
			C.DbgReplaceStem = R.DbgReplaceStem.c_str();
			C.LanPath = R.LanPath.c_str();
			C.PiPath = R.PiPath.c_str();
			C.ManualPath = R.ManualPath.c_str();
			C.ManualTitle = R.ManualTitle.c_str();
			C.LanExistsOnDisk = R.LanExistsOnDisk ? 1 : 0;
			C.ManualExistsOnDisk = R.ManualExistsOnDisk ? 1 : 0;
			Cb(&C, UserCtx);
		}
		return Hit ? 1 : 0;
	}

	__declspec(dllexport) int QaSolutionOverviewAuditC(const char* Scope, QaSolutionOverviewAuditCb Cb, void* UserCtx)
	{
		Q_A::SolutionOverviewAuditSummary S;
		bool Ok = Q_A::SolutionOverviewAuditImpl(Scope ? Scope : "", S);
		if (Cb != nullptr) {
			std::vector<const char*> MissPtrs(S.MissingSolutions.size());
			for (size_t I = 0; I < S.MissingSolutions.size(); ++I) MissPtrs[I] = S.MissingSolutions[I].c_str();
			std::vector<const char*> BrkPtrs(S.BrokenSolutions.size());
			for (size_t I = 0; I < S.BrokenSolutions.size(); ++I) BrkPtrs[I] = S.BrokenSolutions[I].c_str();

			struct QaSolutionOverviewAuditC C = {};
			C.Ok = S.Ok ? 1 : 0;
			C.TotalCatalogSolutions = S.TotalCatalogSolutions;
			C.CoveredInIntentionality = S.CoveredInIntentionality;
			C.CoveredScriptOnDisk = S.CoveredScriptOnDisk;
			C.CoveredManualOnDisk = S.CoveredManualOnDisk;
			C.MissingOverviewCount = S.MissingOverviewCount;
			C.BrokenScriptCount = S.BrokenScriptCount;
			C.BrokenManualCount = S.BrokenManualCount;
			C.OverviewKBCount = S.OverviewKBCount;
			C.CountBootstrapDict = S.CountBootstrapDict;
			C.CountMatchManager = S.CountMatchManager;
			C.CountBranchFilter = S.CountBranchFilter;
			C.CountDbgRoute = S.CountDbgRoute;
			C.MissingSampleCount = (unsigned int)MissPtrs.size();
			C.MissingSample = MissPtrs.empty() ? nullptr : MissPtrs.data();
			C.BrokenSampleCount = (unsigned int)BrkPtrs.size();
			C.BrokenSample = BrkPtrs.empty() ? nullptr : BrkPtrs.data();
			Cb(&C, UserCtx);
		}
		return Ok ? 1 : 0;
	}
}
