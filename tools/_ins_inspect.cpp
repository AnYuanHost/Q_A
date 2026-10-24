	// Domain = {EES, 内核语境SI}：遍历 EES[EESSubEES] 全部子检索器项，
	// 输出真实语境注册表 [{si,type,name,objects,totalSize,system,params}]。
	// params 截断为前 24 个占用对象SI（避免大语境载荷膨胀）。
	bool ServiceInspectContextsFunction(Element& Domain, Element& Range)
	{
		using namespace EES_Base_Struct;

		Element& EES = GetEleOrder(Domain, 0);
		Element& CoreCtx = GetEleOrder(Domain, 1);

		Element UIntE;
		NewUIntElementFunction(EmptyElement, UIntE);
		unsigned int CoreUInt = 0;
		if (SuperIndexSetTest(CoreCtx, SuperIndexSet)) {
			SuperIndexToUIntFunction(CoreCtx, UIntE);
			CoreUInt = GetUIntElement(UIntE);
		}

		std::vector<Element> Store;
		Element& SubTable = GetEleOrder(EES, EESSubEES);
		if (SubTable.KeySpace != nullptr) {
			for (unsigned int midI = 0; midI < GetEleOrderSize(SubTable); midI++) {
				Element& It = GetEleOrder(SubTable, midI);
				if (!ElementOrderSetTest(It, ElementOrderSet) ||
					GetEleOrderSize(It) <= SubEESEle ||
					!SuperIndexSetTest(GetEleOrder(It, SubEESSuperIndex), SuperIndexSet)) {
					continue;
				}
				SuperIndexToUIntFunction(GetEleOrder(It, SubEESSuperIndex), UIntE);
				unsigned int CtxUInt = GetUIntElement(UIntE);
				bool IsCore = (CtxUInt == CoreUInt);

				unsigned int Cnt = 0, Bytes = 0;
				SvcStatSubEESObjects(CtxUInt, EES, UIntE, Cnt, Bytes);

				// params：前 24 个占用槽的对象SI
				std::vector<Element> PStore;
				{
					Element& SubEle = GetEleOrder(It, SubEESEle);
					if (ElementOrderSetTest(SubEle, ElementOrderSet) &&
						GetEleOrderSize(SubEle) > SuperIndexSubEES_Struct::SEES_SI_Parameter) {
						Element& SISP = GetEleOrder(SubEle, SuperIndexSubEES_Struct::SEES_SI_Parameter);
						if (ElementOrderSetTest(SISP, ElementOrderSet) &&
							GetEleOrderSize(SISP) > SuperIndexSubEES_Struct::SEES_SI_End) {
							unsigned int PageSize = GetUIntElement(GetEleOrder(SISP, SuperIndexSubEES_Struct::SEES_SI_PageSize));
							unsigned int Total = GetUIntElement(GetEleOrder(SISP, SuperIndexSubEES_Struct::SEES_SI_End));
							Element& Pages = GetEleOrder(SubEle, SuperIndexSubEES_Struct::SEES_SI_Order);
							unsigned int PageCount = GetEleOrderSize(Pages);
							for (unsigned int O = 0; O < Total && PStore.size() < 24; O++) {
								unsigned int PI = O / PageSize;
								if (PageSize == 0 || PI >= PageCount) break;
								Element& Page = GetEleOrder(Pages, PI);
								unsigned int SlotSI = (O % PageSize) * 3;
								if (!ElementOrderSetTest(Page, ElementOrderSet) || SlotSI >= GetEleOrderSize(Page)) break;
								Element& ObjSI = GetEleOrder(Page, SlotSI);
								if (!SuperIndexSetTest(ObjSI, SuperIndexSet)) continue;
								SuperIndexToUIntFunction(ObjSI, UIntE);
								std::string SiStr = std::to_string(GetUIntElement(UIntE));
								Element NP, TP, VP, CP, FP, Pr;
								SvcStrPkgN(SiStr, NP);
								SvcStrPkg("SuperIndex", 10, TP);
								SvcStrPkgN(SiStr, VP);
								SvcStrPkgN(std::to_string(CtxUInt), CP);
								SvcStrPkg("SubEES", 6, FP);
								SvcObjPkg({ {"name",&NP},{"type",&TP},{"value",&VP},
									{"context",&CP},{"from",&FP} }, Pr);
								PStore.push_back(Pr);
								ReleaseElementFunction(EmptyElement, NP);
								ReleaseElementFunction(EmptyElement, TP);
								ReleaseElementFunction(EmptyElement, VP);
								ReleaseElementFunction(EmptyElement, CP);
								ReleaseElementFunction(EmptyElement, FP);
							}
						}
					}
				}

				std::string CtxName = IsCore ? std::string("内核语境") :
					("语境 " + std::to_string(CtxUInt));
				Element SiP, NmP, TpP, ObP, SzP, SyP, PaP, Entry;
				SvcUIntPkg(CtxUInt, SiP);
				SvcStrPkgN(CtxName, NmP);
				SvcStrPkg("SuperIndexSubEES", 16, TpP);
				SvcUIntPkg(Cnt, ObP);
				SvcUIntPkg(Bytes, SzP);
				SvcBoolPkg(IsCore, SyP);
				std::vector<Element*> PV;
				for (auto& E : PStore) PV.push_back(&E);
				SvcArrPkg(PV, PaP);
				SvcObjPkg({ {"si",&SiP},{"name",&NmP},{"type",&TpP},
					{"count",&ObP},{"objects",&ObP},{"totalSize",&SzP},
					{"system",&SyP},{"params",&PaP} }, Entry);
				Store.push_back(Entry);
				ReleaseElementFunction(EmptyElement, SiP);
				ReleaseElementFunction(EmptyElement, NmP);
				ReleaseElementFunction(EmptyElement, TpP);
				ReleaseElementFunction(EmptyElement, ObP);
				ReleaseElementFunction(EmptyElement, SzP);
				ReleaseElementFunction(EmptyElement, SyP);
				ReleaseElementFunction(EmptyElement, PaP);
				for (auto& E : PStore) ReleaseElementFunction(EmptyElement, E);
			}
		}

		std::vector<Element*> Items;
		for (auto& E : Store) Items.push_back(&E);
		SvcArrPkg(Items, Range);
		for (auto& E : Store) ReleaseElementFunction(EmptyElement, E);
		ReleaseElementFunction(EmptyElement, UIntE);
		return true;
	}

	// Domain = {KRSPDZ 元素}：扫描引擎的问答流图，输出
	// {nodes:[{id,label,state}], edges:[{from,to}], counts:[{state,count}]}。
	bool ServiceInspectQFlowFunction(Element& Domain, Element& Range)
	{
		using namespace QuestionNode_Struct;
		using namespace QuestionFlowMap_Struct;
		using namespace KRSPollingDrivenZero_Struct;

		Element& Engine = GetEleOrder(Domain, 0);
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (GetEleOrderSize(Engine) <= KRSPDZ_QuestionMap) {
			SvcEmptyPkg(Range);
			return true;
		}
		Element& QFM = GetEleOrder(Engine, KRSPDZ_QuestionMap);
		if (!ElementOrderSetTest(QFM, ElementOrderSet) ||
			GetEleOrderSize(QFM) <= QFM_Parameter) {
			SvcEmptyPkg(Range);
			return true;
		}
		Element& Prm = GetEleOrder(QFM, QFM_Parameter);
		if (!ElementOrderSetTest(Prm, ElementOrderSet) ||
			GetEleOrderSize(Prm) <= QFM_End) {
			SvcEmptyPkg(Range);
			return true;
		}
		unsigned int PageSize = GetUIntElement(GetEleOrder(Prm, QFM_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(Prm, QFM_End));
		Element& Order = GetEleOrder(QFM, QFM_Order);
		unsigned int PageCount = GetEleOrderSize(Order);
		if (PageSize == 0 || !ElementOrderSetTest(Order, ElementOrderSet)) {
			SvcEmptyPkg(Range);
			return true;
		}

		static const char* StateName[8] = {
			"zero", "processed", "tractable", "pending",
			"untractable", "wait", "success", "tra-untractable" };
		unsigned int StateCnt[8] = { 0 };
		std::vector<Element> NStore, EStore;
		Element UIntE;
		NewUIntElementFunction(EmptyElement, UIntE);

		for (unsigned int A = 0; A < End; A++) {
			unsigned int PI = A / PageSize;
			if (PI >= PageCount) break;
			Element& Page = GetEleOrder(Order, PI);
			unsigned int Slot = A % PageSize;
			if (!ElementOrderSetTest(Page, ElementOrderSet) || Slot >= GetEleOrderSize(Page)) break;
			Element& Node = GetEleOrder(Page, Slot);
			if (NullElementSetTest(Node, NullElementSet) ||
				!ElementOrderSetTest(Node, ElementOrderSet) ||
				GetEleOrderSize(Node) <= SuperIndex) {
				continue;
			}
			unsigned int State = 0;
			Element& StateEle = GetEleOrder(Node, MapActiveState);
			if (StateEle.KeySpace != nullptr && StateEle.Size == sizeof(unsigned int)) {
				State = GetUIntElement(StateEle) & 0x7;
			}
			StateCnt[State]++;

			// 节点标签：SuperIndex UInt → "SI xxxx"；无 SI 则用地址
			std::string Label;
			Element& SiEle = GetEleOrder(Node, QuestionNode_Struct::SuperIndex);
			if (SuperIndexSetTest(SiEle, SuperIndexSet)) {
				SuperIndexToUIntFunction(SiEle, UIntE);
				Label = "SI " + std::to_string(GetUIntElement(UIntE));
			}
			else {
				Label = "node #" + std::to_string(A);
			}
			std::string Id = "n" + std::to_string(A);
			Element IdP, LbP, StP, N;
			SvcStrPkgN(Id, IdP);
			SvcStrPkgN(Label, LbP);
			SvcStrPkg(StateName[State], (unsigned int)strlen(StateName[State]), StP);
			SvcObjPkg({ {"id",&IdP},{"label",&LbP},{"state",&StP} }, N);
			NStore.push_back(N);
			ReleaseElementFunction(EmptyElement, IdP);
			ReleaseElementFunction(EmptyElement, LbP);
			ReleaseElementFunction(EmptyElement, StP);

			// NextAddress 链 → edge
			Element& NextEle = GetEleOrder(Node, NextAddress);
			if (NextEle.KeySpace != nullptr && NextEle.Size == sizeof(unsigned int)) {
				unsigned int Next = GetUIntElement(NextEle);
				if (Next != UINT_MAX && Next < End) {
					Element FP, TP, E;
					SvcStrPkgN(Id, FP);
					SvcStrPkgN("n" + std::to_string(Next), TP);
					SvcObjPkg({ {"from",&FP},{"to",&TP} }, E);
					EStore.push_back(E);
					ReleaseElementFunction(EmptyElement, FP);
					ReleaseElementFunction(EmptyElement, TP);
				}
			}
		}

		Element NodesArr, EdgesArr, CntArr;
		{
			std::vector<Element*> NV;
			for (auto& E : NStore) NV.push_back(&E);
			SvcArrPkg(NV, NodesArr);
		}
		{
			std::vector<Element*> EV;
			for (auto& E : EStore) EV.push_back(&E);
			SvcArrPkg(EV, EdgesArr);
		}
		{
			std::vector<Element> CStore(8);
			std::vector<Element*> CV;
			for (int I = 0; I < 8; I++) {
				Element SP, CP;
				SvcStrPkg(StateName[I], (unsigned int)strlen(StateName[I]), SP);
				SvcUIntPkg(StateCnt[I], CP);
				SvcObjPkg({ {"state",&SP},{"count",&CP} }, CStore[I]);
				ReleaseElementFunction(EmptyElement, SP);
				ReleaseElementFunction(EmptyElement, CP);
				CV.push_back(&CStore[I]);
			}
			SvcArrPkg(CV, CntArr);
			for (auto& E : CStore) ReleaseElementFunction(EmptyElement, E);
		}
		SvcObjPkg({ {"nodes",&NodesArr},{"edges",&EdgesArr},{"counts",&CntArr} }, Range);
		ReleaseElementFunction(EmptyElement, NodesArr);
		ReleaseElementFunction(EmptyElement, EdgesArr);
		ReleaseElementFunction(EmptyElement, CntArr);
		for (auto& E : NStore) ReleaseElementFunction(EmptyElement, E);
		for (auto& E : EStore) ReleaseElementFunction(EmptyElement, E);
		ReleaseElementFunction(EmptyElement, UIntE);
		return true;
	}

	// Domain = {KRSPDZ 元素, served UInt 元素}：读引擎状态 → 轮询机卡片。
	bool ServiceInspectMachineFunction(Element& Domain, Element& Range)
	{
		using namespace KRSPollingDrivenZero_Struct;

		Element& Engine = GetEleOrder(Domain, 0);
		unsigned int Served = GetEleOrder(Domain, 1).Size == sizeof(unsigned int) ?
			GetUIntElement(GetEleOrder(Domain, 1)) : 0;

		bool Exited = false;
		if (GetEleOrderSize(Engine) > KRSPDZ_Exit) {
			Element& Ex = GetEleOrder(Engine, KRSPDZ_Exit);
			Exited = Ex.KeySpace != nullptr && Ex.Size > 0 && Ex.KeySpace[0] != 0;
		}
		unsigned int InFlight = QuestionFlowExecInFlight(Engine);

		Element NmP, RlP, StP, RdP, ExP, IfP, M;
		SvcStrPkg("KRSPollingDrivenZero", 19, NmP);
		SvcStrPkg("kernel question-flow polling engine", 35, RlP);
		SvcStrPkg(Exited ? "exited" : "running", Exited ? 6 : 7, StP);
		SvcUIntPkg(Served, RdP);
		SvcBoolPkg(Exited, ExP);
		SvcUIntPkg(InFlight, IfP);
		SvcObjPkg({ {"name",&NmP},{"role",&RlP},{"state",&StP},
			{"round",&RdP},{"exit",&ExP},{"inFlight",&IfP} }, M);

		std::vector<Element*> MV = { &M };
		SvcArrPkg(MV, Range);
		ReleaseElementFunction(EmptyElement, M);
		ReleaseElementFunction(EmptyElement, NmP);
		ReleaseElementFunction(EmptyElement, RlP);
		ReleaseElementFunction(EmptyElement, StP);
		ReleaseElementFunction(EmptyElement, RdP);
		ReleaseElementFunction(EmptyElement, ExP);
		ReleaseElementFunction(EmptyElement, IfP);
		return true;
	}
