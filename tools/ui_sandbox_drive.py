# -*- coding: utf-8 -*-
"""UI 脚本沙盒驱动：归档 → 注册 → 投递 → 泵步 → 断言。

用法：
  python tools/ui_sandbox_drive.py archive <name> [context] [folder] [offset]
  python tools/ui_sandbox_drive.py run <name>[,<name2>...] [rounds] [--post <key>] [--expect done]
  python tools/ui_sandbox_drive.py chain          # 只打印当前链路状态

约定（踩过的坑）：
  * ws.sol.archive 的 lan/pi 是**脚本内容流**，不是路径 —— 本脚本负责读文件。
  * 归档后必须 sandbox.task.register{archive:SI}，两个乒乓键都要显式注册。
  * 输出槽类型必须等于原语返回类型，否则 ante=[] 前驱建不起来。
"""
import base64
import contextlib
import io
import os
import sys

sys.stdout.reconfigure(encoding='utf-8', errors='replace')
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import svc  # noqa: E402

SRC = os.path.join(ROOT, 'KRS', 'Data', 'KRS_Solution')
IMGUI_FOLDER = r'..\..\KRS\ImGuiCore_KRS'
IMGUI_OFF = 0x350000
DEFAULT_CTX = 54


def call(op, params, timeout=180):
    buf = io.StringIO()
    with contextlib.redirect_stdout(buf):
        ok, pay = svc.call(op, params, timeout=timeout)
    return ok, pay, buf.getvalue()


def read_script(name):
    lan = os.path.join(SRC, name + '.lan')
    pi = os.path.join(SRC, name + '.pi')
    for p in (lan, pi):
        if not os.path.exists(p):
            raise SystemExit('缺文件: %s' % p)
    return open(lan, 'rb').read(), open(pi, 'rb').read()


def lib_free_slots(folder=IMGUI_FOLDER, offset=IMGUI_OFF):
    """库段内空闲槽（offset+40..offset+1023），升序。

    反复归档会不断推高数据对象游标（`SvcWsMaxSI+1`），到段末之后
    `ws.sol.archive` 自动选槽就失败（archive_si_unavailable），而段内
    其实还有空槽。显式传 archiveSI 落到空槽即可。
    """
    import glob
    from krs_lib_dedup import merged_sis
    lib = os.path.normpath(os.path.join(ROOT, 'x64', 'Release', folder))
    lo, hi = offset + 40, offset + 1023
    have = set()
    for f in glob.glob(os.path.join(lib, '[0-9]*.txt')):
        b = os.path.basename(f)[:-4]
        if b.isdigit():
            have.add(int(b))
    used = have | merged_sis(lib)
    return [s for s in range(lo, hi + 1) if s not in used]


def archive(name, context=DEFAULT_CTX, folder=IMGUI_FOLDER, offset=IMGUI_OFF,
            arch_si=0, extra=None):
    # ws.sol.archive 内部 fopen_s 打开 lan/pi 路径 —— 传**路径**，不是内容流。
    lan = os.path.join(SRC, name + '.lan')
    pi = os.path.join(SRC, name + '.pi')
    for p in (lan, pi):
        if not os.path.exists(p):
            raise SystemExit('缺文件: %s' % p)
    p = {'context': context, 'lan': lan, 'pi': pi, 'name': name,
         'kbFolder': folder, 'kbOffset': offset}
    if arch_si:
        p['archiveSI'] = arch_si
    if extra:
        p.update(extra)
    ok, pay, out = call('ws.sol.archive', p)
    si = 0
    if isinstance(pay, tuple) and pay[0] == 4:
        for it in pay[1]:
            if isinstance(it, tuple) and it[0] == 4 and len(it[1]) >= 2:
                k = it[1][0]
                if isinstance(k, tuple) and k[0] == 3:
                    if k[1].rstrip(b'\0') == b'archiveSI':
                        v = it[1][1]
                        if isinstance(v, tuple) and v[0] == 2:
                            si = v[1]
    print('[archive] %-24s ok=%-5s si=%-9d err=%s' % (name, ok, si, out.strip()[:160]))
    return ok, si


def register(name, si):
    ok, _, out = call('sandbox.task.register', {'name': name, 'archive': si})
    print('[register] %-24s ok=%-5s si=%d %s' % (name, ok, si, out.strip()[:120]))
    return ok


def post(name, count=1, dup=0):
    p = {'name': name, 'count': count}
    if dup:
        p['dup'] = dup
    ok, _, out = call('sandbox.task.post', p)
    print('[post] %-24s ok=%-5s %s' % (name, ok, out.strip()[:120]))
    return ok


def start():
    ok, _, out = call('sandbox.inspire.start', {})
    print('[inspire.start] ok=%-5s %s' % (ok, out.strip()[:120]))
    return ok


def _obj(p):
    """T4 序偶列表 → {字段名: 原始包}"""
    r = {}
    if isinstance(p, tuple) and p[0] == 4:
        for f in p[1]:
            if isinstance(f, tuple) and f[0] == 4 and len(f[1]) >= 2:
                k = f[1][0]
                if isinstance(k, tuple) and k[0] == 3:
                    r[k[1].rstrip(b'\0').decode('utf-8', 'replace')] = f[1][1]
    return r


def _str(v):
    return v[1].rstrip(b'\0').decode('utf-8', 'replace') if isinstance(v, tuple) and v[0] == 3 else ''


def _top(pay):
    return _obj(pay)


def chains(pay):
    """sandbox.step → {键: [链状态...]}（来自 qflow.chains）"""
    r = {}
    d = _top(pay)
    qf = _obj(d.get('qflow'))
    chs = qf.get('chains')
    if not isinstance(chs, tuple) or chs[0] != 4:
        return r
    for c in chs[1]:
        o = _obj(c)
        key = _str(o.get('key'))
        if key:
            r.setdefault(key, []).append(_str(o.get('state')))
    return r


def nodes_of(pay, key=None):
    """sandbox.step → [{key, nodes:[{label,state,inspire,ante,addr}]}]"""
    out = []
    d = _top(pay)
    qf = _obj(d.get('qflow'))
    chs = qf.get('chains')
    if not isinstance(chs, tuple) or chs[0] != 4:
        return out
    for c in chs[1]:
        o = _obj(c)
        k = _str(o.get('key'))
        if key and k != key:
            continue
        ns = []
        raw = o.get('nodes')
        if isinstance(raw, tuple) and raw[0] == 4:
            for n in raw[1]:
                no = _obj(n)
                ante = []
                av = no.get('ante')
                if isinstance(av, tuple) and av[0] == 4:
                    ante = [x[1] for x in av[1] if isinstance(x, tuple) and x[0] == 2]
                ns.append({'label': _str(no.get('label')), 'state': _str(no.get('state')),
                           'inspire': no.get('inspire')[1] if isinstance(no.get('inspire'), tuple) and no['inspire'][0] == 2 else 0,
                           'ante': ante,
                           'addr': no.get('addr')[1] if isinstance(no.get('addr'), tuple) and no['addr'][0] == 2 else 0})
        out.append({'key': k, 'state': _str(o.get('state')), 'nodes': ns})
    return out


def vars_of(pay):
    """sandbox.step → {变量名: (size, 原始字节)}"""
    out = {}
    vs = _top(pay).get('vars')
    if not isinstance(vs, tuple) or vs[0] != 4:
        return out
    for ent in vs[1]:
        o = _obj(ent)
        name = _str(o.get('name'))
        if not name:
            continue
        size = o.get('size')[1] if isinstance(o.get('size'), tuple) and o['size'][0] == 2 else 0
        data = o.get('data')[1] if isinstance(o.get('data'), tuple) and o['data'][0] == 3 else b''
        # data 是 base64 文本（含尾 NUL），先剥 NUL 再解码
        if isinstance(data, bytes):
            try:
                data = base64.b64decode(data.rstrip(b'\0'))
            except Exception:
                pass
        out[name] = (size, data)
    return out


def as_uint(v):
    """vars 里的 UInt/Bool → int"""
    size, data = v
    if len(data) == 4:
        return int.from_bytes(data, 'little')
    if len(data) == 1:
        return data[0]
    return None


def as_str(v):
    return v[1].rstrip(b'\0').decode('utf-8', 'replace')


def step():
    ok, pay, _ = call('sandbox.step', {}, timeout=120)
    return ok, pay


def show_round(i, pay, keys=None):
    ch = chains(pay)
    if keys:
        ch = {k: v for k, v in ch.items() if k in keys}
    print('  r%-3d %s' % (i, '  '.join('%s n=%d %s' % (k, len(v), v) for k, v in sorted(ch.items()))))


def run(names, rounds=12, post_key=None, quiet=False):
    """泵步；names 用于关心哪些键（其它键也打印）。"""
    start()
    key = post_key or names[0]
    post(key)
    hist = {}
    for i in range(rounds):
        _, pay = step()
        hist[i] = chains(pay)
        if not quiet:
            show_round(i, pay)
    return hist


def register_names(name, stem=None):
    """先 inspire.start 再 register —— gDbgRoutesEl 未建时 register 会空转。"""
    start()
    if stem:
        ok, _, out = call('sandbox.task.register', {'name': name, 'stem': stem}, timeout=180)
    else:
        ok = register(name, _si_cache[name])
        return ok
    print('[register/stem] %-20s ok=%-5s %s' % (name, ok, out.strip()[:120]))
    return ok


_si_cache = {}


def cmd_archive(name, context=DEFAULT_CTX, folder=IMGUI_FOLDER, offset=IMGUI_OFF):
    ok, si = archive(name, int(context), folder, int(offset, 0) if isinstance(offset, str) else offset)
    if ok and si:
        register(name, si)
    return ok, si


def restart_daemon(wait=9):
    """重启沙盒 daemon（清内存 KRS 状态）。

    为什么必须：归档时 ISID 末端扩展只对**新的**读取路径生效，
    同一实例内已缓存的 ISID 区间不会再扫——表现就是连着归档第二份时
    报 archive_unreachable（pairs=0，盘上文件其实已写好）。
    """
    import subprocess
    root = os.path.join(ROOT, 'x64', 'Release')
    # **必须关 memprobe**：它默认开启，而 inspect.contexts 会泄漏探测表条目，
    # 表满后每次请求要扫 800 万槽 → daemon 假死，连 ping 都超时
    # （日志指纹 [MP] live table FULL n=8388608）。
    ps = ('Get-Process Service_Base -ErrorAction SilentlyContinue | Stop-Process -Force; '
          'Start-Sleep -Milliseconds 900; '
          "$env:QA_MEMPROBE='0'; "
          "Start-Process -FilePath '%s' -ArgumentList '--sandbox','--daemon' "
          "-WorkingDirectory '%s' -WindowStyle Hidden; Start-Sleep -Seconds %d"
          % (os.path.join(root, 'Service_Base.exe'), root, wait))
    subprocess.run(['powershell', '-NoProfile', '-Command', ps], check=False)
    ok, _, _ = call('service.ping', {}, timeout=30)
    print('[restart] daemon ping ok=%s' % ok)
    return ok


def archive_retry(name, tries=3, **kw):
    """归档 + 失败自动重启 / 改投段内空槽（archive_unreachable、
    archive_si_unavailable 是这个组合的老毛病）。"""
    for i in range(tries):
        ok, si = archive(name, **kw)
        if ok and si:
            return ok, si
        if i + 1 < tries:
            kw = dict(kw)
            free = lib_free_slots(kw.get('folder', IMGUI_FOLDER),
                                  kw.get('offset', IMGUI_OFF))
            if free:
                kw['arch_si'] = free[0]
                print('[archive] 失败，改投段内空槽 %d 重试 %d/%d'
                      % (free[0], i + 1, tries))
            else:
                print('[archive] 失败且段内无空槽，重启 daemon 重试 %d/%d'
                      % (i + 1, tries))
                restart_daemon()
    return False, 0


def flow(names, rounds=14, post_key=None, **kw):
    """完整流程：归档 → inspire.start → register → post → 泵步。

    顺序强制（踩过的坑）：register 必须在 inspire.start 之后，
    否则 gDbgRoutesEl 未建，register 空转（code=0）但方案没进路由表。
    """
    sis = {}
    for nm in names:
        ok, si = archive_retry(nm, **kw)
        if not ok:
            raise SystemExit('归档失败: %s' % nm)
        sis[nm] = si
    start()
    for nm in names:
        register(nm, sis[nm])
    key = post_key or names[0]
    post(key)
    hist = {}
    for i in range(rounds):
        _, pay = step()
        hist[i] = chains(pay)
        show_round(i, pay)
    return sis, hist


if __name__ == '__main__':
    a = sys.argv[1:]
    if not a:
        print(__doc__)
        sys.exit(0)
    c = a[0]
    if c == 'archive':
        cmd_archive(a[1], *(a[2:5] if len(a) > 2 else []))
    elif c == 'run':
        names = a[1].split(',')
        rounds = int(a[2]) if len(a) > 2 and a[2].isdigit() else 12
        pk = None
        if '--post' in a:
            pk = a[a.index('--post') + 1]
        run(names, rounds, pk)
    elif c == 'flow':
        names = a[1].split(',')
        rounds = int(a[2]) if len(a) > 2 and a[2].isdigit() else 14
        pk = None
        if '--post' in a:
            pk = a[a.index('--post') + 1]
        flow(names, rounds, pk)
    elif c == 'chain':
        ok, pay = step()
        show_round(0, pay)
    else:
        print(__doc__)