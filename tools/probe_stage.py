# -*- coding: utf-8 -*-
"""采样 daemon_err.log 的阶段标记时间轴，定位 inspire.start 的耗时阶段。"""
import os, sys, time, threading

sys.path.insert(0, r'D:\AGI\Q_A\AI0001\Q_A\tools')
os.environ['SVC_EXCHANGE_DIR'] = r'D:\AGI\Q_A\AI0001\Q_A\dist\Q_A_Service_W4.57\webapp\app\data\sandbox\script\KRS\Service_Exchange'
import svc

LOG = r'D:\AGI\Q_A\AI0001\Q_A\dist\Q_A_Service_W4.57\webapp\app\data\sandbox\script\x64\Release\daemon_err.log'

samples = []
stop = threading.Event()

def tailer():
    with open(LOG, 'r', encoding='utf-8', errors='replace') as f:
        f.seek(0, 2)
        pos = f.tell()
        buf = ''
        while not stop.is_set():
            f.seek(pos)
            chunk = f.read()
            if chunk:
                pos = f.tell()
                buf += chunk
                for line in buf.split('\n')[:-1]:
                    if line.startswith('['):
                        samples.append((round((time.time() - t0) * 1000), line[:100]))
                buf = buf.split('\n')[-1]
            time.sleep(0.01)

t0 = time.time()
th = threading.Thread(target=tailer, daemon=True)
th.start()
time.sleep(0.3)
t1 = time.time()
ok, pay = svc.call(sys.argv[1] if len(sys.argv) > 1 else 'sandbox.inspire.start', {}, timeout=120, quiet=True)
dur = round((time.time() - t1) * 1000)
time.sleep(0.3)
stop.set()
print('op=%s ok=%s dur=%dms' % (sys.argv[1] if len(sys.argv) > 1 else 'sandbox.inspire.start', ok, dur))
for t, line in samples:
    print('  +%5dms  %s' % (t - 300, line))
