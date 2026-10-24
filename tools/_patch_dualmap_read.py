# -*- coding: utf-8 -*-
import io

p = 'D:/AGI/Q_A/AI0001/Q_A/Solution/h.cpp/SolutionArchive.cpp'
raw = open(p, 'rb').read()
has_bom = raw[:3] == b'\xef\xbb\xbf'
t = raw[3:].decode('utf-8') if has_bom else raw.decode('utf-8')
BS = chr(92)

# ---------- Replace Read() body from Info reading through stream collection
r_start = t.find('\tbool SolutionArchiveRead(Element& EES, unsigned int ISIOffsetValue,')
r_end = t.find('\tbool SolutionArchiveReadFromFolder(')
assert r_start > 0 and r_end > r_start, 'read block'

new_read = '''	bool SolutionArchiveRead(Element& EES, unsigned int ISIOffsetValue,
		unsigned int ArchiveSI, Element& SLM)
	{
		// 档案 → Info
		Element Archive;
		unsigned int CtxHint = UINT_MAX;
		if (!ReadObjectFromEES(EES, ArchiveSI, Archive, CtxHint)) {
			ReleaseElementFunction(EmptyElement, Archive);
			return false;
		}
		unsigned int InfoSI = 0;
		bool Ok = ReadObjectSISlot(Archive, ISIOffsetValue + SA_SolutionInformationManager, InfoSI);
		ZeroElementFunction(EmptyElement, Archive);
		ZeroElementFunction(EmptyElement, Archive);
		if (!Ok) return false;

		// Info → 两图 + 4 参数字典
		Element Info;
		if (!ReadObjectFromEES(EES, InfoSI, Info, CtxHint)) {
			ReleaseElementFunction(EmptyElement, Info);
			return false;
		}
		unsigned int FMapSI = 0, SMapSI = 0;
		unsigned int PrmSI[4] = { 0, 0, 0, 0 };
		Ok = ReadObjectSISlot(Info, ISIOffsetValue + SA_SBRQAFM, FMapSI);
		Ok = Ok && ReadObjectSISlot(Info, ISIOffsetValue + SA_SARQAFM, SMapSI);
		Ok = Ok && ReadObjectSISlot(Info, ISIOffsetValue + SA_SRPI, PrmSI[0]);
		Ok = Ok && ReadObjectSISlot(Info, ISIOffsetValue + SA_SLIPI, PrmSI[1]);
		Ok = Ok && ReadObjectSISlot(Info, ISIOffsetValue + SA_SLOPI, PrmSI[2]);
		Ok = Ok && ReadObjectSISlot(Info, ISIOffsetValue + SA_SRCI, PrmSI[3]);
		ZeroElementFunction(EmptyElement, Info);
		ZeroElementFunction(EmptyElement, Info);
		if (!Ok) return false;

		// 两图 → 各 4 件套 SI
		unsigned int FMI[4] = { 0, 0, 0, 0 };
		unsigned int SMI[4] = { 0, 0, 0, 0 };
		{
			Element MapObj;
			if (!ReadObjectFromEES(EES, FMapSI, MapObj, CtxHint)) {
				ReleaseElementFunction(EmptyElement, MapObj);
				return false;
			}
			Ok = ReadObjectSISlot(MapObj, ISIOffsetValue + SA_QAFMSMI, FMI[0]);
			Ok = Ok && ReadObjectSISlot(MapObj, ISIOffsetValue + SA_QAFMSNSI, FMI[1]);
			Ok = Ok && ReadObjectSISlot(MapObj, ISIOffsetValue + SA_QAFMSILI, FMI[2]);
			Ok = Ok && ReadObjectSISlot(MapObj, ISIOffsetValue + SA_QAFMSDI, FMI[3]);
			ZeroElementFunction(EmptyElement, MapObj);
			ZeroElementFunction(EmptyElement, MapObj);
			if (!Ok) return false;
		}
		{
			Element MapObj;
			if (!ReadObjectFromEES(EES, SMapSI, MapObj, CtxHint)) {
				ReleaseElementFunction(EmptyElement, MapObj);
				return false;
			}
			Ok = ReadObjectSISlot(MapObj, ISIOffsetValue + SA_QAFMSMI, SMI[0]);
			Ok = Ok && ReadObjectSISlot(MapObj, ISIOffsetValue + SA_QAFMSNSI, SMI[1]);
			Ok = Ok && ReadObjectSISlot(MapObj, ISIOffsetValue + SA_QAFMSILI, SMI[2]);
			Ok = Ok && ReadObjectSISlot(MapObj, ISIOffsetValue + SA_QAFMSDI, SMI[3]);
			ZeroElementFunction(EmptyElement, MapObj);
			ZeroElementFunction(EmptyElement, MapObj);
			if (!Ok) return false;
		}

		// 收集 12 流
		Element Streams;
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = StreamCount;
		UIntNewElementOrderFunction(U, Streams);
		ReleaseElementFunction(EmptyElement, U);

		unsigned int CannedQuality = ISIOffsetValue + IntentionalitySuperIndex::CannedData;
		for (int i = 0; i < 4 && Ok; i++) {
			Element Obj;
			if (!ReadObjectFromEES(EES, FMI[i], Obj, CtxHint)) {
				ReleaseElementFunction(EmptyElement, Obj);
				Ok = false;
				break;
			}
			Ok = ReadCannedStream(Obj, GetEleOrder(Streams, i), CannedQuality);
			ZeroElementFunction(EmptyElement, Obj);
			ZeroElementFunction(EmptyElement, Obj);
		}
		for (int i = 0; i < 4 && Ok; i++) {
			Element Obj;
			if (!ReadObjectFromEES(EES, SMI[i], Obj, CtxHint)) {
				ReleaseElementFunction(EmptyElement, Obj);
				Ok = false;
				break;
			}
			Ok = ReadCannedStream(Obj, GetEleOrder(Streams, 4 + i), CannedQuality);
			ZeroElementFunction(EmptyElement, Obj);
			ZeroElementFunction(EmptyElement, Obj);
		}
		for (int i = 0; i < 4 && Ok; i++) {
			Element Obj;
			if (!ReadObjectFromEES(EES, PrmSI[i], Obj, CtxHint)) {
				ReleaseElementFunction(EmptyElement, Obj);
				Ok = false;
				break;
			}
			Ok = ReadCannedStream(Obj, GetEleOrder(Streams, 8 + i), CannedQuality);
			ZeroElementFunction(EmptyElement, Obj);
			ZeroElementFunction(EmptyElement, Obj);
		}

		if (Ok) {
			try {
				SolutionArchiveDeserializeSLMFunction(Streams, SLM);
			}
			catch (...) {
				Ok = false;
			}
		}

		ReleaseElementFunction(EmptyElement, Streams);
		return Ok;
	}

'''
t = t[:r_start] + new_read + t[r_end:]

# ---------- Replace ReadFromFolder body similarly
f_start = t.find('\tbool SolutionArchiveReadFromFolder(const std::string& Folder, unsigned int ISIOffsetValue,')
f_end = t.find('\tMap SolutionArchiveLoadSLM(')
assert f_start > 0 and f_end > f_start, 'folder block'

new_folder = '''	bool SolutionArchiveReadFromFolder(const std::string& Folder, unsigned int ISIOffsetValue,
		unsigned int ArchiveSI, Element& SLM)
	{
		std::string Dir = Folder;
		if (!Dir.empty() && Dir.back() != '\\\\' && Dir.back() != '/') Dir += '\\\\';

		auto ReadObj = [&](unsigned int SIUInt, Element& Object) -> bool {
			return ReadObjectFile(Dir + std::to_string(SIUInt) + ".txt", Object);
		};
		auto SlotSI = [&](Element& Object, unsigned int QualityUInt, unsigned int& TargetSI) -> bool {
			Element Mat;
			NewUIntElementFunction(EmptyElement, Mat);
			bool Ok = ReadObjectSlot(Object, QualityUInt, Mat);
			if (Ok) {
				try {
					Element U;
					NewUIntElementFunction(EmptyElement, U);
					SuperIndexToUIntFunction(Mat, U);
					TargetSI = GetUIntElement(U);
					ReleaseElementFunction(EmptyElement, U);
				}
				catch (...) {
					Ok = false;
				}
			}
			ZeroElementFunction(EmptyElement, Mat);
			ReleaseElementFunction(EmptyElement, Mat);
			return Ok;
		};

		Element Archive;
		if (!ReadObj(ArchiveSI, Archive)) {
			ReleaseElementFunction(EmptyElement, Archive);
			return false;
		}
		unsigned int InfoSI = 0;
		bool Ok = SlotSI(Archive, ISIOffsetValue + SA_SolutionInformationManager, InfoSI);
		ZeroElementFunction(EmptyElement, Archive);
		ReleaseElementFunction(EmptyElement, Archive);
		if (!Ok) return false;

		Element Info;
		if (!ReadObj(InfoSI, Info)) {
			ReleaseElementFunction(EmptyElement, Info);
			return false;
		}
		unsigned int FMapSI = 0, SMapSI = 0;
		unsigned int PrmSI[4] = { 0, 0, 0, 0 };
		Ok = SlotSI(Info, ISIOffsetValue + SA_SBRQAFM, FMapSI);
		Ok = Ok && SlotSI(Info, ISIOffsetValue + SA_SARQAFM, SMapSI);
		Ok = Ok && SlotSI(Info, ISIOffsetValue + SA_SRPI, PrmSI[0]);
		Ok = Ok && SlotSI(Info, ISIOffsetValue + SA_SLIPI, PrmSI[1]);
		Ok = Ok && SlotSI(Info, ISIOffsetValue + SA_SLOPI, PrmSI[2]);
		Ok = Ok && SlotSI(Info, ISIOffsetValue + SA_SRCI, PrmSI[3]);
		ZeroElementFunction(EmptyElement, Info);
		ReleaseElementFunction(EmptyElement, Info);
		if (!Ok) return false;

		unsigned int FMI[4] = { 0, 0, 0, 0 };
		unsigned int SMI[4] = { 0, 0, 0, 0 };
		{
			Element MapObj;
			if (!ReadObj(FMapSI, MapObj)) {
				ReleaseElementFunction(EmptyElement, MapObj);
				return false;
			}
			Ok = SlotSI(MapObj, ISIOffsetValue + SA_QAFMSMI, FMI[0]);
			Ok = Ok && SlotSI(MapObj, ISIOffsetValue + SA_QAFMSNSI, FMI[1]);
			Ok = Ok && SlotSI(MapObj, ISIOffsetValue + SA_QAFMSILI, FMI[2]);
			Ok = Ok && SlotSI(MapObj, ISIOffsetValue + SA_QAFMSDI, FMI[3]);
			ZeroElementFunction(EmptyElement, MapObj);
			ReleaseElementFunction(EmptyElement, MapObj);
			if (!Ok) return false;
		}
		{
			Element MapObj;
			if (!ReadObj(SMapSI, MapObj)) {
				ReleaseElementFunction(EmptyElement, MapObj);
				return false;
			}
			Ok = SlotSI(MapObj, ISIOffsetValue + SA_QAFMSMI, SMI[0]);
			Ok = Ok && SlotSI(MapObj, ISIOffsetValue + SA_QAFMSNSI, SMI[1]);
			Ok = Ok && SlotSI(MapObj, ISIOffsetValue + SA_QAFMSILI, SMI[2]);
			Ok = Ok && SlotSI(MapObj, ISIOffsetValue + SA_QAFMSDI, SMI[3]);
			ZeroElementFunction(EmptyElement, MapObj);
			ReleaseElementFunction(EmptyElement, MapObj);
			if (!Ok) return false;
		}

		Element Streams;
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = StreamCount;
		UIntNewElementOrderFunction(U, Streams);
		ReleaseElementFunction(EmptyElement, U);

		unsigned int CannedQuality = ISIOffsetValue + IntentionalitySuperIndex::CannedData;
		for (int i = 0; i < 4 && Ok; i++) {
			Element Obj;
			if (!ReadObj(FMI[i], Obj)) {
				ReleaseElementFunction(EmptyElement, Obj);
				Ok = false;
				break;
			}
			Ok = ReadCannedStream(Obj, GetEleOrder(Streams, i), CannedQuality);
			ZeroElementFunction(EmptyElement, Obj);
			ReleaseElementFunction(EmptyElement, Obj);
		}
		for (int i = 0; i < 4 && Ok; i++) {
			Element Obj;
			if (!ReadObj(SMI[i], Obj)) {
				ReleaseElementFunction(EmptyElement, Obj);
				Ok = false;
				break;
			}
			Ok = ReadCannedStream(Obj, GetEleOrder(Streams, 4 + i), CannedQuality);
			ZeroElementFunction(EmptyElement, Obj);
			ReleaseElementFunction(EmptyElement, Obj);
		}
		for (int i = 0; i < 4 && Ok; i++) {
			Element Obj;
			if (!ReadObj(PrmSI[i], Obj)) {
				ReleaseElementFunction(EmptyElement, Obj);
				Ok = false;
				break;
			}
			Ok = ReadCannedStream(Obj, GetEleOrder(Streams, 8 + i), CannedQuality);
			ZeroElementFunction(EmptyElement, Obj);
			ReleaseElementFunction(EmptyElement, Obj);
		}

		if (Ok) {
			try {
				SolutionArchiveDeserializeSLMFunction(Streams, SLM);
			}
			catch (...) {
				Ok = false;
			}
		}

		ReleaseElementFunction(EmptyElement, Streams);
		return Ok;
	}

'''
t = t[:f_start] + new_folder + t[f_end:]

io.open(p, 'w', encoding='utf-8', newline='').write((('\ufeff' if has_bom else '')) + t)
print('Read/ReadFromFolder rewritten for dual maps')
