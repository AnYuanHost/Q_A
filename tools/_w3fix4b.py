# -*- coding: utf-8 -*-
p = 'Service_Base/h.cpp/Service.cpp'
d = open(p, 'rb').read().decode('utf-8')

# QS 判定（a1 已应用过则跳过）
old1 = '''				Element& QS = GetEleOrder(Pr, 0);
				if (!SuperIndexSetTest(QS, SuperIndexSet)) {
					continue;
				}'''
new1 = '''				Element& QS = GetEleOrder(Pr, 0);
				if (QS.KeySpace == nullptr || QS.Size != 3) {	// SuperIndex 恒 3 字节（SetTest 恒真不可用）
					continue;
				}'''
if old1 in d:
    d = d.replace(old1, new1, 1)

# Mat 分支改造（含 probe 探针行）
old2 = '''				if (SuperIndexSetTest(Mat, SuperIndexSet)) {
					Element TU;
				fprintf(stderr, "[KBO] pre m2u msz=%u mk=%d\\n", Mat.Size, Mat.KeySpace != nullptr); fflush(stderr);
					SuperIndexToUIntFunction(Mat, TU);
				fprintf(stderr, "[KBO] m2u ok\\n"); fflush(stderr);'''
new2 = '''				Element TU;
				NewUIntElementFunction(EmptyElement, TU);
				bool MatIsSI = Mat.KeySpace != nullptr && Mat.Size == 3 &&
					SuperIndexToUIntFunction(Mat, TU);
				if (MatIsSI) {'''
assert old2 in d, 'a2'
d = d.replace(old2, new2, 1)

# else 分支后统一释放 TU
old3 = '''					ReleaseElementFunction(EmptyElement, TP);
					ReleaseElementFunction(EmptyElement, VP);
				}
			fprintf(stderr, "[KBO] pre itpack\\n"); fflush(stderr);'''
new3 = '''					ReleaseElementFunction(EmptyElement, TP);
					ReleaseElementFunction(EmptyElement, VP);
				}
				ReleaseElementFunction(EmptyElement, TU);
			fprintf(stderr, "[KBO] pre itpack\\n"); fflush(stderr);'''
assert old3 in d, 'a3'
d = d.replace(old3, new3, 1)

open(p, 'wb').write(d.encode('utf-8'))
print('ok')
