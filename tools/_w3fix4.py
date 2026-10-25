# -*- coding: utf-8 -*-
p = 'Service_Base/h.cpp/Service.cpp'
d = open(p, 'rb').read().decode('utf-8')

# 1) QS 判定：SuperIndexSetTest 恒真，改 Size==3 真判定
old1 = '''				Element& QS = GetEleOrder(Pr, 0);
				if (!SuperIndexSetTest(QS, SuperIndexSet)) {
					continue;
				}'''
new1 = '''				Element& QS = GetEleOrder(Pr, 0);
				if (QS.KeySpace == nullptr || QS.Size != 3) {	// SuperIndex 恒 3 字节（SetTest 恒真不可用）
					continue;
				}'''
assert old1 in d, 'a1'
d = d.replace(old1, new1, 1)

# 2) Mat 分支：TU 必须预分配（SuperIndexToUInt 入口即写 Range），Size==3 且转换成功才走 si 分支
old2 = '''				if (SuperIndexSetTest(Mat, SuperIndexSet)) {
					Element TU;
					SuperIndexToUIntFunction(Mat, TU);'''
new2 = '''				Element TU;
				NewUIntElementFunction(EmptyElement, TU);
				bool MatIsSI = Mat.KeySpace != nullptr && Mat.Size == 3 &&
					SuperIndexToUIntFunction(Mat, TU);
				if (MatIsSI) {'''
assert old2 in d, 'a2'
d = d.replace(old2, new2, 1)

# 3) else 分支里 TU 未被 Release——块尾统一释放
old3 = '''				Element QP, MP, It;
				fprintf(stderr, "[KBO] pre uintpkg\\n"); fflush(stderr);
				SvcUIntPkg(Q, QP);'''
new3 = '''				Element QP, MP, It;
				SvcUIntPkg(Q, QP);'''
# （顺带移除旧探针——统一在下一步清理）
if old3 in d:
    d = d.replace(old3, new3, 1)

open(p, 'wb').write(d.encode('utf-8'))
print('ok')
