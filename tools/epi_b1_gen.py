# -*- coding: utf-8 -*-
"""Generate B1 Epi_Sources_KRS spec: person/work/edition seed records.

B0 quality/type SIs are absolute (cross-KRS quality = bare SI on slot);
cross-KRS MATERIAL refs go through dataXref "<targetEntry> <targetSI>"
which also auto-registers the B1->B0 dependency on first use.
"""
import json, os

OFF = 0xD0000  # 851968
B0E = 65791    # B0 registry entry SI

# B0 relation SIs (from epi_b0_spec.json.manifest.json)
Q = {
    'of-type': 786462, 'stable-id': 786463, 'display-zh': 786464,
    'display-en': 786465, 'doc': 786466, 'original-term': 786467,
    'in-lang': 786468, 'applies-to': 786471, 'author-of': 786496,
    'has-status': 786487, 'period': 786490, 'version': 786492,
}
# B0 type SIs
T = {'person': 786445, 'work': 786446, 'source-loc': 786452,
     'citation': 786453}
# B0 enum SIs
L = {'en': 786507, 'de': 786517, 'sa': 786508, 'la': 786512, 'fr': 786518}
ST = {'draft': 786501, 'verified': 786503}

PERSONS = [
    ('hume', 'epi:person:hume', '大卫·休谟', 'David Hume',
     '1711-1776', 'British empiricist'),
    ('kant', 'epi:person:kant', '伊曼努尔·康德', 'Immanuel Kant',
     '1724-1804', 'German philosopher'),
    ('descartes', 'epi:person:descartes', '勒内·笛卡尔', 'René Descartes',
     '1596-1650', 'French rationalist'),
    ('gautama', 'epi:person:gautama', '乔答摩（足目）', 'Akṣapāda Gautama',
     'c. 2nd c. CE', 'Nyāya-sūtra author (traditional attribution)'),
    ('plato', 'epi:person:plato', '柏拉图', 'Plato',
     'c. 428-348 BCE', 'Ancient Greek philosopher'),
]

WORKS = [
    ('treatise', 'epi:work:treatise', '人性论', 'A Treatise of Human Nature',
     'hume', 'en', '1739-40'),
    ('enquiry', 'epi:work:enquiry', '人类理解研究',
     'An Enquiry concerning Human Understanding', 'hume', 'en', '1748'),
    ('cpr', 'epi:work:cpr', '纯粹理性批判', 'Kritik der reinen Vernunft',
     'kant', 'de', '1781/1787'),
    ('meditations', 'epi:work:meditations', '第一哲学沉思集',
     'Meditationes de Prima Philosophia', 'descartes', 'la', '1641'),
    ('nyayasutra', 'epi:work:nyayasutra', '正理经', 'Nyāyasūtra',
     'gautama', 'sa', 'c. 2nd c. CE'),
    ('theaetetus', 'epi:work:theaetetus', '泰阿泰德篇', 'Theaetetus',
     'plato', 'grc', 'c. 369 BCE'),
]

# (id, name, work_id, locator, note) — edition/location records
LOCS = [
    ('treatise-selbybigge', 'epi:loc:treatise-selbybigge', 'treatise',
     'Selby-Bigge/Nidditch edition, Oxford', 'standard scholarly edition'),
    ('cpr-kemp-smith', 'epi:loc:cpr-kemp-smith', 'cpr',
     'Kemp Smith translation, Macmillan 1929', 'standard English translation'),
    ('nyayasutra-vatsyayana', 'epi:loc:nyayasutra-vatsyayana', 'nyayasutra',
     'with Vātsyāyana bhāṣya', 'standard commentary edition'),
]


def main():
    objects, puts = [], []

    def base(gid, name, t_si, zh, en, status='draft'):
        objects.append({'id': gid, 'name': name})
        puts.append({'obj': name, 'q': Q['of-type'],
                     'dataXref': '%d %d' % (B0E, t_si)})
        puts.append({'obj': name, 'q': Q['display-zh'], 'data': zh})
        if en:
            puts.append({'obj': name, 'q': Q['original-term'], 'data': en})
        puts.append({'obj': name, 'q': Q['stable-id'], 'data': name})
        puts.append({'obj': name, 'q': Q['has-status'],
                     'dataXref': '%d %d' % (B0E, ST[status])})

    for gid, name, zh, en, dates, doc in PERSONS:
        base(gid, name, T['person'], zh, en)
        puts.append({'obj': name, 'q': Q['doc'],
                     'data': '%s | %s' % (dates, doc)})

    for gid, name, zh, en, person, lang, year in WORKS:
        base(gid, name, T['work'], zh, en)
        puts.append({'obj': name, 'q': Q['author-of'],
                     'dataSI': 'epi:person:%s' % person})
        puts.append({'obj': name, 'q': Q['in-lang'],
                     'dataXref': '%d %d' % (B0E, L.get(lang, L['en']))})
        puts.append({'obj': name, 'q': Q['doc'], 'data': year})

    for gid, name, work, loc, note in LOCS:
        base(gid, name, T['source-loc'], loc, '')
        puts.append({'obj': name, 'q': Q['doc'], 'data': note})
        puts.append({'obj': name, 'q': Q['applies-to'],
                     'dataSI': 'epi:work:%s' % work})

    # applies-to quality SI (B0) needed for loc->work link
    spec = {
        'lib': {'name': '认识论来源知识库',
                'folder': '..\\..\\KRS\\Epi_Sources_KRS', 'offset': OFF},
        'objects': objects,
        'puts': puts,
    }
    out = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                       'epi_b1_spec.json')
    json.dump(spec, open(out, 'w', encoding='utf-8'),
              ensure_ascii=False, indent=1)
    print('%s objects=%d puts=%d' % (out, len(objects), len(puts)))


if __name__ == '__main__':
    main()
