# -*- coding: utf-8 -*-
p = 'Workshop_Base/h.cpp/Workshop.cpp'
d = open(p, 'rb').read().decode('utf-8')

# 1) 计算段基址（活动页对象的 SI 段）——插在 ActivePage 取视图之后
old1 = '''				Element ActivePage;
				ActivePage |= GetEleOrder(GetEleOrder(GetEleOrder(ISM, ISIManager_PageOrder), GetUIntElement(PageIndex)), ISIMPage_Page);
'''
new1 = '''				Element ActivePage;
				ActivePage |= GetEleOrder(GetEleOrder(GetEleOrder(ISM, ISIManager_PageOrder), GetUIntElement(PageIndex)), ISIMPage_Page);

				unsigned int WsBaseSeg = 0;
				{
					Element SegUInt;
					NewUIntElementFunction(EmptyElement, SegUInt);
					SuperIndexToUIntFunction(GetEleOrder(GetEleOrder(GetEleOrder(ISM, ISIManager_PageOrder),
						GetUIntElement(PageIndex)), ISIMPage_SuperIndex), SegUInt);
					WsBaseSeg = GetUIntElement(SegUInt) & 0xFFFF0000u;
					ReleaseElementFunction(EmptyElement, SegUInt);
				}
'''
assert old1 in d, 'anchor1'
d = d.replace(old1, new1, 1)

# 2) 偶数槽 Precursor 分支：跨界回退到区间末端 Success
old2 = '''						if (GetUIntElement(PageInsideIndex) % 2 == 0) {
							SuperIndexPrecursorFunction(GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)), NewSuperIndex);

							CopyElementFunction(NewSuperIndex, Range);

							ReleaseElementFunction(EmptyElement, GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)));
							GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)) &= NewSuperIndex;
						}
						else {
							SuperIndexSuccessFunction(GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)), NewSuperIndex);

							CopyElementFunction(NewSuperIndex, Range);

							ReleaseElementFunction(EmptyElement, GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)));
							GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)) &= NewSuperIndex;
						}'''
new2 = '''						if (GetUIntElement(PageInsideIndex) % 2 == 0) {
							SuperIndexPrecursorFunction(GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)), NewSuperIndex);

							// 起始边恰在段基址时前驱跨界出段——回退同区间末端后继分配。
							Element SegUInt;
							NewUIntElementFunction(EmptyElement, SegUInt);
							SuperIndexToUIntFunction(NewSuperIndex, SegUInt);
							bool CrossSeg = (GetUIntElement(SegUInt) & 0xFFFF0000u) != WsBaseSeg;
							ReleaseElementFunction(EmptyElement, SegUInt);

							if (CrossSeg) {
								ReleaseElementFunction(EmptyElement, NewSuperIndex);
								SuperIndexSuccessFunction(GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex) + 1), NewSuperIndex);

								CopyElementFunction(NewSuperIndex, Range);

								ReleaseElementFunction(EmptyElement, GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex) + 1));
								GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex) + 1) &= NewSuperIndex;
							}
							else {
								CopyElementFunction(NewSuperIndex, Range);

								ReleaseElementFunction(EmptyElement, GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)));
								GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)) &= NewSuperIndex;
							}
						}
						else {
							SuperIndexSuccessFunction(GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)), NewSuperIndex);

							// 末端边恰在段顶时后继跨界出段——回退同区间起始前驱分配。
							Element SegUInt;
							NewUIntElementFunction(EmptyElement, SegUInt);
							SuperIndexToUIntFunction(NewSuperIndex, SegUInt);
							bool CrossSeg = (GetUIntElement(SegUInt) & 0xFFFF0000u) != WsBaseSeg;
							ReleaseElementFunction(EmptyElement, SegUInt);

							if (CrossSeg) {
								ReleaseElementFunction(EmptyElement, NewSuperIndex);
								SuperIndexPrecursorFunction(GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex) - 1), NewSuperIndex);

								CopyElementFunction(NewSuperIndex, Range);

								ReleaseElementFunction(EmptyElement, GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex) - 1));
								GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex) - 1) &= NewSuperIndex;
							}
							else {
								CopyElementFunction(NewSuperIndex, Range);

								ReleaseElementFunction(EmptyElement, GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)));
								GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)) &= NewSuperIndex;
							}
						}'''
assert old2 in d, 'anchor2'
d = d.replace(old2, new2, 1)

# 3) MergeOrder 分支 Range 计算同样防跨界（只校验输出，页级合并已发生）
old3 = '''					if (GetUIntElement(PageInsideIndex) % 2 == 0) {
						SuperIndexPrecursorFunction(GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)), Range);
					}
					else {
						SuperIndexSuccessFunction(GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)), Range);
					}'''
new3 = '''					if (GetUIntElement(PageInsideIndex) % 2 == 0) {
						SuperIndexPrecursorFunction(GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)), Range);
					}
					else {
						SuperIndexSuccessFunction(GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)), Range);
					}

					// 合并分支同样防跨界：输出 SI 出段时回退为同区间对侧端点。
					{
						Element SegUInt, AltSI;
						NewUIntElementFunction(EmptyElement, SegUInt);
						SuperIndexToUIntFunction(Range, SegUInt);
						if ((GetUIntElement(SegUInt) & 0xFFFF0000u) != WsBaseSeg) {
							if (GetUIntElement(PageInsideIndex) % 2 == 0) {
								ReleaseElementFunction(EmptyElement, Range);
								SuperIndexSuccessFunction(GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex) + 1), Range);
							}
							else {
								ReleaseElementFunction(EmptyElement, Range);
								SuperIndexPrecursorFunction(GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex) - 1), Range);
							}
						}
						ReleaseElementFunction(EmptyElement, SegUInt);
					}'''
assert old3 in d, 'anchor3'
d = d.replace(old3, new3, 1)

open(p, 'wb').write(d.encode('utf-8'))
print('ok 3')
