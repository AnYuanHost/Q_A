# -*- coding: utf-8 -*-
p='Workshop_Base/h.cpp/Workshop.cpp'
d=open(p,'rb').read().decode('utf-8')
n=0
def rep(old,new):
    global d,n
    assert old in d, 'MISSING: '+old[:70]
    d=d.replace(old,new,1); n+=1

rep('\t\t\tWSOP(Ops, WSOP_GET).MapActive(ParaOrder, OldObject);\n\t\t\tif (NullElementSetTest(OldObject, NullElementSet)) {',
    '\t\t\tWSOP(Ops, WSOP_GET).MapActive(ParaOrder, OldObject);\n\t\t\tfprintf(stderr, "[WSP] get done null=%d\\n", NullElementSetTest(OldObject, NullElementSet)?1:0); fflush(stderr);\n\t\t\tif (NullElementSetTest(OldObject, NullElementSet)) {')
rep('\t\t\tWSOP(Ops, WSOP_RELOBJ).MapActive(EmptyElement, OldObject);\n\n\t\t\tElement NewObject;\n\t\t\tWSOP(Ops, WSOP_NEWOBJ).MapActive(EmptyElement, NewObject);',
    '\t\t\tWSOP(Ops, WSOP_RELOBJ).MapActive(EmptyElement, OldObject);\n\t\t\tfprintf(stderr, "[WSP] rel done\\n"); fflush(stderr);\n\n\t\t\tElement NewObject;\n\t\t\tWSOP(Ops, WSOP_NEWOBJ).MapActive(EmptyElement, NewObject);\n\t\t\tfprintf(stderr, "[WSP] newobj done\\n"); fflush(stderr);')
rep('\t\t\t\tWSOP(Ops, WSOP_ADD).MapActive(Quality, NewObject);',
    '\t\t\t\tfprintf(stderr, "[WSP] add %u\\n", midI); fflush(stderr);\n\t\t\t\tWSOP(Ops, WSOP_ADD).MapActive(Quality, NewObject);')
rep('\t\t\t\tGetEleOrder(ParaPair, 0) |= Quality;\n\t\t\t\tGetEleOrder(ParaPair, 1) |= NewObject;\n\t\t\t\tSelectIntentionalityObjectFunction(ParaPair, UIntElement);',
    '\t\t\t\tfprintf(stderr, "[WSP] add done\\n"); fflush(stderr);\n\t\t\t\tGetEleOrder(ParaPair, 0) |= Quality;\n\t\t\t\tGetEleOrder(ParaPair, 1) |= NewObject;\n\t\t\t\tSelectIntentionalityObjectFunction(ParaPair, UIntElement);\n\t\t\t\tfprintf(stderr, "[WSP] sel done\\n"); fflush(stderr);')
rep('\t\t\t\tWSOP(Ops, WSOP_PUTMAT).MapActive(ParaPair, NewObject);',
    '\t\t\t\tWSOP(Ops, WSOP_PUTMAT).MapActive(ParaPair, NewObject);\n\t\t\t\tfprintf(stderr, "[WSP] putmat done\\n"); fflush(stderr);')
rep('\t\t\tGetEleOrder(ParaOrder, 2) &= NewObject;\n\t\t\tWSOP(Ops, WSOP_PUT).MapActive(ParaOrder, EES);',
    '\t\t\tGetEleOrder(ParaOrder, 2) &= NewObject;\n\t\t\tfprintf(stderr, "[WSP] pre eesput\\n"); fflush(stderr);\n\t\t\tWSOP(Ops, WSOP_PUT).MapActive(ParaOrder, EES);\n\t\t\tfprintf(stderr, "[WSP] eesput done\\n"); fflush(stderr);')

open(p,'wb').write(d.encode('utf-8'))
print('probes:', n)
