# -*- coding: utf-8 -*-
import io

p = 'D:/AGI/Q_A/AI0001/Q_A/Service_Base/h.cpp/Service.cpp'
t = io.open(p, encoding='utf-8').read()

states = ['零态', '已处理', '可执行', '挂起', '不可执行', '等待中', '成功', '待前驱']

def esc(s):
    out = ''
    for b in s.encode('utf-8'):
        out += '\\x%02x' % b
    return '"' + out + '"'

lines = []
for i in range(0, 8, 4):
    chunk = ', '.join(esc(s) for s in states[i:i + 4])
    lines.append('\t\t\t' + chunk + (',' if i + 4 < 8 else ' };'))
new_table = 'static const char* StateText[8] = {\n' + '\n'.join(lines)

old = '''static const char* StateText[8] = {
			"零态", "已处理", "可执行", "挂起",
			"不可执行", "等待中", "成功", "待前驱" };'''
assert old in t, 'StateText anchor'
t = t.replace(old, new_table, 1)
io.open(p, 'w', encoding='utf-8', newline='').write(t)
print(new_table)
