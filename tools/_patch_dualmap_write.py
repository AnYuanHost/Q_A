# -*- coding: utf-8 -*-
import io

p = 'D:/AGI/Q_A/AI0001/Q_A/Solution/h.cpp/SolutionArchive.cpp'
raw = open(p, 'rb').read()
has_bom = raw[:3] == b'\xef\xbb\xbf'
t = raw[3:].decode('utf-8') if has_bom else raw.decode('utf-8')
BS = chr(92)

# ---------- 1) WriteObjects: 16 objects (archive + info + 2 maps + 8 data + 4 params)
w_start = t.find('\tbool SolutionArchiveWriteObjectsFunction(Element& Domain, Element& Range)')
w_end = t.find('\tMap SolutionArchiveWriteObjects(')
assert w_start > 0 and w_end > w_start, 'write block'

new_write = '''	bool SolutionArchiveWriteObjectsFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalitySuperIndex;

		unsigned int ISIOffsetValue = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int ArchiveSI = GetUIntElement(GetEleOrder(Domain, 1));
		unsigned int CursorSI = GetUIntElement(GetEleOrder(Domain, 2));
		Element& SLM = GetEleOrder(Domain, 3);
		Element& NameStream = GetEleOrder(Domain, 4);

		// 剩余 15 对象 SI：顺序分配，跳过档案 SI 与其保留段（40..47）。
		auto NextObjectSI = [&](unsigned int& Out) {
			unsigned int Guard = 0;
			while (Guard++ < 64) {
				unsigned int Offset = CursorSI >= ISIOffsetValue ?
					CursorSI - ISIOffsetValue : CursorSI;
				if (Offset >= 40 && Offset <= 47) { CursorSI = ISIOffsetValue + 48; continue; }
				Out = CursorSI++;
				return true;
			}
			return false;
		};

		std::string LibFolder;
		if (GetEleOrderSize(Domain) > 5 && GetEleOrder(Domain, 5).KeySpace != nullptr) {
			LibFolder.assign(GetEleOrder(Domain, 5).KeySpace, GetEleOrder(Domain, 5).Size);
			while (!LibFolder.empty() &&
				(LibFolder.back() == '\\0' || LibFolder.back() == '\\n' ||
				 LibFolder.back() == '\\r')) {
				LibFolder.pop_back();
			}
		}

		// 12 流
		Element Streams;
		SolutionArchiveSerializeSLMFunction(SLM, Streams);

		// 15 个对象 SI：8 数据（前图4+后图4）+ 2 图 + 1 Info + 4 参数
		unsigned int SIs[15];
		for (int i = 0; i < 15; i++) {
			if (!NextObjectSI(SIs[i])) {
				ReleaseElementFunction(EmptyElement, Streams);
				return false;
			}
		}
		unsigned int FMI[4] = { SIs[0], SIs[1], SIs[2], SIs[3] };
		unsigned int SMI[4] = { SIs[4], SIs[5], SIs[6], SIs[7] };
		unsigned int FMapSI = SIs[8];
		unsigned int SMapSI = SIs[9];
		unsigned int InfoSI = SIs[10];
		unsigned int PRMSI[4] = { SIs[11], SIs[12], SIs[13], SIs[14] };

		bool Ok = true;

		// 8 个图数据对象（流 0..7）与 4 个参数字典对象（流 8..11）
		for (int i = 0; i < 8 && Ok; i++) {
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element Mat;
			Element& Src = GetEleOrder(Streams, i);
			MakeStream(Src.KeySpace, Src.Size, Mat);
			ObjectAddPair(Obj, ISIOffsetValue + CannedData, Mat);
			unsigned int TargetSI = (i < 4) ? FMI[i] : SMI[i - 4];
			Ok = WriteObjectFile(LibFolder + std::to_string(TargetSI) + ".txt", Obj);
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		}
		for (int i = 0; i < 4 && Ok; i++) {
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element Mat;
			Element& Src = GetEleOrder(Streams, 8 + i);
			MakeStream(Src.KeySpace, Src.Size, Mat);
			ObjectAddPair(Obj, ISIOffsetValue + CannedData, Mat);
			Ok = WriteObjectFile(LibFolder + std::to_string(PRMSI[i]) + ".txt", Obj);
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		}

		// 两个图对象（各含 4 件套槽）
		if (Ok) {
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element NameCopy;
			MakeGBKStream(L"解决方案前问题流图", NameCopy);
			ObjectAddPair(Obj, ISIOffsetValue + ShowStream, NameCopy);
			ObjectAddSISlot(Obj, ISIOffsetValue + SA_QAFMSMI, FMI[0]);
			ObjectAddSISlot(Obj, ISIOffsetValue + SA_QAFMSNSI, FMI[1]);
			ObjectAddSISlot(Obj, ISIOffsetValue + SA_QAFMSILI, FMI[2]);
			ObjectAddSISlot(Obj, ISIOffsetValue + SA_QAFMSDI, FMI[3]);
			Ok = WriteObjectFile(LibFolder + std::to_string(FMapSI) + ".txt", Obj);
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		}
		if (Ok) {
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element NameCopy;
			MakeGBKStream(L"解决方案后问题流图", NameCopy);
			ObjectAddPair(Obj, ISIOffsetValue + ShowStream, NameCopy);
			ObjectAddSISlot(Obj, ISIOffsetValue + SA_QAFMSMI, SMI[0]);
			ObjectAddSISlot(Obj, ISIOffsetValue + SA_QAFMSNSI, SMI[1]);
			ObjectAddSISlot(Obj, ISIOffsetValue + SA_QAFMSILI, SMI[2]);
			ObjectAddSISlot(Obj, ISIOffsetValue + SA_QAFMSDI, SMI[3]);
			Ok = WriteObjectFile(LibFolder + std::to_string(SMapSI) + ".txt", Obj);
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		}

		// Info 对象：ShowStream + 两图槽 + 4 参数字典槽
		if (Ok) {
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element NameCopy;
			MakeGBKStream(L"解决方案信息字典信息集合", NameCopy);
			ObjectAddPair(Obj, ISIOffsetValue + ShowStream, NameCopy);
			ObjectAddSISlot(Obj, ISIOffsetValue + SA_SBRQAFM, FMapSI);
			ObjectAddSISlot(Obj, ISIOffsetValue + SA_SARQAFM, SMapSI);
			ObjectAddSISlot(Obj, ISIOffsetValue + SA_SRPI, PRMSI[0]);
			ObjectAddSISlot(Obj, ISIOffsetValue + SA_SLIPI, PRMSI[1]);
			ObjectAddSISlot(Obj, ISIOffsetValue + SA_SLOPI, PRMSI[2]);
			ObjectAddSISlot(Obj, ISIOffsetValue + SA_SRCI, PRMSI[3]);
			Ok = WriteObjectFile(LibFolder + std::to_string(InfoSI) + ".txt", Obj);
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		}

		// 档案对象：ShowStream + SolutionInformationManager 槽
		if (Ok) {
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element NameCopy;
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = NameStream.Size;
			ResizeElementFunction(U, NameCopy);
			if (NameStream.Size) memcpy_s(NameCopy.KeySpace, NameStream.Size,
				NameStream.KeySpace, NameStream.Size);
			ReleaseElementFunction(EmptyElement, U);
			ObjectAddPair(Obj, ISIOffsetValue + ShowStream, NameCopy);
			ObjectAddSISlot(Obj, ISIOffsetValue + SA_SolutionInformationManager, InfoSI);
			Ok = WriteObjectFile(LibFolder + std::to_string(ArchiveSI) + ".txt", Obj);
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		}

		ReleaseElementFunction(EmptyElement, Streams);

		GetUIntElement(GetEleOrder(Domain, 2)) = CursorSI;
		GetBoolElement(Range) = Ok;
		return true;
	}

'''
t = t[:w_start] + new_write + t[w_end:]

io.open(p, 'w', encoding='utf-8', newline='').write((('\ufeff' if has_bom else '')) + t)
print('WriteObjects rewritten (16 objects)')
