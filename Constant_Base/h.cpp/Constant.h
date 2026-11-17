#pragma once
#include"E_S_M/h.cpp/E_S_M.h"
#include"ConstantIntentionalitySuperIndex.h"

namespace Q_A {
	// ===== 常量注册指令（通用映射公开符号）=====
	// 每种基础类型一个基础方法。Domain = {目标语境SI, 常量名键元素, 值元素, EES}
	// （Empty 无值元素：{语境SI, 键, EES}）；Range = 输出 UInt（登录成功=1）。
	// 语义：在目标语境下以名注册常量——键未注册则先登录键并排序检索器，
	// 然后 Put 值的独立副本（Empty 常量 Put 空元素/仅占位）。重复执行幂等（覆盖写）。
	// 与 kernel-runtime-logic §8 常量模式对应：脚本 .pi 中 Common 参数的
	// SLPD_Information（=BaseInformation 拷贝）经节点参数树绑定为本映射的值元素。
	bool ConstantLoginStringFunction(Element& Domain, Element& Range);
	bool ConstantLoginUIntFunction(Element& Domain, Element& Range);
	bool ConstantLoginSuperIndexFunction(Element& Domain, Element& Range);
	bool ConstantLoginBoolFunction(Element& Domain, Element& Range);
	bool ConstantLoginEmptyFunction(Element& Domain, Element& Range);
	// 8 比特常量：写 EES 的 8Bit 引用槽（值为 1 字节）。
	bool ConstantLogin8BitFunction(Element& Domain, Element& Range);
}
extern "C" {
	// Map 对象本体须以未修饰名导出，内核桥接按符号名 GetProcAddress 取得
	// Map* 装配通用映射检索器（UMS 键 = 公开名流）。
	__declspec(dllexport) extern Q_A::Map ConstantLoginString;
	__declspec(dllexport) extern Q_A::Map ConstantLoginUInt;
	__declspec(dllexport) extern Q_A::Map ConstantLoginSuperIndex;
	__declspec(dllexport) extern Q_A::Map ConstantLoginBool;
	__declspec(dllexport) extern Q_A::Map ConstantLoginEmpty;
	__declspec(dllexport) extern Q_A::Map ConstantLogin8Bit;
}
namespace Q_A {
	// ===== 常量知识库数据对象生成（测试/生成器用）=====
	// 在 KRS\Constant_KRS\ 写 458752-458757 六个意向性对象文件
	// （管理者/首页/包含信息/管理者字典/基础信息实例/映射符号表实例），
	// 并向内核 KRS_Base 写登记链对象 65618-65622 + 更新字典对象 65558
	// 与内核 ISID(65539)/首页(65537) 覆盖区间到 65622。
	// 幂等：已有登记项则跳过重复登记。
	bool ConstantGenerateKRSDataFunction(Element& Domain, Element& Range);
	extern Map ConstantGenerateKRSData;
}
