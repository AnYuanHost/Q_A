#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Rewrite the chain-repair block in KRS_PollingDrivenZero.cpp.

The old trigger was "nothing dispatched this round AND a full-arena state scan
finds a Tractable node". That fires on a busy queue (the head is simply waiting
for its predecessor), and each firing reseats the tractable head from address
order - measured as trF jumping 1 -> 0 -> 8 -> 2 with no node having run.

The new trigger is damage: the head or tail pointer names something that is not
a usable chain node (out of range, empty slot, freed slot). Waiting is not
damage and must never trigger a rebuild.

Done from a file rather than an inline heredoc because the source contains
"\\n" inside string literals, and a heredoc turns those into real newlines.
"""
import io
import sys

PATH = r'D:\AGI\Q_A\AI0001\Q_A\KRS_Base\h.cpp\KRS_PollingDrivenZero.cpp'

BEGIN = '\t\t// 链修复：本趟零派单但全图扫描发现 state==QN_Tractable 节点'
END = '\t\t\tchain_fix_done:;\n'

NEW = r'''		// Chain repair, triggered by DAMAGE only.
		//
		// The previous trigger was "nothing dispatched this round AND a
		// full-arena state scan finds a Tractable node". That is not damage:
		// a busy queue looks exactly the same - the head is waiting on its
		// predecessor, so nothing dispatches. Every such round reseated the
		// tractable head in address order, which was measured as trF jumping
		// 1 -> 0 -> 8 -> 2 -> 11 with no node ever having run, and as the
		// head being pulled back onto a node that was still parked.
		//
		// A rebuild is only justified when the head or tail names something
		// that cannot be walked: out of range, an empty slot, or a slot whose
		// next/last words are gone. Those are the conditions that actually
		// make the chain unreadable; a waiting node is readable and correct.
		if (PDZAllotted == 0) {
			PDZLastActiveStage = 24;
			Element& FEOrd = GetEleOrder(*PDZQFMMap, QFM_FEAddress);
			Element& QOrd = GetEleOrder(*PDZQFMMap, QFM_Order);
			Element& QP = GetEleOrder(*PDZQFMMap, QFM_Parameter);
			unsigned int QEnd = GetUIntElement(GetEleOrder(QP, QFM_End));
			unsigned int QPSize = GetUIntElement(GetEleOrder(QP, QFM_PageSize));
			if (QPSize == 0) QPSize = 1;
			if (QEnd > 0x1000000u) QEnd = 0x1000000u;

			// Is this address a node we could actually walk?
			auto ChainNodeUsable = [&](unsigned int Addr) -> bool {
				if (Addr == UINT_MAX) return false;			// no such pointer
				if (Addr >= QEnd) return false;				// out of range
				unsigned int Pg = Addr / QPSize;
				if (Pg >= GetEleOrderSize(QOrd)) return false;
				Element& Page = GetEleOrder(QOrd, Pg);
				if (!ElementOrderSetTest(Page, ElementOrderSet)) return false;
				if (Addr % QPSize >= GetEleOrderSize(Page)) return false;
				Element& Node = GetEleOrder(Page, Addr % QPSize);
				if (NullElementSetTest(Node, NullElementSet)) return false;
				if (!ElementOrderSetTest(Node, ElementOrderSet)) return false;
				return GetEleOrderSize(Node) > NextAddress;
			};

			unsigned int HeadF = GetUIntElement(GetEleOrder(FEOrd, QFM_TractableF));
			unsigned int TailE = GetUIntElement(GetEleOrder(FEOrd, QFM_TractableE));
			// A head of UINT_MAX means "the chain holds nothing" - that is a
			// real state, not damage, so it is not a trigger either. Damage is
			// a pointer that is not UINT_MAX and still cannot be walked.
			bool Damaged = false;
			if (HeadF != UINT_MAX && !ChainNodeUsable(HeadF)) Damaged = true;
			if (TailE != UINT_MAX && !ChainNodeUsable(TailE)) Damaged = true;
			// Head and tail disagreeing about emptiness is also damage: one end
			// says "chain is empty", the other names a node.
			if (!Damaged &&
				((HeadF == UINT_MAX) != (TailE == UINT_MAX))) Damaged = true;

			if (Damaged) {
				unsigned int PrevAddr = UINT_MAX;
				unsigned int FirstAddr = UINT_MAX;
				unsigned int FoundCnt = 0;
				for (unsigned int ScanI = 0; ScanI < QEnd; ScanI++) {
					unsigned int SPg = ScanI / QPSize;
					if (SPg >= GetEleOrderSize(QOrd)) break;
					Element& SPage = GetEleOrder(QOrd, SPg);
					if (!ElementOrderSetTest(SPage, ElementOrderSet) ||
						ScanI % QPSize >= GetEleOrderSize(SPage)) break;
					Element& SNode = GetEleOrder(SPage, ScanI % QPSize);
					unsigned int SState = 0;
					// 链成员全态保留：Tractable 链合法承载
					// Tractable/Wait/Success（RemoveNode default 分支即按
					// 此判定脱链）。只回挂 QN_Tractable 会把在飞 Wait 与
					// 待晋升 Success 节点逐出链。
					if (!SafeReadQuestionNodeState(SNode, SState) ||
						(SState != QN_Tractable && SState != QN_Wait &&
							SState != QN_Success)) {
						continue;
					}
					Element& SLast = GetEleOrder(SNode, LastAddress);
					Element& SNext = GetEleOrder(SNode, NextAddress);
					if (SLast.KeySpace == nullptr || SNext.KeySpace == nullptr ||
						SLast.Size != sizeof(unsigned int) ||
						SNext.Size != sizeof(unsigned int)) {
						continue;
					}
					GetUIntElement(SLast) = PrevAddr;
					GetUIntElement(SNext) = UINT_MAX;
					if (PrevAddr != UINT_MAX) {
						unsigned int PPg = PrevAddr / QPSize;
						Element& PNode = GetEleOrder(GetEleOrder(QOrd, PPg),
							PrevAddr % QPSize);
						GetUIntElement(GetEleOrder(PNode, NextAddress)) = ScanI;
					}
					if (FirstAddr == UINT_MAX) FirstAddr = ScanI;
					PrevAddr = ScanI;
					FoundCnt++;
				}
				fprintf(stderr, "[CHNREB] qfm=%p n=%u first=%u last=%u headF=%u tailE=%u\n",
					(void*)PDZQFMMap->KeySpace, FoundCnt, FirstAddr, PrevAddr,
					HeadF, TailE);
				fflush(stderr);
				if (FoundCnt != 0) {
					GetUIntElement(GetEleOrder(FEOrd, QFM_TractableF)) = FirstAddr;
					GetUIntElement(GetEleOrder(FEOrd, QFM_TractableE)) = PrevAddr;
				}
			}
		}

'''

with open(PATH, 'rb') as f:
    src = f.read().decode('utf-8', 'replace')

i = src.index(BEGIN)
j = src.index(END, i) + len(END)

out = src[:i] + NEW + src[j:]
with open(PATH, 'wb') as f:
    f.write(out.encode('utf-8'))

print('rewritten, block %d -> %d bytes' % (j - i, len(NEW)))