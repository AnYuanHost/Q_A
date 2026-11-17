# -*- coding: utf-8 -*-
"""取某个 op 的响应**原始字节**，用于改造前后做 golden 对照。

复用 svc.py 的编码器（保证请求格式与正常客户端一致），但保留 .rsp 文件
不做解码，从而可以逐字节比较「流式改造前后响应是否完全一致」。
这是必要的一步：只看 ok=True 无法发现 payload 少了一层嵌套这类问题。

用法：
  python tools/svc_raw_bytes.py kbase.list              # 打印长度+摘要
  python tools/svc_raw_bytes.py kbase.list out.bin      # 另存字节
  python tools/svc_raw_bytes.py --diff a.bin b.bin      # 比较两份
"""
import hashlib
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import svc


def call_raw(op, params=None, timeout=90.0):
    seq = int(time.time() * 1000) % 100000000 + 1
    rp = os.path.join(svc.REQD, '%d.req' % seq)
    sp = os.path.join(svc.RSPD, '%d.rsp' % seq)
    os.makedirs(svc.REQD, exist_ok=True)
    os.makedirs(svc.RSPD, exist_ok=True)
    body = svc.encode_req(seq, op, params)
    tmp = rp + '.tmp'
    with open(tmp, 'wb') as f:
        f.write(body)
    os.replace(tmp, rp)

    deadline = time.time() + timeout
    while time.time() < deadline:
        if os.path.exists(sp):
            with open(sp, 'rb') as f:
                data = f.read()
            try:
                os.remove(sp)
            except OSError:
                pass
            return data
        time.sleep(0.01)
    raise SystemExit('timeout waiting for %s' % sp)


def diff(a, b):
    if a == b:
        print('IDENTICAL (%d bytes)' % len(a))
        return 0
    print('DIFFERENT: a=%d bytes b=%d bytes' % (len(a), len(b)))
    n = min(len(a), len(b))
    for i in range(n):
        if a[i] != b[i]:
            print('first diff at offset %d: a=0x%02x b=0x%02x' % (i, a[i], b[i]))
            lo = max(0, i - 8)
            print('  a[%d:%d] = %s' % (lo, i + 8, a[lo:i + 8].hex()))
            print('  b[%d:%d] = %s' % (lo, i + 8, b[lo:i + 8].hex()))
            break
    else:
        print('common prefix identical; length differs')
    return 1


def main():
    if len(sys.argv) >= 4 and sys.argv[1] == '--diff':
        with open(sys.argv[2], 'rb') as f:
            a = f.read()
        with open(sys.argv[3], 'rb') as f:
            b = f.read()
        return diff(a, b)

    if len(sys.argv) < 2:
        print(__doc__)
        return 1
    op = sys.argv[1]
    data = call_raw(op)
    print('op=%s bytes=%d sha256=%s'
          % (op, len(data), hashlib.sha256(data).hexdigest()[:16]))
    print('head:', data[:24].hex())
    if len(sys.argv) > 2:
        with open(sys.argv[2], 'wb') as f:
            f.write(data)
        print('written to', sys.argv[2])
    return 0


if __name__ == '__main__':
    sys.exit(main())