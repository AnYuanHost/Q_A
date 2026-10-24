# -*- coding: utf-8 -*-
import io

p = 'D:/AGI/Q_A/AI0001/Q_A/Solution/h.cpp/SolutionArchive.cpp'
raw = open(p, 'rb').read()
has_bom = raw[:3] == b'\xef\xbb\xbf'
t = raw[3:].decode('utf-8') if has_bom else raw.decode('utf-8')
BS = chr(92)

# 1) Add file-based object reader helpers after ReadCannedStream block
anchor = '''	}

	bool SolutionArchiveSerializeSLMFunction(Element& Domain, Element& Range)'''
assert anchor in t, 'serialize anchor'

helpers = '''		// 读对象文件（意向性对象序列化格式）。
		bool ReadObjectFile(const std::string& Path, Element& Object)
		{
			Element Address;
			Element NU;
			NewUIntElementFunction(EmptyElement, NU);
			GetUIntElement(NU) = (unsigned int)Path.size() + 1;
			ResizeElementFunction(NU, Address);
			memcpy_s(Address.KeySpace, Address.Size, Path.c_str(), Address.Size);
			ReleaseElementFunction(EmptyElement, NU);

			Element Fstream;
			NewFstreamFunction(EmptyElement, Fstream);
			if (!OpenFstreamFunction(Address, Fstream)) {
				ReleaseElementFunction(EmptyElement, Address);
				ReleaseFstreamFunction(EmptyElement, Fstream);
				return false;
			}
			ReleaseElementFunction(EmptyElement, Address);
			bool Ok = true;
			try {
				FstreamReadIntentionalityObjectFunction(Fstream, Object);
			}
			catch (...) {
				Ok = false;
			}
			CloseFstreamFunction(EmptyElement, Fstream);
			ReleaseFstreamFunction(EmptyElement, Fstream);
			return Ok;
		}
	}

	bool SolutionArchiveSerializeSLMFunction(Element& Domain, Element& Range)'''

t = t.replace(anchor, helpers, 1)

# 2) Add file-based archive reader after SolutionArchiveRead (before LoadSLM map)
anchor2 = '''	Map SolutionArchiveLoadSLM(&ElementOrderSet, &SolutionLanguageExplainManager,
		SolutionArchiveLoadSLMFunction);'''
assert anchor2 in t, 'load map anchor'

file_reader = '''	// 从库文件夹直读档案对象组 → SLM（不经 EES 语境物化；与内核
	// CoreKRSResolveKRSFile 的"按 SI 打开对象文件"同构）。
	bool SolutionArchiveReadFromFolder(const std::string& Folder, unsigned int ISIOffsetValue,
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
		unsigned int MapSI = 0;
		unsigned int PrmSI[4] = { 0, 0, 0, 0 };
		Ok = SlotSI(Info, ISIOffsetValue + SA_SBRQAFM, MapSI);
		Ok = Ok && SlotSI(Info, ISIOffsetValue + SA_SRPI, PrmSI[0]);
		Ok = Ok && SlotSI(Info, ISIOffsetValue + SA_SLIPI, PrmSI[1]);
		Ok = Ok && SlotSI(Info, ISIOffsetValue + SA_SLOPI, PrmSI[2]);
		Ok = Ok && SlotSI(Info, ISIOffsetValue + SA_SRCI, PrmSI[3]);
		ZeroElementFunction(EmptyElement, Info);
		ReleaseElementFunction(EmptyElement, Info);
		if (!Ok) return false;

		Element MapObj;
		if (!ReadObj(MapSI, MapObj)) {
			ReleaseElementFunction(EmptyElement, MapObj);
			return false;
		}
		unsigned int MISI[4] = { 0, 0, 0, 0 };
		Ok = SlotSI(MapObj, ISIOffsetValue + SA_QAFMSMI, MISI[0]);
		Ok = Ok && SlotSI(MapObj, ISIOffsetValue + SA_QAFMSNSI, MISI[1]);
		Ok = Ok && SlotSI(MapObj, ISIOffsetValue + SA_QAFMSILI, MISI[2]);
		Ok = Ok && SlotSI(MapObj, ISIOffsetValue + SA_QAFMSDI, MISI[3]);
		ZeroElementFunction(EmptyElement, MapObj);
		ReleaseElementFunction(EmptyElement, MapObj);
		if (!Ok) return false;

		Element Streams;
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = StreamCount;
		UIntNewElementOrderFunction(U, Streams);
		ReleaseElementFunction(EmptyElement, U);

		for (int i = 0; i < 4 && Ok; i++) {
			Element Obj;
			if (!ReadObj(MISI[i], Obj)) {
				ReleaseElementFunction(EmptyElement, Obj);
				Ok = false;
				break;
			}
			Ok = ReadCannedStream(Obj, GetEleOrder(Streams, i),
				ISIOffsetValue + IntentionalitySuperIndex::CannedData);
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
			Ok = ReadCannedStream(Obj, GetEleOrder(Streams, 4 + i),
				ISIOffsetValue + IntentionalitySuperIndex::CannedData);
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

	Map SolutionArchiveLoadSLM(&ElementOrderSet, &SolutionLanguageExplainManager,
		SolutionArchiveLoadSLMFunction);'''

t = t.replace(anchor2, file_reader, 1)

open(p, 'wb').write((b'\xef\xbb\xbf' if has_bom else b'') + t.encode('utf-8'))
print('folder reader added')
