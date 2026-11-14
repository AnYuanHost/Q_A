# -*- coding: utf-8 -*-
"""服务分离审计：按《知识库分离标准与规程》对全部知识库分层并给出结论。

判据要点：
- 平台原生映射（ServicePack/ServiceFormSubmit/ServiceOrderItem/... 见 NATIVE）
  不构成"依赖服务知识库"（规程第 0 节）。
- 真正的服务库依赖：使用服务知识库归档方案名，或方案主体是 op 打包/路由投递。

分层（规程 1.1 / 2.1-S2）：
  L3 执行：后置图含 提交→回执 链（ServiceFormSubmit+Receipt）或 ServiceRoute*/服务 op 打包
  L2 交互：含 Untractable 投递节点（等待外部），但不含 L3 主体
  L1 基础：其余（纯计算/解析/变换）

用法：python -X utf8 tools/sep_audit.py [--json out.json]
"""
import sys, os, io, re, json, contextlib, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import epi

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'KRS', 'Data', 'KRS_Solution')

# 平台原生映射（SvcPMapTable）——不算服务库依赖
NATIVE = set("""ServicePack ServiceEncode ServiceDecode ServiceRequestNext ServiceRespond
ServiceField ServiceOrderItem ServiceOrderItemKeep ServiceFieldEq ServiceResponseMake
ServiceOr ServiceNot ServiceAnd ServiceKBaseList ServiceKBaseObjects ServiceInspectContexts
ServiceInspectQFlow ServiceInspectMachine ServiceRouteLoad ServiceRouteFilter
ServiceRouteMatch ServiceRouteDomain ServiceGateBusy ServiceGateMark
ServiceFormSubmit ServiceFormReceipt CalcParseExpr CalcPostKeyedTask CalcWaitItem
ConstantLoginUInt BootstrapPostInspireQuestion BootstrapInspireTask BootstrapPostIf
BootstrapWaitInspireDrain BootstrapSetBool BootstrapClearBool BootstrapSemTryAcquire
BootstrapSemRelease BootstrapCatchInspire BootstrapConstructSolution DbgCatchKeyedPending
BootstrapBuildKeyedSolution BootstrapSetEngineExit BootstrapAttachInspireSolutions
FilterApplyAllowLoad IntMod IntPow TwoIntAdd TwoIntSub TwoIntMul TwoIntDiv
DoubleAdd DoubleSub DoubleMul DoubleDiv CopyElement CopyElementOrder NewOrderedPair
PutPairFirstElement PutPairSecoundElement UIntAdd UIntSub UIntMul UIntDiv UIntMod UIntPow
UIntFromStream IntFromStream DoubleFromStream CalcUIntStr CalcIntStr IntIsZero""".split())

FORM_CHAIN = ('ServiceFormSubmit', 'ServiceFormReceipt')
ROUTE_CHAIN = ('ServiceRouteDomain', 'ServiceRouteFilter', 'ServiceRouteMatch',
               'ServiceRouteLoad', 'ServiceGateMark', 'ServiceGateBusy')
STATES = ('Tractable', 'Untractable', 'TraUntractable', 'Pending', 'Wait')
MAP_RE = re.compile(r'^([A-Za-z_][A-Za-z0-9_]*)$')


def libs():
    with contextlib.redirect_stdout(io.StringIO()):
        ok, rows, _ = epi.call('kbase.list', {}, verbose=False)
    return [dict(r) if isinstance(r, list) else r for r in (rows or [])
            if (dict(r) if isinstance(r, list) else r).get('context')]


def sol_names(ctx):
    with contextlib.redirect_stdout(io.StringIO()):
        ok, pay, _ = epi.call('ws.sol.list', {'context': ctx}, verbose=False)
    return set((s.get('name') or '').strip()
               for s in ((pay or {}).get('solutions') or []) if (s.get('name') or '').strip())


def parse_lan(path):
    """返回 (maps, states) —— 后置图（第二块）的映射名与状态词集合。"""
    maps, states = [], []
    try:
        txt = open(path, encoding='utf-8', errors='replace').read()
    except Exception:
        return maps, states
    blocks = re.findall(r'\{([^{}]*)\}', txt)
    body = blocks[1] if len(blocks) >= 2 else (blocks[0] if blocks else '')
    for ln in body.split('\n'):
        s = ln.strip()
        if not s or s in ('{', '}', '[', ']', '][') or s.startswith('('):
            continue
        if s in STATES:
            states.append(s)
            continue
        m = MAP_RE.match(s)
        if m:
            maps.append(m.group(1))
    return maps, states


def classify(maps, states):
    """-> (layer, reasons)"""
    ms = set(maps)
    reasons = []
    form = [m for m in FORM_CHAIN if m in ms]
    route = [m for m in ROUTE_CHAIN if m in ms]
    if form:
        reasons.append('表单提交/回执链(%s)' % ','.join(form))
        return 'L3', reasons
    if route:
        reasons.append('服务路由链(%s)' % ','.join(route))
        return 'L3', reasons
    if 'Untractable' in states:
        reasons.append('含 Untractable 投递节点')
        return 'L2', reasons
    return 'L1', reasons


def main():
    L = libs()
    ctx_of = {d['name']: d['context'] for d in L}
    svc_ctx = ctx_of.get('服务知识库')
    svc_sols = sol_names(svc_ctx) if svc_ctx else set()

    # 全部散文件方案
    files = {}
    for d in (SRC, os.path.join(SRC, 'cases')):
        if not os.path.isdir(d):
            continue
        for f in os.listdir(d):
            if f.endswith('.lan'):
                files[os.path.splitext(f)[0]] = os.path.join(d, f)

    rows = []
    for d in L:
        nm, ctx = d['name'], d['context']
        mine = sorted(n for n in sol_names(ctx) if n in files)
        if not mine:
            continue
        layers = collections.Counter()
        svc_dep = []
        detail = []
        for s in mine:
            maps, states = parse_lan(files[s])
            layer, why = classify(maps, states)
            layers[layer] += 1
            # 真服务库依赖：命中服务库归档名 且 不是原生映射
            hit = [m for m in maps if m in svc_sols and m not in NATIVE and m != s]
            if hit:
                svc_dep.append((s, sorted(set(hit))))
            detail.append({'sol': s, 'layer': layer, 'why': why, 'svc_hit': hit})
        rows.append({'lib': nm, 'entry': d.get('id'), 'ctx': ctx,
                     'n': len(mine), 'L1': layers['L1'], 'L2': layers['L2'],
                     'L3': layers['L3'], 'svc_dep': svc_dep, 'detail': detail})

    print('%-26s %-6s %-4s %-3s %-3s %-3s %-6s %s' %
          ('库', 'entry', '方案', 'L1', 'L2', 'L3', '服务依赖', '结论'))
    print('-' * 104)
    verdicts = []
    for r in rows:
        dep = 'Y' if r['svc_dep'] else '-'
        # 结论：有 L2/L3 且（真服务依赖 或 L3 含表单链）→ 建议拆出
        need = []
        if r['L3']:
            need = [d['sol'] for d in r['detail'] if d['layer'] == 'L3']
        if need:
            v = '拆出业务服务库: ' + ','.join(need)[:44]
        elif r['L2']:
            v = '待定(L2 投递: %d)' % r['L2']
        else:
            v = '保留'
        verdicts.append((r['lib'], v, need))
        print('%-26s %-6s %-4d %-3d %-3d %-3d %-6s %s' %
              (str(r['lib'])[:26], r['entry'], r['n'], r['L1'], r['L2'], r['L3'], dep, v))
    print('-' * 104)
    print('库 %d；含 L3 的库 %d；真服务库依赖的库 %d' % (
        len(rows), sum(1 for r in rows if r['L3']),
        sum(1 for r in rows if r['svc_dep'])))

    out = os.path.join(ROOT, 'tools', '_sep_audit.json')
    json.dump(rows, open(out, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
    print('明细 -> ' + out)


if __name__ == '__main__':
    main()