# -*- coding: utf-8 -*-
"""沙盒内核直连探针（绕过前端 JS 桥，直连交换目录 TLV 协议）。

为什么需要直连：前端桥在 op 超过 2.5s 时用「进程枚举」判存活，
枚举缓存看不到刚拉起的沙盒 daemon，于是把一次正常的慢 op
（inspire.start 每次重臂要数秒）误判成 `daemon exited`，进而
`start` 报超时、`inspire.start` 报失败——症状看起来像内核崩了。
直连只按文件交换 + 超时判定，能给出「到底是谁没回应」。

协议权威定义见 .devin/skills/kernel-service-protocol/SKILL.md。

用法：
  python -X utf8 tools/sandbox_exchange.py ping
  python -X utf8 tools/sandbox_exchange.py boot --kill      # 重启沙盒内核并等 ping
  python -X utf8 tools/sandbox_exchange.py inspire --attach 1
  python -X utf8 tools/sandbox_exchange.py tasks
  python -X utf8 tools/sandbox_exchange.py seq --name ParadigmSyllogismCaseView --rounds 8
"""
import ctypes
import json
import os
import struct
import subprocess
import sys
import time

MAGIC_REQ = 0x51535251
MAGIC_RSP = 0x51535250
VERSION = 1
T_EMPTY, T_BOOL, T_UINT, T_STREAM, T_ORDER = 0, 1, 2, 3, 4

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
SB = os.path.join(ROOT, '前端网页', 'app', 'data', 'sandbox', 'case1')


# ---------- TLV ----------
def p_uint(n):
    return struct.pack('<BI', T_UINT, n & 0xFFFFFFFF)


def p_bool(b):
    return struct.pack('<BB', T_BOOL, 1 if b else 0)


def p_stream(s):
    b = s.encode('utf-8') + b'\0'
    return struct.pack('<B', T_STREAM) + struct.pack('<I', len(b)) + b


def p_order(items):
    return struct.pack('<B', T_ORDER) + struct.pack('<I', len(items)) + b''.join(items)


def p_empty():
    return struct.pack('<B', T_EMPTY)


def to_pkg(v):
    if v is None:
        return p_empty()
    if isinstance(v, bool):
        return p_bool(v)
    if isinstance(v, int):
        return p_uint(v)
    if isinstance(v, str):
        return p_stream(v)
    if isinstance(v, (list, tuple)):
        return p_order([to_pkg(x) for x in v])
    if isinstance(v, dict):
        return p_order([p_order([p_stream(k), to_pkg(x)]) for k, x in v.items()])
    return p_stream(str(v))


def decode(buf, pos):
    tag = buf[pos]
    pos += 1
    if tag == T_EMPTY:
        return None, pos
    if tag == T_BOOL:
        return buf[pos] != 0, pos + 1
    if tag == T_UINT:
        return struct.unpack('<I', buf[pos:pos + 4])[0], pos + 4
    if tag == T_STREAM:
        n = struct.unpack('<I', buf[pos:pos + 4])[0]
        return buf[pos + 4:pos + 4 + n].rstrip(b'\0').decode('utf-8', 'replace'), pos + 4 + n
    if tag == T_ORDER:
        n = struct.unpack('<I', buf[pos:pos + 4])[0]
        pos += 4
        out = []
        for _ in range(n):
            v, pos = decode(buf, pos)
            out.append(v)
        return out, pos
    raise ValueError('bad tag %d' % tag)


def as_obj(val):
    """序偶序 → dict（协议对象编码）；否则原样返回。"""
    if isinstance(val, list) and val and all(
            isinstance(x, list) and len(x) == 2 and isinstance(x[0], str) for x in val):
        return {x[0]: as_obj(x[1]) for x in val}
    if isinstance(val, list):
        return [as_obj(x) for x in val]
    return val


# ---------- 交换 ----------
_seq = (int(time.time() * 1000) % 100000000) * 16


def exchange_dir():
    return os.path.join(SB, 'KRS', 'Service_Exchange')


def call(op, params=None, timeout=120.0):
    global _seq
    d = exchange_dir()
    reqd, rspd = os.path.join(d, 'requests'), os.path.join(d, 'responses')
    os.makedirs(reqd, exist_ok=True)
    os.makedirs(rspd, exist_ok=True)
    _seq += 1
    seq = _seq
    body = struct.pack('<II', MAGIC_REQ, VERSION) + p_order([
        p_uint(seq), p_stream(op), to_pkg(params or {})])
    tmp = os.path.join(reqd, '%d.req.tmp' % seq)
    with open(tmp, 'wb') as f:
        f.write(body)
    os.replace(tmp, os.path.join(reqd, '%d.req' % seq))
    rsp = os.path.join(rspd, '%d.rsp' % seq)
    t0 = time.time()
    buf = None
    while time.time() - t0 < timeout:
        if os.path.exists(rsp):
            # 内核用 rename 落盘，但杀软/索引器会在极短窗口内持有句柄——
            # 直接 open 会随机 PermissionError（实测 step 序列偶发中断，
            # 看起来像内核超时）。重试若干次再放弃。
            for _try in range(20):
                try:
                    with open(rsp, 'rb') as f:
                        buf = f.read()
                    break
                except (PermissionError, OSError):
                    time.sleep(0.05)
            if buf is None:
                time.sleep(0.05)
                continue
            try:
                os.unlink(rsp)
            except OSError:
                pass
            magic, ver = struct.unpack('<II', buf[:8])
            if magic != MAGIC_RSP:
                raise ValueError('bad rsp magic')
            root, _ = decode(buf, 8)
            _, ok, payload, err = root[:4]
            return {'ok': bool(ok), 'payload': as_obj(payload), 'err': err,
                    'ms': int((time.time() - t0) * 1000)}
        time.sleep(0.02)
    raise TimeoutError('%s 超时 %.0fs' % (op, timeout))


def exe_path():
    return os.path.join(SB, 'x64', 'Release', 'Service_Base.exe')


_TH32CS_SNAPPROCESS = 0x00000002


class _PROCESSENTRY32(ctypes.Structure):
    _fields_ = [('dwSize', ctypes.c_ulong), ('cntUsage', ctypes.c_ulong),
                ('th32ProcessID', ctypes.c_ulong),
                ('th32DefaultHeapID', ctypes.c_void_p),
                ('th32ModuleID', ctypes.c_ulong), ('cntThreads', ctypes.c_ulong),
                ('th32ParentProcessID', ctypes.c_ulong),
                ('pcPriClassBase', ctypes.c_long), ('dwFlags', ctypes.c_ulong),
                ('szExeFile', ctypes.c_char * 260)]


def _procs():
    """toolhelp 快照：{pid: exe 名}。OpenProcess/Get-Process 都会把「已退出但
    父进程仍持有句柄」的僵尸 PID 报成存活（实测 taskkill 说没有此实例），
    快照才反映真实进程表。"""
    k = ctypes.windll.kernel32
    snap = k.CreateToolhelp32Snapshot(_TH32CS_SNAPPROCESS, 0)
    out = {}
    if snap in (0, -1):
        return out
    e = _PROCESSENTRY32()
    e.dwSize = ctypes.sizeof(_PROCESSENTRY32)
    ok = k.Process32First(snap, ctypes.byref(e))
    while ok:
        out[int(e.th32ProcessID)] = e.szExeFile.decode('ascii', 'replace')
        ok = k.Process32Next(snap, ctypes.byref(e))
    k.CloseHandle(snap)
    return out


def pid_alive(pid):
    return int(pid) in _procs()


def sandbox_pids():
    o = owner()
    if o and o.get('pid') and pid_alive(o['pid']):
        return [o['pid']]
    return []


def owner():
    """读归属公告。exe 路径按 GBK 落盘（内核用本地代码页），故多编码回退。"""
    try:
        with open(os.path.join(exchange_dir(), 'owner.txt'), 'r',
                  encoding='utf-8', errors='replace') as f:
            lines = [x.strip() for x in f.read().splitlines()]
        return {'pid': int(lines[0]), 'exe': lines[1] if len(lines) > 1 else '',
                'sandbox': lines[2] if len(lines) > 2 else ''}
    except Exception:
        return None


def kill_all():
    subprocess.run(['taskkill', '/F', '/IM', 'Service_Base.exe'],
                   capture_output=True, text=True, errors='replace')
    time.sleep(1.5)


def boot(timeout=90.0, kill=False):
    if kill:
        kill_all()
    exe = exe_path()
    log = os.path.join(SB, 'x64', 'Release', 'daemon_err.log')
    before = os.path.getsize(log) if os.path.exists(log) else 0
    if not sandbox_pids():
        p = subprocess.Popen([exe, '--daemon', '--sandbox'],
                             cwd=os.path.dirname(exe),
                             stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                             creationflags=0x00000008)  # DETACHED_PROCESS
        print('spawn pid=%d → %s' % (p.pid, log))
    t0 = time.time()
    while time.time() - t0 < timeout:
        try:
            r = call('service.ping', {}, timeout=3)
            if r['ok']:
                print('ping ok (%dms) owner=%s' % (r['ms'], owner()))
                return True
        except Exception:
            pass
        time.sleep(0.5)
    print('boot 超时 %.0fs；本次新增日志：' % (time.time() - t0))
    if os.path.exists(log) and os.path.getsize(log) > before:
        with open(log, 'rb') as f:
            f.seek(before)
            print(f.read()[-4000:].decode('utf-8', 'replace'))
    else:
        print('（daemon 未写任何日志——很可能被单实例闸门拦下，见 owner/INST）')
    return False


def tail(path, n=4000):
    if not os.path.exists(path):
        print('(无日志 %s)' % path)
        return ''
    with open(path, 'r', encoding='utf-8', errors='replace') as f:
        f.seek(0, os.SEEK_END)
        sz = f.tell()
        f.seek(max(0, sz - n))
        txt = f.read()
    print(txt)
    return txt


def log_tail(n=4000, mark=None):
    p = os.path.join(SB, 'x64', 'Release', 'daemon_err.log')
    txt = tail(p, n) if not mark else ''
    if mark:
        with open(p, 'r', encoding='utf-8', errors='replace') as f:
            all_txt = f.read()
        k = all_txt.rfind(mark)
        txt = all_txt[k:] if k >= 0 else all_txt[-n:]
        print('--- 从 %r 起 ---' % mark)
        print(txt[-n:])
    return txt


def code_of(p):
    if isinstance(p, dict):
        try:
            return int(p.get('code', -1))
        except (TypeError, ValueError):
            return -1
    return -1


def show(tag, r, want=('code',)):
    if r['ok']:
        p = r['payload']
        if isinstance(p, dict):
            keep = {k: p.get(k) for k in want if k in p}
            extra = ''
            if 'items' in p:
                extra += ' items=%d' % len(p.get('items') or [])
            if 'vars' in p:
                extra += ' vars=%d' % len(p.get('vars') or [])
            if 'chains' in p:
                extra += ' chains=%s' % (p.get('chains'),)
            print('%-10s ok=True %s%s (%dms)' % (tag, keep, extra, r['ms']))
            return p
        print('%-10s ok=True payload=%r (%dms)' % (tag, p, r['ms']))
        return p
    print('%-10s FAIL err=%r (%dms)' % (tag, r['err'], r['ms']))
    return None


def task_list():
    r = call('sandbox.task.list', {}, timeout=60)
    p = show('task.list', r)
    for it in ((p or {}).get('items') or [])[:20]:
        print('   %-30s si=%s dict=%s' % (it.get('name'), it.get('si'), it.get('dict')))
    return p


def vars_of():
    r = call('sandbox.vars', {}, timeout=60)
    p = show('vars', r)
    out = {}
    for it in ((p or {}).get('vars') or []):
        if isinstance(it, dict) and it.get('name') is not None:
            out[it['name']] = it.get('value')
    return out


def sequence(name, rounds=8, attach=1):
    print('== inspire.start attach=%d ==' % attach)
    r = call('sandbox.inspire.start', {'attach': attach}, timeout=180)
    c = code_of(show('inspire', r))
    log_tail(2500, '[IST]')
    if c != 1:
        print('inspire code=%s —— 停：先修启动段' % c)
        return 2
    print('== task.list ==')
    task_list()
    print('== register ==')
    r = call('sandbox.task.register', {'name': name, 'stem': name}, timeout=120)
    show('register', r)
    print('== post ==')
    r = call('sandbox.task.post', {'name': name, 'count': 1}, timeout=120)
    show('post', r)
    print('== step ==')
    for i in range(rounds):
        r = call('sandbox.step', {}, timeout=180)
        show('step#%d' % (i + 1), r, ('code', 'finished', 'idle', 'step'))
    log_tail(2500, '[STPF]')
    vs = vars_of()
    print('关键变量：')
    for k in ('Match', 'FormFields', 'FormReady', 'Report', 'Verdict',
              'Derivable', 'FigureCode', 'MoodCode', 'FieldMask'):
        if k in vs:
            print('   %-12s = %r' % (k, vs[k]))
    return 0


def main():
    global SB
    argv = sys.argv[1:]
    if '--sb' in argv:
        SB = os.path.abspath(argv[argv.index('--sb') + 1])
    cmd = argv[0] if argv else 'ping'

    def flag(name, default):
        return argv[argv.index(name) + 1] if name in argv else default

    if cmd == 'ping':
        r = call('service.ping', {}, timeout=20)
        print(r, 'owner=', owner(), 'pids=', sandbox_pids())
    elif cmd == 'boot':
        return 0 if boot(kill='--kill' in argv) else 1
    elif cmd == 'kill':
        kill_all()
        print('pids now', sandbox_pids())
    elif cmd == 'log':
        log_tail(int(flag('--tail', 4000)))
    elif cmd == 'inspire':
        c = code_of(show('inspire', call('sandbox.inspire.start',
                                        {'attach': int(flag('--attach', 1))}, timeout=180)))
        log_tail(2500, '[IST]')
        print('code=%s' % c)
    elif cmd == 'tasks':
        task_list()
    elif cmd == 'seq':
        return sequence(flag('--name', 'ParadigmSyllogismCaseView'),
                        int(flag('--rounds', 8)), int(flag('--attach', 1)))
    elif cmd == 'status':
        print(show('status', call('sandbox.status', {}, timeout=30)))
    else:
        print(__doc__)
    return 0


if __name__ == '__main__':
    sys.exit(main() or 0)