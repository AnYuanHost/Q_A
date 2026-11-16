#include"ImGuiTheme.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"ESM_Manage/h.cpp/EES_Base.h"
#include"Math/h.cpp/All_Math.h"
#include"I_O/h.cpp/All_I_O.h"

#include<cstring>
#include<cstdio>
#include<string>

namespace Q_A {

	using namespace ImGuiThemeIntentionalitySuperIndex;

	// ======================================================================
	// ThemeEncoder
	// ======================================================================
	ThemeEncoder::ThemeEncoder()
		: ColorBuf_(nullptr), ColorCap_(0), ColorOff_(0), ColorCnt_(0),
		  VarBuf_(nullptr), VarCap_(0), VarOff_(0), VarCnt_(0)
	{
		GrowColors(64);
		GrowVars(64);
		// 前导 u32 项数占位
		unsigned int Zero = 0;
		memcpy_s(ColorBuf_, ColorCap_, &Zero, sizeof(Zero));
		memcpy_s(VarBuf_, VarCap_, &Zero, sizeof(Zero));
		ColorOff_ = sizeof(unsigned int);
		VarOff_ = sizeof(unsigned int);
	}

	ThemeEncoder::~ThemeEncoder()
	{
		if (ColorBuf_ != nullptr) { delete[] ColorBuf_; ColorBuf_ = nullptr; }
		if (VarBuf_ != nullptr) { delete[] VarBuf_; VarBuf_ = nullptr; }
	}

	void ThemeEncoder::GrowColors(unsigned int Need)
	{
		unsigned int NewCap = (ColorCap_ == 0) ? 64 : ColorCap_;
		while (NewCap < Need) NewCap *= 2;
		if (NewCap == ColorCap_) return;
		unsigned char* N = new unsigned char[NewCap];
		if (ColorBuf_ != nullptr) {
			memcpy_s(N, NewCap, ColorBuf_, ColorOff_);
			delete[] ColorBuf_;
		}
		ColorBuf_ = N;
		ColorCap_ = NewCap;
	}

	void ThemeEncoder::GrowVars(unsigned int Need)
	{
		unsigned int NewCap = (VarCap_ == 0) ? 64 : VarCap_;
		while (NewCap < Need) NewCap *= 2;
		if (NewCap == VarCap_) return;
		unsigned char* N = new unsigned char[NewCap];
		if (VarBuf_ != nullptr) {
			memcpy_s(N, NewCap, VarBuf_, VarOff_);
			delete[] VarBuf_;
		}
		VarBuf_ = N;
		VarCap_ = NewCap;
	}

	void ThemeEncoder::AddColor(unsigned int SlotCode, unsigned int Argb)
	{
		GrowColors(ColorOff_ + 8);
		memcpy_s(ColorBuf_ + ColorOff_, 8, &SlotCode, 4);
		memcpy_s(ColorBuf_ + ColorOff_ + 4, 4, &Argb, 4);
		ColorOff_ += 8;
		ColorCnt_++;
	}

	void ThemeEncoder::AddStyleVar(unsigned int VarCode, double Value)
	{
		// 一项 = u32 变量码 + f64 值（12 字节）
		GrowVars(VarOff_ + 12);
		memcpy_s(VarBuf_ + VarOff_, 12, &VarCode, 4);
		memcpy_s(VarBuf_ + VarOff_ + 4, 8, &Value, 8);
		VarOff_ += 12;
		VarCnt_++;
	}

	void ThemeEncoder::Flush()
	{
		// 把项数写回前导位置（每次取值前调用，保证末项计数正确）
		if (ColorBuf_ != nullptr) {
			memcpy_s(ColorBuf_, sizeof(unsigned int), &ColorCnt_, sizeof(unsigned int));
		}
		if (VarBuf_ != nullptr) {
			memcpy_s(VarBuf_, sizeof(unsigned int), &VarCnt_, sizeof(unsigned int));
		}
	}

	// ======================================================================
	// ThemeDecoder
	// ======================================================================
	bool ThemeDecoder::ParseColors(const unsigned char* Data, unsigned int Size)
	{
		ColorBase_ = Data; ColorSize_ = Size; ColorCnt_ = 0;
		if (Data == nullptr || Size < sizeof(unsigned int)) return false;
		unsigned int N = 0;
		memcpy_s(&N, sizeof(N), Data, sizeof(N));
		if (N > 4096) return false;					// 明显非法
		if (sizeof(unsigned int) + (unsigned long long)N * 8 > Size) return false;
		ColorCnt_ = N;
		return true;
	}

	bool ThemeDecoder::ParseVars(const unsigned char* Data, unsigned int Size)
	{
		VarBase_ = Data; VarSize_ = Size; VarCnt_ = 0;
		if (Data == nullptr || Size < sizeof(unsigned int)) return false;
		unsigned int N = 0;
		memcpy_s(&N, sizeof(N), Data, sizeof(N));
		if (N > 4096) return false;
		if (sizeof(unsigned int) + (unsigned long long)N * 12 > Size) return false;
		VarCnt_ = N;
		return true;
	}

	bool ThemeDecoder::ColorAt(unsigned int Index, unsigned int& SlotCode,
		unsigned int& Argb) const
	{
		if (ColorBase_ == nullptr || Index >= ColorCnt_) return false;
		unsigned int Off = sizeof(unsigned int) + Index * 8;
		if (Off + 8 > ColorSize_) return false;
		memcpy_s(&SlotCode, 4, ColorBase_ + Off, 4);
		memcpy_s(&Argb, 4, ColorBase_ + Off + 4, 4);
		return true;
	}

	bool ThemeDecoder::VarAt(unsigned int Index, unsigned int& VarCode, double& Value) const
	{
		if (VarBase_ == nullptr || Index >= VarCnt_) return false;
		unsigned int Off = sizeof(unsigned int) + Index * 12;
		if (Off + 12 > VarSize_) return false;
		memcpy_s(&VarCode, 4, VarBase_ + Off, 4);
		memcpy_s(&Value, 8, VarBase_ + Off + 4, 8);
		return true;
	}

	// ======================================================================
	// 内置预设
	// ======================================================================
	// 配色槽码沿用 imgui 的 ImGuiCol_ 序号（0..55），此处取最常用的 10 个：
	//   0 Text / 1 TextDisabled / 2 WindowBg / 3 ChildBg / 4 PopupBg /
	//   5 Border / 6 BorderShadow / 7 FrameBg / 8 FrameBgHovered / 9 TitleBg
	// 样式变量码沿用 ImGuiStyleVar_ 序号，此处取 0=Alpha 1=FramePadding.x
	//   2=FramePadding.y 3=WindowRounding 4=FrameRounding
	void ThemeFillPreset(unsigned int Preset, ThemeEncoder& Enc)
	{
		if (Preset == 1) {
			// Light
			Enc.AddColor(0, 0xFF1A1A1Au);	// Text
			Enc.AddColor(1, 0xFF808080u);	// TextDisabled
			Enc.AddColor(2, 0xFFF5F5F5u);	// WindowBg
			Enc.AddColor(3, 0xFFFFFFFFu);	// ChildBg
			Enc.AddColor(4, 0xFFFAFAFAu);	// PopupBg
			Enc.AddColor(5, 0xFFCCCCCCu);	// Border
			Enc.AddColor(6, 0x00000000u);	// BorderShadow
			Enc.AddColor(7, 0xFFEDEDEDu);	// FrameBg
			Enc.AddColor(8, 0xFFDCDCDCu);	// FrameBgHovered
			Enc.AddColor(9, 0xFFE0E0E0u);	// TitleBg
			Enc.AddStyleVar(0, 1.0);		// Alpha
			Enc.AddStyleVar(1, 4.0);		// FramePadding.x
			Enc.AddStyleVar(2, 3.0);		// FramePadding.y
			Enc.AddStyleVar(3, 4.0);		// WindowRounding
			Enc.AddStyleVar(4, 3.0);		// FrameRounding
		}
		else if (Preset == 2) {
			// HighContrast：黑底 + 亮黄文字，色弱友好且对比度最高
			Enc.AddColor(0, 0xFF00FFFFu);	// Text（亮黄/青）
			Enc.AddColor(1, 0xFF808000u);	// TextDisabled
			Enc.AddColor(2, 0xFF000000u);	// WindowBg
			Enc.AddColor(3, 0xFF000000u);	// ChildBg
			Enc.AddColor(4, 0xFF101010u);	// PopupBg
			Enc.AddColor(5, 0xFFFFFFFFu);	// Border（纯白，最醒目）
			Enc.AddColor(6, 0x00000000u);	// BorderShadow
			Enc.AddColor(7, 0xFF202020u);	// FrameBg
			Enc.AddColor(8, 0xFF404040u);	// FrameBgHovered
			Enc.AddColor(9, 0xFF181818u);	// TitleBg
			Enc.AddStyleVar(0, 1.0);
			Enc.AddStyleVar(1, 6.0);
			Enc.AddStyleVar(2, 5.0);
			Enc.AddStyleVar(3, 0.0);		// 无圆角，边界更锐利
			Enc.AddStyleVar(4, 0.0);
		}
		else {
			// Dark（默认）：与前端 #10141a 背景同调
			Enc.AddColor(0, 0xFFE6E6E6u);	// Text
			Enc.AddColor(1, 0xFF808080u);	// TextDisabled
			Enc.AddColor(2, 0xFF10141Au);	// WindowBg  <- 与前端一致
			Enc.AddColor(3, 0xFF0B0E11u);	// ChildBg
			Enc.AddColor(4, 0xFF1A1F26u);	// PopupBg
			Enc.AddColor(5, 0xFF3A4552u);	// Border
			Enc.AddColor(6, 0x00000000u);	// BorderShadow
			Enc.AddColor(7, 0xFF1C222Bu);	// FrameBg
			Enc.AddColor(8, 0xFF262E39u);	// FrameBgHovered
			Enc.AddColor(9, 0xFF151A21u);	// TitleBg
			Enc.AddStyleVar(0, 1.0);
			Enc.AddStyleVar(1, 5.0);
			Enc.AddStyleVar(2, 4.0);
			Enc.AddStyleVar(3, 6.0);
			Enc.AddStyleVar(4, 4.0);
		}
	}

	// ======================================================================
	// 原语 Map
	// ======================================================================
	namespace ImGuiThemeDetail {

		bool ImGuiThemeVersionFunction(Element& Domain, Element& Range)
		{
			const char* Ver = "imgui-theme/0.4";
			unsigned int Len = (unsigned int)strlen(Ver) + 1;
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = Len;
			ResizeElementFunction(U, Range);
			memcpy_s(Range.KeySpace, Range.Size, Ver, Len);
			ReleaseElementFunction(EmptyElement, U);
			return true;
		}

		// 输出一个 4 字节 UInt 槽（元素序的槽不是 UInt，须 Resize 后 memcpy）。
		static void PutSlotUInt(Element& Order, unsigned int Index, unsigned int Value)
		{
			Element U4;
			NewUIntElementFunction(EmptyElement, U4);
			GetUIntElement(U4) = sizeof(unsigned int);
			ResizeElementFunction(U4, GetEleOrder(Order, Index));
			memcpy_s(GetEleOrder(Order, Index).KeySpace, sizeof(unsigned int),
				&Value, sizeof(unsigned int));
			ReleaseElementFunction(EmptyElement, U4);
		}

		// 输出一个字节流槽。
		static void PutSlotStream(Element& Order, unsigned int Index,
			const unsigned char* Data, unsigned int Size)
		{
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = Size;
			ResizeElementFunction(U, GetEleOrder(Order, Index));
			if (Size != 0) {
				memcpy_s(GetEleOrder(Order, Index).KeySpace, Size, Data, Size);
			}
			ReleaseElementFunction(EmptyElement, U);
		}

		// Domain = {预设号}；Range = {配色数, 变量数, 配色流, 变量流}
		bool ThemeBuildPresetFunction(Element& Domain, Element& Range)
		{
			unsigned int Preset = 0;
			if (GetEleOrderSize(Domain) >= 1) {
				Element& P = GetEleOrder(Domain, 0);
				if (P.KeySpace != nullptr && P.Size == sizeof(unsigned int)) {
					Preset = GetUIntElement(P);
				}
			}

			ThemeEncoder Enc;
			ThemeFillPreset(Preset, Enc);

			Element U4;
			NewUIntElementFunction(EmptyElement, U4);
			GetUIntElement(U4) = 4;
			UIntNewElementOrderFunction(U4, Range);
			ReleaseElementFunction(EmptyElement, U4);

			PutSlotUInt(Range, 0, Enc.ColorCount());
			PutSlotUInt(Range, 1, Enc.VarCount());
			PutSlotStream(Range, 2, Enc.Colors(), Enc.ColorsSize());
			PutSlotStream(Range, 3, Enc.Vars(), Enc.VarsSize());
			return true;
		}

		// Domain = {配色字节流, 槽码}；Range = ARGB（UInt，未找到 0）
		bool ThemeLookupColorFunction(Element& Domain, Element& Range)
		{
			unsigned int Argb = 0;
			if (GetEleOrderSize(Domain) >= 2) {
				Element& B = GetEleOrder(Domain, 0);
				Element& K = GetEleOrder(Domain, 1);
				if (B.KeySpace != nullptr && B.Size >= sizeof(unsigned int) &&
					K.KeySpace != nullptr && K.Size == sizeof(unsigned int)) {
					unsigned int Want = GetUIntElement(K);
					ThemeDecoder Dec;
					if (Dec.ParseColors((const unsigned char*)B.KeySpace, B.Size)) {
						for (unsigned int I = 0; I < Dec.ColorCount(); I++) {
							unsigned int Slot = 0, Val = 0;
							if (Dec.ColorAt(I, Slot, Val) && Slot == Want) {
								Argb = Val;
								break;
							}
						}
					}
				}
			}
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = sizeof(unsigned int);
			ResizeElementFunction(U, Range);
			memcpy_s(Range.KeySpace, sizeof(unsigned int), &Argb, sizeof(unsigned int));
			ReleaseElementFunction(EmptyElement, U);
			return true;
		}
	}
}

extern "C" {
	__declspec(dllexport) Q_A::Map ImGuiThemeVersion(
		&Q_A::NullElementSet, &Q_A::NullElementSet, Q_A::ImGuiThemeDetail::ImGuiThemeVersionFunction);
	__declspec(dllexport) Q_A::Map ThemeBuildPreset(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ImGuiThemeDetail::ThemeBuildPresetFunction);
	__declspec(dllexport) Q_A::Map ThemeLookupColor(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ImGuiThemeDetail::ThemeLookupColorFunction);
}