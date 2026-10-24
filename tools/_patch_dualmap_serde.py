# -*- coding: utf-8 -*-
import io

p = 'D:/AGI/Q_A/AI0001/Q_A/Solution/h.cpp/SolutionArchive.cpp'
raw = open(p, 'rb').read()
has_bom = raw[:3] == b'\xef\xbb\xbf'
t = raw[3:].decode('utf-8') if has_bom else raw.decode('utf-8')
BS = chr(92)

# ---------- 1) Serialize: 12 streams (front map 4 + second map 4 + params 4)
s_start = t.find('\tbool SolutionArchiveSerializeSLMFunction(Element& Domain, Element& Range)')
s_end = t.find('\tMap SolutionArchiveSerializeSLM(')
assert s_start > 0 and s_end > s_start, 'serialize block'

new_ser = '''	bool SolutionArchiveSerializeSLMFunction(Element& Domain, Element& Range)
	{
		Element& SLM = Domain;
		Element& Streams = Range;

		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = StreamCount;
		UIntNewElementOrderFunction(U, Streams);
		ReleaseElementFunction(EmptyElement, U);

		Element& First = GetEleOrder(SLM, SL_FirstMap);
		Element& Secound = GetEleOrder(SLM, SL_SecoundMap);

		// 前图（SBRQAFM）
		SolutionLanguageNodeOrderMapInformationToDataFunction(First, GetEleOrder(Streams, Stream_MapInformation));
		SolutionLanguageNodeOrderStateToDataFunction(First, GetEleOrder(Streams, Stream_State));
		SolutionLanguageNodeOrderInsideLinkToDataFunction(First, GetEleOrder(Streams, Stream_InsideLink));
		SolutionLanguageNodeOrderDomainParameterToDataFunction(First, GetEleOrder(Streams, Stream_DomainParameter));

		// 后图（SARQAFM）——SolutionFactory 实际执行该图
		SolutionLanguageNodeOrderMapInformationToDataFunction(Secound, GetEleOrder(Streams, Stream_S_MapInformation));
		SolutionLanguageNodeOrderStateToDataFunction(Secound, GetEleOrder(Streams, Stream_S_State));
		SolutionLanguageNodeOrderInsideLinkToDataFunction(Secound, GetEleOrder(Streams, Stream_S_InsideLink));
		SolutionLanguageNodeOrderDomainParameterToDataFunction(Secound, GetEleOrder(Streams, Stream_S_DomainParameter));

		SolutionLanguageParameterDictionariesToDataFunction(
			GetEleOrder(SLM, SL_MapParameter), GetEleOrder(Streams, Stream_Parameter));
		LoginOutInformationDictionariesToDataFunction(
			GetEleOrder(SLM, SL_LoginInformation), GetEleOrder(Streams, Stream_Login));
		LoginOutInformationDictionariesToDataFunction(
			GetEleOrder(SLM, SL_LogoutInformation), GetEleOrder(Streams, Stream_Logout));
		SolutionLanguageContextDictionariesToDataFunction(
			GetEleOrder(SLM, SL_MPContext), GetEleOrder(Streams, Stream_Context));

		return true;
	}

'''
t = t[:s_start] + new_ser + t[s_end:]

# ---------- 2) Deserialize: 12 streams
d_start = t.find('\tbool SolutionArchiveDeserializeSLMFunction(Element& Domain, Element& Range)')
d_end = t.find('\tMap SolutionArchiveDeserializeSLM(')
assert d_start > 0 and d_end > d_start, 'deserialize block'

new_de = '''	bool SolutionArchiveDeserializeSLMFunction(Element& Domain, Element& Range)
	{
		Element& Streams = Domain;
		Element& SLM = Range;

		Element& First = GetEleOrder(SLM, SL_FirstMap);
		Element& Secound = GetEleOrder(SLM, SL_SecoundMap);

		DataConstructSolutionLanguageNodeOrderMapInformationFunction(
			GetEleOrder(Streams, Stream_MapInformation), First);
		DataConstructSolutionLanguageNodeOrderStateFunction(
			GetEleOrder(Streams, Stream_State), First);
		DataConstructSolutionLanguageNodeOrderInsideLinkFunction(
			GetEleOrder(Streams, Stream_InsideLink), First);
		DataConstructSolutionLanguageNodeOrderDomainParameterFunction(
			GetEleOrder(Streams, Stream_DomainParameter), First);

		DataConstructSolutionLanguageNodeOrderMapInformationFunction(
			GetEleOrder(Streams, Stream_S_MapInformation), Secound);
		DataConstructSolutionLanguageNodeOrderStateFunction(
			GetEleOrder(Streams, Stream_S_State), Secound);
		DataConstructSolutionLanguageNodeOrderInsideLinkFunction(
			GetEleOrder(Streams, Stream_S_InsideLink), Secound);
		DataConstructSolutionLanguageNodeOrderDomainParameterFunction(
			GetEleOrder(Streams, Stream_S_DomainParameter), Secound);

		DataConstructSolutionLanguageParameterDictionariesFunction(
			GetEleOrder(Streams, Stream_Parameter), GetEleOrder(SLM, SL_MapParameter));
		DataConstructLoginOutInformationDictionariesFunction(
			GetEleOrder(Streams, Stream_Login), GetEleOrder(SLM, SL_LoginInformation));
		DataConstructLoginOutInformationDictionariesFunction(
			GetEleOrder(Streams, Stream_Logout), GetEleOrder(SLM, SL_LogoutInformation));
		DataConstructSolutionLanguageContextDictionariesFunction(
			GetEleOrder(Streams, Stream_Context), GetEleOrder(SLM, SL_MPContext));

		return true;
	}

'''
t = t[:d_start] + new_de + t[d_end:]

io.open(p, 'w', encoding='utf-8', newline='').write((('\ufeff' if has_bom else '')) + t)
print('serialize/deserialize rewritten for dual maps')
