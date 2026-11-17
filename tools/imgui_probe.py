# -*- coding: utf-8 -*-
import sys, re
sys.path.insert(0, 'tools')
import svc

r = svc.call('imgui.probe', {}, timeout=120, quiet=True)
s = str(r[1])

# str(bytes) 中 NUL 显示为字面反斜杠 + x00（两个字符：\ 与 x）
SUF = chr(92) + 'x00'
pat_name = re.compile(r"\(3, b'([A-Za-z][A-Za-z0-9]*)" + re.escape(SUF) + r"'\)")
names = [n for n in pat_name.findall(s) if n not in ('name', 'found')]
founds = re.findall(r"\(2, (\d)\)", s)

print('names=%d founds=%d' % (len(names), len(founds)))
if len(names) != len(founds):
    print('条目数不一致，打印原始串前 400 字符：')
    print(s[:400])
    sys.exit(1)

ok = [n for n, f in zip(names, founds) if f == '1']
bad = [n for n, f in zip(names, founds) if f != '1']
print('可解析 %d / 缺失 %d' % (len(ok), len(bad)))
print()
if bad:
    print('=== 缺失清单 ===')
    for b in bad:
        print('  ' + b)
    print()
print('=== 可解析清单 ===')
for k in ok:
    print('  ' + k)