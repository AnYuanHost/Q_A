# -*- coding: utf-8 -*-
"""范式占位的「默认空方案」兜底生成与检查。

为什么必须有：范式图2 的外部占位节点只能被**同签名**的消费者收掉——
同名映射 + 同名参数 + 同名输出。目标库没装载/没注册时，占位既不会被捕获、
也不会自行消失，整条链就永久挂起。所以在范式所属库里给每个外部占位配一个
**同签名空方案**：图2 只把输出清空（CopyElement EmptyElement）+ 收尾，
不制造假结果；真实方案存在时由路由择优（空兜底必须后注册/低优先）。

约定：
  · 空兜底命名 `ParadigmEmpty<Label>`；
  · 图1 = 目标方案图1 的逐字复制（label/参数/输出）；
  · 图2 = `CopyElement(EmptyElement) <输出>` + `BootstrapSemRelease`。

用法：
  python -X utf8 tools/paradigm_fallback_gen.py --check   # 只检查配对
  python -X utf8 tools/paradigm_fallback_gen.py --gen     # 缺的生成出来
"""
import io, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'KRS', 'Data', 'KRS_Solution')
OURS = ('Paradigm',)          # 本组的方案名前缀


def parse_lan(path):
    """→ (first_head, second_nodes)；first_head = (label, params, output)。"""
    txt = io.open(path, encoding='utf-8', errors='replace').read()
    blocks, cur, depth = [], None, 0
    for raw in txt.splitlines():
        s = raw.strip()
        if s == '{':
            depth += 1
            if depth == 1:
                cur = []
            continue
        if s == '}':
            if depth == 1 and cur is not None:
                blocks.append(cur)
            depth -= 1
            continue
        # 参数行 `( A B )` 与状态词都要保留：参数行是签名的一部分
        if depth == 1 and s and s not in ('[', ']', '][', ']['):
            cur.append(s)
    first = blocks[0][0] if blocks else None
    second = blocks[1] if len(blocks) > 1 else []

    def head(block):
        if not block:
            return None
        label = block[0]
        params, output = [], None
        i = 1
        if i < len(block) and block[i].startswith('('):
            params = block[i].strip('()').split()
            i += 1
        if i < len(block):
            output = block[i]
        return label, params, output

    # 图2 的节点三行一组：label / (params) / output，用同样方式切
    nodes, i = [], 0
    while i < len(second):
        label = second[i]
        i += 1
        params = []
        if i < len(second) and second[i].startswith('('):
            params = second[i].strip('()').split()
            i += 1
        out = second[i] if i < len(second) else None
        if out is not None:
            i += 1
        # 跳过状态词（Tractable/Untractable/TraUntractable/Pending/Wait）
        if i < len(second) and second[i] in ('Tractable', 'Untractable',
                                             'TraUntractable', 'Pending', 'Wait'):
            i += 1
        nodes.append((label, params, out))
    return (head(blocks[0]) if blocks else None), nodes


def solution_heads():
    out = {}
    for f in os.listdir(SRC):
        if not f.endswith('.lan'):
            continue
        stem = f[:-4]
        try:
            h, _ = parse_lan(os.path.join(SRC, f))
        except Exception:
            continue
        if h:
            out[stem] = h
    return out


def our_lans():
    return sorted(f for f in os.listdir(SRC)
                  if f.endswith('.lan') and f.startswith(OURS)
                  and not f.startswith('ParadigmEmpty'))


def want_pairs():
    """→ [(占位label, params, output, 目标stem)]"""
    heads = solution_heads()
    need = []
    for f in our_lans():
        _, nodes = parse_lan(os.path.join(SRC, f))
        for label, params, out in nodes:
            if label in heads and not label.startswith('ParadigmEmpty'):
                need.append((label, params, out))
    return need


def emit(label, params, out):
    name = 'ParadigmEmpty' + label
    lan = ('{\n\t%s\n\t( %s )\n\t%s\n\tPending\n}\n{\n'
           '\tCopyElement\n\t( EmptyElement )\n\t%s\n\tTractable\n\n'
           '\tBootstrapSemRelease\n\t( Engine SemK%s )\n\tSemRel%s\n\tTraUntractable\n}\n'
           % (label, ' '.join(params), out, out, name, name))
    lines = ['EmptyElement EmptyElement Null Unlimited Common',
             'Engine SuperIndex 2 Unlimited Common']
    for i, p in enumerate(params):
        lines.append('%s UInt %d Unlimited Common' % (p, i))
    lines.append('%s UInt %d Unlimited Login' % (out, len(params)))
    lines += ['SemK%s String %s Unlimited Common' % (name, name),
              'SemRel%s String SemRel%s Unlimited Login' % (name, name)]
    io.open(os.path.join(SRC, name + '.lan'), 'w', encoding='utf-8', newline='\n').write(lan)
    io.open(os.path.join(SRC, name + '.pi'), 'w', encoding='utf-8', newline='\n').write(
        '\n'.join(lines) + '\n')
    print('  生成 %s  →  %s ( %s ) %s' % (name, label, ' '.join(params), out))


def main():
    need = want_pairs()
    miss = []
    for label, params, out in need:
        name = 'ParadigmEmpty' + label
        if not os.path.exists(os.path.join(SRC, name + '.lan')):
            miss.append((label, params, out))
    print('外部占位 %d 个，缺兜底 %d 个' % (len(need), len(miss)))
    for label, params, out in need:
        mark = 'OK  ' if ('ParadigmEmpty' + label + '.lan') and \
            os.path.exists(os.path.join(SRC, 'ParadigmEmpty' + label + '.lan')) else 'MISS'
        print('  %s %-18s ( %s ) %s' % (mark, label, ' '.join(params), out))
    if '--gen' in sys.argv and miss:
        for label, params, out in miss:
            emit(label, params, out)
    return 0 if not miss or '--gen' in sys.argv else 1


if __name__ == '__main__':
    sys.exit(main())