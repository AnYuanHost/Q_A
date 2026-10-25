# -*- coding: utf-8 -*-
p = 'Service_Base/h.cpp/ServiceDaemon.cpp'
lines = open(p, 'rb').read().decode('utf-8').replace('\r\n', '\n').split('\n')
BS = chr(92); NL = BS + 'n'
# 找 SvcWsReloadContext 体
start = next(i for i, l in enumerate(lines) if 'void SvcWsReloadContext' in l)
end = next(i for i in range(start, len(lines)) if lines[i].rstrip() == '}' and i > start + 10)
out = lines[:start]
for i in range(start, end + 1):
    l = lines[i]
    if 'ReadElementEnvironmentSearcherFunction(Para3, ObjEle);' in l:
        out.append('\t\t\tfprintf(stderr, "[RLD] pre live read' + NL + '"); fflush(stderr);')
        out.append(l)
        out.append('\t\t\tfprintf(stderr, "[RLD] live read ok' + NL + '"); fflush(stderr);')
        continue
    if 'catch (Element&) {' in l and i < start + 40:
        out.append('\t\t\tfprintf(stderr, "[RLD] live read THROW' + NL + '"); fflush(stderr);')
        out.append(l)
        continue
    if 'HaveLive = true;' in l:
        out.append(l)
        out.append('\t\t\t\tfprintf(stderr, "[RLD] havelive' + NL + '"); fflush(stderr);')
        continue
    if 'SystemLogoutIntentionalitySuperIndexDictionariesFunction(P2, EES);' in l:
        out.append('\t\t\tfprintf(stderr, "[RLD] pre syslogout' + NL + '"); fflush(stderr);')
        out.append(l)
        out.append('\t\t\tfprintf(stderr, "[RLD] syslogout ok' + NL + '"); fflush(stderr);')
        continue
    if 'if (SvcWsIsidFromFile(Folder, Offset, NewIsid)) {' in l:
        out.append(l)
        out.append('\t\tfprintf(stderr, "[RLD] isid from file ok' + NL + '"); fflush(stderr);')
        continue
    if 'SystemLoginIntentionalitySuperIndexDictionariesFunction(P2, EES);' in l:
        out.append('\t\t\tfprintf(stderr, "[RLD] pre syslogin' + NL + '"); fflush(stderr);')
        out.append(l)
        out.append('\t\t\tfprintf(stderr, "[RLD] syslogin ok' + NL + '"); fflush(stderr);')
        continue
    out.append(l)
out += lines[end + 1:]
# 末尾补 else 分支探针（IsidFromFile 失败）
src = '\n'.join(out)
marker = '''			ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, NewIsid);
		}
	}'''
if marker in src:
    src = src.replace(marker, '''			ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, NewIsid);
		}
		else {
			fprintf(stderr, "[RLD] isid from file FAIL''' + NL + '''"); fflush(stderr);
		}
	}''', 1)
    out = src.split('\n')
open(p, 'wb').write('\n'.join(out).encode('utf-8'))
print('ok, range', start, end)
