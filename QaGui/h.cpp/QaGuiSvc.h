// QaGuiSvc —— GUI 侧的协议客户端（文件交换 + TLV）
//
// 为什么不让 QaGui 直接 Link Service_Base.dll 调 ServiceKBaseListFunction：
//   那些原语的 Domain 是「内核语境元素 + 字典元素 + 超索引 + EES」，
//   只有在 daemon 进程里、内核已装载之后才有值。GUI 是另一个进程，
//   它拿不到那些元素——直调必然传空域、必然失败。
//   走文件交换是前端网页用的同一条路，也是这个平台对外的既定契约：
//   GUI 与网页都是「同一个 daemon 的客户端」，谁也不该有特权通道。
//
// 协议格式（与 tools/svc.py 一致）：
//   请求文件 = [magic QSRQ][ver][TLV 根：Order{seq,op,params}]
//   响应文件 = [magic QSRP][ver][TLV 根：Order{seq,ok,payload,err}]
//   TLV 标签：0=Empty 1=Bool 2=UInt 3=Stream 4=Order
#pragma once

#include <Windows.h>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace QaGuiSvc {

	constexpr unsigned int MagicReq = 0x51535251;	// "QSRQ"
	constexpr unsigned int MagicRsp = 0x51535250;	// "QSRP"
	constexpr unsigned int Version = 1;

	constexpr unsigned char TagEmpty = 0;
	constexpr unsigned char TagBool = 1;
	constexpr unsigned char TagUInt = 2;
	constexpr unsigned char TagStream = 3;
	constexpr unsigned char TagOrder = 4;

	// ===== 极简树：只够描述请求/响应，不做通用 DOM =====
	// 用固定 tag + 三种载荷（布尔/整数/字节流）+ 子节点数组。
	// 不做 Element 是因为协议层只需要「打包与解包」，用平台的 Element
	// 会让 GUI 依赖 E_S_M 的内存所有权规则（|= vs &=），风险大于收益。
	struct Node {
		unsigned char Tag = TagEmpty;
		bool Bool = false;
		unsigned int UInt = 0;
		std::string Stream;
		std::vector<Node> Kids;
	};

	inline void PutU32(std::string& Out, unsigned int V)
	{
		Out.append((const char*)&V, (const char*)&V + 4);
	}

	inline bool ReadU32(const std::string& In, size_t& Pos, unsigned int& V)
	{
		if (Pos + 4 > In.size()) return false;
		V = *(const unsigned int*)(In.data() + Pos);
		Pos += 4;
		return true;
	}

	inline void Encode(const Node& N, std::string& Out)
	{
		Out.push_back((char)N.Tag);
		switch (N.Tag) {
		case TagBool:
			Out.push_back(N.Bool ? 1 : 0);
			break;
		case TagUInt:
			PutU32(Out, N.UInt);
			break;
		case TagStream:
			PutU32(Out, (unsigned int)N.Stream.size());
			if (!N.Stream.empty()) Out.append(N.Stream);
			break;
		case TagOrder:
			PutU32(Out, (unsigned int)N.Kids.size());
			for (const auto& K : N.Kids) Encode(K, Out);
			break;
		default:
			break;	// Empty 无载荷
		}
	}

	inline bool Decode(const std::string& In, size_t& Pos, Node& Out)
	{
		if (Pos >= In.size()) return false;
		Out.Tag = (unsigned char)In[Pos++];
		unsigned int N = 0;
		switch (Out.Tag) {
		case TagEmpty:
			break;
		case TagBool:
			if (Pos >= In.size()) return false;
			Out.Bool = In[Pos++] != 0;
			break;
		case TagUInt:
			return ReadU32(In, Pos, Out.UInt);
		case TagStream:
			if (!ReadU32(In, Pos, N)) return false;
			if (Pos + N > In.size()) return false;
			Out.Stream.assign(In.data() + Pos, N);
			Pos += N;
			break;
		case TagOrder:
			if (!ReadU32(In, Pos, N)) return false;
			Out.Kids.resize(N);
			for (unsigned int I = 0; I < N; I++) {
				if (!Decode(In, Pos, Out.Kids[I])) return false;
			}
			break;
		default:
			return false;
		}
		return true;
	}

	// ===== 小工具 =====
	// Stream 一律补尾部 NUL：daemon 侧 RequestOpName 按
	// `std::string(数据, Size - 1)` 取值——它假定流是含 NUL 的 C 串。
	// 不补的话 "kbase.list" 会被截成 "kbase.lis"，表现为 unknown_op，
	// 而 op 名本身是对的，极难联想到是编码层少了一个字节。
	inline Node MkBool(bool V) { Node N; N.Tag = TagBool; N.Bool = V; return N; }
	inline Node MkUInt(unsigned int V) { Node N; N.Tag = TagUInt; N.UInt = V; return N; }
	inline Node MkStr(const std::string& S)
	{
		Node N;
		N.Tag = TagStream;
		N.Stream = S;
		if (N.Stream.empty() || N.Stream.back() != '\0') N.Stream.push_back('\0');
		return N;
	}
	inline Node MkEmpty() { Node N; N.Tag = TagEmpty; return N; }
	inline Node MkOrder(std::vector<Node>&& Items)
	{
		Node N; N.Tag = TagOrder; N.Kids = std::move(Items); return N;
	}

	inline bool ReadFileAll(const std::string& Path, std::string& Out)
	{
		HANDLE H = CreateFileA(Path.c_str(), GENERIC_READ, FILE_SHARE_READ,
			nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (H == INVALID_HANDLE_VALUE) return false;
		LARGE_INTEGER Sz;
		if (!GetFileSizeEx(H, &Sz)) { CloseHandle(H); return false; }
		Out.resize((size_t)Sz.QuadPart);
		size_t Got = 0;
		bool Ok = Out.empty() || (ReadFile(H, &Out[0], (DWORD)Out.size(), (LPDWORD)&Got, nullptr) != 0);
		CloseHandle(H);
		return Ok;
	}

	inline bool WriteFileAll(const std::string& Path, const std::string& Data)
	{
		HANDLE H = CreateFileA(Path.c_str(), GENERIC_WRITE, 0,
			nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (H == INVALID_HANDLE_VALUE) return false;
		size_t Put = 0;
		bool Ok = Data.empty() || (WriteFile(H, Data.data(), (DWORD)Data.size(), (LPDWORD)&Put, nullptr) != 0);
		CloseHandle(H);
		return Ok;
	}

	// ===== 调用 =====
	// ExchangeDir 建议传 daemon 的工作目录相对路径：
	//   QaGui 与 Service_Base.exe 同在 x64\Release 时 daemon 用 "..\..\KRS\Service_Exchange"，
	//   而 GUI 的工作目录是 x64\Release，所以同一个串对它也成立。
	struct Result {
		bool Ok = false;
		std::string Err;
		Node Payload;
		unsigned int ElapsedMs = 0;
	};

	inline Result Call(const std::string& ExchangeDir, const std::string& Op,
		const std::vector<Node>& Params, unsigned int TimeoutMs = 20000)
	{
		Result R;
		unsigned long long T0 = GetTickCount64();

		// seq 取毫秒低 28 位：GUI 是单客户端顺序调用，够用且避免递增状态
		unsigned int Seq = (unsigned int)((T0 % 100000000u) + 1);
		std::string ReqDir = ExchangeDir + "\\requests";
		std::string RspDir = ExchangeDir + "\\responses";
		CreateDirectoryA(ExchangeDir.c_str(), nullptr);
		CreateDirectoryA(ReqDir.c_str(), nullptr);
		CreateDirectoryA(RspDir.c_str(), nullptr);

		std::string ReqPath = ReqDir + "\\" + std::to_string(Seq) + ".req";
		std::string RspPath = RspDir + "\\" + std::to_string(Seq) + ".rsp";

		Node Root = MkOrder({ MkUInt(Seq), MkStr(Op), MkOrder(std::vector<Node>(Params)) });
		std::string Bytes;
		PutU32(Bytes, MagicReq);
		PutU32(Bytes, Version);
		Encode(Root, Bytes);

		std::string Tmp = ReqPath + ".tmp";
		if (!WriteFileAll(Tmp, Bytes) || !MoveFileExA(Tmp.c_str(), ReqPath.c_str(),
			MOVEFILE_REPLACE_EXISTING)) {
			R.Err = "cannot publish request file";
			return R;
		}

		for (;;) {
			if (GetTickCount64() - T0 > TimeoutMs) {
				R.Err = "timeout";
				return R;
			}
			std::string Rsp;
			if (ReadFileAll(RspPath, Rsp)) {
				// 写完才改名，但读到半截仍可能（共享读），确认非空再解
				if (Rsp.size() >= 8) {
					size_t Pos = 0;
					unsigned int Magic = 0, Ver = 0;
					if (!ReadU32(Rsp, Pos, Magic) || !ReadU32(Rsp, Pos, Ver) ||
						Magic != MagicRsp) {
						R.Err = "bad response magic";
						return R;
					}
					Node Root2;
					if (!Decode(Rsp, Pos, Root2) || Root2.Kids.size() < 4) {
						R.Err = "bad response body";
						return R;
					}
					R.Ok = Root2.Kids[1].Bool;
					R.Payload = Root2.Kids[2];
					if (!Root2.Kids[3].Stream.empty())
						R.Err.assign(Root2.Kids[3].Stream.c_str());
					DeleteFileA(RspPath.c_str());
					R.ElapsedMs = (unsigned int)(GetTickCount64() - T0);
					return R;
				}
			}
			Sleep(15);
		}
	}

	// ===== 载荷 → 二维表（DSV）=====
	// daemon 的多数列表 op 返回「Order of Order of [key,value] 序偶」，
	// 也就是对象数组。这里把它摊平成 DSV 交给 UiFrameFromTable：
	//   列 = 所有对象出现过的键（按首次出现顺序）
	//   行 = 每个对象
	// 字段内的 \t / \n 替换成空格——本层不做转义，渲染层不做反转义，
	// 少一层规则就少一处不一致。
	inline std::string Escape(const std::string& S)
	{
		std::string O = S;
		for (auto& C : O) if (C == '\t' || C == '\n' || C == '\r') C = ' ';
		return O;
	}

	inline std::string ToDsv(const Node& Payload)
	{
		// 归一：接受「对象数组」或「单对象」两种形状
		std::vector<const Node*> Objects;
		if (Payload.Tag == TagOrder) {
			bool LooksLikeObjArray = true;
			for (const auto& K : Payload.Kids) {
				if (K.Tag != TagOrder) { LooksLikeObjArray = false; break; }
			}
			if (LooksLikeObjArray) {
				for (const auto& K : Payload.Kids) Objects.push_back(&K);
			}
		}
		if (Objects.empty()) return std::string();

		// 收集列名
		std::vector<std::string> Cols;
		auto AddCol = [&](const std::string& C) {
			for (const auto& E : Cols) if (E == C) return;
			Cols.push_back(C);
		};
		for (const Node* O : Objects) {
			for (const auto& P : O->Kids) {
				if (P.Tag == TagOrder && P.Kids.size() >= 2 && P.Kids[0].Tag == TagStream)
					AddCol(std::string(P.Kids[0].Stream.c_str()));
			}
		}
		if (Cols.empty()) return std::string();

		std::string Out;
		for (size_t I = 0; I < Cols.size(); I++) {
			if (I) Out.push_back('\t');
			Out += Cols[I];
		}
		Out.push_back('\n');

		for (const Node* O : Objects) {
			for (size_t C = 0; C < Cols.size(); C++) {
				if (C) Out.push_back('\t');
				for (const auto& P : O->Kids) {
					if (P.Tag != TagOrder || P.Kids.size() < 2) continue;
					if (P.Kids[0].Tag != TagStream) continue;
					if (std::string(P.Kids[0].Stream.c_str()) != Cols[C]) continue;
					const Node& V = P.Kids[1];
					switch (V.Tag) {
					case TagUInt: Out += std::to_string(V.UInt); break;
					case TagBool: Out += (V.Bool ? "是" : "否"); break;
					case TagStream: Out += Escape(std::string(V.Stream.c_str())); break;
					case TagOrder: {
						// 数组值压成 [a,b,c]，比空着有用
						Out.push_back('[');
						for (size_t K = 0; K < V.Kids.size(); K++) {
							if (K) Out.push_back(',');
							if (V.Kids[K].Tag == TagUInt) Out += std::to_string(V.Kids[K].UInt);
							else if (V.Kids[K].Tag == TagStream)
								Out += Escape(std::string(V.Kids[K].Stream.c_str()));
						}
						Out.push_back(']');
						break;
					}
					default: break;
					}
					break;
				}
			}
			Out.push_back('\n');
		}
		return Out;
	}
}