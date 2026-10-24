import io
p = 'Service_Base/h.cpp/Service.cpp'
d = io.open(p, 'rb').read()

old1 = (b'\t\tunsigned int CtxUInt = GetUIntElement(GetEleOrder(Domain, 0));\n'
        b'\t\tElement& EES = GetEleOrder(Domain, 1);\n\n'
        b'\t\tElement UIntE, ShowSI;\n'
        b'\t\tNewUIntElementFunction(EmptyElement, UIntE);\n'
        b'\t\tGetUIntElement(UIntE) = IntentionalitySuperIndex::ISIOffset +\n'
        b'\t\t\tIntentionalitySuperIndex::ShowStream;\n'
        b'\t\tUIntToSuperIndexFunction(UIntE, ShowSI);')
new1 = (b'\t\tunsigned int CtxUInt = GetUIntElement(GetEleOrder(Domain, 0));\n'
        b'\t\tElement& EES = GetEleOrder(Domain, 1);\n\n'
        b'\t\tElement UIntE;\n'
        b'\t\tNewUIntElementFunction(EmptyElement, UIntE);')
assert d.count(old1) == 1, 'old1 count=%d' % d.count(old1)
d = d.replace(old1, new1)

old2 = (b'\t\t\t\t\t\t\tElement Idx;\n'
        b'\t\t\t\t\t\t\tNewUIntElementFunction(EmptyElement, Idx);\n'
        b'\t\t\t\t\t\t\tGetEleOrder(ParaOrder, 0) |= ShowSI;')
new2 = (b'\t\t\t\t\t\t\tElement Idx, ShowSI;\n'
        b'\t\t\t\t\t\t\tNewUIntElementFunction(EmptyElement, Idx);\n'
        b'\t\t\t\t\t\t\t// ShowStream quality = object segment base + ShowStream\n'
        b'\t\t\t\t\t\t\t// (kernel 0x10000, service 0x80000, ...).\n'
        b'\t\t\t\t\t\t\tGetUIntElement(UIntE) = (SI & 0xFFFF0000u) +\n'
        b'\t\t\t\t\t\t\t\tIntentionalitySuperIndex::ShowStream;\n'
        b'\t\t\t\t\t\t\tUIntToSuperIndexFunction(UIntE, ShowSI);\n'
        b'\t\t\t\t\t\t\tGetEleOrder(ParaOrder, 0) |= ShowSI;')
assert d.count(old2) == 1, 'old2 count=%d' % d.count(old2)
d = d.replace(old2, new2)

old3 = (b'\t\t\t\t\t\t\tReleaseElementFunction(EmptyElement, Idx);\n'
        b'\t\t\t\t\t\t\tZeroElementFunction(EmptyElement, ObjEle);')
new3 = (b'\t\t\t\t\t\t\tReleaseElementFunction(EmptyElement, Idx);\n'
        b'\t\t\t\t\t\t\tReleaseElementFunction(EmptyElement, ShowSI);\n'
        b'\t\t\t\t\t\t\tZeroElementFunction(EmptyElement, ObjEle);')
assert d.count(old3) == 1, 'old3 count=%d' % d.count(old3)
d = d.replace(old3, new3)

old4 = (b'\t\tReleaseElementFunction(EmptyElement, ShowSI);\n'
        b'\t\tReleaseElementFunction(EmptyElement, UIntE);\n'
        b'\t\treturn true;\n'
        b'\t}\n\n\t// Domain = {EES,')
new4 = (b'\t\tReleaseElementFunction(EmptyElement, UIntE);\n'
        b'\t\treturn true;\n'
        b'\t}\n\n\t// Domain = {EES,')
assert d.count(old4) == 1, 'old4 count=%d' % d.count(old4)
d = d.replace(old4, new4)

io.open(p, 'wb').write(d)
print('patched OK')
