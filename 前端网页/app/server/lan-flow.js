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
  return engine.buildFlow(lan);
}

module.exports = { build };
