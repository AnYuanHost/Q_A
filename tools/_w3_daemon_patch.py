# -*- coding: utf-8 -*-
# W3 提交链补丁（二次修订版）
# A) Service.cpp + Service.h：新增 ServiceKBaseObject 原语（对象详情读取）
# B) ServiceDaemon.cpp：ws.* 宿主 op 助手 + 5 个分派分支 + include 补充
import io, sys

CPP = 'D:/AGI/Q_A/AI0001/Q_A/Service_Base/h.cpp/Service.cpp'
H   = 'D:/AGI/Q_A/AI0001/Q_A/Service_Base/h.cpp/Service.h'
DMN = 'D:/AGI/Q_A/AI0001/Q_A/Service_Base/h.cpp/ServiceDaemon.cpp'

# ============ A) Service.cpp：ServiceKBaseObjectFunction ============
KB_OBJ_FUNC = r'''
	// ServiceKBaseObject：Domain = {语境SI UInt, 对象SI UInt, EES}；
	// Range = TagOrder 对象包 {si,name,size,pairs:[{q:uint,t:"si"|"bytes",v}]}——
	// 单对象序偶全表读，供前端编辑视图与提交链 diff 使用。
	bool ServiceKBaseObjectFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);

		unsigned int CtxUInt = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int ObjUInt = GetUIntElement(GetEleOrder(Domain, 1));
		Element& EES = GetEleOrder(Domain, 2);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element CtxSIEle, ObjSIEle;
		GetUIntElement(UIntElement) = CtxUInt;
		UIntToSuperIndexFunction(UIntElement, CtxSIEle);
		GetUIntElement(UIntElement) = ObjUInt;
		UIntToSuperIndexFunction(UIntElement, ObjSIEle);

		Element Para3;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, Para3);

		Element ObjEle;
		ZeroElementFunction(EmptyElement, ObjEle);
		GetEleOrder(Para3, 0) |= CtxSIEle;
		GetEleOrder(Para3, 1) |= ObjSIEle;
		GetEleOrder(Para3, 2) |= EES;
		try {
			ReadElementEnvironmentSearcherFunction(Para3, ObjEle);
		}
		catch (Element&) {
			ZeroElementFunction(EmptyElement, ObjEle);
		}

		std::string Name;
		unsigned int ObjSize = ObjEle.Size;
		std::vector<Element> PairStore;
		if (ObjEle.KeySpace != nullptr &&
			ElementOrderSetTest(ObjEle, ElementOrderSet) &&
			GetEleOrderSize(ObjEle) >= 1 &&
			ElementOrderSetTest(GetEleOrder(ObjEle, 0), ElementOrderSet)) {
			ObjSize = GetEleOrder(ObjEle, 0).Size;
			Element& PairTable = GetEleOrder(ObjEle, 0);
			for (unsigned int P = 0; P < GetEleOrderSize(PairTable); P++) {
				Element& Pr = GetEleOrder(PairTable, P);
				if (!ElementOrderSetTest(Pr, ElementOrderSet) ||
					GetEleOrderSize(Pr) < 2) {
					continue;
				}
				Element& QS = GetEleOrder(Pr, 0);
				if (!SuperIndexSetTest(QS, SuperIndexSet)) {
					continue;
				}
				SuperIndexToUIntFunction(QS, UIntElement);
				unsigned int Q = GetUIntElement(UIntElement);
				Element& Mat = GetEleOrder(Pr, 1);

				if (Q == (ObjUInt & 0xFFFF0000u) + IntentionalitySuperIndex::ShowStream &&
					Mat.KeySpace != nullptr && Mat.Size > 0) {
					Name = GbkToUtf8(Mat.KeySpace, Mat.Size);
				}

				Element QP, MP, It;
				SvcUIntPkg(Q, QP);
				if (SuperIndexSetTest(Mat, SuperIndexSet)) {
					Element TU;
					SuperIndexToUIntFunction(Mat, TU);
					Element TP, VP;
					SvcStrPkgN("si", TP);
					SvcUIntPkg(GetUIntElement(TU), VP);
					SvcObjPkg({ {"t",&TP},{"v",&VP} }, MP);
					ReleaseElementFunction(EmptyElement, TU);
					ReleaseElementFunction(EmptyElement, TP);
					ReleaseElementFunction(EmptyElement, VP);
				}
				else {
					Element TP, VP;
					SvcStrPkgN("bytes", TP);
					Element C;
					GetUIntElement(UIntElement) =
						Mat.KeySpace != nullptr ? Mat.Size : 0;
					ResizeElementFunction(UIntElement, C);
					if (Mat.KeySpace != nullptr && Mat.Size > 0) {
						memcpy_s(C.KeySpace, C.Size, Mat.KeySpace, Mat.Size);
					}
					SvcPack(3, C, VP);
					ReleaseElementFunction(EmptyElement, C);
					SvcObjPkg({ {"t",&TP},{"v",&VP} }, MP);
					ReleaseElementFunction(EmptyElement, TP);
					ReleaseElementFunction(EmptyElement, VP);
				}
				SvcObjPkg({ {"q",&QP},{"m",&MP} }, It);
				PairStore.push_back(It);
				ReleaseElementFunction(EmptyElement, QP);
				ReleaseElementFunction(EmptyElement, MP);
			}
		}

		Element SiP, NmP, SzP, PsP;
		SvcUIntPkg(ObjUInt, SiP);
		SvcStrPkgN(Name, NmP);
		SvcUIntPkg(ObjSize, SzP);
		{
			std::vector<Element*> Its;
			for (auto& E : PairStore) Its.push_back(&E);
			SvcArrPkg(Its, PsP);
		}
		SvcObjPkg({ {"si",&SiP},{"name",&NmP},{"size",&SzP},{"pairs",&PsP} }, Range);
		ReleaseElementFunction(EmptyElement, SiP);
		ReleaseElementFunction(EmptyElement, NmP);
		ReleaseElementFunction(EmptyElement, SzP);
		ReleaseElementFunction(EmptyElement, PsP);
		for (auto& E : PairStore) ReleaseElementFunction(EmptyElement, E);

		ZeroElementFunction(EmptyElement, ObjEle);	// 读视图
		ReleaseElementFunction(EmptyElement, Para3);
		ReleaseElementFunction(EmptyElement, CtxSIEle);
		ReleaseElementFunction(EmptyElement, ObjSIEle);
		ReleaseElementFunction(EmptyElement, UIntElement);
		return true;
	}
'''

KB_OBJ_DECL_H = r'''
	// ServiceKBaseObject：Domain = {语境SI UInt元素, 对象SI UInt元素, EES 元素}；
	// Range = TagOrder 对象包 {si,name,size,pairs:[{q,t,v}]}——单对象全表读。
	bool ServiceKBaseObjectFunction(Element& Domain, Element& Range);
'''

KB_OBJ_EXPORT = '''\t__declspec(dllexport) Q_A::Map ServiceKBaseObject(\n\t\t&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::ServiceKBaseObjectFunction);\n'''

# ============ B) ServiceDaemon.cpp 助手段 ============
DAEMON_HELPERS = r'''
	// ===== W3 工作区写链（ws.* 宿主 op）=====
	struct WsLibInfo {
		unsigned int Offset = 0;
		std::string Folder;
		bool Mounted = false;
	};

	// 语境 → 库定位：SubEES 页内最小对象 SI 取段偏移；文件夹经 exe 侧
	// 文件夹字典（挂载时已登记 [offset,+0xFFFF] 段映射）。
	bool SvcWsLibInfo(Element& EES, unsigned int CtxUInt, WsLibInfo& Info)
	{
		Element UIntE;
		NewUIntElementFunction(EmptyElement, UIntE);
		Element& SubTable = GetEleOrder(EES, EES_Base_Struct::EESSubEES);
		unsigned int MinSI = UINT_MAX;
		for (unsigned int midI = 0; SubTable.KeySpace != nullptr &&
			midI < GetEleOrderSize(SubTable); midI++) {
			Element& It = GetEleOrder(SubTable, midI);
			if (!ElementOrderSetTest(It, ElementOrderSet) ||
				GetEleOrderSize(It) <= EES_Base_Struct::SubEESEle ||
				!SuperIndexSetTest(GetEleOrder(It, EES_Base_Struct::SubEESSuperIndex), SuperIndexSet)) {
				continue;
			}
			SuperIndexToUIntFunction(GetEleOrder(It, EES_Base_Struct::SubEESSuperIndex), UIntE);
			if (GetUIntElement(UIntE) != CtxUInt) continue;
			Info.Mounted = true;
			Element& SubEle = GetEleOrder(It, EES_Base_Struct::SubEESEle);
			if (ElementOrderSetTest(SubEle, ElementOrderSet) &&
				GetEleOrderSize(SubEle) > SuperIndexSubEES_Struct::SEES_SI_Parameter &&
				ElementOrderSetTest(GetEleOrder(SubEle, SuperIndexSubEES_Struct::SEES_SI_Parameter), ElementOrderSet) &&
				GetEleOrderSize(GetEleOrder(SubEle, SuperIndexSubEES_Struct::SEES_SI_Parameter)) > SuperIndexSubEES_Struct::SEES_SI_End &&
				ElementOrderSetTest(GetEleOrder(SubEle, SuperIndexSubEES_Struct::SEES_SI_Order), ElementOrderSet)) {
				Element& SISP = GetEleOrder(SubEle, SuperIndexSubEES_Struct::SEES_SI_Parameter);
				unsigned int PageSize = GetUIntElement(GetEleOrder(SISP, SuperIndexSubEES_Struct::SEES_SI_PageSize));
				unsigned int Total = GetUIntElement(GetEleOrder(SISP, SuperIndexSubEES_Struct::SEES_SI_End));
				Element& Pages = GetEleOrder(SubEle, SuperIndexSubEES_Struct::SEES_SI_Order);
				for (unsigned int P = 0; PageSize != 0 && P < Total; P++) {
					unsigned int PgIdx = P / PageSize;
					if (PgIdx >= GetEleOrderSize(Pages)) break;
					Element& Page = GetEleOrder(Pages, PgIdx);
					unsigned int SlotSI = (P % PageSize) * 3;
					if (SlotSI >= GetEleOrderSize(Page)) break;
					Element& ObjSI = GetEleOrder(Page, SlotSI);
					if (!SuperIndexSetTest(ObjSI, SuperIndexSet)) continue;
					SuperIndexToUIntFunction(ObjSI, UIntE);
					if (GetUIntElement(UIntE) < MinSI) MinSI = GetUIntElement(UIntE);
				}
			}
			break;
		}
		if (Info.Mounted && MinSI != UINT_MAX) {
			Info.Offset = MinSI & 0xFFFF0000u;
			Element SIEle, FolderView;
			GetUIntElement(UIntE) = Info.Offset;
			UIntToSuperIndexFunction(UIntE, SIEle);
			ZeroElementFunction(EmptyElement, FolderView);
			try {
				ReadKRSFolderDictionariesFunction(SIEle, FolderView);
			}
			catch (Element&) {
				ZeroElementFunction(EmptyElement, FolderView);
			}
			if (FolderView.KeySpace != nullptr) {
				Info.Folder.assign(FolderView.KeySpace, FolderView.Size);
				while (!Info.Folder.empty() &&
					(Info.Folder.back() == '\0' || Info.Folder.back() == '/' ||
						Info.Folder.back() == '\\')) {
					Info.Folder.pop_back();
				}
			}
			ZeroElementFunction(EmptyElement, FolderView);
			ReleaseElementFunction(EmptyElement, SIEle);
		}
		ReleaseElementFunction(EmptyElement, UIntE);
		return Info.Mounted && Info.Offset != 0 && !Info.Folder.empty();
	}

	// 全局 UMSO 上按符号名调插件 Map（dll 经符号表桥接已注册）。
	// Out 为 Range 深拷贝；返回 false = 映射未注册或调用失败。
	bool SvcUMSCall(const char* Name, Element& Dom, Element& Out)
	{
		Element NameC;
		MakeBytesE(Name, (unsigned int)strlen(Name) + 1, NameC);
		Element U, Pair;
		MakeUIntE(2, U);
		UIntNewElementOrderFunction(U, Pair);
		ReleaseElementFunction(EmptyElement, U);
		GetEleOrder(Pair, 0) |= NameC;
		GetEleOrder(Pair, 1) |= UniversalMapSearcherElement;
		Element Sel;
		ZeroElementFunction(EmptyElement, Sel);
		bool Ok = false;
		try {
			SelectUniversalMapSearcherOrderFunction(Pair, Sel);
			if (Sel.KeySpace != nullptr) {
				Map& M = *(Map*)Sel.KeySpace;
				Ok = M.MapActive != nullptr && M.MapActive(Dom, Out);
			}
		}
		catch (...) {
			Ok = false;
		}
		ZeroElementFunction(EmptyElement, Sel);	// 序偶值视图
		ReleaseElementFunction(EmptyElement, Pair);
		ReleaseElementFunction(EmptyElement, NameC);
		return Ok;
	}

	// 版本文件 <folder>\_version.txt 存 u32 十进制。
	unsigned int SvcWsVersionRead(const std::string& Folder)
	{
		std::ifstream F(Folder + "\\_version.txt", std::ios::binary);
		if (!F.is_open()) return 0;
		unsigned int V = 0;
		F >> V;
		return V;
	}

	void SvcWsVersionWrite(const std::string& Folder, unsigned int V)
	{
		std::ofstream F(Folder + "\\_version.txt", std::ios::binary | std::ios::trunc);
		F << V;
	}

	// 快照根 <repo>\KRS\_snapshots\lib_<hexOffset>\（cwd = x64\Release）。
	std::string SvcWsSnapRoot(unsigned int Offset)
	{
		char B[32];
		_snprintf_s(B, sizeof(B), _TRUNCATE, "lib_%06X", Offset);
		return std::string("..\\..\\KRS\\_snapshots\\") + B;
	}

	void SvcWsMkdirs(const std::string& Path)
	{
		std::string Cur;
		for (size_t I = 0; I < Path.size(); I++) {
			char C = Path[I];
			if ((C == '\\' || C == '/') && !Cur.empty()) {
				CreateDirectoryA(Cur.c_str(), nullptr);
			}
			Cur += C;
		}
		CreateDirectoryA(Path.c_str(), nullptr);
	}

	void SvcWsCopyTree(const std::string& Src, const std::string& Dst)
	{
		CreateDirectoryA(Dst.c_str(), nullptr);
		WIN32_FIND_DATAA Fd;
		HANDLE H = FindFirstFileA((Src + "\\*.txt").c_str(), &Fd);
		if (H != INVALID_HANDLE_VALUE) {
			do {
				if (!(Fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
					CopyFileA((Src + "\\" + Fd.cFileName).c_str(),
						(Dst + "\\" + Fd.cFileName).c_str(), FALSE);
				}
			} while (FindNextFileA(H, &Fd));
			FindClose(H);
		}
	}

	// 事务 journal：<snap root>\_journal.txt 内存放快照目录名；
	// 提交开始前若发现残留则以该快照回滚库文件夹（崩溃恢复）。
	std::string SvcWsJournalPath(unsigned int Offset)
	{
		return SvcWsSnapRoot(Offset) + "\\_journal.txt";
	}

	bool SvcWsJournalRead(unsigned int Offset, std::string& SnapDir)
	{
		std::ifstream F(SvcWsJournalPath(Offset), std::ios::binary);
		if (!F.is_open()) return false;
		std::getline(F, SnapDir);
		return !SnapDir.empty();
	}

	void SvcWsJournalWrite(unsigned int Offset, const std::string& SnapDir)
	{
		SvcWsMkdirs(SvcWsSnapRoot(Offset));
		std::ofstream F(SvcWsJournalPath(Offset), std::ios::binary | std::ios::trunc);
		F << SnapDir;
	}

	void SvcWsJournalClear(unsigned int Offset)
	{
		DeleteFileA(SvcWsJournalPath(Offset).c_str());
	}

	// 幂等缓存：最近 64 条 requestId → {version, applied}。
	struct WsIdemItem { std::string ReqId; unsigned int Version; unsigned int Applied; };
	std::deque<WsIdemItem> gWsIdem;

	// <folder>\<Offset+3>.txt → CannedData 质料 → ISID 元素（拥有）。
	bool SvcWsIsidFromFile(const std::string& Folder, unsigned int Offset, Element& IsidOut)
	{
		Element ObjEle;
		if (!SvcObjIO::ReadObjectFile(
			Folder + "\\" + std::to_string(Offset + 3) + ".txt", ObjEle)) {
			return false;
		}
		Element Mat;
		ZeroElementFunction(EmptyElement, Mat);
		bool Ok = SvcObjIO::ObjectReadSlot(ObjEle, Offset + 2, Mat);
		if (Ok && Mat.KeySpace != nullptr) {
			NewIntentionalitySuperIndexDictionariesFunction(EmptyElement, IsidOut);
			InformationToIntentionalitySuperIndexDictionariesFunction(Mat, IsidOut);
		}
		else {
			Ok = false;
		}
		ZeroElementFunction(EmptyElement, Mat);
		ReleaseIntentionalityObjectFunction(EmptyElement, ObjEle);
		return Ok;
	}

	// 语境重挂：按活语境 SIID 对象重建 ISID 登出 → 从（已还原的）
	// 文件重建 ISID 重新登录。仅 ws.commit 回滚 / snapshot.restore 使用。
	void SvcWsReloadContext(Element& CtxSIEle, Element& EES,
		const std::string& Folder, unsigned int Offset)
	{
		// 1) 活 ISID：读语境内 SIID 对象（offset+3）的 CannedData（offset+2）
		Element LiveIsid;
		NewIntentionalitySuperIndexDictionariesFunction(EmptyElement, LiveIsid);
		bool HaveLive = false;
		{
			Element UIntE, SIEle, ObjEle;
			NewUIntElementFunction(EmptyElement, UIntE);
			GetUIntElement(UIntE) = Offset + 3;
			UIntToSuperIndexFunction(UIntE, SIEle);
			Element Para3, U;
			MakeUIntE(3, U);
			UIntNewElementOrderFunction(U, Para3);
			ReleaseElementFunction(EmptyElement, U);
			GetEleOrder(Para3, 0) |= CtxSIEle;
			GetEleOrder(Para3, 1) |= SIEle;
			GetEleOrder(Para3, 2) |= EES;
			ZeroElementFunction(EmptyElement, ObjEle);
			try {
				ReadElementEnvironmentSearcherFunction(Para3, ObjEle);
				Element Mat;
				ZeroElementFunction(EmptyElement, Mat);
				if (SvcObjIO::ObjectReadSlot(ObjEle, Offset + 2, Mat) &&
					Mat.KeySpace != nullptr) {
					InformationToIntentionalitySuperIndexDictionariesFunction(Mat, LiveIsid);
					HaveLive = true;
				}
				ZeroElementFunction(EmptyElement, Mat);
			}
			catch (Element&) {
			}
			ZeroElementFunction(EmptyElement, ObjEle);
			ReleaseElementFunction(EmptyElement, Para3);
			ReleaseElementFunction(EmptyElement, SIEle);
			ReleaseElementFunction(EmptyElement, UIntE);
		}
		// 2) 登出活对象
		if (HaveLive) {
			Element P2, U;
			MakeUIntE(2, U);
			UIntNewElementOrderFunction(U, P2);
			ReleaseElementFunction(EmptyElement, U);
			GetEleOrder(P2, 0) |= CtxSIEle;
			GetEleOrder(P2, 1) |= LiveIsid;
			try {
				SystemLogoutIntentionalitySuperIndexDictionariesFunction(P2, EES);
			}
			catch (Element&) {
			}
			ReleaseElementFunction(EmptyElement, P2);
		}
		ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, LiveIsid);
		// 3) 从还原后的文件重建 ISID 重新登录
		Element NewIsid;
		if (SvcWsIsidFromFile(Folder, Offset, NewIsid)) {
			Element P2, U;
			MakeUIntE(2, U);
			UIntNewElementOrderFunction(U, P2);
			ReleaseElementFunction(EmptyElement, U);
			GetEleOrder(P2, 0) |= CtxSIEle;
			GetEleOrder(P2, 1) |= NewIsid;
			try {
				SystemLoginIntentionalitySuperIndexDictionariesFunction(P2, EES);
			}
			catch (Element&) {
			}
			ReleaseElementFunction(EmptyElement, P2);
			ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, NewIsid);
		}
	}

	// params 序表（Order[N]{名值序偶包}）按键取字段值包（借用）。
	Element* SvcWsParam(Element& ParamsOut, const char* Key)
	{
		if (ParamsOut.KeySpace == nullptr) return nullptr;
		for (unsigned int I = 0; I < GetEleOrderSize(ParamsOut); I++) {
			Element& Pr = GetEleOrder(ParamsOut, I);
			if (TPType(Pr) != 4) continue;
			Element& KV = TPContent(Pr);
			if (KV.KeySpace == nullptr || GetEleOrderSize(KV) < 2) continue;
			Element& K = GetEleOrder(KV, 0);
			if (TPType(K) == 3 && TPContent(K).KeySpace != nullptr &&
				strcmp(TPContent(K).KeySpace, Key) == 0) {
				return &GetEleOrder(KV, 1);
			}
		}
		return nullptr;
	}

	unsigned int SvcWsUIntParam(Element& ParamsOut, const char* Key, unsigned int Def)
	{
		Element* V = SvcWsParam(ParamsOut, Key);
		if (V != nullptr && TPType(*V) == 2 && TPContent(*V).KeySpace != nullptr) {
			return GetUIntElement(TPContent(*V));
		}
		return Def;
	}

	std::string SvcWsStrParam(Element& ParamsOut, const char* Key)
	{
		Element* V = SvcWsParam(ParamsOut, Key);
		if (V != nullptr && TPType(*V) == 3 && TPContent(*V).KeySpace != nullptr) {
			return TPContent(*V).KeySpace;
		}
		return "";
	}

	// 对象包字段（TagOrder 序偶表内）取字符串 / UInt。
	std::string SvcWsObjStr(Element& Pkg, const char* Key)
	{
		Element* V = ObjField(Pkg, Key);
		if (V != nullptr && TPType(*V) == 3 && TPContent(*V).KeySpace != nullptr) {
			return TPContent(*V).KeySpace;
		}
		return "";
	}

	unsigned int SvcWsObjUInt(Element& Pkg, const char* Key, unsigned int Def)
	{
		Element* V = ObjField(Pkg, Key);
		if (V != nullptr && TPType(*V) == 2 && TPContent(*V).KeySpace != nullptr) {
			return GetUIntElement(TPContent(*V));
		}
		return Def;
	}

	// 质料包 {t:"si"|"str"|"bytes"|"uint"|"bool", v} → 元素（拥有）。
	bool SvcWsMaterial(Element& MPkg, Element& Out)
	{
		std::string T = SvcWsObjStr(MPkg, "t");
		Element* V = ObjField(MPkg, "v");
		if (V == nullptr || T.empty()) return false;
		if (T == "si" && TPType(*V) == 2) {
			Element U;
			MakeUIntE(GetUIntElement(TPContent(*V)), U);
			UIntToSuperIndexFunction(U, Out);
			ReleaseElementFunction(EmptyElement, U);
			return true;
		}
		if ((T == "str" || T == "bytes") && TPType(*V) == 3) {
			Element& C = TPContent(*V);
			MakeBytesE(C.KeySpace != nullptr ? C.KeySpace : "", C.Size, Out);
			return true;
		}
		if (T == "uint" && TPType(*V) == 2) {
			MakeUIntE(GetUIntElement(TPContent(*V)), Out);
			return true;
		}
		if (T == "bool" && TPType(*V) == 1) {
			MakeBoolE(GetBoolElement(TPContent(*V)) != 0, Out);
			return true;
		}
		return false;
	}

	// pairs 值包（TagOrder 数组 {q,t,v}）→ 元素序 [{SI, 质料}]（拥有）。
	void SvcWsPairs(Element& PairsPkg, Element& OutOrder)
	{
		std::vector<Element> Store;
		if (TPType(PairsPkg) == 4 && TPContent(PairsPkg).KeySpace != nullptr) {
			Element& Items = TPContent(PairsPkg);
			for (unsigned int I = 0; I < GetEleOrderSize(Items); I++) {
				Element& It = GetEleOrder(Items, I);
				unsigned int Q = SvcWsObjUInt(It, "q", UINT_MAX);
				if (Q == UINT_MAX) continue;
				Element Pair, U;
				MakeUIntE(2, U);
				UIntNewElementOrderFunction(U, Pair);
				ReleaseElementFunction(EmptyElement, U);
				{
					Element UE;
					MakeUIntE(Q, UE);
					UIntToSuperIndexFunction(UE, GetEleOrder(Pair, 0));
					ReleaseElementFunction(EmptyElement, UE);
				}
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
				{
					Element MPkg;
					Element* MV = ObjField(It, "m");
					if (MV == nullptr) MV = ObjField(It, "v");
					if (MV != nullptr) {
						SvcWsMaterial(*MV, GetEleOrder(Pair, 1));
					}
					else {
						// 兼容 {q,t,v} 平铺形态——把 It 直接当质料包解
						SvcWsMaterial(It, GetEleOrder(Pair, 1));
					}
				}
				Store.push_back(Pair);
			}
		}
		Element U;
		MakeUIntE((unsigned int)Store.size(), U);
		UIntNewElementOrderFunction(U, OutOrder);
		ReleaseElementFunction(EmptyElement, U);
		for (size_t I = 0; I < Store.size(); I++) {
			GetEleOrder(OutOrder, I) &= Store[I];
		}
	}
'''

# 分派分支（插到 unknown_op else 前）
DAEMON_BRANCHES = r'''
			else if (Op == "kbase.object") {
				// {context, si} → {si,name,size,pairs:[{q,t,v}]} 单对象全表读
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				unsigned int CtxU = SvcWsUIntParam(ParamsOut, "context", 0);
				unsigned int ObjU = SvcWsUIntParam(ParamsOut, "si", 0);
				bool Done = false;
				if (CtxU != 0 && ObjU != 0 && KbDomainP != nullptr) {
					try {
						Element Dom, U;
						MakeUIntE(3, U);
						UIntNewElementOrderFunction(U, Dom);
						ReleaseElementFunction(EmptyElement, U);
						MakeUIntE(CtxU, GetEleOrder(Dom, 0));
						MakeUIntE(ObjU, GetEleOrder(Dom, 1));
						GetEleOrder(Dom, 2) |= GetEleOrder(*KbDomainP, 3);	// EES
						ServiceKBaseObjectFunction(Dom, PayPkg);
						Done = (TPType(PayPkg) == 4);
						ReleaseElementFunction(EmptyElement, GetEleOrder(Dom, 0));
						ReleaseElementFunction(EmptyElement, GetEleOrder(Dom, 1));
						ZeroElementFunction(EmptyElement, GetEleOrder(Dom, 2));
						ReleaseElementFunction(EmptyElement, Dom);
					}
					catch (...) {
						Done = false;
					}
				}
				if (!Done) {
					Element EmptyP;
					EmptyOrderPkg(EmptyP);
					PayPkg &= EmptyP;
				}
				ReleaseElementFunction(EmptyElement, ParamsOut);
			}
			else if (Op == "ws.version") {
				// {context} → {context,offset,writable,version,folder}
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				unsigned int CtxU = SvcWsUIntParam(ParamsOut, "context", 0);
				WsLibInfo LI;
				bool Mounted = CtxU != 0 && KbDomainP != nullptr &&
					SvcWsLibInfo(GetEleOrder(*KbDomainP, 3), CtxU, LI);
				if (Mounted) {
					Element CP, OP, WP, VP, FP;
					UIntPkg(CtxU, CP);
					UIntPkg(LI.Offset, OP);
					{
						Element B;
						MakeBoolE(CtxU != 2, B);	// 内核语境拒绝写
						Pack(1, B, WP);
						ReleaseElementFunction(EmptyElement, B);
					}
					UIntPkg(SvcWsVersionRead(LI.Folder), VP);
					StrPkgN(LI.Folder, FP);
					ObjPkg({ {"context",&CP},{"offset",&OP},{"writable",&WP},
						{"version",&VP},{"folder",&FP} }, PayPkg);
					ReleaseElementFunction(EmptyElement, CP);
					ReleaseElementFunction(EmptyElement, OP);
					ReleaseElementFunction(EmptyElement, WP);
					ReleaseElementFunction(EmptyElement, VP);
					ReleaseElementFunction(EmptyElement, FP);
				}
				else {
					Ok = false;
					Err = "context_not_mounted";
					Element EmptyP;
					EmptyOrderPkg(EmptyP);
					PayPkg &= EmptyP;
				}
				ReleaseElementFunction(EmptyElement, ParamsOut);
			}
			else if (Op == "ws.snapshots") {
				// {context} → [{id}]
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				unsigned int CtxU = SvcWsUIntParam(ParamsOut, "context", 0);
				WsLibInfo LI;
				std::vector<Element> Store;
				if (CtxU != 0 && KbDomainP != nullptr &&
					SvcWsLibInfo(GetEleOrder(*KbDomainP, 3), CtxU, LI)) {
					WIN32_FIND_DATAA Fd;
					HANDLE H = FindFirstFileA(
						(SvcWsSnapRoot(LI.Offset) + "\\v*").c_str(), &Fd);
					if (H != INVALID_HANDLE_VALUE) {
						do {
							if (Fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
								Element SP, It;
								StrPkgN(Fd.cFileName, SP);
								ObjPkg({ {"id",&SP} }, It);
								Store.push_back(It);
								ReleaseElementFunction(EmptyElement, SP);
							}
						} while (FindNextFileA(H, &Fd));
						FindClose(H);
					}
				}
				{
					std::vector<Element*> Its;
					for (auto& E : Store) Its.push_back(&E);
					ArrPkg(Its, PayPkg);
				}
				for (auto& E : Store) ReleaseElementFunction(EmptyElement, E);
				ReleaseElementFunction(EmptyElement, ParamsOut);
			}
			else if (Op == "ws.commit") {
				// {context, baseVersion, requestId, ops:[{kind,si?,pairs?}]}
				// 事务：journal残留恢复 → guard → 版本核对 → journal+快照
				//       → 逐op → persist → version++ → 清 journal；失败全量回滚。
				std::lock_guard<std::recursive_mutex> KLock(KRSWriteMutex);
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				unsigned int CtxU = SvcWsUIntParam(ParamsOut, "context", 0);
				unsigned int BaseV = SvcWsUIntParam(ParamsOut, "baseVersion", UINT_MAX);
				std::string ReqId = SvcWsStrParam(ParamsOut, "requestId");
				Element* OpsPkg = SvcWsParam(ParamsOut, "ops");

				Element& EES = KbDomainP != nullptr ?
					GetEleOrder(*KbDomainP, 3) : *(Element*)nullptr;
				Element& KernelCtx = KbDomainP != nullptr ?
					GetEleOrder(*KbDomainP, 2) : *(Element*)nullptr;
				WsLibInfo LI;
				bool Mounted = KbDomainP != nullptr && CtxU != 0 &&
					SvcWsLibInfo(EES, CtxU, LI);

				// 幂等回放
				bool Replayed = false;
				for (auto& II : gWsIdem) {
					if (!ReqId.empty() && II.ReqId == ReqId) {
						Element VP, AP, RP, B;
						UIntPkg(II.Version, VP);
						UIntPkg(II.Applied, AP);
						MakeBoolE(true, B);
						Pack(1, B, RP);
						ReleaseElementFunction(EmptyElement, B);
						ObjPkg({ {"version",&VP},{"applied",&AP},{"replayed",&RP} }, PayPkg);
						ReleaseElementFunction(EmptyElement, VP);
						ReleaseElementFunction(EmptyElement, AP);
						ReleaseElementFunction(EmptyElement, RP);
						Replayed = true;
						break;
					}
				}

				if (!Replayed && !Mounted) {
					Ok = false;
					Err = "context_not_mounted";
					Element EmptyP;
					EmptyOrderPkg(EmptyP);
					PayPkg &= EmptyP;
				}
				else if (!Replayed) {
					// journal 残留 → 先回滚到上一个已提交快照
					{
						std::string Pending;
						if (SvcWsJournalRead(LI.Offset, Pending)) {
							SvcWsCopyTree(Pending, LI.Folder);
							SvcWsJournalClear(LI.Offset);
							// 活语境与文件已不一致——作废 ISM 并重挂
							Element UIntE0, CtxSI0;
							NewUIntElementFunction(EmptyElement, UIntE0);
							GetUIntElement(UIntE0) = CtxU;
							UIntToSuperIndexFunction(UIntE0, CtxSI0);
							{
								Element DDom, DRng, U0;
								MakeUIntE(1, U0);
								UIntNewElementOrderFunction(U0, DDom);
								ReleaseElementFunction(EmptyElement, U0);
								GetEleOrder(DDom, 0) |= CtxSI0;
								ZeroElementFunction(EmptyElement, DRng);
								SvcUMSCall("WorkshopISMDrop", DDom, DRng);
								ReleaseElementFunction(EmptyElement, DRng);
								ReleaseElementFunction(EmptyElement, DDom);
							}
							SvcWsReloadContext(CtxSI0, EES, LI.Folder, LI.Offset);
							ReleaseElementFunction(EmptyElement, CtxSI0);
							ReleaseElementFunction(EmptyElement, UIntE0);
						}
					}

					Element UIntE, CtxSI;
					NewUIntElementFunction(EmptyElement, UIntE);
					GetUIntElement(UIntE) = CtxU;
					UIntToSuperIndexFunction(UIntE, CtxSI);

					// 写守卫：WorkshopGuard Map 优先；桥接缺失回退"非内核语境"
					bool Writable = false;
					{
						Element GDom, GRng, U;
						MakeUIntE(2, U);
						UIntNewElementOrderFunction(U, GDom);
						ReleaseElementFunction(EmptyElement, U);
						GetEleOrder(GDom, 0) |= CtxSI;
						GetEleOrder(GDom, 1) |= KernelCtx;
						ZeroElementFunction(EmptyElement, GRng);
						if (SvcUMSCall("WorkshopGuard", GDom, GRng) &&
							GRng.KeySpace != nullptr && GRng.Size == 1) {
							Writable = GetBoolElement(GRng) != 0;
						}
						else {
							Element Eq, B2;
							{
								Element U2;
								MakeUIntE(2, U2);
								UIntNewElementOrderFunction(U2, Eq);
								ReleaseElementFunction(EmptyElement, U2);
								GetEleOrder(Eq, 0) |= CtxSI;
								GetEleOrder(Eq, 1) |= KernelCtx;
							}
							NewBoolElementFunction(EmptyElement, B2);
							try {
								ElementEqualFunction(Eq, B2);
								Writable = !GetBoolElement(B2);
							}
							catch (Element&) {
							}
							ReleaseElementFunction(EmptyElement, B2);
							ReleaseElementFunction(EmptyElement, Eq);
						}
						ReleaseElementFunction(EmptyElement, GRng);
						ReleaseElementFunction(EmptyElement, GDom);
					}
					unsigned int CurV = SvcWsVersionRead(LI.Folder);

					if (!Writable) {
						Ok = false;
						Err = "readonly_context";
						Element EmptyP;
						EmptyOrderPkg(EmptyP);
						PayPkg &= EmptyP;
					}
					else if (BaseV != UINT_MAX && BaseV != CurV) {
						Ok = false;
						Err = "conflict";
						Element VP;
						UIntPkg(CurV, VP);
						ObjPkg({ {"version",&VP} }, PayPkg);
						ReleaseElementFunction(EmptyElement, VP);
					}
					else {
						// journal + 快照（先复制再写 journal）
						std::string SnapDir = SvcWsSnapRoot(LI.Offset) +
							"\\v" + std::to_string(CurV) + "-" +
							std::to_string((unsigned long long)GetTickCount64());
						SvcWsMkdirs(SnapDir);
						SvcWsCopyTree(LI.Folder, SnapDir);
						SvcWsJournalWrite(LI.Offset, SnapDir);

						unsigned int Applied = 0;
						std::string ApplyErr;
						std::vector<unsigned int> NewSIs;
						bool Fatal = false;

						if (OpsPkg != nullptr && TPType(*OpsPkg) == 4 &&
							TPContent(*OpsPkg).KeySpace != nullptr) {
							Element& Items = TPContent(*OpsPkg);
							for (unsigned int I = 0; !Fatal && I < GetEleOrderSize(Items); I++) {
								Element& It = GetEleOrder(Items, I);
								std::string Kind = SvcWsObjStr(It, "kind");
								if (Kind == "login") {
									Element Dom, Rng, U;
									MakeUIntE(3, U);
									UIntNewElementOrderFunction(U, Dom);
									ReleaseElementFunction(EmptyElement, U);
									GetEleOrder(Dom, 0) |= CtxSI;
									MakeUIntE(LI.Offset, GetEleOrder(Dom, 1));
									GetEleOrder(Dom, 2) |= EES;
									ZeroElementFunction(EmptyElement, Rng);
									if (SvcUMSCall("WorkshopObjectLogin", Dom, Rng) &&
										SuperIndexSetTest(Rng, SuperIndexSet)) {
										SuperIndexToUIntFunction(Rng, UIntE);
										unsigned int NSI = GetUIntElement(UIntE);
										NewSIs.push_back(NSI);
										Applied++;
										Element* Pk = ObjField(It, "pairs");
										if (Pk != nullptr) {
											Element PairsEl;
											SvcWsPairs(*Pk, PairsEl);
											Element PDom, PRng, U2;
											MakeUIntE(4, U2);
											UIntNewElementOrderFunction(U2, PDom);
											ReleaseElementFunction(EmptyElement, U2);
											GetEleOrder(PDom, 0) |= CtxSI;
											GetEleOrder(PDom, 1) |= Rng;
											GetEleOrder(PDom, 2) |= PairsEl;
											GetEleOrder(PDom, 3) |= EES;
											ZeroElementFunction(EmptyElement, PRng);
											if (!SvcUMSCall("WorkshopObjectPut", PDom, PRng)) {
												ApplyErr = "put_failed";
												Fatal = true;
											}
											ReleaseElementFunction(EmptyElement, PRng);
											ReleaseElementFunction(EmptyElement, PDom);
											ReleaseElementFunction(EmptyElement, PairsEl);
										}
									}
									else {
										ApplyErr = "login_failed";
										Fatal = true;
									}
									ReleaseElementFunction(EmptyElement, Rng);
									ReleaseElementFunction(EmptyElement, Dom);
								}
								else if (Kind == "put") {
									unsigned int SI = SvcWsObjUInt(It, "si", 0);
									Element* Pk = ObjField(It, "pairs");
									if (SI == 0 || Pk == nullptr) {
										ApplyErr = "bad_put";
										Fatal = true;
										break;
									}
									Element PairsEl;
									SvcWsPairs(*Pk, PairsEl);
									Element PDom, PRng, U2;
									MakeUIntE(4, U2);
									UIntNewElementOrderFunction(U2, PDom);
									ReleaseElementFunction(EmptyElement, U2);
									GetEleOrder(PDom, 0) |= CtxSI;
									{
										Element UE2;
										MakeUIntE(SI, UE2);
										UIntToSuperIndexFunction(UE2, GetEleOrder(PDom, 1));
										ReleaseElementFunction(EmptyElement, UE2);
									}
									GetEleOrder(PDom, 2) |= PairsEl;
									GetEleOrder(PDom, 3) |= EES;
									ZeroElementFunction(EmptyElement, PRng);
									bool PutOk = SvcUMSCall("WorkshopObjectPut", PDom, PRng) &&
										PRng.KeySpace != nullptr && PRng.Size == 1 &&
										GetBoolElement(PRng);
									if (PutOk) {
										Applied++;
									}
									else {
										ApplyErr = "put_failed";
										Fatal = true;
									}
									ReleaseElementFunction(EmptyElement, PRng);
									ReleaseElementFunction(EmptyElement, PDom);
									ReleaseElementFunction(EmptyElement, PairsEl);
								}
								else if (Kind == "logout") {
									unsigned int SI = SvcWsObjUInt(It, "si", 0);
									if (SI == 0) {
										ApplyErr = "bad_logout";
										Fatal = true;
										break;
									}
									Element LDom, LRng, U2;
									MakeUIntE(4, U2);
									UIntNewElementOrderFunction(U2, LDom);
									ReleaseElementFunction(EmptyElement, U2);
									GetEleOrder(LDom, 0) |= CtxSI;
									{
										Element UE2;
										MakeUIntE(SI, UE2);
										UIntToSuperIndexFunction(UE2, GetEleOrder(LDom, 1));
										ReleaseElementFunction(EmptyElement, UE2);
									}
									MakeUIntE(LI.Offset, GetEleOrder(LDom, 2));
									GetEleOrder(LDom, 3) |= EES;
									ZeroElementFunction(EmptyElement, LRng);
									if (SvcUMSCall("WorkshopObjectLogout", LDom, LRng) &&
										LRng.KeySpace != nullptr && LRng.Size == 1 &&
										GetBoolElement(LRng)) {
										Applied++;
									}
									else {
										ApplyErr = "logout_failed";
										Fatal = true;
									}
									ReleaseElementFunction(EmptyElement, LRng);
									ReleaseElementFunction(EmptyElement, LDom);
								}
								else if (!Kind.empty()) {
									ApplyErr = "bad_kind";
									Fatal = true;
								}
							}
						}

						auto Rollback = [&]() {
							SvcWsCopyTree(SnapDir, LI.Folder);
							Element DDom, DRng, U3;
							MakeUIntE(1, U3);
							UIntNewElementOrderFunction(U3, DDom);
							ReleaseElementFunction(EmptyElement, U3);
							GetEleOrder(DDom, 0) |= CtxSI;
							ZeroElementFunction(EmptyElement, DRng);
							SvcUMSCall("WorkshopISMDrop", DDom, DRng);
							ReleaseElementFunction(EmptyElement, DRng);
							ReleaseElementFunction(EmptyElement, DDom);
							SvcWsReloadContext(CtxSI, EES, LI.Folder, LI.Offset);
							SvcWsJournalClear(LI.Offset);
						};

						if (Fatal) {
							Rollback();
							Ok = false;
							Err = ApplyErr.empty() ? "apply_failed" : ApplyErr.c_str();
							Element EmptyP;
							EmptyOrderPkg(EmptyP);
							PayPkg &= EmptyP;
						}
						else {
							Element PDom, PRng, U3;
							MakeUIntE(4, U3);
							UIntNewElementOrderFunction(U3, PDom);
							ReleaseElementFunction(EmptyElement, U3);
							GetEleOrder(PDom, 0) |= CtxSI;
							MakeUIntE(LI.Offset, GetEleOrder(PDom, 1));
							{
								Element FC;
								MakeBytesE(LI.Folder.c_str(),
									(unsigned int)LI.Folder.size() + 1, FC);
								GetEleOrder(PDom, 2) &= FC;
							}
							GetEleOrder(PDom, 3) |= EES;
							ZeroElementFunction(EmptyElement, PRng);
							bool Persisted = SvcUMSCall("WorkshopPersist", PDom, PRng) &&
								PRng.KeySpace != nullptr && PRng.Size == 1 &&
								GetBoolElement(PRng);
							ReleaseElementFunction(EmptyElement, PRng);
							ReleaseElementFunction(EmptyElement, PDom);

							if (!Persisted) {
								Rollback();
								Ok = false;
								Err = "persist_failed";
								Element EmptyP;
								EmptyOrderPkg(EmptyP);
								PayPkg &= EmptyP;
							}
							else {
								unsigned int NewV = CurV + 1;
								SvcWsVersionWrite(LI.Folder, NewV);
								SvcWsJournalClear(LI.Offset);
								if (!ReqId.empty()) {
									gWsIdem.push_back({ ReqId, NewV, Applied });
									while (gWsIdem.size() > 64) gWsIdem.pop_front();
								}
								Element VP, AP, SP;
								UIntPkg(NewV, VP);
								UIntPkg(Applied, AP);
								{
									std::vector<Element> SIs;
									for (unsigned int NS : NewSIs) {
										Element P;
										UIntPkg(NS, P);
										SIs.push_back(P);
									}
									std::vector<Element*> IPs;
									for (auto& E : SIs) IPs.push_back(&E);
									ArrPkg(IPs, SP);
									for (auto& E : SIs) ReleaseElementFunction(EmptyElement, E);
								}
								ObjPkg({ {"version",&VP},{"applied",&AP},{"si",&SP} }, PayPkg);
								ReleaseElementFunction(EmptyElement, VP);
								ReleaseElementFunction(EmptyElement, AP);
								ReleaseElementFunction(EmptyElement, SP);
							}
						}
					}
					ReleaseElementFunction(EmptyElement, CtxSI);
					ReleaseElementFunction(EmptyElement, UIntE);
				}
				ReleaseElementFunction(EmptyElement, ParamsOut);
			}
			else if (Op == "ws.snapshot.restore") {
				// {context, snapshot} → 快照覆盖库文件夹 + ISM 作废 + 语境重挂 + version++
				std::lock_guard<std::recursive_mutex> KLock(KRSWriteMutex);
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				unsigned int CtxU = SvcWsUIntParam(ParamsOut, "context", 0);
				std::string SnapId = SvcWsStrParam(ParamsOut, "snapshot");
				WsLibInfo LI;
				bool Mounted = KbDomainP != nullptr && CtxU != 0 && CtxU != 2 &&
					!SnapId.empty() && SnapId.find("..") == std::string::npos &&
					SvcWsLibInfo(GetEleOrder(*KbDomainP, 3), CtxU, LI);
				std::string SnapDir = Mounted ?
					SvcWsSnapRoot(LI.Offset) + "\\" + SnapId : "";
				if (!Mounted ||
					GetFileAttributesA(SnapDir.c_str()) == INVALID_FILE_ATTRIBUTES) {
					Ok = false;
					Err = Mounted ? "snapshot_not_found" : "context_not_mounted";
					Element EmptyP;
					EmptyOrderPkg(EmptyP);
					PayPkg &= EmptyP;
				}
				else {
					SvcWsCopyTree(SnapDir, LI.Folder);
					Element UIntE, CtxSI;
					NewUIntElementFunction(EmptyElement, UIntE);
					GetUIntElement(UIntE) = CtxU;
					UIntToSuperIndexFunction(UIntE, CtxSI);
					{
						Element DDom, DRng, U3;
						MakeUIntE(1, U3);
						UIntNewElementOrderFunction(U3, DDom);
						ReleaseElementFunction(EmptyElement, U3);
						GetEleOrder(DDom, 0) |= CtxSI;
						ZeroElementFunction(EmptyElement, DRng);
						SvcUMSCall("WorkshopISMDrop", DDom, DRng);
						ReleaseElementFunction(EmptyElement, DRng);
						ReleaseElementFunction(EmptyElement, DDom);
					}
					SvcWsReloadContext(CtxSI, GetEleOrder(*KbDomainP, 3),
						LI.Folder, LI.Offset);
					unsigned int NewV = SvcWsVersionRead(LI.Folder) + 1;
					SvcWsVersionWrite(LI.Folder, NewV);
					Element VP, SP;
					UIntPkg(NewV, VP);
					StrPkgN(SnapId, SP);
					ObjPkg({ {"version",&VP},{"restored",&SP} }, PayPkg);
					ReleaseElementFunction(EmptyElement, VP);
					ReleaseElementFunction(EmptyElement, SP);
					ReleaseElementFunction(EmptyElement, CtxSI);
					ReleaseElementFunction(EmptyElement, UIntE);
				}
				ReleaseElementFunction(EmptyElement, ParamsOut);
			}
'''

# ---------- 应用补丁 ----------

# A1) Service.cpp：函数插在 ServiceKBaseObjectsFunction 结束之后。
# 定位：找 "ServiceKBaseObjectsFunction(Element& Domain, Element& Range)" 后
# 该函数的收尾——函数以 "\t\treturn true;\n\t}\n" 结束，下一个是别的函数。
# 用导出段前的锚点更安全：插在 "bool ServiceInspectContextsFunction" 定义前。
d = open(CPP, 'rb').read().decode('utf-8')

if 'ServiceKBaseObjectFunction' not in d:
	anchor_inspect = '\tbool ServiceInspectContextsFunction(Element& Domain, Element& Range)'
	assert anchor_inspect in d, 'ServiceInspectContexts anchor missing'
	d = d.replace(anchor_inspect, KB_OBJ_FUNC + '\n' + anchor_inspect, 1)

	# 导出表：插在 ServiceInspectContexts 导出前
	anchor_exp = '__declspec(dllexport) Q_A::Map ServiceInspectContexts('
	assert anchor_exp in d, 'export anchor missing'
	d = d.replace(anchor_exp, KB_OBJ_EXPORT + anchor_exp, 1)
	open(CPP, 'wb').write(d.encode('utf-8'))
	print('Service.cpp patched')
else:
	print('Service.cpp already patched, skip')

# A2) Service.h：声明插在 ServiceKBaseObjects 声明后（锚定下一段注释）
h = open(H, 'rb').read().decode('utf-8')
if 'ServiceKBaseObjectFunction' not in h:
	anchor_decl = '\t// ServiceInspectContexts：Domain = {EES 元素, 内核语境SI元素}；'
	assert anchor_decl in h, 'decl anchor missing'
	h = h.replace(anchor_decl, KB_OBJ_DECL_H + '\n' + anchor_decl, 1)
	open(H, 'wb').write(h.encode('utf-8'))
	print('Service.h patched')
else:
	print('Service.h already patched, skip')

# B) ServiceDaemon.cpp
m = open(DMN, 'rb').read().decode('utf-8')
assert 'SvcWsLibInfo' not in m, 'daemon already patched'

# include 补充
inc_anchor = '#include<utility>'
assert inc_anchor in m
m = m.replace(inc_anchor,
    '#include<utility>\n#include<deque>\n#include<fstream>\n#include"Service_Base/h.cpp/ServiceObjectIO.h"', 1)

# 助手插在第二个匿名命名空间开头（"// ctx 语境卡" 注释前）
helper_anchor = '\t// ctx 语境卡：'
assert helper_anchor in m, 'helper anchor missing'
m = m.replace(helper_anchor, DAEMON_HELPERS + '\n' + helper_anchor, 1)

# 分支插在 unknown_op else 前（CRLF 行尾——锚点带 \r\n）
branch_anchor = '\t\t\telse {\r\n\t\t\t\tOk = false;\r\n\t\t\t\tErr = "unknown_op";'
if branch_anchor not in m:
	branch_anchor = '\t\t\telse {\n\t\t\t\tOk = false;\n\t\t\t\tErr = "unknown_op";'
assert branch_anchor in m, 'branch anchor missing'
m = m.replace(branch_anchor, DAEMON_BRANCHES + branch_anchor, 1)

open(DMN, 'wb').write(m.encode('utf-8'))
print('ServiceDaemon.cpp patched')
