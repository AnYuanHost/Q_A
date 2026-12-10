#include"All_Service_Base.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"

#include<Windows.h>
#include<intrin.h>
#include<iostream>
#include<string>
#include<cstring>
#include<fstream>
#include<share.h>
#include<io.h>
#include<fcntl.h>
#include<cstdlib>

namespace {
	using namespace Q_A;

	void MakeUIntE(unsigned int V, Element& Out)
	{
		NewUIntElementFunction(EmptyElement, Out);
		GetUIntElement(Out) = V;
	}

	void MakeBoolE(bool V, Element& Out)
	{
		NewBoolElementFunction(EmptyElement, Out);
		GetBoolElement(Out) = V;
	}

	void MakeBytesE(const char* Data, unsigned int Size, Element& Out)
	{
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = Size;
		ResizeElementFunction(U, Out);
		if (Size) {
			memcpy_s(Out.KeySpace, Out.Size, Data, Size);
		}
		ReleaseElementFunction(EmptyElement, U);
	}

	// {类型码,内容} → 类型包（调 ServicePackFunction）。
	void Pack(unsigned int Tag, Element& Content, Element& Pkg)
	{
		Element Domain, U;
		MakeUIntE(2, U);
		UIntNewElementOrderFunction(U, Domain);
		ReleaseElementFunction(EmptyElement, U);
		MakeUIntE(Tag, GetEleOrder(Domain, 0));
		GetEleOrder(Domain, 1) |= Content;
		ServicePackFunction(Domain, Pkg);
		ReleaseElementFunction(EmptyElement, GetEleOrder(Domain, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(Domain, 1));
		ReleaseElementFunction(EmptyElement, Domain);
	}

	// 元素序（子类型包按引用装入）→ Order 类型包。
	void PackOrder(Element& Children, Element& Pkg)
	{
		Element Domain;
		Element U;
		MakeUIntE(2, U);
		UIntNewElementOrderFunction(U, Domain);
		ReleaseElementFunction(EmptyElement, U);
		MakeUIntE(4, GetEleOrder(Domain, 0));
		GetEleOrder(Domain, 1) |= Children;
		ServicePackFunction(Domain, Pkg);
		ReleaseElementFunction(EmptyElement, GetEleOrder(Domain, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(Domain, 1));
		ReleaseElementFunction(EmptyElement, Domain);
	}
}

// ===== Engine buffer free-watch (debug probe) =====
// Global deallocation overrides: any release path (ReleaseElementFunction,
// ~Element, direct delete[]) freeing the watched engine buffer logs a
// stack fingerprint for offline symbolization via Service_Base.map.
static void SvcWatchFree(void* P)
{
	if (P != nullptr && P == Q_A::gESMWatchedBuf) {
		void* Frames[24];
		USHORT N = CaptureStackBackTrace(1, 24, Frames, nullptr);
		fprintf(stderr, "[ENGREL] free ks=%p base=%p n=%u", P,
			(void*)GetModuleHandleA(nullptr), (unsigned int)N);
		for (USHORT I = 0; I < N; I++) fprintf(stderr, " %p", Frames[I]);
		fprintf(stderr, "%c", 10);
		fflush(stderr);
		Q_A::gESMWatchedBuf = nullptr;
	}
}

static const unsigned long long MemProbeMagic = 0x51414D454D50524FULL;
static const unsigned long long MemProbeFreed = 0x51414D4546524545ULL;
struct MemProbeHeader { unsigned long long Magic; unsigned long long Size; void* Ret; unsigned long long Epoch; };
static unsigned int MemProbeReports = 0;
static unsigned int MemProbeWriteReports = 0;
// 隔离区：释放后不归还堆，毒化负载供写入检测
static const unsigned int MemProbeQuarCap = 1048576;
static unsigned long long MemProbeEpoch = 1;
static MemProbeHeader* MemProbeQuar[MemProbeQuarCap];
static unsigned int MemProbeQuarN = 0;
static const unsigned char MemProbePoison = 0xDD;

// 活跃指针登记：只登记魔数分配器发出的指针，释放时查表。
// 用途：区分两种完全不同的失败形态 ——
//   A) 指针在表内但标记已释放  → 真·双重释放（本分配器管的内存被放两次）
//   B) 指针不在表内            → 外来指针（引擎自管内存被 delete[]/free 误放）
// 二者修法不同，不能混为一谈。
// 活跃指针登记：只登记魔数分配器发出的指针，释放时查表。
// 用途：区分两种完全不同的失败形态 ——
//   A) 指针在表内             → 真·双重释放（本分配器管的内存被放两次）
//   B) 指针不在表内           → 外来指针（引擎自管内存被 delete[]/free 误放）
// 二者修法完全不同，混为一谈会修错地方。
// 用开放寻址哈希表（空槽=0），避免线性扫描在数万活跃指针时退化成 O(n^2)。
// 容量 1<<23（838 万槽，64MB 表）。
// 原为 1<<20（104 万）：daemon 常驻活跃指针约 37 万，而单次大载荷 op
// （inspect.contexts）会再产生 ~6.5 万个，十余次就接近饱和。
// 一旦饱和，Add 静默丢弃 → Has 误判「已释放」→ ReleaseOrderDeep 退化成
// 浅释放 → 泄漏更多 → 表更满，形成恶性循环，最终每次查找扫满全表，
// 表现为 daemon 假死（不再响应任何请求）。
// 内存代价可接受：表只是指针数组，64MB 相对进程常驻是小项。
static unsigned int MemProbeLiveCap = 1u << 22;
static void** MemProbeLive = nullptr;
static unsigned int MemProbeLiveN = 0;
static SRWLOCK MemProbeLock = SRWLOCK_INIT;
static bool MemProbeLiveInit()
{
	if (MemProbeLive != nullptr) return true;
	MemProbeLive = (void**)calloc(MemProbeLiveCap, sizeof(void*));
	return MemProbeLive != nullptr;
}
static unsigned int MemProbeLiveSlotCap(void* P, unsigned int Cap)
{
	unsigned long long H = (unsigned long long)(size_t)P;
	H ^= H >> 33; H *= 0xff51afd7ed558ccdULL; H ^= H >> 33;
	return (unsigned int)(H & (Cap - 1));
}
static unsigned int MemProbeLiveSlot(void* P)
{
	return MemProbeLiveSlotCap(P, MemProbeLiveCap);
}
static void* const MemProbeTombstone = (void*)(size_t)-1;
static unsigned int MemProbeTombCount = 0;

// 压实墓碑或按需倍增容量（必须在持 MemProbeLock 写锁下调用，仅用 calloc/free 不触发 operator new）
static void MemProbeLiveRehashLocked()
{
	if (MemProbeLive == nullptr) return;
	unsigned int NewCap = MemProbeLiveCap;
	if (MemProbeLiveN * 2 >= MemProbeLiveCap && MemProbeLiveCap < (1u << 26)) {
		NewCap = MemProbeLiveCap << 1;
	}
	void** NewTab = (void**)calloc(NewCap, sizeof(void*));
	if (NewTab == nullptr) return;
	unsigned int Moved = 0;
	for (unsigned int I = 0; I < MemProbeLiveCap; I++) {
		void* P = MemProbeLive[I];
		if (P == nullptr || P == MemProbeTombstone) continue;
		unsigned int S = MemProbeLiveSlotCap(P, NewCap);
		for (unsigned int K = 0; K < NewCap; K++) {
			unsigned int J = (S + K) & (NewCap - 1);
			if (NewTab[J] == nullptr) {
				NewTab[J] = P;
				Moved++;
				break;
			}
		}
	}
	free(MemProbeLive);
	MemProbeLive = NewTab;
	MemProbeLiveCap = NewCap;
	MemProbeLiveN = Moved;
	MemProbeTombCount = 0;
}

static void MemProbeLiveAdd(void* P)
{
	AcquireSRWLockExclusive(&MemProbeLock);
	if (!MemProbeLiveInit()) {
		ReleaseSRWLockExclusive(&MemProbeLock);
		return;
	}
	if ((unsigned long long)(MemProbeLiveN + MemProbeTombCount) * 4ull >=
		(unsigned long long)MemProbeLiveCap * 3ull) {
		MemProbeLiveRehashLocked();
	}
	unsigned int I = MemProbeLiveSlot(P);
	unsigned int FirstTomb = UINT_MAX;
	for (unsigned int K = 0; K < MemProbeLiveCap; K++) {
		unsigned int J = (I + K) & (MemProbeLiveCap - 1);
		void* S = MemProbeLive[J];
		if (S == nullptr) {
			unsigned int Target = (FirstTomb != UINT_MAX) ? FirstTomb : J;
			if (MemProbeLive[Target] == MemProbeTombstone) {
				if (MemProbeTombCount > 0) MemProbeTombCount--;
			}
			MemProbeLive[Target] = P;
			MemProbeLiveN++;
			ReleaseSRWLockExclusive(&MemProbeLock);
			return;
		}
		if (S == P) {
			ReleaseSRWLockExclusive(&MemProbeLock);
			return;
		}
		if (S == MemProbeTombstone && FirstTomb == UINT_MAX) FirstTomb = J;
	}
	if (FirstTomb != UINT_MAX) {
		if (MemProbeTombCount > 0) MemProbeTombCount--;
		MemProbeLive[FirstTomb] = P;
		MemProbeLiveN++;
		ReleaseSRWLockExclusive(&MemProbeLock);
		return;
	}
	static unsigned int Warned = 0;
	if (Warned < 8) {
		Warned++;
		fprintf(stderr, "[MP] live table FULL n=%u tomb=%u%c",
			MemProbeLiveN, MemProbeTombCount, 10);
		fflush(stderr);
	}
	ReleaseSRWLockExclusive(&MemProbeLock);
}

static bool MemProbeLiveHas(void* P)
{
	AcquireSRWLockShared(&MemProbeLock);
	if (MemProbeLive == nullptr) {
		ReleaseSRWLockShared(&MemProbeLock);
		return false;
	}
	unsigned int I = MemProbeLiveSlot(P);
	for (unsigned int K = 0; K < MemProbeLiveCap; K++) {
		unsigned int J = (I + K) & (MemProbeLiveCap - 1);
		void* S = MemProbeLive[J];
		if (S == nullptr) {
			ReleaseSRWLockShared(&MemProbeLock);
			return false;
		}
		if (S == P) {
			ReleaseSRWLockShared(&MemProbeLock);
			return true;
		}
	}
	ReleaseSRWLockShared(&MemProbeLock);
	return false;
}

static void MemProbeLiveDel(void* P)
{
	AcquireSRWLockExclusive(&MemProbeLock);
	if (MemProbeLive == nullptr) {
		ReleaseSRWLockExclusive(&MemProbeLock);
		return;
	}
	unsigned int I = MemProbeLiveSlot(P);
	for (unsigned int K = 0; K < MemProbeLiveCap; K++) {
		unsigned int J = (I + K) & (MemProbeLiveCap - 1);
		void* S = MemProbeLive[J];
		if (S == nullptr) {
			ReleaseSRWLockExclusive(&MemProbeLock);
			return;
		}
		if (S == P) {
			MemProbeLive[J] = MemProbeTombstone;
			MemProbeTombCount++;
			if (MemProbeLiveN > 0) MemProbeLiveN--;
			ReleaseSRWLockExclusive(&MemProbeLock);
			return;
		}
	}
	ReleaseSRWLockExclusive(&MemProbeLock);
}

// 供服务处理器调用：判定某个指针是否由本分配器分配且尚未释放。
// 这是「该 Release 还是该 Zero」的权威判据 —— 只有本分配器发出的指针
// 才能 delete[]，其余（引擎视图/自管内存）只能停在 Zero。
extern "C" __declspec(dllexport) int MemProbeLiveQuery(void* P)
{
	return MemProbeLiveHas(P) ? 1 : 0;
}

// 供服务处理器调用：返回当前活跃的本分配器指针数与总字节数。
// 用途：在「一次操作前后」各取一次，差值即该操作净泄漏（正）或净归还（负）。
// 只有把「误释放」和「漏释放」分开量化，才能判断一个修复是真修好还是把
// bad-free 换成了内存泄漏。
// 供监控采集使用：返回累计捕获的误释放条数。
// MemProbeReports 本是 static，监控无法直接读，故开一个访问器。
// 顺带说明：这个计数器有 64 上限（避免日志刷屏），不是真实总数——
// 故监控判定应用「> 0 即异常」，而不要期望它准确计数。
extern "C" __declspec(dllexport) unsigned int MemProbeBadFreeCount()
{
	return MemProbeReports;
}

extern "C" __declspec(dllexport) void MemProbeLiveStats(unsigned long long* Count, unsigned long long* Bytes)
{
	unsigned long long N = 0, B = 0;
	AcquireSRWLockShared(&MemProbeLock);
	if (MemProbeLive != nullptr) {
		for (unsigned int I = 0; I < MemProbeLiveCap; I++) {
			void* P = MemProbeLive[I];
			// 墓碑必须跳过：它只是探测链的占位标记，不是指针。
			// 把 (void*)-1 当指针去减 sizeof(Header) 再读 Size 就是 AV
			// （实测改墓碑后 daemon 启动即 0xC0000005）。
			if (P == nullptr || P == MemProbeTombstone) continue;
			N++;
			MemProbeHeader* H = (MemProbeHeader*)((char*)P - sizeof(MemProbeHeader));
			B += H->Size;
		}
	}
	ReleaseSRWLockShared(&MemProbeLock);
	if (Count) *Count = N;
	if (Bytes) *Bytes = B;
}

void MemProbeScanQuarantine(const char* Where)
{
	MemProbeEpoch++;
	{
		static int SelfTest = -1;
		static bool SelfDone = false;
		if (SelfTest < 0) { char* E = nullptr; size_t L = 0; _dupenv_s(&E, &L, "QA_WF_SELFTEST"); SelfTest = (E != nullptr) ? 1 : 0; free(E); }
		if (SelfTest == 1 && !SelfDone && MemProbeQuarN > 0) {
			SelfDone = true;
			MemProbeHeader* Q = MemProbeQuar[MemProbeQuarN - 1];
			if (Q != nullptr && Q->Magic == MemProbeFreed && Q->Size > 0) {
				((unsigned char*)(Q + 1))[0] = 0x00;
				fprintf(stderr, "[QS] selftest armed on ptr=%p size=%llu\n", (void*)(Q + 1), Q->Size);
				fflush(stderr);
			}
		}
	}
	unsigned int N = MemProbeQuarN < MemProbeQuarCap ? MemProbeQuarN : MemProbeQuarCap;
	for (unsigned int I = 0; I < N; I++) {
		MemProbeHeader* H = MemProbeQuar[I];
		if (H == nullptr) continue;
		if (H->Magic != MemProbeFreed) {
			if (H->Magic != 0 && MemProbeWriteReports < 32) {
				MemProbeWriteReports++;
				fprintf(stderr, "[WH] header-corrupt where=%s hdr=%p magic=%llx size=%llu alloc-ret=%p\n",
					Where, (void*)H, H->Magic, H->Size, H->Ret);
				fflush(stderr);
			}
			H->Magic = 0;
			continue;
		}
		unsigned char* Pay = (unsigned char*)(H + 1);
		unsigned int Chk = (unsigned int)(H->Size < 32 ? H->Size : 32);
		if (H->Size <= 512) Chk = (unsigned int)H->Size;
		bool Hit = false;
		unsigned long long HitOff = 0;
		for (unsigned int K = 0; K < Chk; K++) {
			if (Pay[K] != MemProbePoison) { Hit = true; HitOff = K; break; }
		}
		if (!Hit && H->Size > Chk) {
			for (unsigned long long K = (H->Size > 16 ? H->Size - 16 : 0); K < H->Size; K++) {
				if (Pay[K] != MemProbePoison) { Hit = true; HitOff = K; break; }
			}
		}
		if (Hit) {
			{
				if (MemProbeWriteReports < 32) {
					MemProbeWriteReports++;
					fprintf(stderr, "[WF] write-after-free where=%s ptr=%p size=%llu alloc-ret=%p off=%u\n",
						Where, (void*)Pay, H->Size, H->Ret, (unsigned int)HitOff);
					fprintf(stderr, "[WF]   bytes:");
					for (unsigned int K2 = 0; K2 < Chk && K2 < 16; K2++)
						fprintf(stderr, " %02X", Pay[K2]);
					fprintf(stderr, "\n");
					fflush(stderr);
				}
				H->Magic = 0;
				break;
			}
		}
	}
}
static bool MemProbeOn()
{
	static int On = -1;
	if (On < 0) {
		char* E = nullptr; size_t L = 0;
		_dupenv_s(&E, &L, "QA_MEMPROBE");
		On = (E != nullptr && E[0] == '0') ? 0 : 1;
		free(E);
	}
	return On != 0;
}
static bool MemGuardOn()
{
	static int On = -1;
	if (On < 0) { char* E = nullptr; size_t L = 0; _dupenv_s(&E, &L, "QA_MEMGUARD"); On = (E != nullptr) ? 1 : 0; free(E); }
	return On != 0;
}
static unsigned long long MemGuardAllocs = 0;
static volatile int MemGuardArmed = 0;
void MemGuardArm(int On)
{
	static int Allow = -1;
	if (Allow < 0) { char* E = nullptr; size_t L = 0; _dupenv_s(&E, &L, "QA_MEMGUARD"); Allow = (E != nullptr) ? 1 : 0; free(E); }
	MemGuardArmed = (On && Allow) ? 1 : 0;
}
// 锁簿记无锁快照（定义在 ServiceEngine.cpp）。文件作用域声明才会产生
// 外部链接——写在函数体内的 `extern` 在 C++ 下不会，链接期会报 LNK2001。
// 定义在 `namespace Q_A` 内，这里必须带上同一个命名空间，否则链接期
// 解析的是全局 ::SvcLockSnapForVeh。
namespace Q_A { void SvcLockSnapForVeh(long&, long&, long&, long&,
	long&, long&, long&, long&); }

static LONG CALLBACK MemGuardVeh(EXCEPTION_POINTERS* EP)
{
	if (EP->ExceptionRecord->ExceptionCode != EXCEPTION_ACCESS_VIOLATION) return EXCEPTION_CONTINUE_SEARCH;
	static unsigned int Reports = 0;
	if (Reports < 16) {
		Reports++;
		void* Frames[32];
		unsigned short N = CaptureStackBackTrace(0, 32, Frames, nullptr);
		// 模块基址必须一起打：沙盒 daemon 每次 ASLR 基址不同，只留帧地址
		// 事后无法还原到 .map（实测用"相邻帧差"反推会得到上万候选、全是误报）。
		HMODULE HMod = GetModuleHandleA(nullptr);
		fprintf(stderr, "[GV] av=addr=%p write=%llu n=%u base=%p\n",
			(void*)EP->ExceptionRecord->ExceptionInformation[1],
			(unsigned long long)EP->ExceptionRecord->ExceptionInformation[0],
			(unsigned int)N, (void*)HMod);
		for (unsigned short I = 0; I < N; I++)
			fprintf(stderr, "[GV]   #%u %p rva=%llX\n", (unsigned int)I, Frames[I],
				(unsigned long long)((char*)Frames[I] - (char*)HMod));
		// 锁簿记快照：判断这次 AV 是不是"加锁/解锁簿记已经坏了"导致的。
		// VEH 里**绝不能取锁**（会与被卡的线程一起堵死），只能无锁读 SRW
		// 的 _Thread_id/_Count 两个字段——这正是区分两种根因的关键证据：
		//   * 若异常时某把锁的 Cnt < 0 或 holder 已死 → 竞争/中毒，属并发问题；
		//   * 若几把锁都干净（-1/0）→ 纯数据形状越界，与加锁无关。
		try {
			long Q1 = -1, Q2 = 0, K1 = -1, K2 = 0, S1 = -1, S2 = 0, V1 = -1, V2 = 0;
			Q_A::SvcLockSnapForVeh(Q1, Q2, K1, K2, S1, S2, V1, V2);
			fprintf(stderr,
				"[GV] locks qfm=%ld/%ld krsw=%ld/%ld slm=%ld/%ld varb=%ld/%ld tid=%lu\n",
				Q1, Q2, K1, K2, S1, S2, V1, V2,
				(unsigned long)GetCurrentThreadId());
		}
		catch (...) {}
		fflush(stderr);
	}
	return EXCEPTION_CONTINUE_SEARCH;
}
static void* MemProbeAlloc(size_t N)
{
	if (!MemProbeOn()) return malloc(N);
	if (MemGuardArmed && N <= 256 && MemGuardAllocs < 400000) {
		unsigned long long Need = (unsigned long long)sizeof(MemProbeHeader) + N;
		unsigned long long Page = 4096;
		unsigned long long Data = ((Need + Page - 1) / Page) * Page;
		unsigned char* Base = (unsigned char*)VirtualAlloc(nullptr, Data + Page,
			MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
		if (Base != nullptr) {
			DWORD Old = 0;
			VirtualProtect(Base + Data, Page, PAGE_NOACCESS, &Old);
			MemGuardAllocs++;
			MemProbeHeader* H = (MemProbeHeader*)(Base + Data - Need);
			H->Magic = MemProbeMagic | 0x8000000000000000ULL;
			H->Size = N;
			H->Ret = _ReturnAddress();
			H->Epoch = 0;
			return (char*)H + sizeof(MemProbeHeader);
		}
	}
	void* Raw = malloc(sizeof(MemProbeHeader) + N);
	if (Raw == nullptr) throw std::bad_alloc();
	MemProbeHeader* H = (MemProbeHeader*)Raw;
	H->Magic = MemProbeMagic;
	H->Size = N;
	H->Ret = _ReturnAddress();
	H->Epoch = 0;
	MemProbeLiveAdd((char*)Raw + sizeof(MemProbeHeader));
	return (char*)Raw + sizeof(MemProbeHeader);
}
static bool MemQuarOn()
{
	static int On = -1;
	if (On < 0) { char* E = nullptr; size_t L = 0; _dupenv_s(&E, &L, "QA_MEMQUAR"); On = (E != nullptr) ? 1 : 0; free(E); }
	return On != 0;
}

static void MemProbeFree(void* P)
{
	if (P == nullptr) return;
	if (!MemProbeOn()) { free(P); return; }
	MemProbeHeader* H = (MemProbeHeader*)((char*)P - sizeof(MemProbeHeader));
	if (H->Magic == (MemProbeMagic | 0x8000000000000000ULL)) {
		unsigned long long Need = (unsigned long long)sizeof(MemProbeHeader) + H->Size;
		unsigned long long Page = 4096;
		unsigned long long Data = ((Need + Page - 1) / Page) * Page;
		unsigned char* Base = (unsigned char*)H - (Data - Need);
		H->Magic = 0;
		SvcWatchFree(P);
		VirtualFree(Base, 0, MEM_RELEASE);
		return;
	}
	if (H->Magic != MemProbeMagic) {
		if (MemProbeReports < 64) {
			MemProbeReports++;
			void* Frames[24];
			unsigned short N = CaptureStackBackTrace(0, 24, Frames, nullptr);
			bool InLive = MemProbeLiveHas(P);
			// 判据：
			//   在活跃表 + magic==0  → 真·双重释放（ours, double-free）
			//   不在活跃表           → 外来指针（foreign，引擎自管内存被误放）
			const char* Kind = InLive ? "DOUBLE-FREE(ours)"
				: "FOREIGN(not from new/new[])";
			fprintf(stderr, "[MF] bad-free ptr=%p magic=%llx kind=%s live=%u n=%u base=%p alloc_from=%p size=%llu\n",
				P, H->Magic, Kind, (unsigned int)MemProbeLiveN, (unsigned int)N,
				(void*)GetModuleHandleA(nullptr), H->Ret, H->Size);
			for (unsigned short I = 0; I < N; I++)
				fprintf(stderr, "[MF]   #%u %p\n", (unsigned int)I, Frames[I]);
			fflush(stderr);
		}
		return;
	}
	SvcWatchFree(P);
	MemProbeLiveDel(P);
	if (!MemQuarOn()) { H->Magic = 0; free(H); return; }
	H->Magic = MemProbeFreed;
	H->Epoch = MemProbeEpoch;
	{
		unsigned char* Pay = (unsigned char*)(H + 1);
		for (unsigned long long K = 0; K < H->Size; K++) Pay[K] = MemProbePoison;
	}
	if (MemProbeQuarN < MemProbeQuarCap) {
		MemProbeQuar[MemProbeQuarN++] = H;
	}
	else {
		MemProbeHeader* Old = MemProbeQuar[MemProbeQuarN % MemProbeQuarCap];
		MemProbeQuar[MemProbeQuarN % MemProbeQuarCap] = H;
		MemProbeQuarN++;
		if (Old != nullptr && Old->Magic == MemProbeFreed) { Old->Magic = 0; free(Old); }
	}
}
void* operator new(size_t N) { return MemProbeAlloc(N); }
void* operator new[](size_t N) { return MemProbeAlloc(N); }
void* operator new(size_t N, const std::nothrow_t&) noexcept { try { return MemProbeAlloc(N); } catch (...) { return nullptr; } }
void* operator new[](size_t N, const std::nothrow_t&) noexcept { try { return MemProbeAlloc(N); } catch (...) { return nullptr; } }
void operator delete(void* P) noexcept { MemProbeFree(P); }
void operator delete(void* P, std::size_t) noexcept { MemProbeFree(P); }
void operator delete[](void* P) noexcept { MemProbeFree(P); }
void operator delete[](void* P, std::size_t) noexcept { MemProbeFree(P); }

int main(int argc, char** argv)
{
	AddVectoredExceptionHandler(1, MemGuardVeh);
	// cwd 自锚定到 exe 目录（两级深 → ..\.. 即仓库根）。
	{
		char ExePath[MAX_PATH];
		if (GetModuleFileNameA(nullptr, ExePath, MAX_PATH)) {
			std::string Dir(ExePath);
			size_t Pos = Dir.find_last_of("\\/");
			if (Pos != std::string::npos) {
				Dir.resize(Pos);
				SetCurrentDirectoryA(Dir.c_str());
			}
		}
	}

	bool SandboxMode = false;
	for (int I = 1; I < argc; I++) {
		if (strcmp(argv[I], "--sandbox") == 0) SandboxMode = true;
	}
	for (int I = 1; I < argc; I++) {
		if (strcmp(argv[I], "--daemon") == 0) { FILE* _DF = _fsopen("daemon_err.log", "a", _SH_DENYNO); if (_DF) { _dup2(_fileno(_DF), _fileno(stderr)); } return Q_A::ServiceDaemonMain(SandboxMode); }
	}

	std::cout << std::unitbuf;
	std::cout << "Service_Base generator/tests\n";
	bool Ok = true;

	bool GenResult = Q_A::ServiceGenerateKRSDataFunction(Q_A::EmptyElement, Q_A::EmptyElement);
	std::cout << "ServiceGenerateKRSData: " << (GenResult ? "PASS" : "FAIL") << "\n";
	Ok = Ok && GenResult;

	bool AssistGenResult = Q_A::AssistGenerateKRSDataFunction(Q_A::EmptyElement, Q_A::EmptyElement);
	std::cout << "AssistGenerateKRSData: " << (AssistGenResult ? "PASS" : "FAIL") << "\n";
	Ok = Ok && AssistGenResult;

	// ===== 请求-响应文件回环测试 =====
	const std::string ExchangeDir = "..\\..\\KRS\\Service_Exchange_Test";
	CreateDirectoryA(ExchangeDir.c_str(), nullptr);
	CreateDirectoryA((ExchangeDir + "\\requests").c_str(), nullptr);
	CreateDirectoryA((ExchangeDir + "\\responses").c_str(), nullptr);

	// 1. 构造请求类型包：Order[3]{seq=42, op="service.echo", params={{who,"devin"}}}
	Element SeqC, OpC, WhoNameC, WhoValC;
	MakeUIntE(42, SeqC);
	MakeBytesE("service.echo", 13, OpC);
	MakeBytesE("who", 4, WhoNameC);
	MakeBytesE("devin", 6, WhoValC);

	Element SeqPkg, OpPkg, WhoNamePkg, WhoValPkg, PairPkg, ParamsPkg, ParamsOrder, ReqRoot, ReqPkg;
	Pack(2, SeqC, SeqPkg);
	Pack(3, OpC, OpPkg);
	Pack(3, WhoNameC, WhoNamePkg);
	Pack(3, WhoValC, WhoValPkg);

	// params = Order[1]{ Order[2]{whoPkg, devinPkg} }
	{
		Element PairOrder;
		Element U;
		MakeUIntE(2, U);
		UIntNewElementOrderFunction(U, PairOrder);	// 序偶本体
		ReleaseElementFunction(EmptyElement, U);
		GetEleOrder(PairOrder, 0) &= WhoNamePkg;
		GetEleOrder(PairOrder, 1) &= WhoValPkg;
		PackOrder(PairOrder, PairPkg);
		ReleaseElementFunction(EmptyElement, PairOrder);
	}
	{
		Element U;
		MakeUIntE(1, U);
		UIntNewElementOrderFunction(U, ParamsOrder);
		ReleaseElementFunction(EmptyElement, U);
		GetEleOrder(ParamsOrder, 0) &= PairPkg;
		PackOrder(ParamsOrder, ParamsPkg);
	}
	{
		Element U;
		MakeUIntE(3, U);
		UIntNewElementOrderFunction(U, ReqRoot);
		ReleaseElementFunction(EmptyElement, U);
		GetEleOrder(ReqRoot, 0) &= SeqPkg;
		GetEleOrder(ReqRoot, 1) &= OpPkg;
		GetEleOrder(ReqRoot, 2) &= ParamsPkg;
		PackOrder(ReqRoot, ReqPkg);
	}

	// 2. 编码 → 加文件帧头写 .req
	{
		Element EncDomain, EncStream;
		Element U;
		MakeUIntE(1, U);
		UIntNewElementOrderFunction(U, EncDomain);
		ReleaseElementFunction(EmptyElement, U);
		GetEleOrder(EncDomain, 0) |= ReqPkg;
		ServiceEncodeFunction(EncDomain, EncStream);
		ZeroElementFunction(EmptyElement, GetEleOrder(EncDomain, 0));
		ReleaseElementFunction(EmptyElement, EncDomain);

		std::string File;
		unsigned int V = 0x51535251;	// QSRQ
		File.append((char*)&V, (char*)&V + 4);
		V = 1;
		File.append((char*)&V, (char*)&V + 4);
		File.append(EncStream.KeySpace, EncStream.KeySpace + EncStream.Size);
		ReleaseElementFunction(EmptyElement, EncStream);

		std::ofstream Out(ExchangeDir + "\\requests\\42.req",
			std::ios::binary | std::ios::trunc);
		Out.write(File.data(), (std::streamsize)File.size());
		Out.close();
	}
	ReleaseElementFunction(EmptyElement, SeqC);
	ReleaseElementFunction(EmptyElement, OpC);
	ReleaseElementFunction(EmptyElement, WhoNameC);
	ReleaseElementFunction(EmptyElement, WhoValC);

	// 3. ServiceRequestNext 认领
	Element DirC, TimeoutC, NxDomain, NxRange;
	MakeBytesE(ExchangeDir.c_str(), (unsigned int)ExchangeDir.size() + 1, DirC);
	MakeUIntE(0, TimeoutC);
	{
		Element U;
		MakeUIntE(2, U);
		UIntNewElementOrderFunction(U, NxDomain);
		ReleaseElementFunction(EmptyElement, U);
		GetEleOrder(NxDomain, 0) |= DirC;
		GetEleOrder(NxDomain, 1) |= TimeoutC;
	}
	ServiceRequestNextFunction(NxDomain, NxRange);
	ZeroElementFunction(EmptyElement, GetEleOrder(NxDomain, 0));
	ZeroElementFunction(EmptyElement, GetEleOrder(NxDomain, 1));
	ReleaseElementFunction(EmptyElement, NxDomain);

	bool Found = GetBoolElement(GetEleOrder(NxRange, 0));
	std::cout << "ServiceRequestNext found: " << (Found ? "PASS" : "FAIL") << "\n";
	Ok = Ok && Found;

	// 4. ServiceField 提取 op/who
	if (Found) {
		Element& Req = GetEleOrder(NxRange, 1);

		Element NameC, FDomain, OpOut;
		MakeBytesE("op", 3, NameC);
		{
			Element U;
			MakeUIntE(2, U);
			UIntNewElementOrderFunction(U, FDomain);
			ReleaseElementFunction(EmptyElement, U);
			GetEleOrder(FDomain, 0) |= Req;
			GetEleOrder(FDomain, 1) |= NameC;
		}
		ServiceFieldFunction(FDomain, OpOut);
		bool OpOk = OpOut.Size == 13 && memcmp(OpOut.KeySpace, "service.echo", 13) == 0;
		std::cout << "ServiceField op: " << (OpOk ? "PASS" : "FAIL") << "\n";
		Ok = Ok && OpOk;
		ReleaseElementFunction(EmptyElement, OpOut);
		ReleaseElementFunction(EmptyElement, NameC);
		ZeroElementFunction(EmptyElement, GetEleOrder(FDomain, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(FDomain, 1));
		ReleaseElementFunction(EmptyElement, FDomain);

		Element WhoC, WDomain, WhoOut;
		MakeBytesE("who", 4, WhoC);
		{
			Element U;
			MakeUIntE(2, U);
			UIntNewElementOrderFunction(U, WDomain);
			ReleaseElementFunction(EmptyElement, U);
			GetEleOrder(WDomain, 0) |= Req;
			GetEleOrder(WDomain, 1) |= WhoC;
		}
		ServiceFieldFunction(WDomain, WhoOut);
		bool WhoOk = WhoOut.Size == 6 && memcmp(WhoOut.KeySpace, "devin", 6) == 0;
		std::cout << "ServiceField who: " << (WhoOk ? "PASS" : "FAIL") << "\n";
		Ok = Ok && WhoOk;
		ReleaseElementFunction(EmptyElement, WhoOut);
		ReleaseElementFunction(EmptyElement, WhoC);
		ZeroElementFunction(EmptyElement, GetEleOrder(WDomain, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(WDomain, 1));
		ReleaseElementFunction(EmptyElement, WDomain);

		// 5. 组响应 Order[3]{ok=true, payload=echo流, err=""} → ServiceRespond
		Element OkC, PayC, ErrC, OkPkg, PayPkg, ErrPkg, RespOrder;
		MakeBoolE(true, OkC);
		MakeBytesE("echo:devin", 11, PayC);
		MakeBytesE("", 1, ErrC);
		Pack(1, OkC, OkPkg);
		Pack(3, PayC, PayPkg);
		Pack(3, ErrC, ErrPkg);
		{
			Element U;
			MakeUIntE(3, U);
			UIntNewElementOrderFunction(U, RespOrder);
			ReleaseElementFunction(EmptyElement, U);
			GetEleOrder(RespOrder, 0) &= OkPkg;
			GetEleOrder(RespOrder, 1) &= PayPkg;
			GetEleOrder(RespOrder, 2) &= ErrPkg;
		}

		Element RDomain, RBool;
		{
			Element U;
			MakeUIntE(3, U);
			UIntNewElementOrderFunction(U, RDomain);
			ReleaseElementFunction(EmptyElement, U);
			GetEleOrder(RDomain, 0) |= DirC;
			GetEleOrder(RDomain, 1) |= Req;
			GetEleOrder(RDomain, 2) |= RespOrder;
		}
		ServiceRespondFunction(RDomain, RBool);
		bool RspOk = GetBoolElement(RBool);
		std::cout << "ServiceRespond: " << (RspOk ? "PASS" : "FAIL") << "\n";
		Ok = Ok && RspOk;

		// 6. 校验 .rsp 文件可解码且 seq=42/ok=1
		std::ifstream In(ExchangeDir + "\\responses\\42.rsp", std::ios::binary);
		std::string RspFile((std::istreambuf_iterator<char>(In)), std::istreambuf_iterator<char>());
		In.close();
		bool FileOk = RspFile.size() > 8 &&
			*(unsigned int*)RspFile.data() == 0x51535250;
		Element RspStream, RspPkg;
		MakeBytesE(RspFile.data() + 8, (unsigned int)RspFile.size() - 8, RspStream);
		try {
			Element DDomain;
			Element U;
			MakeUIntE(1, U);
			UIntNewElementOrderFunction(U, DDomain);
			ReleaseElementFunction(EmptyElement, U);
			GetEleOrder(DDomain, 0) |= RspStream;
			ServiceDecodeFunction(DDomain, RspPkg);
			ZeroElementFunction(EmptyElement, GetEleOrder(DDomain, 0));
			ReleaseElementFunction(EmptyElement, DDomain);

			Element& RspRoot = GetEleOrder(RspPkg, 1);
			bool SeqOk = GetUIntElement(GetEleOrder(GetEleOrder(RspRoot, 0), 1)) == 42;
			bool OkOk = GetBoolElement(GetEleOrder(GetEleOrder(RspRoot, 1), 1)) == true;
			FileOk = FileOk && SeqOk && OkOk;
			ReleaseElementFunction(EmptyElement, RspPkg);
		}
		catch (...) {
			FileOk = false;
		}
		ReleaseElementFunction(EmptyElement, RspStream);
		std::cout << "Response file decode: " << (FileOk ? "PASS" : "FAIL") << "\n";
		Ok = Ok && FileOk;

		ReleaseElementFunction(EmptyElement, OkC);
		ReleaseElementFunction(EmptyElement, PayC);
		ReleaseElementFunction(EmptyElement, ErrC);
		ReleaseElementFunction(EmptyElement, RespOrder);
		ReleaseElementFunction(EmptyElement, RDomain);
		ReleaseElementFunction(EmptyElement, RBool);
	}

	ReleaseElementFunction(EmptyElement, ReqPkg);
	ReleaseElementFunction(EmptyElement, NxRange);
	ReleaseElementFunction(EmptyElement, DirC);
	ReleaseElementFunction(EmptyElement, TimeoutC);

	std::cout << (Ok ? "Result: PASS\n" : "Result: FAIL\n");
	return Ok ? 0 : 1;
}
