# -*- coding: utf-8 -*-
"""内核系知识库 ShowStream 补全：枚举各库无名对象，按序偶结构分类定名并写入
名称槽(段基址+4)。可重入：已有名对象跳过。

分类规则（设计文档口径）：
  空序偶表            -> 结构对象 <SI>   （字典/区间/骨架结构对象）
  质料含可读 ASCII    -> 记录:<内嵌名>   （函数名表/符号记录，取最长可读串）
  含 ff 序列化字节    -> 信息链记录 <SI> （登记/启动信息链）
  其余                -> 数据记录 <SI>

Usage: python -X utf8 tools/kern_localize.py
"""
import sys, json, re, base64, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import epi

KERNEL_NAMES = ('系统内核知识库', '自举构建知识库', '常量知识库', '服务知识库',
                '语境知识库', '工作坊知识库', '辅助知识库', 'MaterialType')


def dec_bytes(v):
    if not isinstance(v, str):
        return b''
    try:
        return base64.b64decode(v)
    except Exception:
        try:
            return v.encode('latin-1')
        except Exception:
            return b''


def classify(si, pairs):
    names = []
    for pr in pairs:
        m = pr.get('m', {}) or {}
        if m.get('t') != 'bytes':
            continue
        v = m.get('v') or ''
        b = bytes.fromhex(v[4:]) if isinstance(v, str) and v.startswith('hex:') \
            else dec_bytes(v)
        for mm in re.finditer(rb'[\x20-\x7e]{4,}', b):
            t = mm.group().decode()
            if t.strip():
                names.append(t)
    if names:
        return ('记录:%s' % max(names, key=len))[:40]
    if not pairs:
        return '结构对象 %d' % si
    for pr in pairs:
        m = pr.get('m', {}) or {}
        v = m.get('v')
        if isinstance(v, str) and 'ff' in v:
            return '信息链记录 %d' % si
    return '数据记录 %d' % si


def main():
    _, rows, _ = epi.call('kbase.list', {}, verbose=False)
    libs = [r for r in rows if isinstance(r, dict)
            and r.get('name') in KERNEL_NAMES and r.get('context') is not None]
    done = {}
    if os.path.exists('tools/_kern_localize_done.json'):
        done = set(int(x) for x in open('tools/_kern_localize_done.json') if x.strip())
    log = open('tools/_kern_localize_done.json', 'a')
    for r in libs:
        ctx, entry = r['context'], r['id']
        _, objs, _ = epi.call('kbase.objects', {'context': ctx}, verbose=False)
        todo = [o['si'] for o in (objs or [])
                if not o.get('name') and o.get('si') not in done]
        n = 0
        for si in todo:
            _, p, _ = epi.call('kbase.object',
                             {'context': ctx, 'si': si}, verbose=False)
            nm = classify(si, (p or {}).get('pairs', []))
            ok, _, err = epi.call('kb.obj.put', {
                'entry': entry, 'si': si,
                'quality': (si & 0xFFFF0000) + 4, 'data': nm},
                verbose=False)
            if ok:
                n += 1
                log.write('%d\n' % si)
                log.flush()
        print('%s(%s): %d unnamed -> named %d'
              % (r['name'], entry, len(todo), n), flush=True)


if __name__ == '__main__':
    main()
