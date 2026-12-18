#pragma once
#include"E_S_M/h.cpp/E_S_M.h"
#include"ServiceIntentionalitySuperIndex.h"
#include<string>
#include<unordered_set>
#include<vector>

namespace Q_A {
	struct SvcRegisteredMapEntry {
		std::string Name;
		const Map* Ptr = nullptr;
		bool IsFwd = false;
	};
	void SvcEnumAllPrivateAndFwdMaps(std::vector<SvcRegisteredMapEntry>& Out);

	// ===== 服务指令（通用映射公开符号）=====
	// 前后端交互 = 交换目录文件 + TLV 打包元素（格式见
	// .devin/skills/kernel-service-protocol/SKILL.md）。
	//
	// 「类型包」（TypedPackage）元素模型：Order[2] {类型码 UInt, 内容元素}——
	// 类型码与 TLV 标签一致：0=Empty 1=Bool 2=UInt 3=Stream 4=Order
	// （Order 内容为子类型包序）。脚本侧用 ServicePack 逐个包构造，
	// ServiceEncode 序列化；ServiceDecode 反向还原类型包。

	// ServicePack：Domain = {类型码 UInt, 内容元素}；Range = 类型包 Order[2]。
	// 全部五种类型统一走此映射（Order 内容传已含子类型包的元素序）。
	bool ServicePackFunction(Element& Domain, Element& Range);

	// ServiceEncode：Domain = {类型包}；Range = TLV 流（不含文件帧头）。
	bool ServiceEncodeFunction(Element& Domain, Element& Range);

	// ServiceDecode：Domain = {TLV 流}；Range = 类型包（还原嵌套结构）。
	bool ServiceDecodeFunction(Element& Domain, Element& Range);

	// ServiceRequestNext：Domain = {交换目录流, 超时毫秒 UInt}；
	// Range = Order[3] {命中 Bool, 请求类型包, 请求文件路径流}。
	// 扫 <目录>\requests\*.req，取序号最小者，读取解码后立即删除（认领）。
	// 无请求时：超时=0 单次扫描直接返回未命中；超时>0 每 50ms 轮询至超时。
	bool ServiceRequestNextFunction(Element& Domain, Element& Range);

	// ServiceRespond：Domain = {交换目录流, 请求类型包, 响应序 Order[3]
	// {okBool类型包, 载荷类型包, 错误流类型包}}；Range = Bool。
	// 从请求类型包 [0] 提取 seq，组 Order[4] 响应根编码后写入
	// <目录>\responses\<seq>.rsp（先 .tmp 再改名保证原子可见）。
	bool ServiceRespondFunction(Element& Domain, Element& Range);

	// ServiceField：Domain = {请求类型包, 字段名流}；Range = 内容元素（无则空）。
	// 保留名："seq"→根[0] 内容(UInt)、"op"→根[1] 内容(Stream)、
	// "params"→根[2] 内容；其余名在 params 序偶表 {名类型包, 值类型包} 中匹配，
	// 返回值类型包的**内容元素**（Order 值返回其子类型包序本身）。
	bool ServiceFieldFunction(Element& Domain, Element& Range);

	// ServiceOrderItem：Domain = {序元素, UInt 下标}；Range = 子元素深拷贝。
	bool ServiceOrderItemFunction(Element& Domain, Element& Range);
	bool ServiceOrderItemKeepFunction(Element& Domain, Element& Range);

	// ServiceFieldEq：Domain = {请求类型包, 字段名流, 期望值流}；Range = Bool。
	// 字段内容字节等于期望值 → true（op 路由用）。
	bool ServiceFieldEqFunction(Element& Domain, Element& Range);

	// ServiceResponseMake：Domain = {ok Bool, 载荷类型包, 错误流}；
	// Range = 响应序 Order[3] {Bool类型包, 载荷类型包, Stream类型包}——
	// 可直接作为 ServiceRespond 的第三参。
	bool ServiceResponseMakeFunction(Element& Domain, Element& Range);

	// ServiceOr / ServiceNot：Bool 组合元语（条件门用）。
	bool ServiceOrFunction(Element& Domain, Element& Range);
	bool ServiceNotFunction(Element& Domain, Element& Range);
	bool ServiceAndFunction(Element& Domain, Element& Range);

	// ServiceKBaseObjects：Domain = {语境SI UInt元素, EES 元素}；
	// Range = TagOrder 类型包——语境内已注册对象序列表
	// [{si:UInt, name:UTF8流(ShowStream)}]。
	// 经 EES SubEES 表定位语境子检索器，遍历其 SISOrder 页（每对象 {SI,Obj} 对），
	// ShowStream 直接读自页内对象元素（不经 EES 再检索）。
	bool ServiceKBaseObjectsFunction(Element& Domain, Element& Range);


	// ServiceKBaseObject：Domain = {语境SI UInt元素, 对象SI UInt元素, EES 元素}；
	// Range = TagOrder 对象包 {si,name,size,pairs:[{q,t,v}]}——单对象全表读。
	bool ServiceKBaseObjectFunction(Element& Domain, Element& Range);

	// SvcCollectMountedSIs：把 EES 中全部已挂载对象超索引填进 Out 集合。
	// 质料的"是不是引用"判定以此为准——双射解码对任意 2–4 字节都能产出数值，
	// 只有目标对象真实挂载时才算指针。导出给 KBOp_Base 的 KBOpFetch 复用，
	// 免得两处各写一份挂载表遍历而逐渐走偏。
	void SvcCollectMountedSIs(Element& EES, Element& UIntE,
		std::unordered_set<unsigned int>& Out);
	void SvcCollectContextMountedSIs(Element& EES, unsigned int CtxUInt,
		Element& UIntE, std::unordered_set<unsigned int>& Out);

	// ServiceSandboxVarBindElement：沙盒变量绑定表 {name, ctxSI, 项键}×N。
	// 这是"该方案参数的值来自哪个对象"的唯一权威记录——库语境并不注册成
	// 引擎 EES 的 SubEES（实测表里只有内核的 71 个语境加固定语境），所以
	// 从 EES 里读不到库；但部署期写下的绑定就在这张表里。
	Element* ServiceSandboxVarBindElement();

	// ServiceInspectContexts：Domain = {EES 元素, 内核语境SI元素}；
	// 遍历 EES[EESSubEES] 子检索器登记表 → 语境注册表
	// [{si, type, name, objects, totalSize}]
	bool ServiceInspectContextsFunction(Element& Domain, Element& Range);

	// ServiceInspectQFlow：Domain = {KRSPDZ 元素}；
	// 读引擎 KRSPDZ_QuestionMap → 节点遍历 → {nodes,edges,counts}
	bool ServiceInspectQFlowFunction(Element& Domain, Element& Range);

	// SEH 壳：快照遍历中途访问违例时清空 Range 并返回 false，
	// 而不是留下半填的结果让上层误判"图里没有节点"。
	bool ServiceInspectQFlowGuardedFunction(Element& Domain, Element& Range);

	// ServiceInspectMachine：Domain = {KRSPDZ 元素, served UInt 元素}；
	// 读 KRSPDZ 引擎状态 → {name, role, state, round, exit, inFlight, questionFlow}
	bool ServiceInspectMachineFunction(Element& Domain, Element& Range);

	// ===== 服务路由表（数据驱动 op→处理方案分派）=====
	// 持久层：Service_KRS 对象 524335（档案带末槽），CannedData =
	//   [u32 N][{u32 名长(含NUL)}{op名}{u32 档案SI}{u32 标志(bit0=写)}]×N。
	// 内存路由表元素 = Order[N+2] × Order[3]{键名流, SLM, 标志 UInt}：
	//   [0] 合成 "ServiceLoop"（BuildKeyed pair0＝最后构建的循环键），
	//   [末] 合成 "ServiceDefault" 兜底键；中间为表条目。

	struct ServiceRouteEntry {
		std::string Op;
		unsigned int TargetAnchorUid = 65623;
		unsigned int ArchiveSI = 0;
		unsigned int Flags = 0;
	};

	// 读路由表对象文件 → 条目序（只解析不写回，写路径属工坊职责）。
	bool ServiceRouteEntriesRead(std::vector<ServiceRouteEntry>& Out);

	// ServiceRouteLoad {EES} → 路由表元素 Order×{名,SLM,标志}。
	// 装填一次入 SvcRoutes 语境槽；工坊追加条目后重跑本映射即热更新。
	bool ServiceRouteLoadFunction(Element& Domain, Element& Range);

	// ServiceRouteFilter {路由表, WriteBusy} → op 名流（逗号分隔 allow 名单）。
	// 仅含可认领项；WriteBusy 真时剔除写类条目（写请求留在目录排队）。
	bool ServiceRouteFilterFunction(Element& Domain, Element& Range);

	// ServiceRouteMatch {请求包, 路由表} → 键名流。
	// 命中返回 op 名（挂起节点 MapInformation 键），未命中 "ServiceDefault"。
	bool ServiceRouteMatchFunction(Element& Domain, Element& Range);

	// ServiceRouteDomain {BCR, 路由表, Engine, ACM, [WriteBusy]} →
	// BuildKeyed 域 Order{BCR, 键,SLM ×N, Engine, ACM}（纯元素拼装）。
	bool ServiceRouteDomainFunction(Element& Domain, Element& Range);
	// 门闩查询 {dummy}->Bool / 认领置位 {found}->Bool（占用由
	// ServiceRespond 写完响应时在 C++ 内释放）。
	bool ServiceGateBusyFunction(Element& Domain, Element& Range);
	bool ServiceGateMarkFunction(Element& Domain, Element& Range);

	// ServiceEnginePrepare：Domain = {Environment, 输出专用引擎(可空)}；
	// 建 0xFF00 引导语境体系 + 编译部署 ServiceInspireLoop 方案到专用引擎。
	// Range = UInt：0 失败 / 1 已部署（宿主应起线程跑 RecursionMain）。
	bool ServiceEnginePrepareFunction(Element& Domain, Element& Range);
	// 数学知识库挂接（先确保挂载 + SEH 壳）：宿主 op math.attach 触发。
	unsigned int MathAttachSafe(Element& Engine, Element& Env);

	// ServiceKBaseList：Domain = {CoreKRSManager 元素, CoreKRSDictionaries 元素,
	// 内核语境超索引元素, EES 元素}；Range = TagOrder 类型包——
	// 已登记知识库序列表，每项为序偶表对象
	// {id:UInt(登记键SI), name:UTF8流(ShowStream), kind:Stream("units"),
	//  mounted:Bool(语境已挂载), context:UInt(语境SI)或Empty}。
	// 数据来自内核已装载知识库（登记项语境槽），非文件扫描。
	bool ServiceKBaseListFunction(Element& Domain, Element& Range);

	// 服务常驻进程入口（--daemon）：持续认领请求并路由响应。
	// Sandbox=true（--sandbox 标志）启用 sandbox.* 宿主 op——进程级副本
	// 沙盒 daemon：布局与主仓库同构但 KRS/交换目录为独立副本。
	int ServiceDaemonMain(bool Sandbox);

	// 沙盒试跑（仅 --sandbox daemon 应答）：物化 SLM → 装配独立临时引擎
	// → 部署 → RecursionMain 驱动 → 按轮采集问答流图快照。
	// Domain = {Env, ArchiveSI(UInt,0=不用), 名(流,空=不用),
	//           Rounds(UInt,0=默认40), TimeoutMs(UInt,0=默认15000)}
	// Range  = Order{ code(UInt 0失败/1完成/2超时/3来源缺失), ticks(UInt),
	//                 timeout(Bool), trace(Order[{tick(UInt), snap包}] ),
	//                 vars(Order[{name流,ctxU,siU,sizeU,addrHi,addrLo,data流}]) }
	bool ServiceSandboxRunFunction(Element& Domain, Element& Range);

	// sandbox.vars：按最近一次 sandbox.run 捕获的 {参数名,语境SI,项键}
	// 绑定重转语境项 KeySpace 现值。Domain = {Env}；Range = vars 序。
	bool ServiceSandboxVarsFunction(Element& Domain, Element& Range);

	// ServiceSandboxLoad：Domain = {Environment, ArchiveSI, Name}；部署不驱动，引擎留堆待 step。
	bool ServiceSandboxLoadFunction(Element& Domain, Element& Range);

	// ServiceSandboxStep：Domain = {Environment}；泵一轮四相位并回转变量活值。
	bool ServiceSandboxStepFunction(Element& Domain, Element& Range);

	// sandbox.exit：退出调试——拆解驻留引擎 + 注销全部注册语境项 + 清绑定。
	bool ServiceSandboxExitFunction(Element& Domain, Element& Range);

	// sandbox.inspire.start：0xFF00 启发机体部署 DbgInspireLoop 并停驻为
	// 步进引擎。Domain = {Environment}；Range = {code,...}
	bool ServiceSandboxInspireStartFunction(Element& Domain, Element& Range);

	// sandbox.task.post：投 Pending 父任务（MI=任务名）进步进引擎 QFM。
	// Domain = {Environment, name流, count}；Range = {code, addr,...}
	bool ServiceSandboxTaskPostFunction(Element& Domain, Element& Range);

	// sandbox.task.register：任务名→方案SLM 追加进 DbgRoutes 槽。
	// Domain = {Environment, name流, archiveSI, stem流}；Range = {code, n,...}
	bool ServiceSandboxTaskRegisterFunction(Element& Domain, Element& Range);

	// sandbox.task.list：枚举 BSDM 各解法字典的可投递任务键。
	// Domain = {Environment}；Range = {code, 条目序{名,solSI,dictSI},...}
	bool ServiceSandboxTaskListFunction(Element& Domain, Element& Range);

	// 最近成功 sandbox.run 的方案名/档案标识（无绑定时为空串）。
	std::string ServiceSandboxVarTagFunction();

	// ===== 服务知识库数据对象生成（测试/生成器用）=====
	// 在 KRS\Service_KRS\ 写 524288-524293 六个意向性对象文件，
	// 并向内核 KRS_Base 写登记链对象 65623-65627 + 更新字典对象 65558
	// 与内核 ISID(65539)/首页(65537) 覆盖区间到 65627。幂等。
	bool ServiceGenerateKRSDataFunction(Element& Domain, Element& Range);
	extern Map ServiceGenerateKRSData;

	// ===== 辅助知识库（Assist_KRS, 0xB0000）数据对象生成 =====
	// 重归档 4 个 Assist 方案（档案槽 +40/+41/+42/+44）、修本库 ISID/首页区间，
	// 并向内核 KRS_Base 写登记链对象 65638-65641 + 字典 65558 追加登记项 +
	// 内核 ISID/首页末区间扩展——使内核装载知识库字典时 Assist 与其余库
	// 一并挂载。纯脚本库无 DLL 信息槽。幂等。
	bool AssistGenerateKRSDataFunction(Element& Domain, Element& Range);
	extern Map AssistGenerateKRSData;

	// ===== 范畴服务知识库（CategoryService_KRS, 0x560000）核心能力 =====
	Element* SvcFindSubEES(Element& EES, unsigned int CtxUInt, Element& UIntE);

	struct SvcCategoryKbState {
		unsigned int Entry = 0;
		unsigned int Context = 0;
		unsigned int Offset = 0;
		unsigned int MaxSI = 0;
		unsigned int ObjCount = 0;
		unsigned int SolCount = 0;
		unsigned int CategorySI = 0;
		unsigned int ConnSI = 0;
		bool Verified = false;
		bool HasIntentDep = false;
		bool HasScriptDep = false;
		std::string Name;
		std::string Dir;
		std::string DomainTag;
		std::string Doc;
		std::string ConceptScopeJson;
		std::string ProvidedServicesJson;
		std::string BoundaryPolicyJson;
		std::vector<std::string> ArchivedSolutions;
		std::vector<unsigned int> Depends;
		std::vector<unsigned int> ConnTargetEntries;
	};
	struct SvcCategoryCheckResult {
		unsigned int Verdict = 0;       // 1=InScope, 2=Delegated, 0=OutOfScope
		unsigned int OwnerEntry = 0;
		unsigned int DelegateEntry = 0;
		std::string Reason;
	};
	struct SvcCategorySyncResult {
		unsigned int Ok = 0;
		unsigned int CategorySI = 0;
		unsigned int Verified = 0;
		std::string Err;
	};
	struct SvcCategoryAuditResult {
		unsigned int Ok = 0;
		unsigned int Entry = 0;
		unsigned int CategorySI = 0;
		unsigned int DriftCode = 0;     // 0=consistent, 1=missing, 2=incomplete, 3=solution_drift, 4=delegation_drift
		std::string Name;
		std::string Dir;
		std::string DomainTag;
		std::string Summary;
	};

	bool SvcCategoryProbeImpl(unsigned int TargetEntry, const std::string& TargetQuery,
		SvcCategoryKbState& Out);
	bool SvcCategoryListAllImpl(std::vector<SvcCategoryKbState>& OutList);
	bool SvcCategoryCheckImpl(unsigned int TargetEntry, const std::string& TargetQuery,
		const std::string& QuerySymbol, SvcCategoryCheckResult& Out);
	bool SvcCategorySyncImpl(unsigned int TargetEntry, const std::string& DomainTag,
		const std::string& ScopeJson, const std::string& ServicesJson,
		const std::string& BoundaryJson, const std::string& DocText,
		bool DoMerge, SvcCategorySyncResult& Out);
	bool SvcCategoryAuditImpl(unsigned int TargetEntry, const std::string& TargetQuery,
		SvcCategoryAuditResult& Out);

	bool CategoryProbeFunction(Element& Domain, Element& Range);
	bool CategoryBoundaryCheckFunction(Element& Domain, Element& Range);
	bool CategorySyncFunction(Element& Domain, Element& Range);
	bool CategoryAuditFunction(Element& Domain, Element& Range);
}
extern "C" {
	// Map 对象本体须以未修饰名导出，内核桥接按符号名 GetProcAddress 取得
	// Map* 装配通用映射检索器（UMS 键 = 公开名流）。
	__declspec(dllexport) extern Q_A::Map ServicePack;
	__declspec(dllexport) extern Q_A::Map ServiceEncode;
	__declspec(dllexport) extern Q_A::Map ServiceDecode;
	__declspec(dllexport) extern Q_A::Map ServiceRequestNext;
	__declspec(dllexport) extern Q_A::Map ServiceRespond;
	__declspec(dllexport) extern Q_A::Map ServiceField;
	__declspec(dllexport) extern Q_A::Map ServiceOrderItem;
	__declspec(dllexport) extern Q_A::Map ServiceOrderItemKeep;
	__declspec(dllexport) extern Q_A::Map ServiceFieldEq;
	__declspec(dllexport) extern Q_A::Map ServiceResponseMake;
	__declspec(dllexport) extern Q_A::Map ServiceOr;
	__declspec(dllexport) extern Q_A::Map ServiceNot;
	__declspec(dllexport) extern Q_A::Map ServiceAnd;
	__declspec(dllexport) extern Q_A::Map ServiceKBaseList;
	__declspec(dllexport) extern Q_A::Map ServiceKBaseObjects;
	__declspec(dllexport) extern Q_A::Map ServiceKBaseObject;
	__declspec(dllexport) extern Q_A::Map ServiceInspectContexts;
	__declspec(dllexport) extern Q_A::Map ServiceInspectQFlow;
	__declspec(dllexport) extern Q_A::Map ServiceInspectQFlowGuarded;
	__declspec(dllexport) extern Q_A::Map ServiceInspectMachine;
	__declspec(dllexport) extern Q_A::Map ServiceRouteLoad;
	__declspec(dllexport) extern Q_A::Map ServiceRouteFilter;
	__declspec(dllexport) extern Q_A::Map ServiceRouteMatch;
	__declspec(dllexport) extern Q_A::Map ServiceRouteDomain;
	__declspec(dllexport) extern Q_A::Map ServiceGateBusy;
	__declspec(dllexport) extern Q_A::Map ServiceGateMark;
	__declspec(dllexport) extern Q_A::Map UiDataFetch;
	__declspec(dllexport) extern Q_A::Map CalcDebugSim;
	__declspec(dllexport) extern Q_A::Map MathDebugSim;
	__declspec(dllexport) extern Q_A::Map LogicDebugSim;
	__declspec(dllexport) extern Q_A::Map ParadigmDebugSim;
	__declspec(dllexport) extern Q_A::Map SubAgentDebugSim;
	__declspec(dllexport) extern Q_A::Map ImGuiDebugSim;
	__declspec(dllexport) extern Q_A::Map MonitorDebugSim;
	__declspec(dllexport) extern Q_A::Map UiFrameDebugSim;
	__declspec(dllexport) extern Q_A::Map ContextDebugSim;
	__declspec(dllexport) extern Q_A::Map FilterDebugSim;
	__declspec(dllexport) extern Q_A::Map AssistDebugSim;
	__declspec(dllexport) extern Q_A::Map WorkshopDebugSim;
	__declspec(dllexport) extern Q_A::Map ServiceDebugSim;
	__declspec(dllexport) extern Q_A::Map ZeroPollingDebugSim;
	__declspec(dllexport) extern Q_A::Map QfmDebugSim;
	__declspec(dllexport) extern Q_A::Map ConstantDebugSim;
	__declspec(dllexport) extern Q_A::Map CategoryDebugSim;
	__declspec(dllexport) extern Q_A::Map CategoryProbe;
	__declspec(dllexport) extern Q_A::Map CategoryBoundaryCheck;
	__declspec(dllexport) extern Q_A::Map CategorySync;
	__declspec(dllexport) extern Q_A::Map CategoryAudit;
}
