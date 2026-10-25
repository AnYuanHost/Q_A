# -*- coding: utf-8 -*-
import io

ROOT = r"D:/AGI/Q_A/AI0001/Q_A"
p = ROOT + "/Service_Base/h.cpp/ServiceEngine.cpp"
t = io.open(p, encoding='utf-8-sig', newline='').read().replace('\r\n', '\n')

# 1) 键控 Put 助手（紧跟 PutSvcItem lambda 之后）
anchor = """			ReleaseElementFunction(EmptyElement, SlotSI);
		};

		const char* SvcKeyNames[7] = {"""
assert anchor in t, "anchor1"
t = t.replace(anchor, """			ReleaseElementFunction(EmptyElement, SlotSI);
		};

		// 字符串键版 Put：Login 缺失键 + 把 Value 放进键控槽（值所有权移交）。
		auto PutSvcKeyedItem = [&](const char* KeyStr, Element& Value) {
			Element KeyEl, KeyStream;
			NewStringFunction(EmptyElement, KeyEl);
			GetStringElement(KeyEl) = KeyStr;
			StringToStreamFunction(KeyEl, KeyStream);
			GetEleOrder(EESPara, 1) |= KeyStream;
			GetEleOrder(EESPara, 2) &= Value;
			GetEleOrder(EESPara, 0) |= ItemSI;
			PutElementEnvironmentSearcherFunction(EESPara, EES);
			GetEleOrder(EESPara, 2) |= EES;
			ZeroElementFunction(EmptyElement, GetEleOrder(EESPara, 1));
			ReleaseElementFunction(EmptyElement, KeyEl);
			ReleaseElementFunction(EmptyElement, KeyStream);
		};

		const char* SvcKeyNames[7] = {""", 1)

# 2) 槽注册循环之后装填 SvcRoutes / WriteBusy
anchor2 = """		for (unsigned int midK = 0; midK < sizeof(SvcSlotKeys) / sizeof(const char*); midK++) {
			LoginSvcStringKey(SvcSlotKeys[midK]);
		}
"""
assert anchor2 in t, "anchor2"
fill = anchor2 + """
		// 路由表装填：ServiceRouteLoad 生成 {名,SLM,标志} 序写入 SvcRoutes
		// 槽（含合成 ServiceLoop/ServiceDefault 固定键项）；WriteBusy 置初值
		// false。工坊追加路由条目后重跑 RouteLoad 即热更新。
		{
			Element RD, Routes;
			GetUIntElement(UIntElement) = 1;
			UIntNewElementOrderFunction(UIntElement, RD);
			GetEleOrder(RD, 0) |= EES;
			ZeroElementFunction(EmptyElement, Routes);
			try {
				ServiceRouteLoadFunction(RD, Routes);
			}
			catch (...) {
			}
			if (ElementOrderSetTest(Routes, ElementOrderSet) &&
				GetEleOrderSize(Routes) > 0) {
				PutSvcKeyedItem("SvcRoutes", Routes);
				fprintf(stderr, "service routes loaded: %u entries\\n",
					GetEleOrderSize(Routes));
			}
			else {
				fprintf(stderr, "service routes: load failed\\n");
			}
			fflush(stderr);
			ReleaseElementFunction(EmptyElement, RD);
			Element WBusy;
			NewBoolElementFunction(EmptyElement, WBusy);
			GetBoolElement(WBusy) = false;
			PutSvcKeyedItem("WriteBusy", WBusy);
		}
"""
t = t.replace(anchor2, fill, 1)

io.open(p, 'w', encoding='utf-8-sig', newline='').write(t.replace('\n', '\r\n'))
print("ServiceEngine fill ok")
