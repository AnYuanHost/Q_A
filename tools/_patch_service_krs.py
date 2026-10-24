# -*- coding: utf-8 -*-
import io

p = 'D:/AGI/Q_A/AI0001/Q_A/Service_Base/h.cpp/ServiceKRSData.cpp'
raw = open(p, 'rb').read()
has_bom = raw[:3] == b'\xef\xbb\xbf'
t = raw[3:].decode('utf-8') if has_bom else raw.decode('utf-8')

anchor = '''		// ===== 1. 库内六个对象 ====='''
assert anchor in t, 'anchor missing'

block = '''		// ===== 0. 服务方案知识化（Solution Archive）=====
		// 照内核启动解决方案的意向性结构，把 7 个服务脚本方案序列化为知识库
		// 对象组（档案 + 信息 + 图 + 四件套 + 参数字典 = 11 对象/方案），登记进
		// 本库超索引字典区间；档案对象固定占 ISIOffset+40.. 槽位段，
		// 其余对象自 ObjectEnd+1 起顺序分配（写入器跳过档案段）。
		unsigned int LibEndSI = ISIOffset + ObjectEnd;
		{
			const char* PlanNames[7] = {
				"ServiceInspireLoop", "ServicePing", "ServiceEcho", "ServiceDefault",
				"ServiceShutdown", "ServiceInspectQFlow", "ServiceInspectMachine" };
			unsigned int ArchiveBase = ISIOffset + 40;
			unsigned int CursorSI = ISIOffset + ObjectEnd + 1;
			bool PlanOk = true;

			for (unsigned int midP = 0; midP < 7 && PlanOk; midP++) {
				Element SLM;
				bool Compiled = false;
				try {
					Element Address, FstreamElement, StringElement;
					NewFstreamFunction(EmptyElement, FstreamElement);
					NewStringFunction(EmptyElement, StringElement);

					std::string LanPath = std::string("..\\\\..\\\\KRS\\\\Data\\\\KRS_Solution\\\\") +
						PlanNames[midP] + ".lan";
					GetStringElement(StringElement) = LanPath.c_str();
					StringToStreamFunction(StringElement, Address);
					OpenFstreamFunction(Address, FstreamElement);
					NewSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
					FstreamConstructSolutionLanguageExplainManagerMapFunction(FstreamElement, SLM);
					CloseFstreamFunction(EmptyElement, FstreamElement);
					ReleaseElementFunction(EmptyElement, Address);

					std::string PiPath = std::string("..\\\\..\\\\KRS\\\\Data\\\\KRS_Solution\\\\") +
						PlanNames[midP] + ".pi";
					GetStringElement(StringElement) = PiPath.c_str();
					StringToStreamFunction(StringElement, Address);
					OpenFstreamFunction(Address, FstreamElement);
					FstreamConstructSolutionParameterInformationFunction(FstreamElement, SLM);
					CloseFstreamFunction(EmptyElement, FstreamElement);
					ReleaseElementFunction(EmptyElement, Address);

					ReleaseStringFunction(EmptyElement, StringElement);
					ReleaseFstreamFunction(EmptyElement, FstreamElement);
					SolutionLanguageExplainManagerConstructLoginOutDictionariesFunction(EmptyElement, SLM);
					Compiled = true;
				}
				catch (...) {
					Compiled = false;
				}

				if (Compiled) {
					Element Domain, UU, ISIOff, ArcSI, CurSI, NameStream, FolderEl, BoolOut;
					NewUIntElementFunction(EmptyElement, UU);
					GetUIntElement(UU) = 6;
					UIntNewElementOrderFunction(UU, Domain);
					ReleaseElementFunction(EmptyElement, UU);

					NewUIntElementFunction(EmptyElement, ISIOff);
					NewUIntElementFunction(EmptyElement, ArcSI);
					NewUIntElementFunction(EmptyElement, CurSI);
					GetUIntElement(ISIOff) = ISIOffset;
					GetUIntElement(ArcSI) = ArchiveBase + midP;
					GetUIntElement(CurSI) = CursorSI;

					GetEleOrder(Domain, 0) |= ISIOff;
					GetEleOrder(Domain, 1) |= ArcSI;
					GetEleOrder(Domain, 2) |= CurSI;
					GetEleOrder(Domain, 3) |= SLM;

					{
						Element NU;
						NewUIntElementFunction(EmptyElement, NU);
						unsigned int NameLen = (unsigned int)strlen(PlanNames[midP]) + 1;
						GetUIntElement(NU) = NameLen;
						ResizeElementFunction(NU, NameStream);
						memcpy_s(NameStream.KeySpace, NameLen, PlanNames[midP], NameLen);
						ReleaseElementFunction(EmptyElement, NU);
					}
					GetEleOrder(Domain, 4) |= NameStream;

					{
						Element NU;
						NewUIntElementFunction(EmptyElement, NU);
						unsigned int FolderLen = (unsigned int)LibFolder.size() + 1;
						GetUIntElement(NU) = FolderLen;
						ResizeElementFunction(NU, FolderEl);
						memcpy_s(FolderEl.KeySpace, FolderLen, LibFolder.c_str(), FolderLen);
						ReleaseElementFunction(EmptyElement, NU);
					}
					GetEleOrder(Domain, 5) |= FolderEl;

					NewBoolElementFunction(EmptyElement, BoolOut);
					SolutionArchiveWriteObjectsFunction(Domain, BoolOut);
					PlanOk = GetBoolElement(BoolOut);
					CursorSI = GetUIntElement(CurSI);
					if (PlanOk) LibEndSI = CursorSI - 1;

					ReleaseElementFunction(EmptyElement, BoolOut);
					ZeroElementFunction(EmptyElement, GetEleOrder(Domain, 3));
					ZeroElementFunction(EmptyElement, GetEleOrder(Domain, 4));
					ZeroElementFunction(EmptyElement, GetEleOrder(Domain, 5));
					ReleaseElementFunction(EmptyElement, Domain);
					ReleaseElementFunction(EmptyElement, ISIOff);
					ReleaseElementFunction(EmptyElement, ArcSI);
					ReleaseElementFunction(EmptyElement, CurSI);
					ReleaseElementFunction(EmptyElement, NameStream);
					ReleaseElementFunction(EmptyElement, FolderEl);
				}
				ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
			}

			if (!PlanOk) {
				std::cout << "Service solution archive generation failed." << std::endl;
			}
		}

'''

t = t.replace(anchor, block + anchor, 1)

# SIID / page-chain end -> LibEndSI (two occurrences)
old_end = 'MakeSI(ISIOffset + ObjectEnd, EndSI);'
assert t.count(old_end) >= 2, t.count(old_end)
t = t.replace(old_end, 'MakeSI(LibEndSI, EndSI);')

open(p, 'wb').write((b'\xef\xbb\xbf' if has_bom else b'') + t.encode('utf-8'))
print('ServiceKRSData patched, LibEndSI refs:', t.count('LibEndSI'))
