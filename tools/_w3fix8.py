# -*- coding: utf-8 -*-
# W3 加固：Information 流解析的 count 上界校验 + WsReadManager Select 越界防护
import io

p1 = 'Intentionality/h.cpp/Intentionality_Manager.cpp'
raw = io.open(p1, 'r', encoding='utf-8').read()

# --- InformationToIntentionalitySuperIndexManagerFunction：PageNumber 上界 ---
old = '''	bool InformationToIntentionalitySuperIndexManagerFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element UIntOffset;
		NewUIntElementFunction(EmptyElement, UIntOffset);

		GetUIntElement(GetEleOrder(Range, ISIManager_PageNumber)) = *(unsigned int*)Domain.KeySpace;

		UIntNewElementOrderFunction(GetEleOrder(Range, ISIManager_PageNumber), GetEleOrder(Range, ISIManager_PageOrder));'''
new = '''	bool InformationToIntentionalitySuperIndexManagerFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element UIntOffset;
		NewUIntElementFunction(EmptyElement, UIntOffset);

		// 流完整性校验：PageNumber 取自流前4字节——旧版/异构对象读出的
		// 垃圾值会导致数十亿次分配循环。每页至少占 4B 数 + SI(3B) = 7B。
		if (Domain.KeySpace == nullptr || Domain.Size < sizeof(unsigned int)) {
			return false;
		}
		unsigned int PageN = *(unsigned int*)Domain.KeySpace;
		if (PageN > (Domain.Size - sizeof(unsigned int)) / (sizeof(unsigned int) + 3)) {
			return false;
		}

		GetUIntElement(GetEleOrder(Range, ISIManager_PageNumber)) = PageN;

		UIntNewElementOrderFunction(GetEleOrder(Range, ISIManager_PageNumber), GetEleOrder(Range, ISIManager_PageOrder));'''
assert old in raw, 'ISM anchor'
raw = raw.replace(old, new, 1)

# --- InformationToIntentionalityEmptyOrderFunction：区间数上界 ---
old = '''		GetUIntElement(GetEleOrder(Range, 0)) = *(unsigned int*)Domain.KeySpace;

		GetUIntElement(UIntElement) = sizeof(unsigned int);'''
new = '''		// 流完整性校验：区间数若超出流可容纳上限即垃圾值，
		// 每区间至少 2 项 x (4B 偏移 + SI 3B) = 14B。防止死循环。
		if (Domain.KeySpace == nullptr || Domain.Size < sizeof(unsigned int)) {
			return false;
		}
		if (*(unsigned int*)Domain.KeySpace >
			(Domain.Size - sizeof(unsigned int)) / (2 * (sizeof(unsigned int) + 3))) {
			return false;
		}

		GetUIntElement(GetEleOrder(Range, 0)) = *(unsigned int*)Domain.KeySpace;

		GetUIntElement(UIntElement) = sizeof(unsigned int);'''
assert old in raw, 'EO anchor'
raw = raw.replace(old, new, 1)
io.open(p1, 'w', encoding='utf-8', newline='').write(raw)
print('Intentionality_Manager ok')

# --- WsReadManager：Select 返回 UINT_MAX（键不存在）时早退 ---
p2 = 'Workshop_Base/h.cpp/Workshop.cpp'
raw = io.open(p2, 'r', encoding='utf-8').read()

old = '''		GetEleOrder(ParaOrder, 0) |= CannedSuperIndex;
		GetEleOrder(ParaOrder, 1) |= ManagerInfoObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		Element ManagerInformation;'''
new = '''		GetEleOrder(ParaOrder, 0) |= CannedSuperIndex;
		GetEleOrder(ParaOrder, 1) |= ManagerInfoObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);
		if (GetUIntElement(UIntElement) == 0xFFFFFFFFu) {
			// 旧版对象无 CannedData 序偶——物化失败早退，
			// 防止 Read 越界读垃圾流进入 ISM 解析死循环。
			ReleaseElementFunction(EmptyElement, ParaOrder);
			ReleaseElementFunction(EmptyElement, ObjectSuperIndex);
			ReleaseElementFunction(EmptyElement, CannedSuperIndex);
			ReleaseElementFunction(EmptyElement, UIntElement);
			ZeroElementFunction(EmptyElement, ManagerInfoObject);
			return false;
		}

		Element ManagerInformation;'''
assert old in raw, 'WRM select anchor'
raw = raw.replace(old, new, 1)
io.open(p2, 'w', encoding='utf-8', newline='').write(raw)
print('Workshop ok')
