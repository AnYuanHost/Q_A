# -*- coding: utf-8 -*-
"""直接解析 .lan 并求值，验证脚本语义（而非手写等价逻辑）。

支持本方案用到的映射子集：
  UIntDiv/UIntMod/UIntSub/UIntAdd/UIntMul  数值运算
  UIntLess/UIntGreater                      比较 -> bool
  BoolAnd/BoolOr/BoolNot                    布尔
  ElementEqual                              相等 -> bool
  CopyElement                               恒等赋值
参数来源：.pi 里的常量（String 名前缀）与本文件注入的 MoodCode/FigureCode。
"""
import sys, os, re
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import logic_ref

LAN = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
                   'KRS', 'Data', 'KRS_Solution', 'SyllogismRuleCheck.lan')

CODE2 = 2
CODE4 = 4
CODE16 = 16
ONE = 1
TWO = 2


def parse(lan_path):
    """解析 .lan：返回 [(map, [dom...], range, state)]，只取第二块（后置图）。"""
    txt = open(lan_path, encoding='utf-8').read()
    blocks = re.findall(r'\{([^{}]*)\}', txt)
    assert len(blocks) >= 2, 'need 2 blocks, got %d' % len(blocks)
    body = blocks[1]
    nodes = []
    cur = None
    for raw in body.split('\n'):
        s = raw.strip()
        if not s:
            continue
        STATES = ('Tractable', 'Untractable', 'TraUntractable', 'Pending', 'Wait')
        if s in STATES:
            assert cur is not None and cur['map'], 'state without node: %r' % s
            cur['state'] = s
            nodes.append(cur)
            cur = None
            continue
        if s.startswith('(') and s.endswith(')'):
            assert cur is not None and cur['map'], 'domain without map: %r' % s
            cur['dom'] = s[1:-1].split()
            continue
        if re.fullmatch(r'[A-Za-z_][A-Za-z0-9_:]*', s):
            if cur is None:
                cur = {'map': s, 'dom': [], 'rng': None, 'state': None}
                continue
            if cur['dom'] and cur['rng'] is None:
                cur['rng'] = s
                continue
            raise ValueError('unexpected bare line %r after %r' % (s, cur))
        raise ValueError('unparsed line: %r' % s)
    return nodes


def build_env(extra):
    env = {
        'Code2': CODE2, 'Code4': CODE4, 'Code16': CODE16,
        'One': ONE, 'Two': TWO,
    }
    env.update(extra)
    return env


def run(nodes, mood_code, figure_code):
    env = build_env({'MoodCode': mood_code, 'FigureCode': figure_code})
    neg_ops = []

    def get(name):
        if name not in env:
            raise KeyError('undefined symbol: %s' % name)
        return env[name]

    def num(name):
        v = get(name)
        if isinstance(v, bool):
            return 1 if v else 0
        return v

    for nd in nodes:
        m = nd['map']
        d = nd['dom']
        r = nd['rng']
        if m == 'UIntAdd':
            env[r] = num(d[0]) + num(d[1])
        elif m == 'UIntSub':
            a, b = num(d[0]), num(d[1])
            if a < b:
                neg_ops.append((r, a, b))
                env[r] = 0
            else:
                env[r] = a - b
        elif m == 'UIntMul':
            env[r] = num(d[0]) * num(d[1])
        elif m == 'UIntDiv':
            assert num(d[1]) != 0, (r, 'div0')
            env[r] = num(d[0]) // num(d[1])
        elif m == 'UIntMod':
            assert num(d[1]) != 0, (r, 'mod0')
            env[r] = num(d[0]) % num(d[1])
        elif m == 'UIntLess':
            env[r] = num(d[0]) < num(d[1])
        elif m == 'UIntGreater':
            env[r] = num(d[0]) > num(d[1])
        elif m == 'ElementEqual':
            env[r] = bool(num(d[0])) == bool(num(d[1]))
        elif m == 'BoolAnd':
            env[r] = bool(num(d[0])) and bool(num(d[1]))
        elif m == 'BoolOr':
            env[r] = bool(num(d[0])) or bool(num(d[1]))
        elif m == 'BoolNot':
            env[r] = not bool(num(d[0]))
        elif m == 'CopyElement':
            env[r] = num(d[0])
        else:
            raise NotImplementedError('map not modelled: %s' % m)
    return env, neg_ops


def main():
    nodes = parse(LAN)
    print('解析节点数：', len(nodes))
    maps = sorted(set(n['map'] for n in nodes))
    print('使用映射：', maps)
    neg_all = []
    mism = []
    valid = set()
    for fig in (1, 2, 3, 4):
        for m1 in 'AEIO':
            for m2 in 'AEIO':
                for m3 in 'AEIO':
                    mc = logic_ref.code(m1) * 16 + logic_ref.code(m2) * 4 + logic_ref.code(m3)
                    env, neg = run(nodes, mc, fig)
                    if neg:
                        neg_all.append(((m1, m2, m3, fig), neg))
                    rv, mask = logic_ref.check((m1, m2, m3), fig)
                    if bool(env['RuleValid']) != bool(rv):
                        mism.append(((m1, m2, m3, fig), env['RuleValid'], rv, mask))
                    if env['RuleValid']:
                        valid.add((m1, m2, m3, fig))
    print('负中间值：', len(neg_all))
    for x in neg_all[:5]:
        print('   ', x)
    print('与参考不一致：', len(mism))
    for x in mism[:6]:
        print('   ', x)
    known = set(logic_ref.ARISTOTLE) | set(logic_ref.WEAK) | set(logic_ref.FOURTH)
    known.add(('A', 'E', 'O', 4))
    print('有效式数：', len(valid), '一致：', valid == known)
    print('  extra  :', sorted(valid - known))
    print('  missing:', sorted(known - valid))
    return 0 if (not neg_all and not mism and valid == known) else 1


if __name__ == '__main__':
    sys.exit(main())