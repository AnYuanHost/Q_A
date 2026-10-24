import io

# ---- kernel-runtime-logic：SystemLogin/Logout 空洞容错 ----
p = '.devin/skills/kernel-runtime-logic/SKILL.md'
t = io.open(p, encoding='utf-8').read()
anchor = "- `SystemLogout` 按 ISID 连续区间逐 SI Get/Logout——区间内空洞或未注册 SI 会\n  throw Element(OrderOut)；菜单级清理应包 try/catch 保证注销步骤仍执行。"
new = anchor + """
- **`SystemLogin`/`SystemLogout` 已对区间空洞容错（已修）**：ISID 区间允许含
  缺失对象的 SI（如档案保留槽）。Login 改为**先读对象文件再注册键**——
  `OpenFstream` 失败/对象读失败 → 跳过该 SI 不中断区间；**顺序不可倒过来**：
  先 Login 键再 Logout 摘除会使下一次 Put 访问违例（Service_KRS 在
  offset+47 保留槽处实测崩溃于 524336）。Logout 对未注册 SI 逐条 try
  跳过。注意 `OpenFstream` 缺文件返回 false 不抛异常——必须显式查
  `is_open()` 再读，否则读到空流会注册进一个空对象。"""
assert anchor in t
t = t.replace(anchor, new)
io.open(p, 'w', encoding='utf-8').write(t)
print('kernel-runtime-logic updated')

# ---- kernel-service-protocol：kbase.objects 段基址质性 ----
p = '.devin/skills/kernel-service-protocol/SKILL.md'
t = io.open(p, encoding='utf-8').read()
anchor = "`kbase.objects` | `{context:UInt}`"
idx = t.find('| `kbase.objects`')
assert idx > 0
# 在 7.2 节尾部追加坑记录
anchor2 = "**C++ 中文字面量必须写 UTF-8 字节转义（已实测）**"
assert anchor2 in t
add = """**`kbase.objects` 的 ShowStream 质性必须按对象段基址构造（已修）**：曾用固定
`IntentionalitySuperIndex::ISIOffset + ShowStream`（内核 0x10000）查名，插件库对象
的 ShowStream 质性是其自身段基址+4（服务 0x80000+4=524292）→ 全部 name 为空。
正确写法：`GetUIntElement(UIntE) = (SI & 0xFFFF0000u) + ShowStream`——逐对象按
自身段构造。`kbase.list` 的入口名不受影响（入口对象恒在内核段）。

""" + anchor2
t = t.replace(anchor2, add)
io.open(p, 'w', encoding='utf-8').write(t)
print('kernel-service-protocol updated')

# ---- plugin-development：当前状态更新 ----
p = '.devin/skills/plugin-development/SKILL.md'
t = io.open(p, encoding='utf-8').read()
old = "- **遗留**：Bootstrap 库知识化接入；EES 通道稳定性；83+ 对象挂载完整性。"
new = """- **挂载完整性（已修 2026-10）**：`SystemLogin` 空洞容错修复后 118 对象全部
  物化进语境，`kbase.objects` 枚举完整（含 7 方案档案/Info/前后流图/四件套，
  名经段基址 ShowStream 查询显示）。前端知识库页可见全部脚本意向性对象。
- **遗留**：Bootstrap 库知识化接入；EES 通道稳定性；引擎线程偶发
  `SolutionReplaceKRSQuestionFlowMapFunction` SEH（启动时序竞争，非确定性，
  地址在 Service_Base.exe 内 0x61376 附近——exe 已开 GenerateMapFile 便于定位）。"""
assert old in t
t = t.replace(old, new)
io.open(p, 'w', encoding='utf-8').write(t)
print('plugin-development updated')
