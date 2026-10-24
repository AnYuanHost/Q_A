f = r'KRS_Base/h.cpp/KRS_PollingDrivenZero.cpp'
raw = open(f, 'rb').read()
bom = raw[:3] == b'\xef\xbb\xbf'
s = raw.decode('utf-8-sig')
crlf = '\r\n' in s
s = s.replace('\r\n', '\n')

i = s.find('\t\t\t\t\t// Map domain: evaluate the node DomainTree')
j = s.find('GetUIntElement(UIntElement) = QN_Success;', i)
assert i > 0 and j > i, (i, j)
# back up to the closing brace of the if-block before QN_Success
k = s.rfind('}', i, j)
assert k > i

new = '''\t\t\t\t\t{
\t\t\t\t\t\tElement& DT = GetEleOrder(TractableNode, DomainTree);
\t\t\t\t\t\tElement& RT = GetEleOrder(TractableNode, RangeTree);
\t\t\t\t\t\tchar B[256];
\t\t\t\t\t\t_snprintf_s(B, sizeof(B), _TRUNCATE,
\t\t\t\t\t\t\t"[ND] dt=%u rt=%u", DT.Size, RT.Size);
\t\t\t\t\t\tfputs(B, stderr);
\t\t\t\t\t\tunsigned int DN = GetEleOrderSize(DT);
\t\t\t\t\t\tfor (unsigned int li = 0; li < DN && li < 6; li++) {
\t\t\t\t\t\t\tElement& Lf = GetEleOrder(DT, li);
\t\t\t\t\t\t\t_snprintf_s(B, sizeof(B), _TRUNCATE,
\t\t\t\t\t\t\t\t" [ND] L%u sz=%u ord=%u", li, Lf.Size, GetEleOrderSize(Lf));
\t\t\t\t\t\t\tfputs(B, stderr);
\t\t\t\t\t\t\tfor (unsigned int l2 = 0; l2 < GetEleOrderSize(Lf) && l2 < 3; l2++) {
\t\t\t\t\t\t\t\tElement& Sub = GetEleOrder(Lf, l2);
\t\t\t\t\t\t\t\t_snprintf_s(B, sizeof(B), _TRUNCATE,
\t\t\t\t\t\t\t\t\t" {sz=%u,ks=%p}", Sub.Size, (void*)Sub.KeySpace);
\t\t\t\t\t\t\t\tfputs(B, stderr);
\t\t\t\t\t\t\t}
\t\t\t\t\t\t}
\t\t\t\t\t\tfflush(stderr);
\t\t\t\t\t}
'''
s = s[:i] + new + s[k:]
if crlf:
    s = s.replace('\n', '\r\n')
open(f, 'wb').write((b'\xef\xbb\xbf' if bom else b'') + s.encode('utf-8'))
print('nd dump applied')
