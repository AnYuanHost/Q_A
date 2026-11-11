/**
 * .lan → 分层问答流图（共享模块）
 *
 * 供 flow-preview（可视化）与 script-runner（模拟执行）共用，避免两份解析漂移。
 * 分层规则：
 *   - 每个 `{ }` 图块独立成图；
 *   - 图内按源码行号还原顺序：普通节点各占一层，`[]` 并行块整体占一层；
 *   - 相邻层全连接（并行组与前后全连接）。
 */
'use strict';

const engine = require('../web/js/lan-toolkit.js');

function build(lan) {
  const p = engine.parse(String(lan || ''));
  const nodes = [];
  const edges = [];
  const graphs = [];

  p.graphs.forEach((g, gi) => {
    const items = [
      ...g.nodes.map((n) => ({ type: 'node', startLine: n.startLine, node: n })),
      ...g.parallels.map((par) => ({ type: 'parallel', startLine: par.startLine, nodes: par.nodes })),
    ].sort((a, b) => a.startLine - b.startLine);

    // `][` 与 `]`换行`[` 都是同一并行构造的兄弟分支（parser 按段拆成
    // 多个 parallel 对象）——相邻 parallel 项合并为一个构造段。
    // 内核语义：分支内裸节点串行（各占一层），兄弟分支并行展开；
    // 构造整体占 max(分支深度) 层，各分支首节点共享构造输入链、
    // 尾节点合并为构造输出链（见 solution-script-writing skill §19）。
    const sections = [];
    items.forEach((it) => {
      const last = sections[sections.length - 1];
      if (it.type === 'parallel' && last && last.type === 'parsec') {
        last.branches.push(it.nodes);
      } else {
        sections.push(it.type === 'parallel'
          ? { type: 'parsec', startLine: it.startLine, branches: [it.nodes] }
          : { type: 'node', startLine: it.startLine, node: it.node });
      }
    });

    const layers = [];
    let seq = 0;
    const addNode = (n, li, kind) => {
      const id = `${gi}-${seq++}`;
      nodes.push({
        id, graph: gi, layer: li, kind,
        label: n.segments[0] || '—',
        domain: n.segments[1] || '',
        range: n.segments[2] || '',
        state: n.segments[3] || '',
        line: n.startLine,
      });
      (layers[li] = layers[li] || []).push(id);
      return id;
    };

    let cursor = 0;      // 层游标
    let frontier = [];   // 上一前沿节点 id：串行节点=[id]；并行构造=各分支尾
    for (const sec of sections) {
      if (sec.type === 'node') {
        const id = addNode(sec.node, cursor, 'node');
        for (const f of frontier) edges.push({ from: f, to: id });
        frontier = [id];
        cursor++;
      } else {
        let depth = 0;
        const tails = [];
        for (const branch of sec.branches) {
          depth = Math.max(depth, branch.length);
          let prevInBranch = null;
          branch.forEach((n, i) => {
            const id = addNode(n, cursor + i, 'parallel');
            if (prevInBranch) edges.push({ from: prevInBranch, to: id });
            else for (const f of frontier) edges.push({ from: f, to: id });
            prevInBranch = id;
          });
          if (prevInBranch) tails.push(prevInBranch);
        }
        frontier = tails;
        cursor += depth;
      }
    }

    graphs.push({ index: gi, startLine: g.startLine, layers, parallelCount: g.parallels.length });
  });

  return { nodes, edges, graphs, consts: p.consts.length, problems: p.problems };
}

module.exports = { build };
