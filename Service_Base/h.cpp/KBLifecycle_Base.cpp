#include"KBLifecycle_Base.h"
#include"Service.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Intentionality/h.cpp/All_Intentionality.h"
#include"Math/h.cpp/All_Math.h"
#include"I_O/h.cpp/All_I_O.h"
#include"ESM_Manage/h.cpp/All_ESM_Manage.h"
#include"KRS_Lib/h.cpp/All_KRS_Lib.h"
#include"KRS_Base/h.cpp/All_KRS_Base.h"
#include"Polling_Base/h.cpp/All_Polling_Base.h"
#include"Fast_CMD/h.cpp/Initialize_CMD.h"
#include"Fast_CMD/h.cpp/Dictionaries_CMD.h"
#include"Bootstrap_Base/h.cpp/SolutionBootstrap.h"
#include"Bootstrap_Base/h.cpp/BootstrapIntentionalitySuperIndex.h"

#include<Windows.h>
#include<algorithm>
#include<cstdio>
#include<cstdlib>
#include<cstring>
#include<deque>
#include<fstream>
#include<iostream>
#include<map>
#include<mutex>
#include<set>
#include<sstream>
#include<string>
#include<vector>

extern "C" int MemProbeLiveQuery(void* P);

namespace Q_A {

	namespace {

		enum KBLcSlot : unsigned int {
			LcSlot_0 = 0,
			LcSlot_1 = 1,
			LcSlot_2 = 2,
			LcSlot_3 = 3,
			LcSlot_4 = 4,
			LcSlot_5 = 5,
			LcSlot_6 = 6,
			LcSlot_7 = 7,
			LcSlot_8 = 8,
		};

		static Element* gLcEnvPtr = nullptr;
		static Element* gLcSvcEnginePtr = nullptr;
		static void (*gLcClearSandboxMissFn)() = nullptr;
		static std::recursive_mutex gLcCatalogMtx;
		static bool gLcCatalogLoaded = false;
		static std::vector<KBCatalogEntryView> gLcCatalogEntries;
		static std::set<std::string> gLcLockedKBs;

		struct KBTopoPlanState {
			std::string RootKBId;
			std::vector<std::string> OrderedKBIds;
			bool HasCycle = false;
		};
		static std::map<unsigned int, KBTopoPlanState> gLcTopoPlans;
		static unsigned int gLcNextPlanId = 1;
		static std::map<std::string, std::vector<std::string>> gLcLastCascadeDependents;
		static std::map<std::string, std::vector<std::string>> gLcPendingHotRestoreDependents;

		struct KBLifecycleQueueItem {
			std::string ReqKind;
			std::string TargetKBId;
		};
		static std::deque<KBLifecycleQueueItem> gLcReqQueue;

		struct KBSyncRouteCfg {
			std::string PrimaryChannel = "git";
			std::string FallbackChannel = "server";
			std::string GitRepoUrl = "https://github.com/AnYuanHost/Q_A_KRS.git";
			std::string GitBranch = "main";
			std::string GitRosterPath = "kb_catalog.remote.json";
			std::string GitPackagesPrefix = "packages";
			bool GitEnabled = true;
			std::string ServerEndpoint = "..\\..\\KRS\\Data\\KB_RemoteServerShare";
			std::string ServerProtocol = "exchange";
			std::string ServerRosterPath = "kb_catalog.remote.json";
			std::string ServerPackagesPrefix = "packages";
			bool ServerEnabled = true;
		};

		// ---- Self-contained FIPS 180-4 SHA-256 ----
		struct Sha256Ctx {
			unsigned int State[8];
			unsigned long long BitLen;
			unsigned char Data[64];
			unsigned int DataLen;
		};

		static inline unsigned int ShaRotR(unsigned int X, unsigned int N) {
			return (X >> N) | (X << (32u - N));
		}

		static void Sha256Transform(Sha256Ctx& C, const unsigned char Data[64])
		{
			static const unsigned int K[64] = {
				0x428a2f98u,0x71374491u,0xb5c0fbcfu,0xe9b5dba5u,0x3956c25bu,0x59f111f1u,0x923f82a4u,0xab1c5ed5u,
				0xd807aa98u,0x12835b01u,0x243185beu,0x550c7dc3u,0x72be5d74u,0x80deb1feu,0x9bdc06a7u,0xc19bf174u,
				0xe49b69c1u,0xefbe4786u,0x0fc19dc6u,0x240ca1ccu,0x2de92c6fu,0x4a7484aau,0x5cb0a9dcu,0x76f988dau,
				0x983e5152u,0xa831c66du,0xb00327c8u,0xbf597fc7u,0xc6e00bf3u,0xd5a79147u,0x06ca6351u,0x14292967u,
				0x27b70a85u,0x2e1b2138u,0x4d2c6dfcu,0x53380d13u,0x650a7354u,0x766a0abbu,0x81c2c92eu,0x92722c85u,
				0xa2bfe8a1u,0xa81a664bu,0xc24b8b70u,0xc76c51a3u,0xd192e819u,0xd6990624u,0xf40e3585u,0x106aa070u,
				0x19a4c116u,0x1e376c08u,0x2748774cu,0x34b0bcb5u,0x391c0cb3u,0x4ed8aa4au,0x5b9cca4fu,0x682e6ff3u,
				0x748f82eeu,0x78a5636fu,0x84c87814u,0x8cc70208u,0x90befffau,0xa4506cebu,0xbef9a3f7u,0xc67178f2u
			};
			unsigned int M[64];
			for (unsigned int I = 0, J = 0; I < 16; ++I, J += 4) {
				M[I] = ((unsigned int)Data[J] << 24) | ((unsigned int)Data[J + 1] << 16) |
					((unsigned int)Data[J + 2] << 8) | ((unsigned int)Data[J + 3]);
			}
			for (unsigned int I = 16; I < 64; ++I) {
				unsigned int S0 = ShaRotR(M[I - 15], 7) ^ ShaRotR(M[I - 15], 18) ^ (M[I - 15] >> 3);
				unsigned int S1 = ShaRotR(M[I - 2], 17) ^ ShaRotR(M[I - 2], 19) ^ (M[I - 2] >> 10);
				M[I] = M[I - 16] + S0 + M[I - 7] + S1;
			}
			unsigned int A = C.State[0], B = C.State[1], Cc = C.State[2], D = C.State[3];
			unsigned int E = C.State[4], F = C.State[5], G = C.State[6], H = C.State[7];
			for (unsigned int I = 0; I < 64; ++I) {
				unsigned int S1 = ShaRotR(E, 6) ^ ShaRotR(E, 11) ^ ShaRotR(E, 25);
				unsigned int Ch = (E & F) ^ ((~E) & G);
				unsigned int T1 = H + S1 + Ch + K[I] + M[I];
				unsigned int S0 = ShaRotR(A, 2) ^ ShaRotR(A, 13) ^ ShaRotR(A, 22);
				unsigned int Maj = (A & B) ^ (A & Cc) ^ (B & Cc);
				unsigned int T2 = S0 + Maj;
				H = G; G = F; F = E; E = D + T1;
				D = Cc; Cc = B; B = A; A = T1 + T2;
			}
			C.State[0] += A; C.State[1] += B; C.State[2] += Cc; C.State[3] += D;
			C.State[4] += E; C.State[5] += F; C.State[6] += G; C.State[7] += H;
		}

		static void Sha256Init(Sha256Ctx& C)
		{
			C.DataLen = 0;
			C.BitLen = 0;
			C.State[0] = 0x6a09e667u; C.State[1] = 0xbb67ae85u;
			C.State[2] = 0x3c6ef372u; C.State[3] = 0xa54ff53au;
			C.State[4] = 0x510e527fu; C.State[5] = 0x9b05688cu;
			C.State[6] = 0x1f83d9abu; C.State[7] = 0x5be0cd19u;
		}

		static void Sha256Update(Sha256Ctx& C, const void* Raw, size_t Len)
		{
			const unsigned char* P = (const unsigned char*)Raw;
			for (size_t I = 0; I < Len; ++I) {
				C.Data[C.DataLen++] = P[I];
				if (C.DataLen == 64) {
					Sha256Transform(C, C.Data);
					C.BitLen += 512;
					C.DataLen = 0;
				}
			}
		}

		static std::string Sha256FinalHex(Sha256Ctx& C)
		{
			unsigned int I = C.DataLen;
			if (C.DataLen < 56) {
				C.Data[I++] = 0x80;
				while (I < 56) C.Data[I++] = 0x00;
			}
			else {
				C.Data[I++] = 0x80;
				while (I < 64) C.Data[I++] = 0x00;
				Sha256Transform(C, C.Data);
				memset(C.Data, 0, 56);
			}
			C.BitLen += (unsigned long long)C.DataLen * 8ull;
			for (int B = 0; B < 8; ++B) {
				C.Data[63 - B] = (unsigned char)((C.BitLen >> (B * 8)) & 0xFFu);
			}
			Sha256Transform(C, C.Data);
			char Hex[65];
			for (int W = 0; W < 8; ++W) {
				snprintf(Hex + W * 8, 9, "%08x", C.State[W]);
			}
			Hex[64] = '\0';
			return std::string(Hex);
		}

		static std::wstring LcStrToWide(const std::string& S, UINT CodePage = CP_ACP)
		{
			if (S.empty()) return std::wstring();
			int N = MultiByteToWideChar(CodePage, 0, S.data(), (int)S.size(), nullptr, 0);
			if (N <= 0) return std::wstring();
			std::wstring Out((size_t)N, L'\0');
			MultiByteToWideChar(CodePage, 0, S.data(), (int)S.size(), &Out[0], N);
			return Out;
		}

		static std::string LcWideToUtf8(const std::wstring& W)
		{
			if (W.empty()) return std::string();
			int N = WideCharToMultiByte(CP_UTF8, 0, W.data(), (int)W.size(), nullptr, 0, nullptr, nullptr);
			if (N <= 0) return std::string();
			std::string Out((size_t)N, '\0');
			WideCharToMultiByte(CP_UTF8, 0, W.data(), (int)W.size(), &Out[0], N, nullptr, nullptr);
			return Out;
		}

		static std::string Sha256FileHexW(const std::wstring& FilePath)
		{
			std::ifstream In(FilePath.c_str(), std::ios::in | std::ios::binary);
			if (!In.is_open()) return std::string();
			Sha256Ctx C;
			Sha256Init(C);
			char Buf[8192];
			while (In.good()) {
				In.read(Buf, sizeof(Buf));
				std::streamsize N = In.gcount();
				if (N > 0) Sha256Update(C, Buf, (size_t)N);
			}
			return Sha256FinalHex(C);
		}

		static std::string Sha256FileHex(const std::string& FilePath)
		{
			std::ifstream In(FilePath.c_str(), std::ios::in | std::ios::binary);
			if (!In.is_open()) return std::string();
			Sha256Ctx C;
			Sha256Init(C);
			char Buf[8192];
			while (In.good()) {
				In.read(Buf, sizeof(Buf));
				std::streamsize N = In.gcount();
				if (N > 0) Sha256Update(C, Buf, (size_t)N);
			}
			return Sha256FinalHex(C);
		}

		// ---- Element & Path helpers ----
		static std::string LcReadStream(Element& E)
		{
			if (E.KeySpace == nullptr || E.Size == 0) return std::string();
			std::string S(E.KeySpace, E.Size);
			while (!S.empty() && (S.back() == '\0' || S.back() == '\r' || S.back() == '\n')) {
				S.pop_back();
			}
			return S;
		}

		static unsigned int LcReadUInt(Element& E, unsigned int DefVal = 0)
		{
			if (E.KeySpace == nullptr || E.Size == 0) return DefVal;
			if (E.Size == sizeof(unsigned int)) {
				const unsigned char* B = (const unsigned char*)E.KeySpace;
				bool Ascii3 = (B[0] >= '0' && B[0] <= '9') &&
					(B[1] == 0 || (B[1] >= '0' && B[1] <= '9')) && B[3] == 0;
				if (!Ascii3) return GetUIntElement(E);
			}
			std::string S = LcReadStream(E);
			if (S.empty()) return DefVal;
			return (unsigned int)strtoul(S.c_str(), nullptr, 0);
		}

		static void LcMakeStream(const std::string& S, Element& Out)
		{
			ZeroElementFunction(EmptyElement, Out);
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = (unsigned int)S.size() + 1;
			ResizeElementFunction(U, Out);
			if (!S.empty()) {
				memcpy_s(Out.KeySpace, Out.Size, S.data(), S.size());
			}
			Out.KeySpace[S.size()] = '\0';
			ReleaseElementFunction(EmptyElement, U);
		}

		static void LcMakeUInt(unsigned int V, Element& Out)
		{
			ZeroElementFunction(EmptyElement, Out);
			NewUIntElementFunction(EmptyElement, Out);
			GetUIntElement(Out) = V;
		}

		static bool LcIsTrueElementOrder(Element& E)
		{
			if (E.KeySpace == nullptr || E.Size == 0 || (E.Size % sizeof(Element)) != 0) {
				return false;
			}
			unsigned int N = (unsigned int)GetEleOrderSize(E);
			for (unsigned int I = 0; I < N; ++I) {
				Element& Child = GetEleOrder(E, I);
				if (Child.KeySpace == nullptr) {
					if (Child.Size != 0) return false;
				}
				else {
					if (!MemProbeLiveQuery(Child.KeySpace)) return false;
				}
			}
			return true;
		}

		static Element& LcArgAt(Element& Domain, KBLcSlot Idx)
		{
			if (LcIsTrueElementOrder(Domain) &&
				GetEleOrderSize(Domain) > (unsigned int)Idx) {
				return GetEleOrder(Domain, (unsigned int)Idx);
			}
			return (Idx == LcSlot_0) ? Domain : EmptyElement;
		}

		static std::string LcResolveDataRoot()
		{
			DWORD Attr = GetFileAttributesA("..\\..\\KRS");
			if (Attr != INVALID_FILE_ATTRIBUTES && (Attr & FILE_ATTRIBUTE_DIRECTORY) != 0) {
				return "..\\..\\KRS";
			}
			return "KRS";
		}

		static std::string LcCatalogFilePath()
		{
			return LcResolveDataRoot() + "\\Data\\KB_Registry\\kb_catalog.json";
		}

		static std::string LcRouteFilePath()
		{
			return LcResolveDataRoot() + "\\Data\\KB_Registry\\kb_sync_route.json";
		}

		static std::string LcStagingRoot()
		{
			return LcResolveDataRoot() + "\\Data\\KB_Staging";
		}

		static std::string LcGitTempWorkRoot()
		{
			char Buf[MAX_PATH + 8] = { 0 };
			DWORD N = GetTempPathA(MAX_PATH, Buf);
			std::string Base = (N > 0 && N < MAX_PATH) ? std::string(Buf, N) : (LcStagingRoot() + "\\");
			while (!Base.empty() && (Base.back() == '\\' || Base.back() == '/')) Base.pop_back();
			Base += "\\qa_kb_git_work_" + std::to_string((unsigned int)GetCurrentProcessId());
			return Base;
		}

		static void LcEnsureDirectoryRecursive(const std::string& DirPath)
		{
			if (DirPath.empty()) return;
			std::string Norm = DirPath;
			for (size_t I = 0; I < Norm.size(); ++I) {
				if (Norm[I] == '/') Norm[I] = '\\';
			}
			size_t Pos = 0;
			while (Pos < Norm.size()) {
				size_t Next = Norm.find('\\', Pos);
				std::string Sub = (Next == std::string::npos) ? Norm : Norm.substr(0, Next);
				if (!Sub.empty() && Sub != "." && Sub != ".." && Sub.back() != ':') {
					CreateDirectoryA(Sub.c_str(), nullptr);
				}
				if (Next == std::string::npos) break;
				Pos = Next + 1;
			}
		}

		static void LcRemoveDirectoryRecursive(const std::string& DirPath)
		{
			DWORD Attr = GetFileAttributesA(DirPath.c_str());
			if (Attr == INVALID_FILE_ATTRIBUTES) return;
			if ((Attr & FILE_ATTRIBUTE_DIRECTORY) == 0) {
				SetFileAttributesA(DirPath.c_str(), FILE_ATTRIBUTE_NORMAL);
				DeleteFileA(DirPath.c_str());
				return;
			}
			std::string Pat = DirPath + "\\*";
			WIN32_FIND_DATAA FD;
			HANDLE H = FindFirstFileA(Pat.c_str(), &FD);
			if (H != INVALID_HANDLE_VALUE) {
				do {
					std::string Name(FD.cFileName);
					if (Name == "." || Name == "..") continue;
					std::string Child = DirPath + "\\" + Name;
					if ((FD.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
						LcRemoveDirectoryRecursive(Child);
					}
					else {
						SetFileAttributesA(Child.c_str(), FILE_ATTRIBUTE_NORMAL);
						DeleteFileA(Child.c_str());
					}
				} while (FindNextFileA(H, &FD));
				FindClose(H);
			}
			SetFileAttributesA(DirPath.c_str(), FILE_ATTRIBUTE_NORMAL);
			RemoveDirectoryA(DirPath.c_str());
		}

		static bool LcCopyDirectoryRecursive(const std::string& SrcDir, const std::string& DstDir)
		{
			DWORD Attr = GetFileAttributesA(SrcDir.c_str());
			if (Attr == INVALID_FILE_ATTRIBUTES || (Attr & FILE_ATTRIBUTE_DIRECTORY) == 0) return false;
			LcEnsureDirectoryRecursive(DstDir);
			std::string Pat = SrcDir + "\\*";
			WIN32_FIND_DATAA FD;
			HANDLE H = FindFirstFileA(Pat.c_str(), &FD);
			if (H == INVALID_HANDLE_VALUE) return false;
			bool Ok = true;
			do {
				std::string Name(FD.cFileName);
				if (Name == "." || Name == "..") continue;
				std::string SPath = SrcDir + "\\" + Name;
				std::string DPath = DstDir + "\\" + Name;
				if ((FD.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
					if (!LcCopyDirectoryRecursive(SPath, DPath)) Ok = false;
				}
				else {
					if (!CopyFileA(SPath.c_str(), DPath.c_str(), FALSE)) {
						// Windows allows renaming a currently mapped DLL/EXE in-place so the new image can be written
						std::string OldHeld = DPath + ".old_locked";
						DeleteFileA(OldHeld.c_str());
						if (MoveFileExA(DPath.c_str(), OldHeld.c_str(), MOVEFILE_REPLACE_EXISTING) &&
							CopyFileA(SPath.c_str(), DPath.c_str(), FALSE)) {
							MoveFileExA(OldHeld.c_str(), nullptr, MOVEFILE_DELAY_UNTIL_REBOOT);
						}
						else {
							Ok = false;
						}
					}
				}
			} while (FindNextFileA(H, &FD));
			FindClose(H);
			return Ok;
		}

		static bool LcIsAllDigitsTxtName(const std::string& Name)
		{
			if (Name.size() <= 4 || Name.compare(Name.size() - 4, 4, ".txt") != 0) return false;
			for (size_t I = 0; I + 4 < Name.size(); ++I) {
				if (Name[I] < '0' || Name[I] > '9') return false;
			}
			return true;
		}

		static void LcCollectRelativeFilesUtf8W(const std::wstring& BaseDirW, const std::wstring& RelPrefixW,
			std::vector<std::pair<std::string, std::wstring> >& OutEntries, bool SkipTopNumericTxt)
		{
			std::wstring CurDirW = RelPrefixW.empty() ? BaseDirW : (BaseDirW + L"\\" + RelPrefixW);
			std::wstring PatW = CurDirW + L"\\*";
			WIN32_FIND_DATAW FD;
			HANDLE H = FindFirstFileW(PatW.c_str(), &FD);
			if (H == INVALID_HANDLE_VALUE) return;
			do {
				std::wstring NameW(FD.cFileName);
				if (NameW == L"." || NameW == L".." || NameW == L".git" || NameW == L"h.cpp") continue;
				std::string NameUtf8 = LcWideToUtf8(NameW);
				if (SkipTopNumericTxt && RelPrefixW.empty() &&
					(FD.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0 &&
					LcIsAllDigitsTxtName(NameUtf8)) {
					continue;
				}
				if ((FD.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
					std::wstring SubW = RelPrefixW.empty() ? NameW : (RelPrefixW + L"\\" + NameW);
					LcCollectRelativeFilesUtf8W(BaseDirW, SubW, OutEntries, SkipTopNumericTxt);
				}
				else {
					std::wstring RelW = RelPrefixW.empty() ? NameW : (RelPrefixW + L"/" + NameW);
					for (size_t I = 0; I < RelW.size(); ++I) if (RelW[I] == L'\\') RelW[I] = L'/';
					OutEntries.push_back(std::make_pair(LcWideToUtf8(RelW), CurDirW + L"\\" + NameW));
				}
			} while (FindNextFileW(H, &FD));
			FindClose(H);
		}

		// ---- Minimal JSON reader & writer for kb_catalog.json & kb_sync_route.json ----
		static size_t LcJsonSkipWs(const std::string& J, size_t P)
		{
			while (P < J.size() && (J[P] == ' ' || J[P] == '\t' || J[P] == '\r' || J[P] == '\n')) P++;
			return P;
		}

		static bool LcJsonParseStrAt(const std::string& J, size_t& P, std::string& Out)
		{
			Out.clear();
			P = LcJsonSkipWs(J, P);
			if (P >= J.size() || J[P] != '"') return false;
			P++;
			while (P < J.size()) {
				char C = J[P++];
				if (C == '"') return true;
				if (C == '\\' && P < J.size()) {
					char E = J[P++];
					switch (E) {
					case '"': Out.push_back('"'); break;
					case '\\': Out.push_back('\\'); break;
					case '/': Out.push_back('/'); break;
					case 'n': Out.push_back('\n'); break;
					case 'r': Out.push_back('\r'); break;
					case 't': Out.push_back('\t'); break;
					default: Out.push_back(E); break;
					}
				}
				else {
					Out.push_back(C);
				}
			}
			return false;
		}

		static size_t LcJsonMatchEnd(const std::string& J, size_t OpenPos, char OpenCh, char CloseCh)
		{
			int Depth = 0;
			bool InStr = false;
			for (size_t P = OpenPos; P < J.size(); ++P) {
				char C = J[P];
				if (InStr) {
					if (C == '\\') P++;
					else if (C == '"') InStr = false;
					continue;
				}
				if (C == '"') InStr = true;
				else if (C == OpenCh) Depth++;
				else if (C == CloseCh) {
					Depth--;
					if (Depth == 0) return P;
				}
			}
			return std::string::npos;
		}

		static bool LcJsonFindKey(const std::string& J, size_t Begin, size_t End,
			const char* Key, size_t& ValPos)
		{
			std::string Pat = std::string("\"") + Key + "\"";
			size_t Cur = Begin;
			while (Cur < End) {
				size_t Hit = J.find(Pat, Cur);
				if (Hit == std::string::npos || Hit >= End) return false;
				size_t After = LcJsonSkipWs(J, Hit + Pat.size());
				if (After < End && J[After] == ':') {
					ValPos = LcJsonSkipWs(J, After + 1);
					return true;
				}
				Cur = Hit + Pat.size();
			}
			return false;
		}

		static std::string LcJsonStr(const std::string& J, size_t B, size_t E, const char* K, const char* Def = "")
		{
			size_t VP = 0;
			std::string Out;
			if (LcJsonFindKey(J, B, E, K, VP) && LcJsonParseStrAt(J, VP, Out)) return Out;
			return Def ? std::string(Def) : std::string();
		}

		static unsigned int LcJsonUInt(const std::string& J, size_t B, size_t E, const char* K, unsigned int Def = 0)
		{
			size_t VP = 0;
			if (!LcJsonFindKey(J, B, E, K, VP) || VP >= E) return Def;
			if (J[VP] == '"') {
				std::string S;
				if (!LcJsonParseStrAt(J, VP, S) || S.empty()) return Def;
				return (unsigned int)strtoul(S.c_str(), nullptr, 0);
			}
			return (unsigned int)strtoul(J.c_str() + VP, nullptr, 0);
		}

		static bool LcJsonBool(const std::string& J, size_t B, size_t E, const char* K, bool Def)
		{
			size_t VP = 0;
			if (!LcJsonFindKey(J, B, E, K, VP) || VP >= E) return Def;
			if (E - VP >= 4 && J.compare(VP, 4, "true") == 0) return true;
			if (E - VP >= 5 && J.compare(VP, 5, "false") == 0) return false;
			return Def;
		}

		static void LcJsonUIntVec(const std::string& J, size_t B, size_t E, const char* K, std::vector<unsigned int>& Out)
		{
			Out.clear();
			size_t VP = 0;
			if (!LcJsonFindKey(J, B, E, K, VP) || VP >= E || J[VP] != '[') return;
			size_t ArrEnd = LcJsonMatchEnd(J, VP, '[', ']');
			if (ArrEnd == std::string::npos || ArrEnd > E) ArrEnd = E;
			size_t P = VP + 1;
			while (P < ArrEnd) {
				P = LcJsonSkipWs(J, P);
				if (P >= ArrEnd || J[P] == ']') break;
				if (J[P] >= '0' && J[P] <= '9') {
					char* EndPtr = nullptr;
					unsigned int V = (unsigned int)strtoul(J.c_str() + P, &EndPtr, 10);
					if (EndPtr != J.c_str() + P && V != 0) Out.push_back(V);
					P = (size_t)(EndPtr - J.c_str());
				}
				else {
					P++;
				}
			}
		}

		static void LcJsonStrVec(const std::string& J, size_t B, size_t E, const char* K, std::vector<std::string>& Out)
		{
			Out.clear();
			size_t VP = 0;
			if (!LcJsonFindKey(J, B, E, K, VP) || VP >= E || J[VP] != '[') return;
			size_t ArrEnd = LcJsonMatchEnd(J, VP, '[', ']');
			if (ArrEnd == std::string::npos || ArrEnd > E) ArrEnd = E;
			size_t P = VP + 1;
			while (P < ArrEnd) {
				P = LcJsonSkipWs(J, P);
				if (P >= ArrEnd || J[P] == ']') break;
				if (J[P] == '"') {
					std::string S;
					if (LcJsonParseStrAt(J, P, S) && !S.empty()) Out.push_back(S);
				}
				else {
					P++;
				}
			}
		}

		static std::string LcJsonEscape(const std::string& S)
		{
			std::string Out;
			Out.reserve(S.size() + 8);
			for (size_t I = 0; I < S.size(); ++I) {
				unsigned char C = (unsigned char)S[I];
				switch (C) {
				case '"': Out += "\\\""; break;
				case '\\': Out += "\\\\"; break;
				case '\n': Out += "\\n"; break;
				case '\r': Out += "\\r"; break;
				case '\t': Out += "\\t"; break;
				default:
					if (C >= 0x20) Out.push_back((char)C);
					break;
				}
			}
			return Out;
		}

		static std::string LcFormatHexOffset(unsigned int Off)
		{
			char Buf[32];
			snprintf(Buf, sizeof(Buf), "0x%06X", Off);
			return std::string(Buf);
		}

		static bool LcParseCatalogBuffer(const std::string& Content, std::vector<KBCatalogEntryView>& Out)
		{
			Out.clear();
			size_t EntriesPos = 0;
			if (!LcJsonFindKey(Content, 0, Content.size(), "entries", EntriesPos) ||
				EntriesPos >= Content.size() || Content[EntriesPos] != '[') {
				return false;
			}
			size_t ArrEnd = LcJsonMatchEnd(Content, EntriesPos, '[', ']');
			if (ArrEnd == std::string::npos) ArrEnd = Content.size();
			size_t P = EntriesPos + 1;
			while (P < ArrEnd) {
				P = LcJsonSkipWs(Content, P);
				if (P >= ArrEnd || Content[P] == ']') break;
				if (Content[P] != '{') { P++; continue; }
				size_t ObjEnd = LcJsonMatchEnd(Content, P, '{', '}');
				if (ObjEnd == std::string::npos || ObjEnd > ArrEnd) break;

				KBCatalogEntryView E;
				E.KBId = LcJsonStr(Content, P, ObjEnd, "kbId");
				E.Name = LcJsonStr(Content, P, ObjEnd, "name", E.KBId.c_str());
				E.IsSeed = LcJsonBool(Content, P, ObjEnd, "isSeed", false);
				E.AutoMount = LcJsonBool(Content, P, ObjEnd, "autoMount", true);
				E.AnchorUid = LcJsonUInt(Content, P, ObjEnd, "anchorUid", 0);
				E.ISIOffset = LcJsonUInt(Content, P, ObjEnd, "isiOffset", 0);
				E.DictSI = LcJsonUInt(Content, P, ObjEnd, "dictSI", E.ISIOffset + 3u);
				E.StorageKind = LcJsonStr(Content, P, ObjEnd, "storageKind", "merged");
				E.LocalFolder = LcJsonStr(Content, P, ObjEnd, "localFolder");
				if (E.LocalFolder.empty() && !E.KBId.empty()) {
					E.LocalFolder = std::string("..\\..\\KRS\\") + E.KBId;
				}
				E.RelativeEntry = LcJsonStr(Content, P, ObjEnd, "relativeEntry", "merged.txt");
				E.HasDll = LcJsonBool(Content, P, ObjEnd, "hasDll", false);
				E.DllPath = LcJsonStr(Content, P, ObjEnd, "dllPath");
				E.HasSolutions = LcJsonBool(Content, P, ObjEnd, "hasSolutions", false);
				E.HasBranchFilters = LcJsonBool(Content, P, ObjEnd, "hasBranchFilters", false);
				E.IsLocalized = LcJsonBool(Content, P, ObjEnd, "isLocalized", true);
				E.LoadProfile = LcJsonStr(Content, P, ObjEnd, "loadProfile", "PureData");
				LcJsonUIntVec(Content, P, ObjEnd, "depends", E.Depends);
				LcJsonStrVec(Content, P, ObjEnd, "dependKBIds", E.DependKBIds);
				E.Rev = LcJsonUInt(Content, P, ObjEnd, "rev", 1);
				E.Semver = LcJsonStr(Content, P, ObjEnd, "semver", "1.0.0");
				E.ManifestSha256 = LcJsonStr(Content, P, ObjEnd, "manifestSha256");
				E.PackageSha256 = LcJsonStr(Content, P, ObjEnd, "packageSha256");
				E.ReleaseTag = LcJsonStr(Content, P, ObjEnd, "releaseTag");
				E.ReleaseAssetName = LcJsonStr(Content, P, ObjEnd, "releaseAssetName");
				E.ReleaseAssetUrl = LcJsonStr(Content, P, ObjEnd, "releaseAssetUrl");
				E.SourcePath = LcJsonStr(Content, P, ObjEnd, "sourcePath");
				E.OriginChannel = LcJsonStr(Content, P, ObjEnd, "originChannel", "local");
				E.EvalDomain = LcJsonStr(Content, P, ObjEnd, "domain");
				E.EvalSummary = LcJsonStr(Content, P, ObjEnd, "summary");
				E.EvalKeywords = LcJsonStr(Content, P, ObjEnd, "keywordsText");
				if (!E.KBId.empty()) {
					Out.push_back(E);
				}
				P = ObjEnd + 1;
			}
			return true;
		}

		static std::string LcSerializeCatalogBuffer(const std::vector<KBCatalogEntryView>& Entries)
		{
			std::ostringstream Os;
			Os << "{\n  \"schemaVersion\": 1,\n  \"entries\": [\n";
			for (size_t I = 0; I < Entries.size(); ++I) {
				const KBCatalogEntryView& E = Entries[I];
				Os << "    {\n";
				Os << "      \"kbId\": \"" << LcJsonEscape(E.KBId) << "\",\n";
				Os << "      \"name\": \"" << LcJsonEscape(E.Name) << "\",\n";
				Os << "      \"isSeed\": " << (E.IsSeed ? "true" : "false") << ",\n";
				Os << "      \"autoMount\": " << (E.AutoMount ? "true" : "false") << ",\n";
				Os << "      \"anchoring\": {\n";
				Os << "        \"anchorUid\": " << E.AnchorUid << ",\n";
				Os << "        \"isiOffset\": \"" << LcFormatHexOffset(E.ISIOffset) << "\",\n";
				Os << "        \"dictSI\": " << E.DictSI << "\n";
				Os << "      },\n";
				Os << "      \"artifact\": {\n";
				Os << "        \"storageKind\": \"" << LcJsonEscape(E.StorageKind) << "\",\n";
				Os << "        \"localFolder\": \"" << LcJsonEscape(E.LocalFolder) << "\",\n";
				Os << "        \"relativeEntry\": \"" << LcJsonEscape(E.RelativeEntry) << "\",\n";
				Os << "        \"hasDll\": " << (E.HasDll ? "true" : "false") << ",\n";
				Os << "        \"dllPath\": \"" << LcJsonEscape(E.DllPath) << "\",\n";
				Os << "        \"hasSolutions\": " << (E.HasSolutions ? "true" : "false") << ",\n";
				Os << "        \"hasBranchFilters\": " << (E.HasBranchFilters ? "true" : "false") << ",\n";
				Os << "        \"isLocalized\": " << (E.IsLocalized ? "true" : "false") << ",\n";
				Os << "        \"loadProfile\": \"" << LcJsonEscape(E.LoadProfile) << "\"\n";
				Os << "      },\n";
				Os << "      \"dependencies\": {\n";
				Os << "        \"depends\": [";
				for (size_t D = 0; D < E.Depends.size(); ++D) {
					if (D > 0) Os << ", ";
					Os << E.Depends[D];
				}
				Os << "],\n        \"dependKBIds\": [";
				for (size_t D = 0; D < E.DependKBIds.size(); ++D) {
					if (D > 0) Os << ", ";
					Os << "\"" << LcJsonEscape(E.DependKBIds[D]) << "\"";
				}
				Os << "]\n      },\n";
				Os << "      \"versionInfo\": {\n";
				Os << "        \"rev\": " << E.Rev << ",\n";
				Os << "        \"semver\": \"" << LcJsonEscape(E.Semver) << "\",\n";
				Os << "        \"manifestSha256\": \"" << LcJsonEscape(E.ManifestSha256) << "\",\n";
				if (!E.PackageSha256.empty()) {
					Os << "        \"packageSha256\": \"" << LcJsonEscape(E.PackageSha256) << "\",\n";
				}
				if (!E.ReleaseTag.empty()) {
					Os << "        \"releaseTag\": \"" << LcJsonEscape(E.ReleaseTag) << "\",\n";
				}
				if (!E.ReleaseAssetName.empty()) {
					Os << "        \"releaseAssetName\": \"" << LcJsonEscape(E.ReleaseAssetName) << "\",\n";
				}
				if (!E.ReleaseAssetUrl.empty()) {
					Os << "        \"releaseAssetUrl\": \"" << LcJsonEscape(E.ReleaseAssetUrl) << "\",\n";
				}
				if (!E.SourcePath.empty()) {
					Os << "        \"sourcePath\": \"" << LcJsonEscape(E.SourcePath) << "\",\n";
				}
				Os << "        \"originChannel\": \"" << LcJsonEscape(E.OriginChannel) << "\"\n";
				Os << "      },\n";
				Os << "      \"evalProfile\": {\n";
				Os << "        \"domain\": \"" << LcJsonEscape(E.EvalDomain) << "\",\n";
				Os << "        \"summary\": \"" << LcJsonEscape(E.EvalSummary) << "\",\n";
				Os << "        \"keywordsText\": \"" << LcJsonEscape(E.EvalKeywords) << "\"\n";
				Os << "      }\n";
				Os << "    }" << (I + 1 < Entries.size() ? "," : "") << "\n";
			}
			Os << "  ]\n}\n";
			return Os.str();
		}

		static bool LcAtomicWriteFile(const std::string& TargetPath, const std::string& Content)
		{
			size_t Slash = TargetPath.find_last_of("\\/");
			if (Slash != std::string::npos) {
				LcEnsureDirectoryRecursive(TargetPath.substr(0, Slash));
			}
			std::string TmpPath = TargetPath + ".tmp";
			{
				std::ofstream Out(TmpPath.c_str(), std::ios::out | std::ios::binary | std::ios::trunc);
				if (!Out.is_open()) return false;
				Out.write(Content.data(), (std::streamsize)Content.size());
				Out.flush();
				if (!Out.good()) return false;
			}
			return MoveFileExA(TmpPath.c_str(), TargetPath.c_str(),
				MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != FALSE;
		}

		static bool LcSaveCatalogLocked()
		{
			return LcAtomicWriteFile(LcCatalogFilePath(), LcSerializeCatalogBuffer(gLcCatalogEntries));
		}

		static KBSyncRouteCfg LcLoadRouteCfg()
		{
			KBSyncRouteCfg Cfg;
			std::string Path = LcRouteFilePath();
			std::ifstream In(Path.c_str(), std::ios::in | std::ios::binary);
			if (!In.is_open()) return Cfg;
			std::string J((std::istreambuf_iterator<char>(In)), std::istreambuf_iterator<char>());
			In.close();
			if (J.empty()) return Cfg;
			Cfg.PrimaryChannel = LcJsonStr(J, 0, J.size(), "primaryChannel", "git");
			Cfg.FallbackChannel = LcJsonStr(J, 0, J.size(), "fallbackChannel",
				Cfg.PrimaryChannel == "git" ? "server" : "git");
			Cfg.GitRepoUrl = LcJsonStr(J, 0, J.size(), "gitRepoUrl", Cfg.GitRepoUrl.c_str());
			Cfg.GitBranch = LcJsonStr(J, 0, J.size(), "gitBranch", "master");
			Cfg.GitRosterPath = LcJsonStr(J, 0, J.size(), "gitRosterPath", "kb_catalog.remote.json");
			Cfg.GitPackagesPrefix = LcJsonStr(J, 0, J.size(), "gitPackagesPrefix", "packages");
			Cfg.GitEnabled = LcJsonBool(J, 0, J.size(), "gitEnabled", true);
			Cfg.ServerEndpoint = LcJsonStr(J, 0, J.size(), "serverEndpoint", Cfg.ServerEndpoint.c_str());
			Cfg.ServerProtocol = LcJsonStr(J, 0, J.size(), "serverProtocol", "exchange");
			Cfg.ServerRosterPath = LcJsonStr(J, 0, J.size(), "serverRosterPath", "kb_catalog.remote.json");
			Cfg.ServerPackagesPrefix = LcJsonStr(J, 0, J.size(), "serverPackagesPrefix", "packages");
			Cfg.ServerEnabled = LcJsonBool(J, 0, J.size(), "serverEnabled", true);
			return Cfg;
		}

		static unsigned int LcProbeRuntimeContextSI(unsigned int AnchorUid)
		{
			if (gLcEnvPtr == nullptr || AnchorUid == 0) return 0;
			if (AnchorUid == 2 || AnchorUid == 65536u) return 2;
			Element& Dict = GetEleOrder(*gLcEnvPtr, Environment::CoreKRSDictionaries);
			if (NullElementSetTest(Dict, NullElementSet)) return 0;
			Element U, EntrySI, ParaPair, CtxView;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = AnchorUid;
			UIntToSuperIndexFunction(U, EntrySI);
			NewOrderedPairFunction(EmptyElement, ParaPair);
			ZeroElementFunction(EmptyElement, CtxView);
			GetEleOrder(ParaPair, LcSlot_0) |= EntrySI;
			GetEleOrder(ParaPair, LcSlot_1) |= Dict;
			try { ReadCoreKRSDictionariesContextFunction(ParaPair, CtxView); }
			catch (...) { ZeroElementFunction(EmptyElement, CtxView); }
			unsigned int CtxU = 0;
			if (!NullElementSetTest(CtxView, NullElementSet)) {
				try {
					if (SuperIndexToUIntFunction(CtxView, U)) CtxU = GetUIntElement(U);
				}
				catch (...) { CtxU = 0; }
			}
			ZeroElementFunction(EmptyElement, CtxView);
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, LcSlot_0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, LcSlot_1));
			ReleaseElementFunction(EmptyElement, ParaPair);
			ReleaseElementFunction(EmptyElement, EntrySI);
			ReleaseElementFunction(EmptyElement, U);
			return CtxU;
		}

		static std::string LcResolveKBPhysicalDir(const KBCatalogEntryView& E)
		{
			if (!E.KBId.empty()) {
				std::string D = LcResolveDataRoot() + "\\" + E.KBId;
				return D;
			}
			return E.LocalFolder;
		}

		static std::string LcDetectLoadProfile(const KBCatalogEntryView& E)
		{
			if (E.HasDll && (E.HasSolutions || E.HasBranchFilters)) return "FullFeatured";
			if (E.HasSolutions || E.HasBranchFilters) return "SolutionLib";
			if (E.HasDll) return "PluginDll";
			return "PureData";
		}

		static void LcRefreshRuntimeStatesLocked()
		{
			std::map<unsigned int, size_t> ByUid;
			std::map<std::string, size_t> ById;
			for (size_t I = 0; I < gLcCatalogEntries.size(); ++I) {
				KBCatalogEntryView& E = gLcCatalogEntries[I];
				std::string PhysDir = LcResolveKBPhysicalDir(E);
				DWORD Attr = GetFileAttributesA((PhysDir + "\\merged.txt").c_str());
				unsigned int ScatterDictSI = (E.DictSI != 0) ? E.DictSI : (E.ISIOffset + 3u);
				DWORD AttrScatter = GetFileAttributesA((PhysDir + "\\" + std::to_string(ScatterDictSI) + ".txt").c_str());
				E.IsLocalized = (Attr != INVALID_FILE_ATTRIBUTES) || (AttrScatter != INVALID_FILE_ATTRIBUTES);
				E.RuntimeContextSI = LcProbeRuntimeContextSI(E.AnchorUid);
				E.IsMounted = (E.RuntimeContextSI != 0);
				E.ActiveRefCount = 0;
				if (E.LoadProfile.empty()) E.LoadProfile = LcDetectLoadProfile(E);
				if (E.AnchorUid != 0) ByUid[E.AnchorUid] = I;
				if (!E.KBId.empty()) ById[E.KBId] = I;
			}
			for (size_t I = 0; I < gLcCatalogEntries.size(); ++I) {
				const KBCatalogEntryView& Up = gLcCatalogEntries[I];
				if (!Up.IsMounted) continue;
				std::set<size_t> Touched;
				for (size_t D = 0; D < Up.Depends.size(); ++D) {
					auto It = ByUid.find(Up.Depends[D]);
					if (It != ByUid.end() && It->second != I) Touched.insert(It->second);
				}
				for (size_t D = 0; D < Up.DependKBIds.size(); ++D) {
					auto It = ById.find(Up.DependKBIds[D]);
					if (It != ById.end() && It->second != I) Touched.insert(It->second);
				}
				for (size_t TargetIdx : Touched) {
					gLcCatalogEntries[TargetIdx].ActiveRefCount++;
				}
			}
		}

		static void LcEnsureCatalogLoadedLocked(bool ForceReload = false)
		{
			if (gLcCatalogLoaded && !ForceReload) {
				LcRefreshRuntimeStatesLocked();
				return;
			}
			std::string Path = LcCatalogFilePath();
			std::ifstream In(Path.c_str(), std::ios::in | std::ios::binary);
			if (In.is_open()) {
				std::string Content((std::istreambuf_iterator<char>(In)), std::istreambuf_iterator<char>());
				In.close();
				LcParseCatalogBuffer(Content, gLcCatalogEntries);
			}
			gLcCatalogLoaded = true;
			LcRefreshRuntimeStatesLocked();
		}

		static int LcFindEntryIndexLocked(const std::string& KeyOrUid)
		{
			if (KeyOrUid.empty()) return -1;
			unsigned int ParsedUid = 0;
			bool AllNum = true;
			for (size_t I = 0; I < KeyOrUid.size(); ++I) {
				if (KeyOrUid[I] < '0' || KeyOrUid[I] > '9') { AllNum = false; break; }
			}
			if (AllNum) ParsedUid = (unsigned int)strtoul(KeyOrUid.c_str(), nullptr, 10);
			for (size_t I = 0; I < gLcCatalogEntries.size(); ++I) {
				if (gLcCatalogEntries[I].KBId == KeyOrUid || gLcCatalogEntries[I].Name == KeyOrUid) {
					return (int)I;
				}
				if (ParsedUid != 0 && gLcCatalogEntries[I].AnchorUid == ParsedUid) {
					return (int)I;
				}
			}
			return -1;
		}

		static unsigned int LcProfileCode(const std::string& P)
		{
			if (P == "PluginDll") return 2u;
			if (P == "SolutionLib") return 3u;
			if (P == "FullFeatured") return 4u;
			return 1u;
		}

		static bool LcRunProcessWithTimeout(const std::string& CmdLine, DWORD TimeoutMs, DWORD& OutExitCode)
		{
			OutExitCode = 1;
			STARTUPINFOA SI;
			PROCESS_INFORMATION PI;
			ZeroMemory(&SI, sizeof(SI));
			ZeroMemory(&PI, sizeof(PI));
			SI.cb = sizeof(SI);
			SI.dwFlags = STARTF_USESHOWWINDOW;
			SI.wShowWindow = SW_HIDE;

			std::vector<char> MutableCmd(CmdLine.begin(), CmdLine.end());
			MutableCmd.push_back('\0');

			BOOL Started = CreateProcessA(
				nullptr,
				MutableCmd.data(),
				nullptr,
				nullptr,
				FALSE,
				CREATE_NO_WINDOW,
				nullptr,
				nullptr,
				&SI,
				&PI);
			if (!Started) return false;

			DWORD WaitRes = WaitForSingleObject(PI.hProcess, TimeoutMs);
			if (WaitRes == WAIT_TIMEOUT) {
				TerminateProcess(PI.hProcess, 124);
				CloseHandle(PI.hThread);
				CloseHandle(PI.hProcess);
				OutExitCode = 124;
				return false;
			}
			GetExitCodeProcess(PI.hProcess, &OutExitCode);
			CloseHandle(PI.hThread);
			CloseHandle(PI.hProcess);
			return OutExitCode == 0;
		}

		static std::string LcResolveRelPathFromCwd(const std::string& CfgPath)
		{
			if (CfgPath.empty()) return CfgPath;
			if (CfgPath.find("://") != std::string::npos || CfgPath.rfind("git@", 0) == 0) {
				return CfgPath;
			}
			DWORD Attr = GetFileAttributesA(CfgPath.c_str());
			if (Attr != INVALID_FILE_ATTRIBUTES) return CfgPath;
			if (CfgPath.rfind("..\\..\\", 0) == 0) {
				std::string Stripped = CfgPath.substr(6);
				if (GetFileAttributesA(Stripped.c_str()) != INVALID_FILE_ATTRIBUTES) {
					return Stripped;
				}
			}
			return CfgPath;
		}

		static bool LcIsRemoteGitUrl(const std::string& Repo)
		{
			return Repo.find("://") != std::string::npos || Repo.rfind("git@", 0) == 0;
		}

		static std::string LcDeriveGitHubReleaseUrl(const std::string& RepoUrl,
			const std::string& Tag, const std::string& AssetName)
		{
			if (Tag.empty() || AssetName.empty()) return std::string();
			std::string Base = RepoUrl;
			while (!Base.empty() && (Base.back() == '/' || Base.back() == '\\')) Base.pop_back();
			if (Base.size() > 4 && Base.compare(Base.size() - 4, 4, ".git") == 0) {
				Base.resize(Base.size() - 4);
			}
			if (Base.rfind("git@github.com:", 0) == 0) {
				Base = std::string("https://github.com/") + Base.substr(15);
			}
			if (Base.find("github.com/") == std::string::npos) return std::string();
			return Base + "/releases/download/" + Tag + "/" + AssetName;
		}

		static std::string LcResolveRuntimeDebugDllDir()
		{
			DWORD Attr = GetFileAttributesA("..\\..\\KRS");
			if (Attr != INVALID_FILE_ATTRIBUTES && (Attr & FILE_ATTRIBUTE_DIRECTORY) != 0) {
				return "..\\..\\x64\\Debug";
			}
			return "x64\\Debug";
		}

		static std::string LcResolvePublisherScriptPath()
		{
			std::string Prefix;
			for (int Depth = 0; Depth <= 8; ++Depth) {
				std::string Cand = Prefix + "tools\\kb_github_publisher.py";
				if (GetFileAttributesA(Cand.c_str()) != INVALID_FILE_ATTRIBUTES) {
					return Cand;
				}
				Prefix += "..\\";
			}
			return std::string();
		}

		static bool LcGitProbe(const KBSyncRouteCfg& Cfg)
		{
			if (!Cfg.GitEnabled || Cfg.GitRepoUrl.empty()) return false;
			std::string Repo = LcResolveRelPathFromCwd(Cfg.GitRepoUrl);
			DWORD ExitCode = 1;
			std::string Cmd = std::string("git ls-remote \"") + Repo + "\" HEAD";
			return LcRunProcessWithTimeout(Cmd, LcIsRemoteGitUrl(Repo) ? 25000 : 15000, ExitCode);
		}

		static bool LcServerProbe(const KBSyncRouteCfg& Cfg)
		{
			if (!Cfg.ServerEnabled || Cfg.ServerEndpoint.empty()) return false;
			std::string Ep = LcResolveRelPathFromCwd(Cfg.ServerEndpoint);
			DWORD Attr = GetFileAttributesA(Ep.c_str());
			return Attr != INVALID_FILE_ATTRIBUTES && (Attr & FILE_ATTRIBUTE_DIRECTORY) != 0;
		}

		static bool LcRemoteRosterHasKB(const std::string& RosterFilePath, const std::string& KBId,
			KBCatalogEntryView* OutFound = nullptr)
		{
			std::ifstream In(RosterFilePath.c_str(), std::ios::in | std::ios::binary);
			if (!In.is_open()) return false;
			std::string Content((std::istreambuf_iterator<char>(In)), std::istreambuf_iterator<char>());
			In.close();
			std::vector<KBCatalogEntryView> RemoteEntries;
			if (!LcParseCatalogBuffer(Content, RemoteEntries)) return false;
			for (size_t I = 0; I < RemoteEntries.size(); ++I) {
				if (RemoteEntries[I].KBId == KBId) {
					if (OutFound != nullptr) *OutFound = RemoteEntries[I];
					return true;
				}
			}
			return false;
		}

	} // anonymous namespace

	// =========================================================================
	// Host hooks
	// =========================================================================
	void KBLifecycleBindEnvironment(Element* EnvPtr, Element* SvcEnginePtr)
	{
		std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
		gLcEnvPtr = EnvPtr;
		gLcSvcEnginePtr = SvcEnginePtr;
	}

	void KBLifecycleSetSandboxClearMissFn(void (*ClearFn)())
	{
		gLcClearSandboxMissFn = ClearFn;
	}

	std::string KBLifecycleComputeDirManifestSha256(const std::string& DirPath)
	{
		DWORD Attr = GetFileAttributesA(DirPath.c_str());
		if (Attr == INVALID_FILE_ATTRIBUTES || (Attr & FILE_ATTRIBUTE_DIRECTORY) == 0) {
			return std::string();
		}
		bool HasMerged = (GetFileAttributesA((DirPath + "\\merged.txt").c_str()) != INVALID_FILE_ATTRIBUTES);
		std::wstring BaseW = LcStrToWide(DirPath, CP_ACP);
		std::vector<std::pair<std::string, std::wstring> > Rels;
		LcCollectRelativeFilesUtf8W(BaseW, L"", Rels, HasMerged);
		std::sort(Rels.begin(), Rels.end(), [](const std::pair<std::string, std::wstring>& A,
			const std::pair<std::string, std::wstring>& B) { return A.first < B.first; });
		if (Rels.empty()) return std::string();

		Sha256Ctx RootCtx;
		Sha256Init(RootCtx);
		for (size_t I = 0; I < Rels.size(); ++I) {
			std::string FSha = Sha256FileHexW(Rels[I].second);
			std::string Line = Rels[I].first + ":" + FSha + "\n";
			Sha256Update(RootCtx, Line.data(), Line.size());
		}
		return Sha256FinalHex(RootCtx);
	}

	static bool LcUnpackKrsZipToStaging(const std::string& ZipPath, const std::string& ExpectedPkgSha,
		const std::string& KBId, std::string& OutDestDir, std::string& OutManifestSha)
	{
		OutManifestSha.clear();
		DWORD ZAttr = GetFileAttributesA(ZipPath.c_str());
		if (ZAttr == INVALID_FILE_ATTRIBUTES || (ZAttr & FILE_ATTRIBUTE_DIRECTORY) != 0) {
			std::cout << "[KBComm] unpack fail: missing zip " << ZipPath << "\n";
			return false;
		}
		if (!ExpectedPkgSha.empty() && ExpectedPkgSha != "-") {
			std::string ActualPkgSha = Sha256FileHex(ZipPath);
			if (ActualPkgSha.empty() || ActualPkgSha != ExpectedPkgSha) {
				std::cout << "[KBComm] unpack fail: pkg sha mismatch got=" << ActualPkgSha
					<< " exp=" << ExpectedPkgSha << "\n";
				return false;
			}
		}

		std::string ExtractDir = LcGitTempWorkRoot() + "\\_unzip_" + KBId;
		std::string ExtraDir = LcStagingRoot() + "\\_pkg_extra_" + KBId;
		LcRemoveDirectoryRecursive(ExtractDir);
		LcRemoveDirectoryRecursive(ExtraDir);
		LcRemoveDirectoryRecursive(OutDestDir);
		LcEnsureDirectoryRecursive(ExtractDir);
		LcEnsureDirectoryRecursive(LcStagingRoot());

		DWORD ExitCode = 1;
		std::string PyUnzipCmd = std::string(
			"python -X utf8 -c \"import sys,zipfile; zipfile.ZipFile(sys.argv[1]).extractall(sys.argv[2])\" \"") +
			ZipPath + "\" \"" + ExtractDir + "\"";
		bool Extracted = LcRunProcessWithTimeout(PyUnzipCmd, 30000, ExitCode);
		if (!Extracted) {
			std::string TarCmd = std::string("tar -xf \"") + ZipPath + "\" -C \"" + ExtractDir + "\"";
			Extracted = LcRunProcessWithTimeout(TarCmd, 30000, ExitCode);
		}
		if (!Extracted) {
			std::cout << "[KBComm] unpack fail: extract exit=" << ExitCode << " for " << KBId << "\n";
			LcRemoveDirectoryRecursive(ExtractDir);
			return false;
		}

		std::string KrsSub = ExtractDir + "\\krs";
		DWORD KAttr = GetFileAttributesA(KrsSub.c_str());
		bool Copied = false;
		if (KAttr != INVALID_FILE_ATTRIBUTES && (KAttr & FILE_ATTRIBUTE_DIRECTORY) != 0) {
			Copied = LcCopyDirectoryRecursive(KrsSub, OutDestDir);
			if (Copied) {
				std::string SolSub = ExtractDir + "\\krs_solutions";
				if (GetFileAttributesA(SolSub.c_str()) != INVALID_FILE_ATTRIBUTES) {
					LcCopyDirectoryRecursive(SolSub, ExtraDir + "\\krs_solutions");
				}
				std::string BinSub = ExtractDir + "\\bin";
				if (GetFileAttributesA(BinSub.c_str()) != INVALID_FILE_ATTRIBUTES) {
					LcCopyDirectoryRecursive(BinSub, ExtraDir + "\\bin");
				}
				std::string ManifestJson = ExtractDir + "\\kb_package.json";
				if (GetFileAttributesA(ManifestJson.c_str()) != INVALID_FILE_ATTRIBUTES) {
					LcEnsureDirectoryRecursive(ExtraDir);
					CopyFileA(ManifestJson.c_str(), (ExtraDir + "\\kb_package.json").c_str(), FALSE);
				}
			}
		}
		else if (GetFileAttributesA((ExtractDir + "\\merged.txt").c_str()) != INVALID_FILE_ATTRIBUTES) {
			Copied = LcCopyDirectoryRecursive(ExtractDir, OutDestDir);
		}

		LcRemoveDirectoryRecursive(ExtractDir);
		if (!Copied) return false;
		OutManifestSha = KBLifecycleComputeDirManifestSha256(OutDestDir);
		return !OutManifestSha.empty();
	}

	bool KBLifecycleReloadCatalogImpl(bool ForceDiskReload, unsigned int& OutTotal, unsigned int& OutMounted)
	{
		std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
		LcEnsureCatalogLoadedLocked(ForceDiskReload);
		OutTotal = (unsigned int)gLcCatalogEntries.size();
		OutMounted = 0;
		for (size_t I = 0; I < gLcCatalogEntries.size(); ++I) {
			if (gLcCatalogEntries[I].IsMounted) OutMounted++;
		}
		return true;
	}

	bool KBLifecycleListCatalogImpl(std::vector<KBCatalogEntryView>& OutEntries)
	{
		std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
		LcEnsureCatalogLoadedLocked(false);
		OutEntries = gLcCatalogEntries;
		return true;
	}

	bool KBLifecycleQueryEntryImpl(const std::string& KBIdOrUid, KBCatalogEntryView& OutEntry)
	{
		std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
		LcEnsureCatalogLoadedLocked(false);
		int Idx = LcFindEntryIndexLocked(KBIdOrUid);
		if (Idx < 0) return false;
		OutEntry = gLcCatalogEntries[(size_t)Idx];
		return true;
	}

	void KBLifecycleGetRouteConfigImpl(KBSyncRouteConfigView& OutCfg)
	{
		KBSyncRouteCfg Cfg = LcLoadRouteCfg();
		OutCfg.PrimaryChannel = Cfg.PrimaryChannel;
		OutCfg.FallbackChannel = Cfg.FallbackChannel;
		OutCfg.GitRepoUrl = Cfg.GitRepoUrl;
		OutCfg.ServerEndpoint = Cfg.ServerEndpoint;
		OutCfg.GitEnabled = Cfg.GitEnabled;
		OutCfg.ServerEnabled = Cfg.ServerEnabled;
	}

	bool KBLifecycleSetRouteConfigImpl(const std::string& PrimaryChannel,
		const std::string& GitRepoUrl, const std::string& ServerEndpoint,
		bool GitEnabled, bool ServerEnabled)
	{
		KBSyncRouteCfg Cfg = LcLoadRouteCfg();
		if (!PrimaryChannel.empty()) {
			Cfg.PrimaryChannel = PrimaryChannel;
			Cfg.FallbackChannel = (PrimaryChannel == "git") ? "server" : "git";
		}
		if (!GitRepoUrl.empty()) Cfg.GitRepoUrl = GitRepoUrl;
		if (!ServerEndpoint.empty()) Cfg.ServerEndpoint = ServerEndpoint;
		Cfg.GitEnabled = GitEnabled;
		Cfg.ServerEnabled = ServerEnabled;

		std::ostringstream Os;
		Os << "{\n";
		Os << "  \"primaryChannel\": \"" << LcJsonEscape(Cfg.PrimaryChannel) << "\",\n";
		Os << "  \"fallbackChannel\": \"" << LcJsonEscape(Cfg.FallbackChannel) << "\",\n";
		Os << "  \"gitEnabled\": " << (Cfg.GitEnabled ? "true" : "false") << ",\n";
		Os << "  \"gitRepoUrl\": \"" << LcJsonEscape(Cfg.GitRepoUrl) << "\",\n";
		Os << "  \"gitBranch\": \"" << LcJsonEscape(Cfg.GitBranch) << "\",\n";
		Os << "  \"gitRosterPath\": \"" << LcJsonEscape(Cfg.GitRosterPath) << "\",\n";
		Os << "  \"gitPackagesPrefix\": \"" << LcJsonEscape(Cfg.GitPackagesPrefix) << "\",\n";
		Os << "  \"serverEnabled\": " << (Cfg.ServerEnabled ? "true" : "false") << ",\n";
		Os << "  \"serverEndpoint\": \"" << LcJsonEscape(Cfg.ServerEndpoint) << "\",\n";
		Os << "  \"serverProtocol\": \"" << LcJsonEscape(Cfg.ServerProtocol) << "\",\n";
		Os << "  \"serverRosterPath\": \"" << LcJsonEscape(Cfg.ServerRosterPath) << "\",\n";
		Os << "  \"serverPackagesPrefix\": \"" << LcJsonEscape(Cfg.ServerPackagesPrefix) << "\"\n";
		Os << "}\n";
		return LcAtomicWriteFile(LcRouteFilePath(), Os.str());
	}

	// =========================================================================
	// 1. KBEntry_KRS (0x570000) Primitives
	// =========================================================================
	bool KBEntryReloadCatalogFunction(Element& Domain, Element& Range)
	{
		unsigned int Force = LcReadUInt(LcArgAt(Domain, LcSlot_0), 1u);
		unsigned int Total = 0, Mounted = 0;
		bool Ok = KBLifecycleReloadCatalogImpl(Force != 0, Total, Mounted);

		ZeroElementFunction(EmptyElement, Range);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 3;
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		LcMakeUInt(Ok ? 1u : 0u, GetEleOrder(Range, LcSlot_0));
		LcMakeUInt(Total, GetEleOrder(Range, LcSlot_1));
		LcMakeUInt(Mounted, GetEleOrder(Range, LcSlot_2));
		return true;
	}

	bool KBEntryQueryRecordFunction(Element& Domain, Element& Range)
	{
		std::string Key = LcReadStream(LcArgAt(Domain, LcSlot_0));
		if (Key.empty()) {
			unsigned int Uid = LcReadUInt(LcArgAt(Domain, LcSlot_0), 0);
			if (Uid != 0) Key = std::to_string(Uid);
		}
		KBCatalogEntryView E;
		bool Found = KBLifecycleQueryEntryImpl(Key, E);

		ZeroElementFunction(EmptyElement, Range);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 9;
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		LcMakeUInt(Found ? 1u : 0u, GetEleOrder(Range, LcSlot_0));
		LcMakeUInt(Found ? E.AnchorUid : 0u, GetEleOrder(Range, LcSlot_1));
		LcMakeUInt(Found ? E.ISIOffset : 0u, GetEleOrder(Range, LcSlot_2));
		LcMakeUInt((Found && E.IsLocalized) ? 1u : 0u, GetEleOrder(Range, LcSlot_3));
		LcMakeUInt((Found && E.IsMounted) ? 1u : 0u, GetEleOrder(Range, LcSlot_4));
		LcMakeUInt(Found ? LcProfileCode(E.LoadProfile) : 0u, GetEleOrder(Range, LcSlot_5));
		LcMakeUInt(Found ? E.RuntimeContextSI : 0u, GetEleOrder(Range, LcSlot_6));
		LcMakeUInt(Found ? E.ActiveRefCount : 0u, GetEleOrder(Range, LcSlot_7));
		LcMakeUInt(Found ? E.Rev : 0u, GetEleOrder(Range, LcSlot_8));
		return true;
	}

	bool KBEntryUpsertStateFunction(Element& Domain, Element& Range)
	{
		std::string KBId = LcReadStream(LcArgAt(Domain, LcSlot_0));
		unsigned int IsLoc = LcReadUInt(LcArgAt(Domain, LcSlot_1), 1u);
		unsigned int IsMnt = LcReadUInt(LcArgAt(Domain, LcSlot_2), 1u);
		unsigned int NewRev = LcReadUInt(LcArgAt(Domain, LcSlot_3), 0u);

		unsigned int OutUid = 0;
		bool Ok = false;
		{
			std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
			LcEnsureCatalogLoadedLocked(false);
			int Idx = LcFindEntryIndexLocked(KBId);
			if (Idx >= 0) {
				KBCatalogEntryView& E = gLcCatalogEntries[(size_t)Idx];
				E.IsLocalized = (IsLoc != 0);
				E.IsMounted = (IsMnt != 0);
				if (NewRev != 0) E.Rev = NewRev;
				OutUid = E.AnchorUid;
				Ok = LcSaveCatalogLocked();
			}
		}

		ZeroElementFunction(EmptyElement, Range);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 2;
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		LcMakeUInt(Ok ? 1u : 0u, GetEleOrder(Range, LcSlot_0));
		LcMakeUInt(OutUid, GetEleOrder(Range, LcSlot_1));
		return true;
	}

	bool KBEntryTryLockFunction(Element& Domain, Element& Range)
	{
		std::string KBId = LcReadStream(LcArgAt(Domain, LcSlot_0));
		bool Locked = false;
		if (!KBId.empty()) {
			std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
			Locked = gLcLockedKBs.insert(KBId).second;
		}
		LcMakeUInt(Locked ? 1u : 0u, Range);
		return true;
	}

	bool KBEntryUnlockFunction(Element& Domain, Element& Range)
	{
		std::string KBId = LcReadStream(LcArgAt(Domain, LcSlot_0));
		if (!KBId.empty()) {
			std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
			gLcLockedKBs.erase(KBId);
		}
		LcMakeUInt(1u, Range);
		return true;
	}

	bool KBEntryAllocContextFunction(Element& Domain, Element& Range)
	{
		std::string KBId = LcReadStream(LcArgAt(Domain, LcSlot_0));
		unsigned int AnchorUid = 0, OffU = 0;
		bool Ok = false;
		{
			std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
			LcEnsureCatalogLoadedLocked(false);
			int Idx = LcFindEntryIndexLocked(KBId);
			if (Idx >= 0 && gLcEnvPtr != nullptr) {
				const KBCatalogEntryView& E = gLcCatalogEntries[(size_t)Idx];
				AnchorUid = E.AnchorUid;
				OffU = E.ISIOffset;
				Ok = CoreKRSCatalogEnsureInMemoryEntry(*gLcEnvPtr, E.AnchorUid, E.Name,
					E.LocalFolder, E.RelativeEntry, E.DictSI, E.DllPath, E.Depends);
			}
		}
		ZeroElementFunction(EmptyElement, Range);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 3;
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		LcMakeUInt(Ok ? 1u : 0u, GetEleOrder(Range, LcSlot_0));
		LcMakeUInt(AnchorUid, GetEleOrder(Range, LcSlot_1));
		LcMakeUInt(OffU, GetEleOrder(Range, LcSlot_2));
		return true;
	}

	bool KBEntryLoadIntentionalityFunction(Element& Domain, Element& Range)
	{
		std::string KBId = LcReadStream(LcArgAt(Domain, LcSlot_0));
		unsigned int CtxU = 0, OffU = 0;
		bool Ok = false;
		{
			std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
			LcEnsureCatalogLoadedLocked(false);
			int Idx = LcFindEntryIndexLocked(KBId);
			if (Idx >= 0 && gLcEnvPtr != nullptr) {
				KBCatalogEntryView& E = gLcCatalogEntries[(size_t)Idx];
				CoreKRSCatalogEnsureInMemoryEntry(*gLcEnvPtr, E.AnchorUid, E.Name,
					E.LocalFolder, E.RelativeEntry, E.DictSI, E.DllPath, E.Depends);
				Ok = CoreKRSCatalogMountContextOnly(*gLcEnvPtr, E.AnchorUid, CtxU, OffU);
				if (Ok) {
					E.RuntimeContextSI = CtxU;
					E.IsMounted = true;
				}
				LcRefreshRuntimeStatesLocked();
			}
		}
		ZeroElementFunction(EmptyElement, Range);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 3;
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		LcMakeUInt(Ok ? 1u : 0u, GetEleOrder(Range, LcSlot_0));
		LcMakeUInt(CtxU, GetEleOrder(Range, LcSlot_1));
		LcMakeUInt(OffU, GetEleOrder(Range, LcSlot_2));
		return true;
	}

	bool KBEntryLoadPluginDllFunction(Element& Domain, Element& Range)
	{
		std::string KBId = LcReadStream(LcArgAt(Domain, LcSlot_0));
		bool Ok = false, DllLoaded = false;
		{
			std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
			LcEnsureCatalogLoadedLocked(false);
			int Idx = LcFindEntryIndexLocked(KBId);
			if (Idx >= 0 && gLcEnvPtr != nullptr) {
				const KBCatalogEntryView& E = gLcCatalogEntries[(size_t)Idx];
				Ok = CoreKRSCatalogBridgeDllOnly(*gLcEnvPtr, E.AnchorUid, E.ISIOffset, DllLoaded);
			}
		}
		ZeroElementFunction(EmptyElement, Range);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 2;
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		LcMakeUInt(Ok ? 1u : 0u, GetEleOrder(Range, LcSlot_0));
		LcMakeUInt(DllLoaded ? 1u : 0u, GetEleOrder(Range, LcSlot_1));
		return true;
	}

	bool KBEntryRegisterSolutionsFunction(Element& Domain, Element& Range)
	{
		Element& EngineArg = LcArgAt(Domain, LcSlot_0);
		std::string KBId = LcReadStream(LcArgAt(Domain, LcSlot_1));
		if (KBId.empty()) {
			KBId = LcReadStream(EngineArg);
		}

		unsigned int Attached = 0;
		bool Ok = false;
		{
			std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
			LcEnsureCatalogLoadedLocked(false);
			int Idx = LcFindEntryIndexLocked(KBId);
			if (Idx >= 0) {
				const KBCatalogEntryView& E = gLcCatalogEntries[(size_t)Idx];
				BootstrapInvalidateSegFolderCache(E.ISIOffset);
				unsigned int BfCnt = BootstrapBranchFilterScanSingleKRS(E.KBId.c_str(), nullptr);
				if (gLcClearSandboxMissFn != nullptr) {
					gLcClearSandboxMissFn();
				}

				Element* UseEng = nullptr;
				if (!NullElementSetTest(EngineArg, NullElementSet) &&
					LcIsTrueElementOrder(EngineArg) &&
					KRSPollingDrivenZeroTest(EngineArg, KRSPollingDrivenZero)) {
					UseEng = &EngineArg;
				}
				else if (gLcSvcEnginePtr != nullptr &&
					!NullElementSetTest(*gLcSvcEnginePtr, NullElementSet)) {
					UseEng = gLcSvcEnginePtr;
				}

				if (UseEng != nullptr) {
					using namespace KRSPollingDrivenZero_Struct;
					Element& EES = GetEleOrder(*UseEng, KRSPDZ_EES);
					Element BSDMView;
					ZeroElementFunction(EmptyElement, BSDMView);
					if (!NullElementSetTest(EES, NullElementSet)) {
						Element U, CtxSI, MgrSI, P3;
						NewUIntElementFunction(EmptyElement, U);
						GetUIntElement(U) = BootstrapInspireContext::ContextSI;
						UIntToSuperIndexFunction(U, CtxSI);
						GetUIntElement(U) = BootstrapInspireContext::DictionariesManagerSI;
						UIntToSuperIndexFunction(U, MgrSI);
						GetUIntElement(U) = 3;
						UIntNewElementOrderFunction(U, P3);
						GetEleOrder(P3, LcSlot_0) |= CtxSI;
						GetEleOrder(P3, LcSlot_1) |= MgrSI;
						GetEleOrder(P3, LcSlot_2) |= EES;
						try { ReadElementEnvironmentSearcherFunction(P3, BSDMView); }
						catch (...) { ZeroElementFunction(EmptyElement, BSDMView); }
						ZeroElementFunction(EmptyElement, GetEleOrder(P3, LcSlot_2));
						ReleaseElementFunction(EmptyElement, P3);
						ReleaseElementFunction(EmptyElement, MgrSI);
						ReleaseElementFunction(EmptyElement, CtxSI);
						ReleaseElementFunction(EmptyElement, U);
					}
					if (BfCnt > 0 && !NullElementSetTest(BSDMView, NullElementSet)) {
						BootstrapBranchFilterPopulateBSDM(BSDMView);
					}
					Element AttDom, AttRng, U4;
					NewUIntElementFunction(EmptyElement, U4);
					GetUIntElement(U4) = NullElementSetTest(BSDMView, NullElementSet) ? 3u : 4u;
					UIntNewElementOrderFunction(U4, AttDom);
					ReleaseElementFunction(EmptyElement, U4);
					GetEleOrder(AttDom, LcSlot_0) |= *UseEng;
					LcMakeUInt(E.AnchorUid, GetEleOrder(AttDom, LcSlot_1));
					LcMakeUInt(E.ISIOffset, GetEleOrder(AttDom, LcSlot_2));
					if (!NullElementSetTest(BSDMView, NullElementSet)) {
						GetEleOrder(AttDom, LcSlot_3) |= BSDMView;
					}
					NewUIntElementFunction(EmptyElement, AttRng);
					BootstrapAttachInspireSolutionsFunction(AttDom, AttRng);
					Attached = GetUIntElement(AttRng) + BfCnt;
					ReleaseElementFunction(EmptyElement, AttRng);
					ZeroElementFunction(EmptyElement, GetEleOrder(AttDom, LcSlot_0));
					if (!NullElementSetTest(BSDMView, NullElementSet)) {
						ZeroElementFunction(EmptyElement, GetEleOrder(AttDom, LcSlot_3));
					}
					ZeroElementFunction(EmptyElement, BSDMView);
					ReleaseElementFunction(EmptyElement, AttDom);
				}
				else {
					Attached = BfCnt;
				}
				Ok = true;
			}
		}

		ZeroElementFunction(EmptyElement, Range);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 2;
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		LcMakeUInt(Ok ? 1u : 0u, GetEleOrder(Range, LcSlot_0));
		LcMakeUInt(Attached, GetEleOrder(Range, LcSlot_1));
		return true;
	}

	bool KBEntryUnregisterSolutionsFunction(Element& Domain, Element& Range)
	{
		Element& EngineArg = LcArgAt(Domain, LcSlot_0);
		std::string KBId = LcReadStream(LcArgAt(Domain, LcSlot_1));
		if (KBId.empty()) KBId = LcReadStream(EngineArg);

		unsigned int Detached = 0;
		bool Ok = false;
		{
			std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
			LcEnsureCatalogLoadedLocked(false);
			int Idx = LcFindEntryIndexLocked(KBId);
			if (Idx >= 0) {
				const KBCatalogEntryView& E = gLcCatalogEntries[(size_t)Idx];
				Element* UseEng = nullptr;
				if (!NullElementSetTest(EngineArg, NullElementSet) &&
					LcIsTrueElementOrder(EngineArg) &&
					KRSPollingDrivenZeroTest(EngineArg, KRSPollingDrivenZero)) {
					UseEng = &EngineArg;
				}
				else if (gLcSvcEnginePtr != nullptr &&
					!NullElementSetTest(*gLcSvcEnginePtr, NullElementSet)) {
					UseEng = gLcSvcEnginePtr;
				}
				if (UseEng != nullptr) {
					Element DetDom, DetRng, U3;
					NewUIntElementFunction(EmptyElement, U3);
					GetUIntElement(U3) = 3;
					UIntNewElementOrderFunction(U3, DetDom);
					ReleaseElementFunction(EmptyElement, U3);
					GetEleOrder(DetDom, LcSlot_0) |= *UseEng;
					LcMakeUInt(E.AnchorUid, GetEleOrder(DetDom, LcSlot_1));
					LcMakeUInt(E.ISIOffset, GetEleOrder(DetDom, LcSlot_2));
					NewUIntElementFunction(EmptyElement, DetRng);
					BootstrapDetachInspireSolutionsFunction(DetDom, DetRng);
					Detached = GetUIntElement(DetRng);
					ReleaseElementFunction(EmptyElement, DetRng);
					ZeroElementFunction(EmptyElement, GetEleOrder(DetDom, LcSlot_0));
					ReleaseElementFunction(EmptyElement, DetDom);
				}
				Ok = true;
			}
		}

		ZeroElementFunction(EmptyElement, Range);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 2;
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		LcMakeUInt(Ok ? 1u : 0u, GetEleOrder(Range, LcSlot_0));
		LcMakeUInt(Detached, GetEleOrder(Range, LcSlot_1));
		return true;
	}

	bool KBEntryUnloadPluginDllFunction(Element& Domain, Element& Range)
	{
		std::string KBId = LcReadStream(LcArgAt(Domain, LcSlot_0));
		bool Ok = false;
		{
			std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
			LcEnsureCatalogLoadedLocked(false);
			int Idx = LcFindEntryIndexLocked(KBId);
			if (Idx >= 0 && gLcEnvPtr != nullptr) {
				Ok = CoreKRSCatalogUnbridgeDllOnly(*gLcEnvPtr, gLcCatalogEntries[(size_t)Idx].AnchorUid);
			}
		}
		LcMakeUInt(Ok ? 1u : 0u, Range);
		return true;
	}

	bool KBEntryReleaseContextFunction(Element& Domain, Element& Range)
	{
		std::string KBId = LcReadStream(LcArgAt(Domain, LcSlot_0));
		bool Ok = false;
		{
			std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
			LcEnsureCatalogLoadedLocked(false);
			int Idx = LcFindEntryIndexLocked(KBId);
			if (Idx >= 0 && gLcEnvPtr != nullptr) {
				KBCatalogEntryView& E = gLcCatalogEntries[(size_t)Idx];
				if (!E.IsSeed && !CoreKRSIsEntrySeed(E.AnchorUid)) {
					Ok = CoreKRSCatalogUnmountContextOnly(*gLcEnvPtr, E.AnchorUid, false);
					if (Ok) {
						E.IsMounted = false;
						E.RuntimeContextSI = 0;
						LcRefreshRuntimeStatesLocked();
					}
				}
			}
		}
		LcMakeUInt(Ok ? 1u : 0u, Range);
		return true;
	}

	// =========================================================================
	// 2. KBLoadFlow_KRS (0x580000) Primitives
	// =========================================================================
	bool KBLoadFlowEvalCandidateFunction(Element& Domain, Element& Range)
	{
		std::string KBId = LcReadStream(LcArgAt(Domain, LcSlot_0));
		std::string Tag = "NotInCatalog";
		{
			std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
			LcEnsureCatalogLoadedLocked(false);
			int Idx = LcFindEntryIndexLocked(KBId);
			if (Idx >= 0) {
				const KBCatalogEntryView& E = gLcCatalogEntries[(size_t)Idx];
				if (!E.IsLocalized) {
					Tag = "NeedPull";
				}
				else {
					Tag = E.LoadProfile.empty() ? LcDetectLoadProfile(E) : E.LoadProfile;
				}
			}
		}
		LcMakeStream(Tag, Range);
		return true;
	}

	static std::vector<std::string> LcSplitUtf8Chars(const std::string& S)
	{
		std::vector<std::string> Out;
		size_t I = 0;
		while (I < S.size()) {
			unsigned char C = (unsigned char)S[I];
			size_t Len = 1;
			if ((C & 0x80u) == 0) Len = 1;
			else if ((C & 0xE0u) == 0xC0u) Len = 2;
			else if ((C & 0xF0u) == 0xE0u) Len = 3;
			else if ((C & 0xF8u) == 0xF0u) Len = 4;
			if (I + Len > S.size()) Len = 1;
			if (C > 32u) Out.push_back(S.substr(I, Len));
			I += Len;
		}
		return Out;
	}

	bool KBTargetSpecifyResolveFunction(Element& Domain, Element& Range)
	{
		std::string Query = LcReadStream(LcArgAt(Domain, LcSlot_0));
		std::string Mode = LcReadStream(LcArgAt(Domain, LcSlot_1));
		if (Mode.empty()) Mode = "DirectId";

		std::string Resolved;
		unsigned int BestScore = 0;
		bool Ok = false;
		{
			std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
			LcEnsureCatalogLoadedLocked(false);
			int DirectIdx = LcFindEntryIndexLocked(Query);
			if (DirectIdx >= 0) {
				Resolved = gLcCatalogEntries[(size_t)DirectIdx].KBId;
				BestScore = 100u;
				Ok = true;
			}
			else if (!Query.empty() && Mode != "StrictId") {
				const bool WantDebug = (Query.find("调试") != std::string::npos) ||
					(Query.find("Debug") != std::string::npos) ||
					(Query.find("debug") != std::string::npos);
				const bool WantMapOv = (Query.find("\xE6\x98\xA0\xE5\xB0\x84") != std::string::npos) ||
					(Query.find("\xE6\xA6\x82\xE8\xBF\xB0") != std::string::npos) ||
					(Query.find("MapOverview") != std::string::npos) ||
					(Query.find("mapoverview") != std::string::npos);
				const bool WantSolOv = (Query.find("\xE6\x96\xB9\xE6\xA1\x88") != std::string::npos) ||
					(Query.find("\xE6\xA6\x82\xE8\xBF\xB0") != std::string::npos) ||
					(Query.find("SolutionOverview") != std::string::npos) ||
					(Query.find("solutionoverview") != std::string::npos);
				std::vector<std::string> QChars = LcSplitUtf8Chars(Query);
				std::vector<std::string> QBigrams;
				for (size_t B = 0; B + 1 < QChars.size(); ++B) {
					QBigrams.push_back(QChars[B] + QChars[B + 1]);
				}
				for (size_t I = 0; I < gLcCatalogEntries.size(); ++I) {
					const KBCatalogEntryView& E = gLcCatalogEntries[I];
					const bool IsDbgKB = (E.KBId.size() > 10 &&
						E.KBId.compare(E.KBId.size() - 10, 10, "_Debug_KRS") == 0);
					if (IsDbgKB && !WantDebug) continue;
					const bool IsMapOvKB = (E.KBId.size() > 16 &&
						E.KBId.compare(E.KBId.size() - 16, 16, "_MapOverview_KRS") == 0);
					if (IsMapOvKB && !WantMapOv) continue;
					const bool IsSolOvKB = (E.KBId.size() > 21 &&
						E.KBId.compare(E.KBId.size() - 21, 21, "_SolutionOverview_KRS") == 0);
					if (IsSolOvKB && !WantSolOv) continue;
					unsigned int Score = 0;
					if (!E.KBId.empty() && E.KBId.find(Query) != std::string::npos) Score += 80;
					if (!E.Name.empty() && E.Name.find(Query) != std::string::npos) Score += 80;
					if (!E.EvalKeywords.empty() && E.EvalKeywords.find(Query) != std::string::npos) Score += 55;
					if (!E.EvalSummary.empty() && E.EvalSummary.find(Query) != std::string::npos) Score += 45;
					if (!E.EvalDomain.empty() && E.EvalDomain.find(Query) != std::string::npos) Score += 20;
					for (size_t B = 0; B < QBigrams.size(); ++B) {
						const std::string& Bg = QBigrams[B];
						if (Bg == "知识" || Bg == "识库") {
							if (E.Name.find(Bg) != std::string::npos) Score += 1;
							continue;
						}
						if (!E.Name.empty() && E.Name.find(Bg) != std::string::npos) Score += 12;
						if (!E.EvalSummary.empty() && E.EvalSummary.find(Bg) != std::string::npos) Score += 7;
						if (!E.EvalKeywords.empty() && E.EvalKeywords.find(Bg) != std::string::npos) Score += 5;
					}
					if (Score > BestScore) {
						BestScore = Score;
						Resolved = E.KBId;
					}
				}
				Ok = !Resolved.empty();
			}
		}

		ZeroElementFunction(EmptyElement, Range);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 3;
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		LcMakeUInt(Ok ? 1u : 0u, GetEleOrder(Range, LcSlot_0));
		LcMakeStream(Ok ? Resolved : Query, GetEleOrder(Range, LcSlot_1));
		LcMakeUInt(BestScore, GetEleOrder(Range, LcSlot_2));
		return true;
	}

	bool KBLifecycleQueuePushFunction(Element& Domain, Element& Range)
	{
		std::string Kind = LcReadStream(LcArgAt(Domain, LcSlot_0));
		std::string Target = LcReadStream(LcArgAt(Domain, LcSlot_1));
		unsigned int QSize = 0;
		if (!Kind.empty() && !Target.empty()) {
			std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
			KBLifecycleQueueItem Item;
			Item.ReqKind = Kind;
			Item.TargetKBId = Target;
			gLcReqQueue.push_back(Item);
			QSize = (unsigned int)gLcReqQueue.size();
		}
		LcMakeUInt(QSize, Range);
		return true;
	}

	bool KBLifecycleQueuePollFunction(Element& Domain, Element& Range)
	{
		(void)Domain;
		bool HasReq = false;
		KBLifecycleQueueItem Item;
		{
			std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
			if (!gLcReqQueue.empty()) {
				Item = gLcReqQueue.front();
				gLcReqQueue.pop_front();
				HasReq = true;
			}
		}
		ZeroElementFunction(EmptyElement, Range);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 3;
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		LcMakeUInt(HasReq ? 1u : 0u, GetEleOrder(Range, LcSlot_0));
		LcMakeStream(Item.ReqKind, GetEleOrder(Range, LcSlot_1));
		LcMakeStream(Item.TargetKBId, GetEleOrder(Range, LcSlot_2));
		return true;
	}

	// =========================================================================
	// 3. KBDepend_KRS (0x590000) Primitives
	// =========================================================================
	bool KBDependBuildTopoPlanFunction(Element& Domain, Element& Range)
	{
		std::string RootKB = LcReadStream(LcArgAt(Domain, LcSlot_0));
		unsigned int PlanId = 0, StepCount = 0;
		bool HasCycle = false, Ok = false;
		{
			std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
			LcEnsureCatalogLoadedLocked(false);
			int RootIdx = LcFindEntryIndexLocked(RootKB);
			if (RootIdx >= 0) {
				std::map<unsigned int, std::string> UidToId;
				for (size_t I = 0; I < gLcCatalogEntries.size(); ++I) {
					if (gLcCatalogEntries[I].AnchorUid != 0) {
						UidToId[gLcCatalogEntries[I].AnchorUid] = gLcCatalogEntries[I].KBId;
					}
				}
				KBTopoPlanState Plan;
				Plan.RootKBId = gLcCatalogEntries[(size_t)RootIdx].KBId;
				std::map<std::string, int> Color; // 0=unvisited, 1=visiting, 2=done

				struct DfsHelper {
					static void Visit(const std::string& CurId,
						const std::map<unsigned int, std::string>& UidMap,
						std::map<std::string, int>& Col,
						KBTopoPlanState& OutPlan)
					{
						if (OutPlan.HasCycle) return;
						int C = Col[CurId];
						if (C == 2) return;
						if (C == 1) { OutPlan.HasCycle = true; return; }
						Col[CurId] = 1;
						int Idx = LcFindEntryIndexLocked(CurId);
						if (Idx >= 0) {
							const KBCatalogEntryView& E = gLcCatalogEntries[(size_t)Idx];
							std::vector<std::string> Deps = E.DependKBIds;
							for (size_t D = 0; D < E.Depends.size(); ++D) {
								auto It = UidMap.find(E.Depends[D]);
								if (It != UidMap.end() &&
									std::find(Deps.begin(), Deps.end(), It->second) == Deps.end()) {
									Deps.push_back(It->second);
								}
							}
							for (size_t D = 0; D < Deps.size(); ++D) {
								if (!Deps[D].empty() && Deps[D] != CurId) {
									Visit(Deps[D], UidMap, Col, OutPlan);
								}
							}
						}
						Col[CurId] = 2;
						OutPlan.OrderedKBIds.push_back(CurId);
					}
				};

				DfsHelper::Visit(Plan.RootKBId, UidToId, Color, Plan);
				HasCycle = Plan.HasCycle;
				if (!HasCycle && !Plan.OrderedKBIds.empty()) {
					PlanId = gLcNextPlanId++;
					StepCount = (unsigned int)Plan.OrderedKBIds.size();
					gLcTopoPlans[PlanId] = Plan;
					Ok = true;
				}
			}
		}

		ZeroElementFunction(EmptyElement, Range);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 4;
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		LcMakeUInt(Ok ? 1u : 0u, GetEleOrder(Range, LcSlot_0));
		LcMakeUInt(PlanId, GetEleOrder(Range, LcSlot_1));
		LcMakeUInt(StepCount, GetEleOrder(Range, LcSlot_2));
		LcMakeUInt(HasCycle ? 1u : 0u, GetEleOrder(Range, LcSlot_3));
		return true;
	}

	bool KBDependPlanNextFunction(Element& Domain, Element& Range)
	{
		unsigned int PlanId = LcReadUInt(LcArgAt(Domain, LcSlot_0), 0);
		unsigned int Cursor = LcReadUInt(LcArgAt(Domain, LcSlot_1), 0);
		bool HasCur = false, IsTail = true;
		std::string CurKB;
		unsigned int NextCur = Cursor;
		{
			std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
			LcEnsureCatalogLoadedLocked(false);
			auto It = gLcTopoPlans.find(PlanId);
			if (It != gLcTopoPlans.end() && !It->second.OrderedKBIds.empty()) {
				const std::vector<std::string>& Ord = It->second.OrderedKBIds;
				if (Cursor >= 9999u || Cursor + 1 >= Ord.size()) {
					HasCur = true;
					CurKB = Ord.back();
					IsTail = true;
					NextCur = (unsigned int)Ord.size();
				}
				else if (Cursor == 0 && Ord.size() > 1) {
					HasCur = true;
					IsTail = false;
					CurKB = Ord[0];
					NextCur = 1u;
					for (size_t K = 0; K + 1 < Ord.size(); ++K) {
						int EIdx = LcFindEntryIndexLocked(Ord[K]);
						if (EIdx >= 0 && !gLcCatalogEntries[(size_t)EIdx].IsMounted) {
							CurKB = Ord[K];
							NextCur = (unsigned int)(K + 1);
							break;
						}
					}
				}
				else {
					HasCur = true;
					CurKB = Ord[Cursor];
					IsTail = (Cursor + 1 >= Ord.size());
					NextCur = Cursor + 1;
				}
			}
		}

		ZeroElementFunction(EmptyElement, Range);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 5;
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		LcMakeUInt(HasCur ? 1u : 0u, GetEleOrder(Range, LcSlot_0));
		LcMakeStream(CurKB, GetEleOrder(Range, LcSlot_1));
		LcMakeUInt(IsTail ? 1u : 0u, GetEleOrder(Range, LcSlot_2));
		LcMakeUInt(NextCur, GetEleOrder(Range, LcSlot_3));
		LcMakeStream(IsTail ? "TailSelf" : "MoreDeps", GetEleOrder(Range, LcSlot_4));
		return true;
	}

	bool KBDependCheckReverseRefsFunction(Element& Domain, Element& Range)
	{
		std::string KBId = LcReadStream(LcArgAt(Domain, LcSlot_0));
		unsigned int RefCount = 0;
		std::string FirstDep;
		{
			std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
			LcEnsureCatalogLoadedLocked(false);
			int Idx = LcFindEntryIndexLocked(KBId);
			if (Idx >= 0) {
				const KBCatalogEntryView& Target = gLcCatalogEntries[(size_t)Idx];
				RefCount = Target.ActiveRefCount;
				for (size_t I = 0; I < gLcCatalogEntries.size(); ++I) {
					if ((int)I == Idx || !gLcCatalogEntries[I].IsMounted) continue;
					const KBCatalogEntryView& Up = gLcCatalogEntries[I];
					bool Hit = (std::find(Up.DependKBIds.begin(), Up.DependKBIds.end(), Target.KBId) != Up.DependKBIds.end()) ||
						(Target.AnchorUid != 0 && std::find(Up.Depends.begin(), Up.Depends.end(), Target.AnchorUid) != Up.Depends.end());
					if (Hit) {
						FirstDep = Up.KBId;
						break;
					}
				}
			}
		}

		ZeroElementFunction(EmptyElement, Range);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 2;
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		LcMakeUInt(RefCount, GetEleOrder(Range, LcSlot_0));
		LcMakeStream(FirstDep, GetEleOrder(Range, LcSlot_1));
		return true;
	}

	static bool LcHostMountSingleKB(const std::string& KBId);
	static void LcReleaseKnownOrder(Element& Ord);

	bool KBDependReleasePlanFunction(Element& Domain, Element& Range)
	{
		unsigned int PlanId = LcReadUInt(LcArgAt(Domain, LcSlot_0), 0);
		std::vector<std::string> HotRestoreReverse;
		{
			std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
			auto It = gLcTopoPlans.find(PlanId);
			if (It != gLcTopoPlans.end()) {
				std::string RootKB = It->second.RootKBId;
				gLcTopoPlans.erase(It);
				auto HIt = gLcPendingHotRestoreDependents.find(RootKB);
				if (HIt != gLcPendingHotRestoreDependents.end()) {
					HotRestoreReverse = std::move(HIt->second);
					gLcPendingHotRestoreDependents.erase(HIt);
				}
			}
		}
		// If this KBLoadRequest was the reload tail of a hot update on a lower-layer KB,
		// re-mount all cascade-unloaded upper dependents in forward topological order (reverse of leaf-first unload).
		for (auto RIt = HotRestoreReverse.rbegin(); RIt != HotRestoreReverse.rend(); ++RIt) {
			if (!RIt->empty()) {
				LcHostMountSingleKB(*RIt);
			}
		}
		LcMakeUInt(1u, Range);
		return true;
	}

	bool KBDependDrainMidPrereqsFunction(Element& Domain, Element& Range)
	{
		Element& EngineArg = LcArgAt(Domain, LcSlot_0);
		unsigned int PlanId = LcReadUInt(LcArgAt(Domain, LcSlot_1), 0);
		if (PlanId == 0) PlanId = LcReadUInt(EngineArg, 0);

		std::vector<std::string> Prereqs;
		{
			std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
			auto It = gLcTopoPlans.find(PlanId);
			if (It != gLcTopoPlans.end() && It->second.OrderedKBIds.size() > 1) {
				for (size_t I = 0; I + 1 < It->second.OrderedKBIds.size(); ++I) {
					Prereqs.push_back(It->second.OrderedKBIds[I]);
				}
			}
		}

		unsigned int Drained = 0;
		for (size_t I = 0; I < Prereqs.size(); ++I) {
			const std::string& DepId = Prereqs[I];
			KBCatalogEntryView CurE;
			if (!KBLifecycleQueryEntryImpl(DepId, CurE)) continue;
			if (CurE.IsMounted) continue;
			if (!CurE.IsLocalized) {
				KBHostSyncResult PullRes;
				KBLifecycleHostSyncPullImpl(DepId, false, PullRes);
				if (!PullRes.Ok) continue;
				if (!KBLifecycleQueryEntryImpl(DepId, CurE) || !CurE.IsLocalized || CurE.IsMounted) {
					continue;
				}
			}
			bool HasDll = CurE.HasDll;
			bool HasSol = CurE.HasSolutions || CurE.HasBranchFilters;

			Element ArgId, R1, R2, R3, R4, R5, RegDom, UpDom, U;
			LcMakeStream(DepId, ArgId);
			KBEntryAllocContextFunction(ArgId, R1);
			LcReleaseKnownOrder(R1);
			KBEntryLoadIntentionalityFunction(ArgId, R2);
			LcReleaseKnownOrder(R2);
			if (HasDll) {
				KBEntryLoadPluginDllFunction(ArgId, R3);
				LcReleaseKnownOrder(R3);
			}
			if (HasSol) {
				NewUIntElementFunction(EmptyElement, U);
				GetUIntElement(U) = 2;
				UIntNewElementOrderFunction(U, RegDom);
				ReleaseElementFunction(EmptyElement, U);
				if (!NullElementSetTest(EngineArg, NullElementSet) &&
					KRSPollingDrivenZeroTest(EngineArg, KRSPollingDrivenZero)) {
					GetEleOrder(RegDom, LcSlot_0) |= EngineArg;
				}
				LcMakeStream(DepId, GetEleOrder(RegDom, LcSlot_1));
				KBEntryRegisterSolutionsFunction(RegDom, R4);
				ZeroElementFunction(EmptyElement, GetEleOrder(RegDom, LcSlot_0));
				LcReleaseKnownOrder(RegDom);
				LcReleaseKnownOrder(R4);
			}
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = 4;
			UIntNewElementOrderFunction(U, UpDom);
			ReleaseElementFunction(EmptyElement, U);
			LcMakeStream(DepId, GetEleOrder(UpDom, LcSlot_0));
			LcMakeUInt(1u, GetEleOrder(UpDom, LcSlot_1));
			LcMakeUInt(1u, GetEleOrder(UpDom, LcSlot_2));
			LcMakeUInt(0u, GetEleOrder(UpDom, LcSlot_3));
			KBEntryUpsertStateFunction(UpDom, R5);
			LcReleaseKnownOrder(UpDom);
			LcReleaseKnownOrder(R5);
			ReleaseElementFunction(EmptyElement, ArgId);
			++Drained;
		}
		LcMakeUInt(Drained, Range);
		return true;
	}

	// =========================================================================
	// 4. KBComm_KRS (0x5A0000) Primitives
	// =========================================================================
	bool KBCommPackVerifyFunction(Element& Domain, Element& Range)
	{
		std::string StagingPath = LcReadStream(LcArgAt(Domain, LcSlot_0));
		std::string ExpectedSha = LcReadStream(LcArgAt(Domain, LcSlot_1));

		DWORD Attr = GetFileAttributesA(StagingPath.c_str());
		std::string ActualSha;
		bool Ok = false;
		if (Attr != INVALID_FILE_ATTRIBUTES) {
			if ((Attr & FILE_ATTRIBUTE_DIRECTORY) != 0) {
				ActualSha = KBLifecycleComputeDirManifestSha256(StagingPath);
			}
			else {
				ActualSha = Sha256FileHex(StagingPath);
			}
			if (!ActualSha.empty()) {
				Ok = ExpectedSha.empty() || ExpectedSha == "-" || (ActualSha == ExpectedSha);
			}
		}

		ZeroElementFunction(EmptyElement, Range);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 2;
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		LcMakeUInt(Ok ? 1u : 0u, GetEleOrder(Range, LcSlot_0));
		LcMakeStream(ActualSha, GetEleOrder(Range, LcSlot_1));
		return true;
	}

	bool KBGitPingFunction(Element& Domain, Element& Range)
	{
		(void)Domain;
		KBSyncRouteCfg Cfg = LcLoadRouteCfg();
		bool Reachable = LcGitProbe(Cfg);
		LcMakeUInt(Reachable ? 1u : 0u, Range);
		return true;
	}

	bool KBGitTransferRosterFunction(Element& Domain, Element& Range)
	{
		(void)Domain;
		KBSyncRouteCfg Cfg = LcLoadRouteCfg();
		std::string DestFile = LcStagingRoot() + "\\kb_catalog.remote.json";
		std::string WorkTmp = LcGitTempWorkRoot() + "\\_git_roster_work";
		LcRemoveDirectoryRecursive(WorkTmp);
		LcEnsureDirectoryRecursive(LcGitTempWorkRoot());
		LcEnsureDirectoryRecursive(LcStagingRoot());

		bool Ok = false;
		std::string Sha;
		if (Cfg.GitEnabled && !Cfg.GitRepoUrl.empty()) {
			std::string Repo = LcResolveRelPathFromCwd(Cfg.GitRepoUrl);
			bool IsRemote = LcIsRemoteGitUrl(Repo);
			DWORD ExitCode = 1;
			std::string CloneCmd = IsRemote
				? (std::string("git -c core.autocrlf=false clone --depth 1 --filter=blob:none --no-checkout \"") + Repo + "\" \"" + WorkTmp + "\"")
				: (std::string("git -c core.autocrlf=false clone --no-checkout \"") + Repo + "\" \"" + WorkTmp + "\"");
			if (LcRunProcessWithTimeout(CloneCmd, IsRemote ? 45000 : 20000, ExitCode)) {
				LcRunProcessWithTimeout(std::string("git -C \"") + WorkTmp + "\" sparse-checkout init --no-cone", 10000, ExitCode);
				LcRunProcessWithTimeout(std::string("git -C \"") + WorkTmp + "\" sparse-checkout set \"/" + Cfg.GitRosterPath + "\"", 10000, ExitCode);
				if (LcRunProcessWithTimeout(std::string("git -C \"") + WorkTmp + "\" checkout", IsRemote ? 35000 : 15000, ExitCode)) {
					std::string Pulled = WorkTmp + "\\" + Cfg.GitRosterPath;
					if (CopyFileA(Pulled.c_str(), DestFile.c_str(), FALSE)) {
						Sha = Sha256FileHex(DestFile);
						Ok = !Sha.empty();
					}
				}
			}
			LcRemoveDirectoryRecursive(WorkTmp);
		}

		ZeroElementFunction(EmptyElement, Range);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 3;
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		LcMakeUInt(Ok ? 1u : 0u, GetEleOrder(Range, LcSlot_0));
		LcMakeStream(DestFile, GetEleOrder(Range, LcSlot_1));
		LcMakeStream(Sha, GetEleOrder(Range, LcSlot_2));
		return true;
	}

	bool KBGitTransferSingleKBFunction(Element& Domain, Element& Range)
	{
		std::string KBId = LcReadStream(LcArgAt(Domain, LcSlot_0));
		KBSyncRouteCfg Cfg = LcLoadRouteCfg();
		std::string DestDir = LcStagingRoot() + "\\" + KBId;
		std::string ExtraDir = LcStagingRoot() + "\\_pkg_extra_" + KBId;
		std::string WorkTmp = LcGitTempWorkRoot() + "\\_git_kb_work_" + KBId;
		LcRemoveDirectoryRecursive(WorkTmp);
		LcRemoveDirectoryRecursive(DestDir);
		LcRemoveDirectoryRecursive(ExtraDir);
		LcEnsureDirectoryRecursive(LcGitTempWorkRoot());
		LcEnsureDirectoryRecursive(LcStagingRoot());

		bool Ok = false;
		std::string Sha;
		if (!KBId.empty() && Cfg.GitEnabled && !Cfg.GitRepoUrl.empty()) {
			std::string Repo = LcResolveRelPathFromCwd(Cfg.GitRepoUrl);
			bool IsRemote = LcIsRemoteGitUrl(Repo);
			std::string StagingRoster = LcStagingRoot() + "\\kb_catalog.remote.json";

			// Ensure remote roster exists in staging when pulling from a remote URL
			if (IsRemote && GetFileAttributesA(StagingRoster.c_str()) == INVALID_FILE_ATTRIBUTES) {
				Element DummyDom, DummyRng;
				KBGitTransferRosterFunction(DummyDom, DummyRng);
				if (DummyRng.KeySpace != nullptr && GetEleOrderSize(DummyRng) >= 3) {
					for (unsigned int I = 0; I < GetEleOrderSize(DummyRng); ++I) {
						ReleaseElementFunction(EmptyElement, GetEleOrder(DummyRng, I));
					}
				}
				ReleaseElementFunction(EmptyElement, DummyRng);
			}

			// 1) Try standard GitHub Release .krs.zip package download if release URL or tag/asset is present
			KBCatalogEntryView Meta;
			bool HaveMeta = LcRemoteRosterHasKB(StagingRoster, KBId, &Meta);
			if (!HaveMeta) {
				HaveMeta = KBLifecycleQueryEntryImpl(KBId, Meta);
			}
			std::string AssetUrl = HaveMeta ? Meta.ReleaseAssetUrl : std::string();
			if (AssetUrl.empty() && HaveMeta && !Meta.ReleaseTag.empty() && !Meta.ReleaseAssetName.empty()) {
				AssetUrl = LcDeriveGitHubReleaseUrl(Repo, Meta.ReleaseTag, Meta.ReleaseAssetName);
			}
			if (AssetUrl.empty()) {
				std::cout << "[KBComm] no releaseAssetUrl for " << KBId << " (haveMeta=" << (HaveMeta ? 1 : 0) << ")\n";
			}
			else {
				LcEnsureDirectoryRecursive(WorkTmp);
				std::string ZipFile = WorkTmp + "\\" + KBId + ".krs.zip";
				bool GotZip = false;
				if (AssetUrl.find("://") == std::string::npos) {
					GotZip = (CopyFileA(AssetUrl.c_str(), ZipFile.c_str(), FALSE) != FALSE);
				}
				else {
					DWORD CurlExit = 1;
					std::string CurlCmd = std::string("curl.exe -fsSL --ssl-no-revoke --retry 2 --connect-timeout 20 -o \"") +
						ZipFile + "\" \"" + AssetUrl + "\"";
					GotZip = LcRunProcessWithTimeout(CurlCmd, 90000, CurlExit);
					if (!GotZip) {
						std::cout << "[KBComm] curl exit=" << CurlExit << " url=" << AssetUrl << "; trying python fallback\n";
						std::string PyDlCmd = std::string(
							"python -X utf8 -c \"import sys,os,subprocess,urllib.request; "
							"p=os.environ.get('HTTPS_PROXY') or os.environ.get('HTTP_PROXY') or "
							"subprocess.run(['git','config','--get','https.proxy'],capture_output=True,text=True).stdout.strip(); "
							"op=urllib.request.build_opener(urllib.request.ProxyHandler({'http':p,'https':p})) if p else urllib.request.build_opener(); "
							"r=op.open(urllib.request.Request(sys.argv[1],headers={'User-Agent':'Q_A_KBComm/1.0'}),timeout=60); "
							"open(sys.argv[2],'wb').write(r.read())\" \"") + AssetUrl + "\" \"" + ZipFile + "\"";
						GotZip = LcRunProcessWithTimeout(PyDlCmd, 90000, CurlExit);
					}
				}
				if (GotZip) {
					Ok = LcUnpackKrsZipToStaging(ZipFile, Meta.PackageSha256, KBId, DestDir, Sha);
				}
			}

			// 2) Fallback: Git sparse-checkout of packages/<KBId> (supports local bare test repos & sparse packages)
			if (!Ok) {
				LcRemoveDirectoryRecursive(WorkTmp);
				std::string SparseSub = Cfg.GitPackagesPrefix + "/" + KBId;
				DWORD ExitCode = 1;
				std::string CloneCmd = IsRemote
					? (std::string("git -c core.autocrlf=false clone --depth 1 --filter=blob:none --no-checkout \"") + Repo + "\" \"" + WorkTmp + "\"")
					: (std::string("git -c core.autocrlf=false clone --no-checkout \"") + Repo + "\" \"" + WorkTmp + "\"");
				if (LcRunProcessWithTimeout(CloneCmd, IsRemote ? 45000 : 20000, ExitCode)) {
					LcRunProcessWithTimeout(std::string("git -C \"") + WorkTmp + "\" sparse-checkout init --cone", 10000, ExitCode);
					LcRunProcessWithTimeout(std::string("git -C \"") + WorkTmp + "\" sparse-checkout set \"" + SparseSub + "\"", 10000, ExitCode);
					if (LcRunProcessWithTimeout(std::string("git -C \"") + WorkTmp + "\" checkout", IsRemote ? 35000 : 15000, ExitCode)) {
						std::string SrcSub = WorkTmp + "\\" + Cfg.GitPackagesPrefix + "\\" + KBId;
						std::string SrcZip = SrcSub + ".krs.zip";
						if (GetFileAttributesA(SrcZip.c_str()) != INVALID_FILE_ATTRIBUTES) {
							Ok = LcUnpackKrsZipToStaging(SrcZip, Meta.PackageSha256, KBId, DestDir, Sha);
						}
						else if (LcCopyDirectoryRecursive(SrcSub, DestDir)) {
							Sha = KBLifecycleComputeDirManifestSha256(DestDir);
							Ok = !Sha.empty();
						}
					}
				}
			}
			LcRemoveDirectoryRecursive(WorkTmp);
		}

		ZeroElementFunction(EmptyElement, Range);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 3;
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		LcMakeUInt(Ok ? 1u : 0u, GetEleOrder(Range, LcSlot_0));
		LcMakeStream(DestDir, GetEleOrder(Range, LcSlot_1));
		LcMakeStream(Sha, GetEleOrder(Range, LcSlot_2));
		return true;
	}

	bool KBServerPingFunction(Element& Domain, Element& Range)
	{
		(void)Domain;
		KBSyncRouteCfg Cfg = LcLoadRouteCfg();
		bool Reachable = LcServerProbe(Cfg);
		LcMakeUInt(Reachable ? 1u : 0u, Range);
		return true;
	}

	bool KBServerTransferRosterFunction(Element& Domain, Element& Range)
	{
		(void)Domain;
		KBSyncRouteCfg Cfg = LcLoadRouteCfg();
		std::string DestFile = LcStagingRoot() + "\\kb_catalog.remote.json";
		LcEnsureDirectoryRecursive(LcStagingRoot());

		bool Ok = false;
		std::string Sha;
		if (LcServerProbe(Cfg)) {
			std::string Ep = LcResolveRelPathFromCwd(Cfg.ServerEndpoint);
			std::string Src = Ep + "\\" + Cfg.ServerRosterPath;
			if (CopyFileA(Src.c_str(), DestFile.c_str(), FALSE)) {
				Sha = Sha256FileHex(DestFile);
				Ok = !Sha.empty();
			}
		}

		ZeroElementFunction(EmptyElement, Range);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 3;
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		LcMakeUInt(Ok ? 1u : 0u, GetEleOrder(Range, LcSlot_0));
		LcMakeStream(DestFile, GetEleOrder(Range, LcSlot_1));
		LcMakeStream(Sha, GetEleOrder(Range, LcSlot_2));
		return true;
	}

	bool KBServerTransferSingleKBFunction(Element& Domain, Element& Range)
	{
		std::string KBId = LcReadStream(LcArgAt(Domain, LcSlot_0));
		KBSyncRouteCfg Cfg = LcLoadRouteCfg();
		std::string DestDir = LcStagingRoot() + "\\" + KBId;
		std::string ExtraDir = LcStagingRoot() + "\\_pkg_extra_" + KBId;
		LcRemoveDirectoryRecursive(DestDir);
		LcRemoveDirectoryRecursive(ExtraDir);
		LcEnsureDirectoryRecursive(LcStagingRoot());

		bool Ok = false;
		std::string Sha;
		if (!KBId.empty() && LcServerProbe(Cfg)) {
			std::string Ep = LcResolveRelPathFromCwd(Cfg.ServerEndpoint);
			KBCatalogEntryView Meta;
			bool HaveMeta = LcRemoteRosterHasKB(Ep + "\\" + Cfg.ServerRosterPath, KBId, &Meta);
			if (!HaveMeta) {
				HaveMeta = LcRemoteRosterHasKB(LcStagingRoot() + "\\kb_catalog.remote.json", KBId, &Meta);
			}
			if (!HaveMeta) {
				HaveMeta = KBLifecycleQueryEntryImpl(KBId, Meta);
			}

			std::vector<std::string> ZipCandidates;
			if (HaveMeta && !Meta.ReleaseAssetName.empty()) {
				ZipCandidates.push_back(Ep + "\\releases\\" + Meta.ReleaseAssetName);
			}
			ZipCandidates.push_back(Ep + "\\releases\\" + KBId + ".krs.zip");
			ZipCandidates.push_back(Ep + "\\" + Cfg.ServerPackagesPrefix + "\\" + KBId + ".krs.zip");

			for (size_t Z = 0; Z < ZipCandidates.size(); ++Z) {
				if (GetFileAttributesA(ZipCandidates[Z].c_str()) != INVALID_FILE_ATTRIBUTES) {
					if (LcUnpackKrsZipToStaging(ZipCandidates[Z], HaveMeta ? Meta.PackageSha256 : std::string(),
						KBId, DestDir, Sha)) {
						Ok = true;
						break;
					}
				}
			}

			if (!Ok) {
				std::string SrcDir = Ep + "\\" + Cfg.ServerPackagesPrefix + "\\" + KBId;
				if (LcCopyDirectoryRecursive(SrcDir, DestDir)) {
					Sha = KBLifecycleComputeDirManifestSha256(DestDir);
					Ok = !Sha.empty();
				}
			}
		}

		ZeroElementFunction(EmptyElement, Range);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 3;
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		LcMakeUInt(Ok ? 1u : 0u, GetEleOrder(Range, LcSlot_0));
		LcMakeStream(DestDir, GetEleOrder(Range, LcSlot_1));
		LcMakeStream(Sha, GetEleOrder(Range, LcSlot_2));
		return true;
	}

	// =========================================================================
	// 5. KBSync_KRS (0x5B0000) Primitives
	// =========================================================================
	bool KBSyncEvalPrimaryRouteFunction(Element& Domain, Element& Range)
	{
		std::string Target = LcReadStream(LcArgAt(Domain, LcSlot_0));
		KBSyncRouteCfg Cfg = LcLoadRouteCfg();
		std::string Pick = "primary_fail";
		if (Cfg.PrimaryChannel == "git") {
			if (LcGitProbe(Cfg)) Pick = "git";
		}
		else if (Cfg.PrimaryChannel == "server") {
			if (LcServerProbe(Cfg)) Pick = "server";
		}
		(void)Target;
		LcMakeStream(Pick, Range);
		return true;
	}

	bool KBSyncEvalInvertedRouteFunction(Element& Domain, Element& Range)
	{
		std::string Target = LcReadStream(LcArgAt(Domain, LcSlot_0));
		unsigned int PrimaryOk = LcReadUInt(LcArgAt(Domain, LcSlot_1), 0);
		(void)Target;
		if (PrimaryOk != 0) {
			LcMakeStream("skip_ok", Range);
			return true;
		}
		KBSyncRouteCfg Cfg = LcLoadRouteCfg();
		std::string Inverted = (Cfg.PrimaryChannel == "git") ? "server" : "git";
		std::string Pick = "terminal_error";
		if (Inverted == "server" && LcServerProbe(Cfg)) {
			Pick = "server";
		}
		else if (Inverted == "git" && LcGitProbe(Cfg)) {
			Pick = "git";
		}
		LcMakeStream(Pick, Range);
		return true;
	}

	bool KBSyncAtomicCommitKBFunction(Element& Domain, Element& Range)
	{
		std::string KBId = LcReadStream(LcArgAt(Domain, LcSlot_0));
		unsigned int PullOk = LcReadUInt(LcArgAt(Domain, LcSlot_1), 0);
		if (PullOk == 0 || KBId.empty()) {
			LcMakeUInt(500u, Range);
			return true;
		}

		std::string StageDir = LcStagingRoot() + "\\" + KBId;
		std::string TargetDir = LcResolveDataRoot() + "\\" + KBId;
		std::string BackupDir = LcStagingRoot() + "\\_bak_" + KBId;
		DWORD StageAttr = GetFileAttributesA(StageDir.c_str());
		if (StageAttr == INVALID_FILE_ATTRIBUTES || (StageAttr & FILE_ATTRIBUTE_DIRECTORY) == 0) {
			LcMakeUInt(500u, Range);
			return true;
		}

		LcRemoveDirectoryRecursive(BackupDir);
		bool HadOld = (GetFileAttributesA(TargetDir.c_str()) != INVALID_FILE_ATTRIBUTES);
		if (HadOld) {
			LcCopyDirectoryRecursive(TargetDir, BackupDir);
			LcRemoveDirectoryRecursive(TargetDir);
		}
		bool Committed = LcCopyDirectoryRecursive(StageDir, TargetDir);
		if (!Committed && HadOld) {
			LcCopyDirectoryRecursive(BackupDir, TargetDir);
		}
		LcRemoveDirectoryRecursive(BackupDir);

		if (Committed) {
			// Install any companion package payloads (global KRS_Solution scripts & plugin DLLs)
			std::string ExtraDir = LcStagingRoot() + "\\_pkg_extra_" + KBId;
			if (GetFileAttributesA(ExtraDir.c_str()) != INVALID_FILE_ATTRIBUTES) {
				std::string ExtraSols = ExtraDir + "\\krs_solutions";
				if (GetFileAttributesA(ExtraSols.c_str()) != INVALID_FILE_ATTRIBUTES) {
					LcCopyDirectoryRecursive(ExtraSols, LcResolveDataRoot() + "\\Data\\KRS_Solution");
				}
				std::string ExtraDlls = ExtraDir + "\\bin\\x64\\Debug";
				if (GetFileAttributesA(ExtraDlls.c_str()) != INVALID_FILE_ATTRIBUTES) {
					LcCopyDirectoryRecursive(ExtraDlls, LcResolveRuntimeDebugDllDir());
				}
				LcRemoveDirectoryRecursive(ExtraDir);
			}

			std::string NewSha = KBLifecycleComputeDirManifestSha256(TargetDir);
			std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
			LcEnsureCatalogLoadedLocked(false);
			KBCatalogEntryView RemoteMeta;
			std::string RemoteRoster = LcStagingRoot() + "\\kb_catalog.remote.json";
			bool HaveRemoteMeta = LcRemoteRosterHasKB(RemoteRoster, KBId, &RemoteMeta);
			int Idx = LcFindEntryIndexLocked(KBId);
			if (Idx >= 0) {
				KBCatalogEntryView& E = gLcCatalogEntries[(size_t)Idx];
				E.IsLocalized = true;
				if (!NewSha.empty()) E.ManifestSha256 = NewSha;
				if (HaveRemoteMeta) {
					E.Rev = RemoteMeta.Rev;
					E.Semver = RemoteMeta.Semver;
					if (!RemoteMeta.PackageSha256.empty()) E.PackageSha256 = RemoteMeta.PackageSha256;
					if (!RemoteMeta.ReleaseTag.empty()) E.ReleaseTag = RemoteMeta.ReleaseTag;
					if (!RemoteMeta.ReleaseAssetName.empty()) E.ReleaseAssetName = RemoteMeta.ReleaseAssetName;
					if (!RemoteMeta.ReleaseAssetUrl.empty()) E.ReleaseAssetUrl = RemoteMeta.ReleaseAssetUrl;
					if (!RemoteMeta.SourcePath.empty()) E.SourcePath = RemoteMeta.SourcePath;
					E.HasDll = RemoteMeta.HasDll;
					if (!RemoteMeta.DllPath.empty()) E.DllPath = RemoteMeta.DllPath;
					E.HasSolutions = RemoteMeta.HasSolutions;
					E.HasBranchFilters = RemoteMeta.HasBranchFilters;
					if (!RemoteMeta.LoadProfile.empty()) E.LoadProfile = RemoteMeta.LoadProfile;
				}
			}
			else if (HaveRemoteMeta) {
				RemoteMeta.IsLocalized = true;
				if (!NewSha.empty()) RemoteMeta.ManifestSha256 = NewSha;
				gLcCatalogEntries.push_back(RemoteMeta);
			}
			BootstrapInvalidateSegFolderCache(0);
			LcSaveCatalogLocked();
		}

		LcMakeUInt(Committed ? 1u : 500u, Range);
		return true;
	}

	bool KBSyncCommitRosterFunction(Element& Domain, Element& Range)
	{
		unsigned int PullOk = LcReadUInt(LcArgAt(Domain, LcSlot_0), 0);
		if (PullOk == 0) {
			LcMakeUInt(500u, Range);
			return true;
		}
		std::string RemoteRoster = LcStagingRoot() + "\\kb_catalog.remote.json";
		std::ifstream In(RemoteRoster.c_str(), std::ios::in | std::ios::binary);
		if (!In.is_open()) {
			LcMakeUInt(500u, Range);
			return true;
		}
		std::string Content((std::istreambuf_iterator<char>(In)), std::istreambuf_iterator<char>());
		In.close();
		std::vector<KBCatalogEntryView> RemoteEntries;
		if (!LcParseCatalogBuffer(Content, RemoteEntries)) {
			LcMakeUInt(500u, Range);
			return true;
		}

		{
			std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
			LcEnsureCatalogLoadedLocked(false);
			for (size_t R = 0; R < RemoteEntries.size(); ++R) {
				const KBCatalogEntryView& RE = RemoteEntries[R];
				int Idx = LcFindEntryIndexLocked(RE.KBId);
				if (Idx < 0) {
					KBCatalogEntryView NewE = RE;
					NewE.IsSeed = false;
					NewE.IsLocalized = false;
					NewE.AutoMount = false;
					gLcCatalogEntries.push_back(NewE);
				}
				else {
					KBCatalogEntryView& Loc = gLcCatalogEntries[(size_t)Idx];
					if (!Loc.IsSeed) {
						if (!RE.PackageSha256.empty()) Loc.PackageSha256 = RE.PackageSha256;
						if (!RE.ReleaseTag.empty()) Loc.ReleaseTag = RE.ReleaseTag;
						if (!RE.ReleaseAssetName.empty()) Loc.ReleaseAssetName = RE.ReleaseAssetName;
						if (!RE.ReleaseAssetUrl.empty()) Loc.ReleaseAssetUrl = RE.ReleaseAssetUrl;
						if (!RE.SourcePath.empty()) Loc.SourcePath = RE.SourcePath;
						if (!Loc.IsLocalized) {
							Loc.Rev = RE.Rev;
							Loc.Semver = RE.Semver;
							Loc.ManifestSha256 = RE.ManifestSha256;
							Loc.Depends = RE.Depends;
							Loc.DependKBIds = RE.DependKBIds;
							Loc.HasDll = RE.HasDll;
							Loc.DllPath = RE.DllPath;
							Loc.HasSolutions = RE.HasSolutions;
							Loc.HasBranchFilters = RE.HasBranchFilters;
							Loc.LoadProfile = RE.LoadProfile;
							if (!RE.EvalDomain.empty()) Loc.EvalDomain = RE.EvalDomain;
							if (!RE.EvalSummary.empty()) Loc.EvalSummary = RE.EvalSummary;
							if (!RE.EvalKeywords.empty()) Loc.EvalKeywords = RE.EvalKeywords;
						}
					}
				}
			}
			LcRefreshRuntimeStatesLocked();
			LcSaveCatalogLocked();
		}
		LcMakeUInt(1u, Range);
		return true;
	}

	// =========================================================================
	// 6. KBVersion_KRS (0x5C0000) Primitives
	// =========================================================================
	bool KBVersionCompareTargetFunction(Element& Domain, Element& Range)
	{
		std::string KBId = LcReadStream(LcArgAt(Domain, LcSlot_0));
		unsigned int Verdict = 0; // 0=UpToDate, 1=OutdatedNeedPull, 2=MissingLocal, 3=LocalAhead
		unsigned int LocalRev = 0, RemoteRev = 0, IsMounted = 0;
		std::string ActionTag = "UpToDate";

		{
			std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
			LcEnsureCatalogLoadedLocked(false);
			int Idx = LcFindEntryIndexLocked(KBId);
			KBCatalogEntryView RemoteE;
			bool HasRemote = LcRemoteRosterHasKB(LcStagingRoot() + "\\kb_catalog.remote.json", KBId, &RemoteE);
			if (Idx >= 0) {
				const KBCatalogEntryView& Loc = gLcCatalogEntries[(size_t)Idx];
				LocalRev = Loc.Rev;
				IsMounted = Loc.IsMounted ? 1u : 0u;
				if (!Loc.IsLocalized) {
					Verdict = 2u;
					RemoteRev = HasRemote ? RemoteE.Rev : Loc.Rev;
					ActionTag = "OutdatedCold";
				}
				else if (HasRemote) {
					RemoteRev = RemoteE.Rev;
					if (RemoteE.Rev > Loc.Rev ||
						(RemoteE.Rev == Loc.Rev && !RemoteE.ManifestSha256.empty() &&
							!Loc.ManifestSha256.empty() && RemoteE.ManifestSha256 != Loc.ManifestSha256)) {
						Verdict = 1u;
						ActionTag = Loc.IsMounted ? "OutdatedHot" : "OutdatedCold";
					}
					else if (Loc.Rev > RemoteE.Rev) {
						Verdict = 3u;
					}
				}
			}
			else if (HasRemote) {
				Verdict = 2u;
				RemoteRev = RemoteE.Rev;
				ActionTag = "OutdatedCold";
			}
		}

		ZeroElementFunction(EmptyElement, Range);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 5;
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		LcMakeUInt(Verdict, GetEleOrder(Range, LcSlot_0));
		LcMakeUInt(LocalRev, GetEleOrder(Range, LcSlot_1));
		LcMakeUInt(RemoteRev, GetEleOrder(Range, LcSlot_2));
		LcMakeUInt(IsMounted, GetEleOrder(Range, LcSlot_3));
		LcMakeStream(ActionTag, GetEleOrder(Range, LcSlot_4));
		return true;
	}

	bool KBVersionNextInstalledFunction(Element& Domain, Element& Range)
	{
		unsigned int Cursor = LcReadUInt(LcArgAt(Domain, LcSlot_0), 0);
		bool HasItem = false, IsTail = true;
		std::string KBId;
		unsigned int NextCur = Cursor;
		{
			std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
			LcEnsureCatalogLoadedLocked(false);
			std::vector<std::string> NonSeedIds;
			for (size_t I = 0; I < gLcCatalogEntries.size(); ++I) {
				if (!gLcCatalogEntries[I].IsSeed && gLcCatalogEntries[I].IsLocalized) {
					NonSeedIds.push_back(gLcCatalogEntries[I].KBId);
				}
			}
			if (Cursor < NonSeedIds.size()) {
				HasItem = true;
				KBId = NonSeedIds[Cursor];
				IsTail = (Cursor + 1 >= NonSeedIds.size());
				NextCur = Cursor + 1;
			}
		}

		ZeroElementFunction(EmptyElement, Range);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 4;
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		LcMakeUInt(HasItem ? 1u : 0u, GetEleOrder(Range, LcSlot_0));
		LcMakeStream(KBId, GetEleOrder(Range, LcSlot_1));
		LcMakeUInt(IsTail ? 1u : 0u, GetEleOrder(Range, LcSlot_2));
		LcMakeUInt(NextCur, GetEleOrder(Range, LcSlot_3));
		return true;
	}

	bool KBVersionSyncLocalStampFunction(Element& Domain, Element& Range)
	{
		std::string KBId = LcReadStream(LcArgAt(Domain, LcSlot_0));
		unsigned int OutRev = 0;
		{
			std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
			LcEnsureCatalogLoadedLocked(false);
			int Idx = LcFindEntryIndexLocked(KBId);
			if (Idx >= 0) {
				KBCatalogEntryView& Loc = gLcCatalogEntries[(size_t)Idx];
				KBCatalogEntryView RemoteE;
				if (LcRemoteRosterHasKB(LcStagingRoot() + "\\kb_catalog.remote.json", KBId, &RemoteE)) {
					Loc.Rev = RemoteE.Rev;
					Loc.Semver = RemoteE.Semver;
				}
				std::string Sha = KBLifecycleComputeDirManifestSha256(LcResolveKBPhysicalDir(Loc));
				if (!Sha.empty()) Loc.ManifestSha256 = Sha;
				OutRev = Loc.Rev;
				auto CIt = gLcLastCascadeDependents.find(KBId);
				if (CIt != gLcLastCascadeDependents.end() && !CIt->second.empty()) {
					gLcPendingHotRestoreDependents[KBId] = CIt->second;
				}
				LcSaveCatalogLocked();
			}
		}
		LcMakeUInt(OutRev, Range);
		return true;
	}

	// =========================================================================
	// 7. KBPublish_KRS (0x5D0000) Primitives
	// =========================================================================
	bool KBPublishValidateLocalFunction(Element& Domain, Element& Range)
	{
		std::string KBId = LcReadStream(LcArgAt(Domain, LcSlot_0));
		std::string DirPath = LcResolveDataRoot() + "\\" + KBId;
		std::string Sha = KBLifecycleComputeDirManifestSha256(DirPath);
		bool HasMerged = (GetFileAttributesA((DirPath + "\\merged.txt").c_str()) != INVALID_FILE_ATTRIBUTES);
		bool ValidOk = !KBId.empty() && !Sha.empty() && HasMerged;

		ZeroElementFunction(EmptyElement, Range);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 2;
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		LcMakeUInt(ValidOk ? 1u : 0u, GetEleOrder(Range, LcSlot_0));
		LcMakeStream(Sha, GetEleOrder(Range, LcSlot_1));
		return true;
	}

	bool KBPublishAllocOrBumpAnchorFunction(Element& Domain, Element& Range)
	{
		std::string KBId = LcReadStream(LcArgAt(Domain, LcSlot_0));
		std::string SemverHint = LcReadStream(LcArgAt(Domain, LcSlot_1));
		unsigned int AnchorUid = 0, OffU = 0, NewRev = 0;
		bool Ok = false;

		{
			std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
			LcEnsureCatalogLoadedLocked(false);
			std::string DirPath = LcResolveDataRoot() + "\\" + KBId;
			std::string Sha = KBLifecycleComputeDirManifestSha256(DirPath);
			if (!KBId.empty() && !Sha.empty()) {
				int Idx = LcFindEntryIndexLocked(KBId);
				if (Idx >= 0) {
					KBCatalogEntryView& E = gLcCatalogEntries[(size_t)Idx];
					AnchorUid = E.AnchorUid;
					OffU = E.ISIOffset;
					if (E.ManifestSha256 != Sha) {
						E.Rev += 1;
						E.ManifestSha256 = Sha;
					}
					if (!SemverHint.empty() && SemverHint != "-") E.Semver = SemverHint;
					{
						std::ifstream MetaIn((DirPath + "\\kb_meta.json").c_str(), std::ios::in | std::ios::binary);
						if (MetaIn.is_open()) {
							std::string MJ((std::istreambuf_iterator<char>(MetaIn)), std::istreambuf_iterator<char>());
							MetaIn.close();
							if (!MJ.empty()) {
								std::string MSum = LcJsonStr(MJ, 0, MJ.size(), "summary");
								if (!MSum.empty()) E.EvalSummary = MSum;
								std::string MKw = LcJsonStr(MJ, 0, MJ.size(), "keywordsText");
								if (!MKw.empty()) E.EvalKeywords = MKw;
								std::vector<unsigned int> NewDeps;
								std::vector<std::string> NewDepIds;
								LcJsonUIntVec(MJ, 0, MJ.size(), "depends", NewDeps);
								LcJsonStrVec(MJ, 0, MJ.size(), "dependKBIds", NewDepIds);
								if (!NewDepIds.empty()) E.DependKBIds = NewDepIds;
								if (!NewDeps.empty()) E.Depends = NewDeps;
								for (size_t D = 0; D < E.DependKBIds.size(); ++D) {
									int DIdx = LcFindEntryIndexLocked(E.DependKBIds[D]);
									if (DIdx >= 0 && gLcCatalogEntries[(size_t)DIdx].AnchorUid != 0) {
										unsigned int DUid = gLcCatalogEntries[(size_t)DIdx].AnchorUid;
										if (std::find(E.Depends.begin(), E.Depends.end(), DUid) == E.Depends.end()) {
											E.Depends.push_back(DUid);
										}
									}
								}
							}
						}
					}
					NewRev = E.Rev;
					Ok = LcSaveCatalogLocked();
				}
				else {
					unsigned int MaxAnchor = 68000u;
					std::set<unsigned int> UsedSegs;
					for (size_t I = 0; I < gLcCatalogEntries.size(); ++I) {
						if (gLcCatalogEntries[I].AnchorUid >= MaxAnchor) {
							MaxAnchor = gLcCatalogEntries[I].AnchorUid + 1u;
						}
						if (gLcCatalogEntries[I].ISIOffset != 0) {
							UsedSegs.insert(gLcCatalogEntries[I].ISIOffset & 0xFFFF0000u);
						}
					}
					// Probe ISIOffset from merged.txt header (native TLV [u32 sLen][sLen SI] or "KRSM")
					unsigned int DetectedOff = 0;
					bool MergedHasArchiveQuality = false;
					{
						std::ifstream Mf((DirPath + "\\merged.txt").c_str(), std::ios::in | std::ios::binary);
						if (Mf.is_open()) {
							std::string AllBytes((std::istreambuf_iterator<char>(Mf)), std::istreambuf_iterator<char>());
							Mf.close();
							if (AllBytes.size() >= 8) {
								size_t SiLenOff = 0;
								if (AllBytes.size() >= 12 && memcmp(AllBytes.data(), "KRSM", 4) == 0) {
									unsigned int Cnt = 0;
									memcpy(&Cnt, AllBytes.data() + 4, 4);
									SiLenOff = (Cnt > 0) ? 8 : AllBytes.size();
								}
								if (SiLenOff + 4 <= AllBytes.size()) {
									unsigned int SLen = 0;
									memcpy(&SLen, AllBytes.data() + SiLenOff, 4);
									if (SLen >= 1 && SLen <= 4 && SiLenOff + 4 + SLen <= AllBytes.size()) {
										Element SiBuf, UOut;
										NewUIntElementFunction(EmptyElement, UOut);
										GetUIntElement(UOut) = SLen;
										ResizeElementFunction(UOut, SiBuf);
										memcpy(SiBuf.KeySpace, AllBytes.data() + SiLenOff + 4, SLen);
										if (SuperIndexToUIntFunction(SiBuf, UOut)) {
											DetectedOff = GetUIntElement(UOut) & 0xFFFF0000u;
										}
										ReleaseElementFunction(EmptyElement, SiBuf);
										ReleaseElementFunction(EmptyElement, UOut);
									}
								}
								{
									Element UQ, Q27;
									NewUIntElementFunction(EmptyElement, UQ);
									GetUIntElement(UQ) = DetectedOff + 0x27u; // SA_SolutionInformationManager
									UIntToSuperIndexFunction(UQ, Q27);
									ReleaseElementFunction(EmptyElement, UQ);
									if (Q27.KeySpace != nullptr && Q27.Size > 0 && AllBytes.size() >= Q27.Size + 4u) {
										// 按 TLV 质性字段 [u32 Q27.Size][Q27] 精确匹配，避免 1 字节 0x27 在任意流内误匹配
										unsigned int QLen = Q27.Size;
										for (size_t P = 0; P + 4u + Q27.Size <= AllBytes.size(); ++P) {
											if (memcmp(AllBytes.data() + P, &QLen, 4u) == 0 &&
												memcmp(AllBytes.data() + P + 4u, Q27.KeySpace, Q27.Size) == 0) {
												MergedHasArchiveQuality = true;
												break;
											}
										}
									}
									ReleaseElementFunction(EmptyElement, Q27);
								}
							}
						}
					}
					// 新建/发布知识库默认采用 0 超索引起始地址（DetectedOff = 0，DictSI = 3）

					KBCatalogEntryView NewE;
					NewE.KBId = KBId;
					NewE.Name = KBId;
					NewE.IsSeed = false;
					NewE.AutoMount = false;
					NewE.AnchorUid = MaxAnchor;
					NewE.ISIOffset = DetectedOff;
					NewE.DictSI = DetectedOff + 3u;
					NewE.StorageKind = "merged";
					NewE.LocalFolder = std::string("..\\..\\KRS\\") + KBId;
					NewE.RelativeEntry = "merged.txt";
					NewE.HasBranchFilters = (GetFileAttributesA((DirPath + "\\branch_filters.txt").c_str()) != INVALID_FILE_ATTRIBUTES);
					NewE.HasSolutions = NewE.HasBranchFilters || MergedHasArchiveQuality ||
						(GetFileAttributesA((DirPath + "\\solutions").c_str()) != INVALID_FILE_ATTRIBUTES) ||
						(GetFileAttributesA((DirPath + "\\" + std::to_string(DetectedOff + 40u) + ".txt").c_str()) != INVALID_FILE_ATTRIBUTES);
					NewE.IsLocalized = true;
					NewE.LoadProfile = LcDetectLoadProfile(NewE);
					NewE.Rev = 1u;
					NewE.Semver = (!SemverHint.empty() && SemverHint != "-") ? SemverHint : "1.0.0";
					NewE.ManifestSha256 = Sha;
					NewE.OriginChannel = "published";
					NewE.EvalDomain = "dom.published";
					NewE.EvalSummary = std::string("Published knowledge base ") + KBId;
					NewE.EvalKeywords = KBId;
					{
						std::ifstream MetaIn((DirPath + "\\kb_meta.json").c_str(), std::ios::in | std::ios::binary);
						if (MetaIn.is_open()) {
							std::string MJ((std::istreambuf_iterator<char>(MetaIn)), std::istreambuf_iterator<char>());
							MetaIn.close();
							if (!MJ.empty()) {
								std::string MNm = LcJsonStr(MJ, 0, MJ.size(), "name");
								if (!MNm.empty()) NewE.Name = MNm;
								std::string MDom = LcJsonStr(MJ, 0, MJ.size(), "domain");
								if (!MDom.empty()) NewE.EvalDomain = MDom;
								std::string MSum = LcJsonStr(MJ, 0, MJ.size(), "summary");
								if (!MSum.empty()) NewE.EvalSummary = MSum;
								std::string MKw = LcJsonStr(MJ, 0, MJ.size(), "keywordsText");
								if (!MKw.empty()) NewE.EvalKeywords = MKw;
								LcJsonUIntVec(MJ, 0, MJ.size(), "depends", NewE.Depends);
								LcJsonStrVec(MJ, 0, MJ.size(), "dependKBIds", NewE.DependKBIds);
								for (size_t D = 0; D < NewE.DependKBIds.size(); ++D) {
									int DIdx = LcFindEntryIndexLocked(NewE.DependKBIds[D]);
									if (DIdx >= 0 && gLcCatalogEntries[(size_t)DIdx].AnchorUid != 0) {
										unsigned int DUid = gLcCatalogEntries[(size_t)DIdx].AnchorUid;
										if (std::find(NewE.Depends.begin(), NewE.Depends.end(), DUid) == NewE.Depends.end()) {
											NewE.Depends.push_back(DUid);
										}
									}
								}
							}
						}
					}
					gLcCatalogEntries.push_back(NewE);

					AnchorUid = NewE.AnchorUid;
					OffU = NewE.ISIOffset;
					NewRev = NewE.Rev;
					Ok = LcSaveCatalogLocked();
				}
			}
		}

		ZeroElementFunction(EmptyElement, Range);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 4;
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		LcMakeUInt(Ok ? 1u : 0u, GetEleOrder(Range, LcSlot_0));
		LcMakeUInt(AnchorUid, GetEleOrder(Range, LcSlot_1));
		LcMakeUInt(OffU, GetEleOrder(Range, LcSlot_2));
		LcMakeUInt(NewRev, GetEleOrder(Range, LcSlot_3));
		return true;
	}

	bool KBPublishExportToRegistryFunction(Element& Domain, Element& Range)
	{
		std::string KBId = LcReadStream(LcArgAt(Domain, LcSlot_0));
		KBSyncRouteCfg Cfg = LcLoadRouteCfg();
		bool Exported = false;
		bool NeedGitHubPublish = false;

		{
			std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
			LcEnsureCatalogLoadedLocked(false);
			int Idx = LcFindEntryIndexLocked(KBId);
			if (Idx >= 0) {
				const KBCatalogEntryView& E = gLcCatalogEntries[(size_t)Idx];
				std::string SrcDir = LcResolveKBPhysicalDir(E);
				// 1) Export sparse subdirectory package into Server share if local directory exists
				std::string SrvEp = LcResolveRelPathFromCwd(Cfg.ServerEndpoint);
				if (!SrvEp.empty() && SrvEp.find("://") == std::string::npos &&
					(Cfg.ServerEnabled || !LcIsRemoteGitUrl(Cfg.GitRepoUrl))) {
					LcEnsureDirectoryRecursive(SrvEp + "\\" + Cfg.ServerPackagesPrefix);
					std::string SrvPkg = SrvEp + "\\" + Cfg.ServerPackagesPrefix + "\\" + KBId;
					LcRemoveDirectoryRecursive(SrvPkg);
					if (LcCopyDirectoryRecursive(SrcDir, SrvPkg)) {
						std::string SrvRoster = SrvEp + "\\" + Cfg.ServerRosterPath;
						std::vector<KBCatalogEntryView> RList;
						{
							std::ifstream RIn(SrvRoster.c_str(), std::ios::in | std::ios::binary);
							if (RIn.is_open()) {
								std::string RC((std::istreambuf_iterator<char>(RIn)), std::istreambuf_iterator<char>());
								RIn.close();
								LcParseCatalogBuffer(RC, RList);
							}
						}
						bool Updated = false;
						for (size_t R = 0; R < RList.size(); ++R) {
							if (RList[R].KBId == E.KBId) { RList[R] = E; Updated = true; break; }
						}
						if (!Updated) RList.push_back(E);
						LcAtomicWriteFile(SrvRoster, LcSerializeCatalogBuffer(RList));
						Exported = true;
					}
				}

				if (Cfg.GitEnabled && Cfg.GitRepoUrl.find("github.com") != std::string::npos) {
					NeedGitHubPublish = true;
				}
				else if (!Exported) {
					Exported = true;
				}
			}
		}

		// 2) If Git route targets GitHub, invoke kb_github_publisher.py to push source code + upload Release .krs.zip!
		if (NeedGitHubPublish) {
			std::string PubScript = LcResolvePublisherScriptPath();
			if (PubScript.empty()) {
				std::cout << "[KBPublish] publisher script not found from cwd\n";
			}
			else {
				LcEnsureDirectoryRecursive(LcGitTempWorkRoot());
				std::string PubLog = LcGitTempWorkRoot() + "\\_publish_" + KBId + ".log";
				DWORD ExitCode = 1;
				std::string Cmd = std::string("python -X utf8 \"") + PubScript +
					"\" --log-file \"" + PubLog +
					"\" publish-one --kb \"" + KBId +
					"\" --repo-url \"" + Cfg.GitRepoUrl +
					"\" --data-root \"" + LcResolveDataRoot() + "\"";
				if (LcRunProcessWithTimeout(Cmd, 180000, ExitCode)) {
					unsigned int Tot = 0, Mnt = 0;
					KBLifecycleReloadCatalogImpl(true, Tot, Mnt);
					Exported = true;
				}
				else {
					std::ifstream LIn(PubLog.c_str(), std::ios::in | std::ios::binary);
					std::string LBody((std::istreambuf_iterator<char>(LIn)), std::istreambuf_iterator<char>());
					std::cout << "[KBPublish] publish-one failed exit=" << ExitCode << " log=" << LBody << "\n";
					Exported = false;
				}
				DeleteFileA(PubLog.c_str());
			}
		}

		LcMakeUInt(Exported ? 1u : 0u, Range);
		return true;
	}

	// =========================================================================
	// 8. KBUnloadFlow_KRS (0x5E0000) Primitives
	// =========================================================================
	bool KBUnloadFlowEvalCandidateFunction(Element& Domain, Element& Range)
	{
		std::string KBId = LcReadStream(LcArgAt(Domain, LcSlot_0));
		unsigned int PolicyCode = LcReadUInt(LcArgAt(Domain, LcSlot_1), 0u); // 0=Reject, 1=Cascade
		std::string Tag = "ProtectedOrMissing";

		{
			std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
			LcEnsureCatalogLoadedLocked(false);
			int Idx = LcFindEntryIndexLocked(KBId);
			if (Idx >= 0) {
				const KBCatalogEntryView& E = gLcCatalogEntries[(size_t)Idx];
				if (E.IsSeed || CoreKRSIsEntrySeed(E.AnchorUid)) {
					Tag = "ProtectedOrMissing";
				}
				else if (!E.IsMounted) {
					Tag = "AlreadyUnmounted";
				}
				else if (E.ActiveRefCount > 0) {
					Tag = (PolicyCode == 1u) ? "CascadeDependents" : "BlockedByDependents";
				}
				else {
					Tag = "CanUnload";
				}
			}
		}

		LcMakeStream(Tag, Range);
		return true;
	}

	static std::string LcFindLeafMountedDependentLocked(int TargetIdx)
	{
		if (TargetIdx < 0 || (size_t)TargetIdx >= gLcCatalogEntries.size()) return std::string();
		int CurIdx = TargetIdx;
		std::set<int> Visited;
		Visited.insert(CurIdx);
		for (unsigned int Guard = 0; Guard < 128; ++Guard) {
			const KBCatalogEntryView& Cur = gLcCatalogEntries[(size_t)CurIdx];
			int NextUp = -1;
			for (size_t I = 0; I < gLcCatalogEntries.size(); ++I) {
				if ((int)I == CurIdx || !gLcCatalogEntries[I].IsMounted) continue;
				if (Visited.count((int)I) != 0) continue;
				const KBCatalogEntryView& Up = gLcCatalogEntries[I];
				if (Up.IsSeed || CoreKRSIsEntrySeed(Up.AnchorUid)) continue;
				bool Hit = (std::find(Up.DependKBIds.begin(), Up.DependKBIds.end(), Cur.KBId) != Up.DependKBIds.end()) ||
					(Cur.AnchorUid != 0 && std::find(Up.Depends.begin(), Up.Depends.end(), Cur.AnchorUid) != Up.Depends.end());
				if (Hit) {
					NextUp = (int)I;
					break;
				}
			}
			if (NextUp < 0) break;
			Visited.insert(NextUp);
			CurIdx = NextUp;
		}
		if (CurIdx == TargetIdx) return std::string();
		return gLcCatalogEntries[(size_t)CurIdx].KBId;
	}

	bool KBUnloadFirstDependentFunction(Element& Domain, Element& Range)
	{
		std::string KBId = LcReadStream(LcArgAt(Domain, LcSlot_0));
		std::string FirstDep;
		{
			std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
			LcEnsureCatalogLoadedLocked(false);
			int Idx = LcFindEntryIndexLocked(KBId);
			if (Idx >= 0) {
				FirstDep = LcFindLeafMountedDependentLocked(Idx);
			}
			std::vector<std::string>& Vec = gLcLastCascadeDependents[KBId];
			Vec.clear();
			if (!FirstDep.empty()) {
				Vec.push_back(FirstDep);
			}
		}
		LcMakeStream(FirstDep, Range);
		return true;
	}

	static void LcReleaseKnownOrder(Element& Ord)
	{
		if (LcIsTrueElementOrder(Ord)) {
			unsigned int N = (unsigned int)GetEleOrderSize(Ord);
			for (unsigned int I = 0; I < N; ++I) {
				Element& Child = GetEleOrder(Ord, I);
				if (Child.KeySpace != nullptr && MemProbeLiveQuery(Child.KeySpace)) {
					LcReleaseKnownOrder(Child);
				}
				else {
					ZeroElementFunction(EmptyElement, Child);
				}
			}
		}
		if (Ord.KeySpace != nullptr && MemProbeLiveQuery(Ord.KeySpace)) {
			ReleaseElementFunction(EmptyElement, Ord);
		}
		else {
			ZeroElementFunction(EmptyElement, Ord);
		}
	}

	bool KBUnloadDrainRemainingDepsFunction(Element& Domain, Element& Range)
	{
		Element& EngineArg = LcArgAt(Domain, LcSlot_0);
		std::string TargetKBId = LcReadStream(LcArgAt(Domain, LcSlot_1));
		if (TargetKBId.empty()) TargetKBId = LcReadStream(EngineArg);

		unsigned int Unloaded = 0;
		std::set<std::string> TriedLeaves;
		for (unsigned int Guard = 0; Guard < 128; ++Guard) {
			std::string LeafDep;
			{
				std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
				LcEnsureCatalogLoadedLocked(false);
				int Idx = LcFindEntryIndexLocked(TargetKBId);
				if (Idx >= 0) {
					LeafDep = LcFindLeafMountedDependentLocked(Idx);
				}
			}
			if (LeafDep.empty() || !TriedLeaves.insert(LeafDep).second) break;

			Element UnregDom, ArgId, UpDom, R1, R2, R3, R4, U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = 2;
			UIntNewElementOrderFunction(U, UnregDom);
			ReleaseElementFunction(EmptyElement, U);
			if (!NullElementSetTest(EngineArg, NullElementSet) &&
				LcIsTrueElementOrder(EngineArg) &&
				KRSPollingDrivenZeroTest(EngineArg, KRSPollingDrivenZero)) {
				GetEleOrder(UnregDom, LcSlot_0) |= EngineArg;
			}
			LcMakeStream(LeafDep, GetEleOrder(UnregDom, LcSlot_1));
			KBEntryUnregisterSolutionsFunction(UnregDom, R1);
			ZeroElementFunction(EmptyElement, GetEleOrder(UnregDom, LcSlot_0));
			LcReleaseKnownOrder(UnregDom);
			LcReleaseKnownOrder(R1);

			LcMakeStream(LeafDep, ArgId);
			KBEntryUnloadPluginDllFunction(ArgId, R2);
			LcReleaseKnownOrder(R2);
			KBEntryReleaseContextFunction(ArgId, R3);
			LcReleaseKnownOrder(R3);
			ReleaseElementFunction(EmptyElement, ArgId);

			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = 4;
			UIntNewElementOrderFunction(U, UpDom);
			ReleaseElementFunction(EmptyElement, U);
			LcMakeStream(LeafDep, GetEleOrder(UpDom, LcSlot_0));
			LcMakeUInt(1u, GetEleOrder(UpDom, LcSlot_1));
			LcMakeUInt(0u, GetEleOrder(UpDom, LcSlot_2));
			LcMakeUInt(0u, GetEleOrder(UpDom, LcSlot_3));
			KBEntryUpsertStateFunction(UpDom, R4);

			LcReleaseKnownOrder(UpDom);
			LcReleaseKnownOrder(R4);
			{
				std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
				std::vector<std::string>& Vec = gLcLastCascadeDependents[TargetKBId];
				if (std::find(Vec.begin(), Vec.end(), LeafDep) == Vec.end()) {
					Vec.push_back(LeafDep);
				}
			}
			++Unloaded;
		}
		LcMakeUInt(Unloaded, Range);
		return true;
	}

	// =========================================================================
	// 9. Host Service Daemon Lifecycle Facades (for Web UI & Direct Service Ops)
	// =========================================================================

	static void LcBuildKnownOrder(unsigned int Count, Element& OutOrd)
	{
		ZeroElementFunction(EmptyElement, OutOrd);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = Count;
		UIntNewElementOrderFunction(U, OutOrd);
		ReleaseElementFunction(EmptyElement, U);
	}

	static bool LcHostMountSingleKB(const std::string& KBId)
	{
		KBCatalogEntryView E;
		if (!KBLifecycleQueryEntryImpl(KBId, E)) return false;
		if (E.IsMounted) return true;
		if (!E.IsLocalized) return false;

		Element ArgId, R1, R2, R3, R4, R5, RegDom, UpDom;
		LcMakeStream(E.KBId, ArgId);
		KBEntryAllocContextFunction(ArgId, R1);
		LcReleaseKnownOrder(R1);
		KBEntryLoadIntentionalityFunction(ArgId, R2);
		LcReleaseKnownOrder(R2);
		if (E.HasDll) {
			KBEntryLoadPluginDllFunction(ArgId, R3);
			LcReleaseKnownOrder(R3);
		}
		if (E.HasSolutions || E.HasBranchFilters) {
			LcBuildKnownOrder(2u, RegDom);
			if (gLcSvcEnginePtr != nullptr && !NullElementSetTest(*gLcSvcEnginePtr, NullElementSet) &&
				KRSPollingDrivenZeroTest(*gLcSvcEnginePtr, KRSPollingDrivenZero)) {
				GetEleOrder(RegDom, LcSlot_0) |= *gLcSvcEnginePtr;
			}
			LcMakeStream(E.KBId, GetEleOrder(RegDom, LcSlot_1));
			KBEntryRegisterSolutionsFunction(RegDom, R4);
			ZeroElementFunction(EmptyElement, GetEleOrder(RegDom, LcSlot_0));
			LcReleaseKnownOrder(RegDom);
			LcReleaseKnownOrder(R4);
		}
		LcBuildKnownOrder(4u, UpDom);
		LcMakeStream(E.KBId, GetEleOrder(UpDom, LcSlot_0));
		LcMakeUInt(1u, GetEleOrder(UpDom, LcSlot_1));
		LcMakeUInt(1u, GetEleOrder(UpDom, LcSlot_2));
		LcMakeUInt(0u, GetEleOrder(UpDom, LcSlot_3));
		KBEntryUpsertStateFunction(UpDom, R5);
		LcReleaseKnownOrder(UpDom);
		LcReleaseKnownOrder(R5);
		ReleaseElementFunction(EmptyElement, ArgId);

		KBCatalogEntryView After;
		return KBLifecycleQueryEntryImpl(E.KBId, After) && After.IsMounted;
	}

	static bool LcHostUnmountSingleLeafKB(const std::string& KBId)
	{
		KBCatalogEntryView E;
		if (!KBLifecycleQueryEntryImpl(KBId, E)) return false;
		if (E.IsSeed || CoreKRSIsEntrySeed(E.AnchorUid)) return false;
		if (!E.IsMounted) return true;

		Element UnregDom, R1, R2, R3, R4, ArgId, UpDom;
		LcBuildKnownOrder(2u, UnregDom);
		if (gLcSvcEnginePtr != nullptr && !NullElementSetTest(*gLcSvcEnginePtr, NullElementSet) &&
			KRSPollingDrivenZeroTest(*gLcSvcEnginePtr, KRSPollingDrivenZero)) {
			GetEleOrder(UnregDom, LcSlot_0) |= *gLcSvcEnginePtr;
		}
		LcMakeStream(E.KBId, GetEleOrder(UnregDom, LcSlot_1));
		KBEntryUnregisterSolutionsFunction(UnregDom, R1);
		ZeroElementFunction(EmptyElement, GetEleOrder(UnregDom, LcSlot_0));
		LcReleaseKnownOrder(UnregDom);
		LcReleaseKnownOrder(R1);

		LcMakeStream(E.KBId, ArgId);
		KBEntryUnloadPluginDllFunction(ArgId, R2);
		ReleaseElementFunction(EmptyElement, R2);
		KBEntryReleaseContextFunction(ArgId, R3);
		ReleaseElementFunction(EmptyElement, R3);
		ReleaseElementFunction(EmptyElement, ArgId);

		LcBuildKnownOrder(4u, UpDom);
		LcMakeStream(E.KBId, GetEleOrder(UpDom, LcSlot_0));
		LcMakeUInt(E.IsLocalized ? 1u : 0u, GetEleOrder(UpDom, LcSlot_1));
		LcMakeUInt(0u, GetEleOrder(UpDom, LcSlot_2));
		LcMakeUInt(0u, GetEleOrder(UpDom, LcSlot_3));
		KBEntryUpsertStateFunction(UpDom, R4);
		LcReleaseKnownOrder(UpDom);
		LcReleaseKnownOrder(R4);

		KBCatalogEntryView After;
		return KBLifecycleQueryEntryImpl(E.KBId, After) && !After.IsMounted;
	}

	bool KBLifecycleHostSpecifyImpl(const std::string& Query, const std::string& Mode, KBHostSpecifyResult& Out)
	{
		Out = KBHostSpecifyResult();
		if (Query.empty()) return false;
		Element Dom, Rng;
		LcBuildKnownOrder(2u, Dom);
		LcMakeStream(Query, GetEleOrder(Dom, LcSlot_0));
		LcMakeStream(Mode.empty() ? "AILlmSelect" : Mode, GetEleOrder(Dom, LcSlot_1));
		KBTargetSpecifyResolveFunction(Dom, Rng);
		LcReleaseKnownOrder(Dom);

		if (Rng.KeySpace != nullptr && GetEleOrderSize(Rng) >= 3) {
			Out.Ok = (LcReadUInt(GetEleOrder(Rng, LcSlot_0), 0) != 0);
			Out.KBId = LcReadStream(GetEleOrder(Rng, LcSlot_1));
			Out.Score = LcReadUInt(GetEleOrder(Rng, LcSlot_2), 0);
		}
		LcReleaseKnownOrder(Rng);

		if (Out.Ok && !Out.KBId.empty()) {
			KBCatalogEntryView E;
			if (KBLifecycleQueryEntryImpl(Out.KBId, E)) {
				Out.Name = E.Name;
				Out.IsSeed = E.IsSeed || CoreKRSIsEntrySeed(E.AnchorUid);
				Out.IsLocalized = E.IsLocalized;
				Out.IsMounted = E.IsMounted;
				Out.LoadProfile = E.LoadProfile;
			}
		}
		return Out.Ok;
	}

	bool KBLifecycleHostSyncPullImpl(const std::string& KBId, bool RosterOnly, KBHostSyncResult& Out)
	{
		Out = KBHostSyncResult();
		Out.KBId = KBId;
		Out.RosterOnly = RosterOnly;
		if (!RosterOnly && KBId.empty()) {
			Out.Code = 400u;
			Out.Summary = "missing_kb_id";
			return false;
		}

		std::string TargetKey = RosterOnly ? std::string("default_roster") : KBId;
		Element ArgTarget, PrimaryPickE;
		LcMakeStream(TargetKey, ArgTarget);
		KBSyncEvalPrimaryRouteFunction(ArgTarget, PrimaryPickE);
		std::string PrimaryPick = LcReadStream(PrimaryPickE);
		ReleaseElementFunction(EmptyElement, PrimaryPickE);

		auto RunChannelTransfer = [&](const std::string& Ch, std::string& OutSha) -> bool {
			Element TrRng;
			if (Ch == "git") {
				if (RosterOnly) KBGitTransferRosterFunction(ArgTarget, TrRng);
				else KBGitTransferSingleKBFunction(ArgTarget, TrRng);
			}
			else if (Ch == "server") {
				if (RosterOnly) KBServerTransferRosterFunction(ArgTarget, TrRng);
				else KBServerTransferSingleKBFunction(ArgTarget, TrRng);
			}
			else {
				return false;
			}
			bool TrOk = false;
			if (TrRng.KeySpace != nullptr && GetEleOrderSize(TrRng) >= 3) {
				TrOk = (LcReadUInt(GetEleOrder(TrRng, LcSlot_0), 0) != 0);
				OutSha = LcReadStream(GetEleOrder(TrRng, LcSlot_2));
			}
			LcReleaseKnownOrder(TrRng);
			return TrOk;
		};

		std::string PulledSha;
		bool PullOk = false;
		if (PrimaryPick == "git" || PrimaryPick == "server") {
			PullOk = RunChannelTransfer(PrimaryPick, PulledSha);
			if (PullOk) Out.ChannelUsed = PrimaryPick;
		}

		if (!PullOk) {
			Element InvDom, InvRng;
			LcBuildKnownOrder(2u, InvDom);
			LcMakeStream(TargetKey, GetEleOrder(InvDom, LcSlot_0));
			LcMakeUInt(0u, GetEleOrder(InvDom, LcSlot_1));
			KBSyncEvalInvertedRouteFunction(InvDom, InvRng);
			std::string InvPick = LcReadStream(InvRng);
			LcReleaseKnownOrder(InvDom);
			ReleaseElementFunction(EmptyElement, InvRng);
			if (InvPick == "git" || InvPick == "server") {
				Out.PriorityInverted = true;
				PullOk = RunChannelTransfer(InvPick, PulledSha);
				if (PullOk) Out.ChannelUsed = InvPick;
			}
		}
		ReleaseElementFunction(EmptyElement, ArgTarget);

		if (!PullOk) {
			Out.Ok = false;
			Out.Code = 500u;
			Out.Summary = "both_channels_unreachable_or_missing_package";
			return true;
		}

		unsigned int CommitCode = 500u;
		if (RosterOnly) {
			Element OneE, ComRng;
			LcMakeUInt(1u, OneE);
			KBSyncCommitRosterFunction(OneE, ComRng);
			CommitCode = LcReadUInt(ComRng, 500u);
			ReleaseElementFunction(EmptyElement, OneE);
			ReleaseElementFunction(EmptyElement, ComRng);
		}
		else {
			Element ComDom, ComRng;
			LcBuildKnownOrder(2u, ComDom);
			LcMakeStream(KBId, GetEleOrder(ComDom, LcSlot_0));
			LcMakeUInt(1u, GetEleOrder(ComDom, LcSlot_1));
			KBSyncAtomicCommitKBFunction(ComDom, ComRng);
			CommitCode = LcReadUInt(ComRng, 500u);
			LcReleaseKnownOrder(ComDom);
			ReleaseElementFunction(EmptyElement, ComRng);
		}

		Out.Ok = (CommitCode == 1u);
		Out.Code = CommitCode;
		Out.ManifestSha256 = PulledSha;
		if (!RosterOnly && Out.Ok) {
			KBCatalogEntryView E;
			if (KBLifecycleQueryEntryImpl(KBId, E)) {
				Out.Rev = E.Rev;
				Out.Semver = E.Semver;
				Out.ManifestSha256 = E.ManifestSha256;
			}
		}
		Out.Summary = Out.Ok
			? (std::string("pulled_via_") + Out.ChannelUsed + (Out.PriorityInverted ? "_inverted" : ""))
			: "atomic_commit_failed";
		return true;
	}

	bool KBLifecycleHostLoadImpl(const std::string& KBIdOrQuery, const std::string& Mode, KBHostLoadResult& Out)
	{
		Out = KBHostLoadResult();
		KBHostSpecifyResult Spec;
		if (!KBLifecycleHostSpecifyImpl(KBIdOrQuery, Mode, Spec) || Spec.KBId.empty()) {
			// In a pure-seed package before first roster sync, pull remote catalog once and retry
			KBHostSyncResult RosterSync;
			KBLifecycleHostSyncPullImpl("", true, RosterSync);
			if (RosterSync.Ok) {
				Spec = KBHostSpecifyResult();
				KBLifecycleHostSpecifyImpl(KBIdOrQuery, Mode, Spec);
			}
		}
		if (!Spec.Ok || Spec.KBId.empty()) {
			Out.Ok = false;
			Out.Code = 404u;
			Out.Summary = "target_kb_not_found";
			return true;
		}
		Out.KBId = Spec.KBId;
		Out.Name = Spec.Name;
		Out.Score = Spec.Score;
		Out.LoadProfile = Spec.LoadProfile;

		Element PlanArg, PlanRng;
		LcMakeStream(Spec.KBId, PlanArg);
		KBDependBuildTopoPlanFunction(PlanArg, PlanRng);
		ReleaseElementFunction(EmptyElement, PlanArg);

		bool PlanOk = false, HasCycle = false;
		unsigned int PlanId = 0;
		if (PlanRng.KeySpace != nullptr && GetEleOrderSize(PlanRng) >= 4) {
			PlanOk = (LcReadUInt(GetEleOrder(PlanRng, LcSlot_0), 0) != 0);
			PlanId = LcReadUInt(GetEleOrder(PlanRng, LcSlot_1), 0);
			HasCycle = (LcReadUInt(GetEleOrder(PlanRng, LcSlot_3), 0) != 0);
		}
		LcReleaseKnownOrder(PlanRng);

		if (!PlanOk || HasCycle) {
			Out.Ok = false;
			Out.Code = HasCycle ? 409u : 404u;
			Out.Summary = HasCycle ? "dependency_cycle_detected" : "topo_plan_failed";
			return true;
		}

		{
			std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
			auto It = gLcTopoPlans.find(PlanId);
			if (It != gLcTopoPlans.end()) {
				Out.PlanOrder = It->second.OrderedKBIds;
				gLcTopoPlans.erase(It);
			}
		}

		for (size_t I = 0; I < Out.PlanOrder.size(); ++I) {
			const std::string& CurId = Out.PlanOrder[I];
			KBCatalogEntryView CurE;
			if (!KBLifecycleQueryEntryImpl(CurId, CurE)) continue;
			if (!CurE.IsLocalized) {
				KBHostSyncResult PullRes;
				KBLifecycleHostSyncPullImpl(CurId, false, PullRes);
				if (!PullRes.Ok) {
					Out.Ok = false;
					Out.Code = 500u;
					Out.Summary = std::string("pull_unlocalized_failed:") + CurId;
					return true;
				}
				KBLifecycleQueryEntryImpl(CurId, CurE);
			}
			if (!CurE.IsMounted) {
				if (!LcHostMountSingleKB(CurId)) {
					Out.Ok = false;
					Out.Code = 500u;
					Out.Summary = std::string("mount_failed:") + CurId;
					return true;
				}
				Out.LoadedKBs.push_back(CurId);
			}
		}

		KBCatalogEntryView FinalE;
		if (KBLifecycleQueryEntryImpl(Spec.KBId, FinalE) && FinalE.IsMounted) {
			Out.Ok = true;
			unsigned int ProfCode = LcProfileCode(FinalE.LoadProfile);
			Out.Code = 100u + (ProfCode == 0 ? 1u : ProfCode);
			Out.ContextSI = FinalE.RuntimeContextSI;
			Out.LoadProfile = FinalE.LoadProfile;
			Out.Summary = Out.LoadedKBs.empty() ? "already_mounted" : "mounted_topo_dag";
		}
		else {
			Out.Ok = false;
			Out.Code = 500u;
			Out.Summary = "target_not_mounted_after_plan";
		}
		return true;
	}

	bool KBLifecycleHostUnloadImpl(const std::string& KBId, bool Cascade, KBHostUnloadResult& Out)
	{
		Out = KBHostUnloadResult();
		Out.KBId = KBId;
		if (KBId.empty()) {
			Out.Ok = false;
			Out.Code = 400u;
			Out.Summary = "missing_kb_id";
			return true;
		}

		Element EvalDom, EvalRng;
		LcBuildKnownOrder(2u, EvalDom);
		LcMakeStream(KBId, GetEleOrder(EvalDom, LcSlot_0));
		LcMakeUInt(Cascade ? 1u : 0u, GetEleOrder(EvalDom, LcSlot_1));
		KBUnloadFlowEvalCandidateFunction(EvalDom, EvalRng);
		std::string Tag = LcReadStream(EvalRng);
		LcReleaseKnownOrder(EvalDom);
		ReleaseElementFunction(EmptyElement, EvalRng);

		if (Tag == "ProtectedOrMissing") {
			KBCatalogEntryView E;
			bool Found = KBLifecycleQueryEntryImpl(KBId, E);
			Out.Ok = false;
			Out.Code = Found ? 403u : 404u;
			Out.Summary = Found ? "protected_seed_kb" : "kb_not_in_catalog";
			return true;
		}
		if (Tag == "AlreadyUnmounted") {
			Out.Ok = true;
			Out.Code = 200u;
			Out.UnloadedCount = 0u;
			Out.Summary = "already_unmounted";
			return true;
		}
		if (Tag == "BlockedByDependents") {
			Element RefArg, RefRng;
			LcMakeStream(KBId, RefArg);
			KBDependCheckReverseRefsFunction(RefArg, RefRng);
			ReleaseElementFunction(EmptyElement, RefArg);
			if (RefRng.KeySpace != nullptr && GetEleOrderSize(RefRng) >= 2) {
				Out.ActiveRefCount = LcReadUInt(GetEleOrder(RefRng, LcSlot_0), 0);
				Out.FirstDependent = LcReadStream(GetEleOrder(RefRng, LcSlot_1));
			}
			LcReleaseKnownOrder(RefRng);
			Out.Ok = false;
			Out.Code = 409u;
			Out.Summary = std::string("blocked_by_dependent:") + Out.FirstDependent;
			return true;
		}
		if (Tag == "CascadeDependents") {
			{
				std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
				gLcLastCascadeDependents[KBId].clear();
			}
			Element DrainDom, DrainRng;
			LcBuildKnownOrder(2u, DrainDom);
			if (gLcSvcEnginePtr != nullptr && !NullElementSetTest(*gLcSvcEnginePtr, NullElementSet) &&
				KRSPollingDrivenZeroTest(*gLcSvcEnginePtr, KRSPollingDrivenZero)) {
				GetEleOrder(DrainDom, LcSlot_0) |= *gLcSvcEnginePtr;
			}
			LcMakeStream(KBId, GetEleOrder(DrainDom, LcSlot_1));
			KBUnloadDrainRemainingDepsFunction(DrainDom, DrainRng);
			unsigned int Drained = LcReadUInt(DrainRng, 0);
			ZeroElementFunction(EmptyElement, GetEleOrder(DrainDom, LcSlot_0));
			LcReleaseKnownOrder(DrainDom);
			ReleaseElementFunction(EmptyElement, DrainRng);

			{
				std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
				Out.UnloadedKBs = gLcLastCascadeDependents[KBId];
			}
			bool TargetOk = LcHostUnmountSingleLeafKB(KBId);
			if (TargetOk) {
				Out.UnloadedKBs.push_back(KBId);
			}
			Out.Ok = TargetOk;
			Out.Code = TargetOk ? 201u : 500u;
			Out.UnloadedCount = Drained + (TargetOk ? 1u : 0u);
			Out.Summary = TargetOk ? "cascade_unloaded" : "target_unmount_failed";
			return true;
		}
		if (Tag == "CanUnload") {
			bool TargetOk = LcHostUnmountSingleLeafKB(KBId);
			if (TargetOk) {
				Out.UnloadedKBs.push_back(KBId);
			}
			Out.Ok = TargetOk;
			Out.Code = TargetOk ? 200u : 500u;
			Out.UnloadedCount = TargetOk ? 1u : 0u;
			Out.Summary = TargetOk ? "unloaded" : "unmount_failed";
			return true;
		}

		Out.Ok = false;
		Out.Code = 500u;
		Out.Summary = "unexpected_unload_state";
		return true;
	}

	bool KBLifecycleHostVersionCheckImpl(const std::string& KBId, bool ApplyUpdate, KBHostVersionResult& Out)
	{
		Out = KBHostVersionResult();
		Out.KBId = KBId;
		if (KBId.empty()) {
			Out.Ok = false;
			Out.Code = 400u;
			Out.Summary = "missing_kb_id";
			return true;
		}

		Element ArgId, CmpRng;
		LcMakeStream(KBId, ArgId);
		KBVersionCompareTargetFunction(ArgId, CmpRng);
		ReleaseElementFunction(EmptyElement, ArgId);

		if (CmpRng.KeySpace != nullptr && GetEleOrderSize(CmpRng) >= 5) {
			Out.Verdict = LcReadUInt(GetEleOrder(CmpRng, LcSlot_0), 0);
			Out.LocalRev = LcReadUInt(GetEleOrder(CmpRng, LcSlot_1), 0);
			Out.RemoteRev = LcReadUInt(GetEleOrder(CmpRng, LcSlot_2), 0);
			Out.IsMounted = (LcReadUInt(GetEleOrder(CmpRng, LcSlot_3), 0) != 0);
			Out.Action = LcReadStream(GetEleOrder(CmpRng, LcSlot_4));
		}
		LcReleaseKnownOrder(CmpRng);

		KBCatalogEntryView CurE;
		if (KBLifecycleQueryEntryImpl(KBId, CurE)) {
			Out.Semver = CurE.Semver;
			Out.ManifestSha256 = CurE.ManifestSha256;
		}

		if (ApplyUpdate && (Out.Verdict == 1u || Out.Verdict == 2u)) {
			bool WasHot = (Out.Action == "OutdatedHot" || Out.IsMounted);
			std::vector<std::string> CascadeUpperDeps;
			if (WasHot) {
				KBHostUnloadResult UnRes;
				KBLifecycleHostUnloadImpl(KBId, true, UnRes);
				if (!UnRes.Ok && UnRes.Code != 200u) {
					Out.Ok = false;
					Out.Code = UnRes.Code;
					Out.Summary = std::string("hot_update_unload_blocked:") + UnRes.Summary;
					return true;
				}
				for (size_t U = 0; U < UnRes.UnloadedKBs.size(); ++U) {
					if (UnRes.UnloadedKBs[U] != KBId) {
						CascadeUpperDeps.push_back(UnRes.UnloadedKBs[U]);
					}
				}
			}
			KBHostSyncResult PullRes;
			KBLifecycleHostSyncPullImpl(KBId, false, PullRes);
			if (!PullRes.Ok) {
				Out.Ok = false;
				Out.Code = 500u;
				Out.Summary = std::string("update_pull_failed:") + PullRes.Summary;
				return true;
			}
			Element SyncArg, SyncRng;
			LcMakeStream(KBId, SyncArg);
			KBVersionSyncLocalStampFunction(SyncArg, SyncRng);
			ReleaseElementFunction(EmptyElement, SyncArg);
			ReleaseElementFunction(EmptyElement, SyncRng);
			{
				std::lock_guard<std::recursive_mutex> L(gLcCatalogMtx);
				gLcPendingHotRestoreDependents.erase(KBId);
			}

			if (WasHot) {
				KBHostLoadResult LoadRes;
				KBLifecycleHostLoadImpl(KBId, "DirectId", LoadRes);
				if (LoadRes.Ok) {
					for (auto RIt = CascadeUpperDeps.rbegin(); RIt != CascadeUpperDeps.rend(); ++RIt) {
						KBHostLoadResult DepLoadRes;
						KBLifecycleHostLoadImpl(*RIt, "DirectId", DepLoadRes);
					}
				}
				Out.Updated = LoadRes.Ok;
				Out.Ok = LoadRes.Ok;
				Out.Code = LoadRes.Ok ? 4u : 500u;
				Out.Summary = LoadRes.Ok ? "hot_updated_and_reloaded" : LoadRes.Summary;
			}
			else {
				Out.Updated = true;
				Out.Ok = true;
				Out.Code = 3u;
				Out.Summary = "cold_updated";
			}
			if (KBLifecycleQueryEntryImpl(KBId, CurE)) {
				Out.LocalRev = CurE.Rev;
				Out.Semver = CurE.Semver;
				Out.ManifestSha256 = CurE.ManifestSha256;
				Out.IsMounted = CurE.IsMounted;
			}
			return true;
		}

		Out.Ok = true;
		Out.Code = (Out.Verdict == 0u || Out.Verdict == 3u) ? 1u : 2u;
		Out.Summary = (Out.Verdict == 0u) ? "up_to_date"
			: (Out.Verdict == 1u) ? "outdated_update_available"
			: (Out.Verdict == 2u) ? "not_localized_yet"
			: "local_ahead_of_remote";
		return true;
	}

	bool KBLifecycleHostPublishImpl(const std::string& KBId, const std::string& Semver, bool ExportRemote, KBHostPublishResult& Out)
	{
		Out = KBHostPublishResult();
		Out.KBId = KBId;
		if (KBId.empty()) {
			Out.Ok = false;
			Out.Code = 400u;
			Out.Summary = "missing_kb_id";
			return true;
		}

		Element ValArg, ValRng;
		LcMakeStream(KBId, ValArg);
		KBPublishValidateLocalFunction(ValArg, ValRng);
		ReleaseElementFunction(EmptyElement, ValArg);

		bool ValidOk = false;
		if (ValRng.KeySpace != nullptr && GetEleOrderSize(ValRng) >= 2) {
			ValidOk = (LcReadUInt(GetEleOrder(ValRng, LcSlot_0), 0) != 0);
			Out.ManifestSha256 = LcReadStream(GetEleOrder(ValRng, LcSlot_1));
		}
		LcReleaseKnownOrder(ValRng);

		if (!ValidOk) {
			Out.Ok = false;
			Out.Code = 400u;
			Out.Summary = "local_kb_missing_merged_txt";
			return true;
		}

		Element PubDom, PubRng;
		LcBuildKnownOrder(2u, PubDom);
		LcMakeStream(KBId, GetEleOrder(PubDom, LcSlot_0));
		LcMakeStream(Semver.empty() ? "-" : Semver, GetEleOrder(PubDom, LcSlot_1));
		KBPublishAllocOrBumpAnchorFunction(PubDom, PubRng);
		LcReleaseKnownOrder(PubDom);

		bool AllocOk = false;
		if (PubRng.KeySpace != nullptr && GetEleOrderSize(PubRng) >= 4) {
			AllocOk = (LcReadUInt(GetEleOrder(PubRng, LcSlot_0), 0) != 0);
			Out.AnchorUid = LcReadUInt(GetEleOrder(PubRng, LcSlot_1), 0);
			Out.ISIOffset = LcReadUInt(GetEleOrder(PubRng, LcSlot_2), 0);
			Out.Rev = LcReadUInt(GetEleOrder(PubRng, LcSlot_3), 0);
		}
		LcReleaseKnownOrder(PubRng);

		if (!AllocOk) {
			Out.Ok = false;
			Out.Code = 500u;
			Out.Summary = "catalog_alloc_or_save_failed";
			return true;
		}

		if (ExportRemote) {
			Element ExpArg, ExpRng;
			LcMakeStream(KBId, ExpArg);
			KBPublishExportToRegistryFunction(ExpArg, ExpRng);
			Out.Exported = (LcReadUInt(ExpRng, 0) != 0);
			ReleaseElementFunction(EmptyElement, ExpArg);
			ReleaseElementFunction(EmptyElement, ExpRng);
		}

		KBCatalogEntryView CurE;
		if (KBLifecycleQueryEntryImpl(KBId, CurE)) {
			Out.Semver = CurE.Semver;
			Out.ManifestSha256 = CurE.ManifestSha256;
			Out.PackageSha256 = CurE.PackageSha256;
			Out.ReleaseTag = CurE.ReleaseTag;
			Out.ReleaseAssetUrl = CurE.ReleaseAssetUrl;
			Out.Rev = CurE.Rev;
		}
		Out.Ok = true;
		Out.Code = Out.Rev + (Out.Exported ? 1u : 0u);
		Out.Summary = Out.Exported ? "published_and_exported" : "published_local_catalog";
		return true;
	}

} // namespace Q_A

extern "C" {
	// 1. KBEntry_KRS
	__declspec(dllexport) Q_A::Map KBEntryReloadCatalog(&Q_A::UniversalSet, &Q_A::ElementOrderSet, Q_A::KBEntryReloadCatalogFunction);
	__declspec(dllexport) Q_A::Map KBEntryQueryRecord(&Q_A::UniversalSet, &Q_A::ElementOrderSet, Q_A::KBEntryQueryRecordFunction);
	__declspec(dllexport) Q_A::Map KBEntryUpsertState(&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::KBEntryUpsertStateFunction);
	__declspec(dllexport) Q_A::Map KBEntryTryLock(&Q_A::UniversalSet, &Q_A::UIntSet, Q_A::KBEntryTryLockFunction);
	__declspec(dllexport) Q_A::Map KBEntryUnlock(&Q_A::UniversalSet, &Q_A::UIntSet, Q_A::KBEntryUnlockFunction);
	__declspec(dllexport) Q_A::Map KBEntryAllocContext(&Q_A::UniversalSet, &Q_A::ElementOrderSet, Q_A::KBEntryAllocContextFunction);
	__declspec(dllexport) Q_A::Map KBEntryLoadIntentionality(&Q_A::UniversalSet, &Q_A::ElementOrderSet, Q_A::KBEntryLoadIntentionalityFunction);
	__declspec(dllexport) Q_A::Map KBEntryLoadPluginDll(&Q_A::UniversalSet, &Q_A::ElementOrderSet, Q_A::KBEntryLoadPluginDllFunction);
	__declspec(dllexport) Q_A::Map KBEntryRegisterSolutions(&Q_A::UniversalSet, &Q_A::ElementOrderSet, Q_A::KBEntryRegisterSolutionsFunction);
	__declspec(dllexport) Q_A::Map KBEntryUnregisterSolutions(&Q_A::UniversalSet, &Q_A::ElementOrderSet, Q_A::KBEntryUnregisterSolutionsFunction);
	__declspec(dllexport) Q_A::Map KBEntryUnloadPluginDll(&Q_A::UniversalSet, &Q_A::UIntSet, Q_A::KBEntryUnloadPluginDllFunction);
	__declspec(dllexport) Q_A::Map KBEntryReleaseContext(&Q_A::UniversalSet, &Q_A::UIntSet, Q_A::KBEntryReleaseContextFunction);

	// 2. KBLoadFlow_KRS
	__declspec(dllexport) Q_A::Map KBLoadFlowEvalCandidate(&Q_A::UniversalSet, &Q_A::UniversalSet, Q_A::KBLoadFlowEvalCandidateFunction);
	__declspec(dllexport) Q_A::Map KBTargetSpecifyResolve(&Q_A::UniversalSet, &Q_A::ElementOrderSet, Q_A::KBTargetSpecifyResolveFunction);
	__declspec(dllexport) Q_A::Map KBLifecycleQueuePush(&Q_A::ElementOrderSet, &Q_A::UIntSet, Q_A::KBLifecycleQueuePushFunction);
	__declspec(dllexport) Q_A::Map KBLifecycleQueuePoll(&Q_A::UniversalSet, &Q_A::ElementOrderSet, Q_A::KBLifecycleQueuePollFunction);

	// 3. KBDepend_KRS
	__declspec(dllexport) Q_A::Map KBDependBuildTopoPlan(&Q_A::UniversalSet, &Q_A::ElementOrderSet, Q_A::KBDependBuildTopoPlanFunction);
	__declspec(dllexport) Q_A::Map KBDependPlanNext(&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::KBDependPlanNextFunction);
	__declspec(dllexport) Q_A::Map KBDependCheckReverseRefs(&Q_A::UniversalSet, &Q_A::ElementOrderSet, Q_A::KBDependCheckReverseRefsFunction);
	__declspec(dllexport) Q_A::Map KBDependReleasePlan(&Q_A::UniversalSet, &Q_A::UIntSet, Q_A::KBDependReleasePlanFunction);
	__declspec(dllexport) Q_A::Map KBDependDrainMidPrereqs(&Q_A::UniversalSet, &Q_A::UIntSet, Q_A::KBDependDrainMidPrereqsFunction);

	// 4. KBComm_KRS
	__declspec(dllexport) Q_A::Map KBCommPackVerify(&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::KBCommPackVerifyFunction);
	__declspec(dllexport) Q_A::Map KBGitPing(&Q_A::UniversalSet, &Q_A::UIntSet, Q_A::KBGitPingFunction);
	__declspec(dllexport) Q_A::Map KBGitTransferRoster(&Q_A::UniversalSet, &Q_A::ElementOrderSet, Q_A::KBGitTransferRosterFunction);
	__declspec(dllexport) Q_A::Map KBGitTransferSingleKB(&Q_A::UniversalSet, &Q_A::ElementOrderSet, Q_A::KBGitTransferSingleKBFunction);
	__declspec(dllexport) Q_A::Map KBServerPing(&Q_A::UniversalSet, &Q_A::UIntSet, Q_A::KBServerPingFunction);
	__declspec(dllexport) Q_A::Map KBServerTransferRoster(&Q_A::UniversalSet, &Q_A::ElementOrderSet, Q_A::KBServerTransferRosterFunction);
	__declspec(dllexport) Q_A::Map KBServerTransferSingleKB(&Q_A::UniversalSet, &Q_A::ElementOrderSet, Q_A::KBServerTransferSingleKBFunction);

	// 5. KBSync_KRS
	__declspec(dllexport) Q_A::Map KBSyncEvalPrimaryRoute(&Q_A::UniversalSet, &Q_A::UniversalSet, Q_A::KBSyncEvalPrimaryRouteFunction);
	__declspec(dllexport) Q_A::Map KBSyncEvalInvertedRoute(&Q_A::ElementOrderSet, &Q_A::UniversalSet, Q_A::KBSyncEvalInvertedRouteFunction);
	__declspec(dllexport) Q_A::Map KBSyncAtomicCommitKB(&Q_A::ElementOrderSet, &Q_A::UIntSet, Q_A::KBSyncAtomicCommitKBFunction);
	__declspec(dllexport) Q_A::Map KBSyncCommitRoster(&Q_A::UniversalSet, &Q_A::UIntSet, Q_A::KBSyncCommitRosterFunction);

	// 6. KBVersion_KRS
	__declspec(dllexport) Q_A::Map KBVersionCompareTarget(&Q_A::UniversalSet, &Q_A::ElementOrderSet, Q_A::KBVersionCompareTargetFunction);
	__declspec(dllexport) Q_A::Map KBVersionNextInstalled(&Q_A::UniversalSet, &Q_A::ElementOrderSet, Q_A::KBVersionNextInstalledFunction);
	__declspec(dllexport) Q_A::Map KBVersionSyncLocalStamp(&Q_A::UniversalSet, &Q_A::UIntSet, Q_A::KBVersionSyncLocalStampFunction);

	// 7. KBPublish_KRS
	__declspec(dllexport) Q_A::Map KBPublishValidateLocal(&Q_A::UniversalSet, &Q_A::ElementOrderSet, Q_A::KBPublishValidateLocalFunction);
	__declspec(dllexport) Q_A::Map KBPublishAllocOrBumpAnchor(&Q_A::UniversalSet, &Q_A::ElementOrderSet, Q_A::KBPublishAllocOrBumpAnchorFunction);
	__declspec(dllexport) Q_A::Map KBPublishExportToRegistry(&Q_A::UniversalSet, &Q_A::UIntSet, Q_A::KBPublishExportToRegistryFunction);

	// 8. KBUnloadFlow_KRS
	__declspec(dllexport) Q_A::Map KBUnloadFlowEvalCandidate(&Q_A::UniversalSet, &Q_A::UniversalSet, Q_A::KBUnloadFlowEvalCandidateFunction);
	__declspec(dllexport) Q_A::Map KBUnloadFirstDependent(&Q_A::UniversalSet, &Q_A::UniversalSet, Q_A::KBUnloadFirstDependentFunction);
	__declspec(dllexport) Q_A::Map KBUnloadDrainRemainingDeps(&Q_A::UniversalSet, &Q_A::UIntSet, Q_A::KBUnloadDrainRemainingDepsFunction);
}
