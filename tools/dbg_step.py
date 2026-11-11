# -*- coding: utf-8 -*-
"""完整 sandbox.step 解码客户端——svc.py 的 show() 截断 800 字符，此处给全量。"""
import sys, os, json
sys.stdout.reconfigure(encoding='utf-8', errors='replace')
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import svc

def to_py(p):
    tag, c = p
    if tag == 4:
        return [to_py(x) for x in c]
    if tag == 3:
        try: return c.rstrip(b'\0').decode('utf-8')
        except Exception: return 'hex:'+c.hex()
    return c

def to_dict(p):
    v = to_py(p)
    if isinstance(v, list) and all(isinstance(x, list) and len(x)==2 and isinstance(x[0],str) for x in v):
        return {k: to_py_wrap(val) for k,val in v}
    return v

def to_py_wrap(v):
    return to_dict_raw(v)

def to_dict_raw(v):
    # v is raw (tag,content) tuple children after to_py? keep simple: recursive below
    return v

def full(p):
    tag,c = p
    if tag == 4:
        ch = [full(x) for x in c]
        if all(isinstance(x, list) and len(x)==2 and isinstance(x[0],str) for x in ch):
            return {x[0]: x[1] for x in ch}
        return ch
    if tag == 3:
        try: return c.rstrip(b'\0').decode('utf-8')
        except Exception: return 'hex:'+c.hex()
    return c

def call_full(op, params=None, timeout=90):
    ok, pay = svc.call(op, params, timeout=timeout)
    if pay is None: return None
    tag,c = pay
    return full((tag,c))

if __name__ == '__main__':
    op = sys.argv[1] if len(sys.argv)>1 else 'sandbox.step'
    params = json.loads(sys.argv[2]) if len(sys.argv)>2 else {}
    os.environ.setdefault('SVC_EXCHANGE_DIR',
        os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
        'dist','Q_A_Service_W4.16','webapp','app','data','sandbox','dbg','KRS','Service_Exchange'))
    r = call_full(op, params)
    print(json.dumps(r, ensure_ascii=False)[:200000])
