---
name: kernel-service-protocol
description: Q_A 内核与前端之间的服务数据交换协议——交换目录文件布局、TLV 类型包编码、请求/响应语义、原子认领与防重放规则。实现位于 Service_Base/h.cpp/Service.cpp。
---

# kernel-service-protocol —— 前后端交互数据文件格式

> 实现代码：`Service_Base/h.cpp/Service.cpp`；导出映射见 `Service.h`。
> 本文档是协议的唯一权威定义；改协议先改这里。

## 1. 交换模型：目录 + 文件

内核与前端不共享内存，走**文件交换目录**。默认目录：

```
KRS\Service_Exchange\
    requests\      前端 → 内核（请求文件 *.req）
    responses\     内核 → 前端（响应文件 *.rsp）
```

- `ServiceRequestNext`/`ServiceRespond` 的目录参数为空元素时用此默认路径。
- 目录不存在时由服务侧逐级创建（`CreateDirectoryA` 不建中间目录，必须逐级）。
- 工作目录约定：可执行文件在 `<repo>\x64\<Config>` 下运行，`..\..` 即仓库根。

## 2. 文件帧（8 字节头 + TLV 载荷）

| 偏移 | 字段 | 值 |
|---|---|---|
| 0 | u32 Magic | 请求 `0x51535251`（"QSRQ"），响应 `0x51535250`（"QSRP"） |
| 4 | u32 Version | 当前 `1` |
| 8 | TLV 载荷 | 单个类型包，见 §3 |

文件命名：
- 请求 `requests\<seq>.req`——`seq` 为十进制无符号整数，**前端必须保证单调递增**（服务侧取序号最小者）。
- 响应 `responses\<seq>.rsp`——`seq` 与请求一致（回显关联键）。

## 3. TLV 载荷：类型包（TypedPackage）

类型包 = 递归自描述结构。**元素侧等价物**为 `Order[2] {类型码 UInt, 内容元素}`，由 `ServicePack` 构造。

线上字节格式（全部小端 u32）：

```
[ u8 Tag ] [ 类型相关负载 ]
```

| Tag | 名称 | 负载格式 |
|---|---|---|
| 0x00 | Empty | 无负载 |
| 0x01 | Bool | `u8`（0/1） |
| 0x02 | UInt | `u32` |
| 0x03 | Stream | `u32 长度` + 原始字节（约定含 NUL 结尾，读取时容忍无 NUL） |
| 0x04 | Order | `u32 子项数` + 子项×N（**每个子项必须是完整类型包**，不允许裸元素） |

> 已验证的坑：Order 子项若放裸 `Order[2]{名包,值包}`（未包类型包）会被编码器按
> `PackageType` 读其 [0] 当类型码 → 序偶内容被静默丢弃。构造 params 序偶时
> 必须对每个 `{名包,值包}` 再做一层 `ServicePack(4, ...)`。

## 4. 请求语义

请求根 = `TagOrder` 包，内容为 `Order[3]`：

| 槽 | 含义 | 类型包 |
|---|---|---|
| [0] | seq 序列号 | `TagUInt` |
| [1] | op 操作名 | `TagStream`（如 `service.ping`） |
| [2] | params 参数表 | `TagOrder`，内容 = 序偶包序：`Order[N]{ Pair包 }`，每个 Pair包 = `TagOrder{ Order[2]{名包(TagStream), 值包(任意)} }` |

### 4.1 内置操作（op）

| op | params | 响应 payload |
|---|---|---|
| `service.ping` | — | `TagStream` `"pong"` |
| `service.echo` | 任意 | `TagOrder`：params 原样回显 |
| `service.shutdown` | — | `TagStream` `"bye"`，随后引擎置退出标志 |
| 其他 | — | ok=false，err=`unknown_op`，payload=op 回显 |

### 4.2 字段访问

`ServiceField {请求包, 名}`：
- 保留名：`seq`/`op`/`params` → 根序对应槽的**内容元素**。
- 其余名在 params 序偶表按名匹配，返回值包的内容元素（Order 值返回其类型包序）。

## 5. 响应语义

响应根 = `TagOrder` 包，内容 `Order[4]`：

| 槽 | 含义 |
|---|---|
| [0] | seq（回显请求 seq） |
| [1] | ok Bool 包 |
| [2] | payload 类型包 |
| [3] | err Stream 包 |

`ServiceResponseMake {ok, 载荷类型包, err流}` 直接产出可交给 `ServiceRespond` 的
Order[3]{ok,payload,err}（seq 由 `ServiceRespond` 从请求包 [0] 自取并入帧）。

## 6. 文件生命周期（原子性/幂等）

```
前端写：   <seq>.req.tmp → 改名单 <seq>.req     （先写后改，内核只见完整文件）
内核认领： 扫描 *.req → 取 seq 最小 → 读+解码 → 立即删除文件
内核响应： <seq>.rsp.tmp → 改名单 <seq>.rsp     （MoveFileEx REPLACE_EXISTING）
前端读：   按 seq 匹配响应；超时未出现视为失败
```

- 认领即删除：同 seq 不会处理两次；解析失败的文件隔离为 `.bad`（不阻塞后续）。
- 响应 `.tmp→.rsp` 改名保证前端永远不会读到半截文件。
- 重复运行的请求不产生重复响应：响应覆盖写同名 `.rsp`。

## 7. 脚本侧使用（导出映射）

| 映射 | Domain | Range |
|---|---|---|
| `ServicePack` | {类型码 UInt, 内容} | 类型包 |
| `ServiceEncode` | {类型包} | TLV 流（无帧头） |
| `ServiceDecode` | {TLV 流} | 类型包 |
| `ServiceRequestNext` | {目录流, 超时ms UInt} | Order[3]{命中Bool, 请求包, 路径流} |
| `ServiceRespond` | {目录流, 请求包, 响应序} | Bool |
| `ServiceField` | {请求包, 名} | 内容元素 |
| `ServiceFieldEq` | {请求包, 名, 期望流} | Bool（op 路由） |
| `ServiceOrderItem` | {序, UInt下标} | 子元素深拷贝 |
| `ServiceResponseMake` | {ok Bool, 载荷包, err流} | 响应序 Order[3] |
| `ServiceOr`/`ServiceAnd`/`ServiceNot` | Bool 组合 | Bool |

脚本参考：`KRS\Data\KRS_Solution\ServiceInspireLoop.lan/.pi`
（轮询+路由+自再入）与 `ServicePing/Echo/Default/Shutdown` 处理器。

## 8. 版本与错误

- 帧头 Version=1；未知版本/Magic → 请求隔离 `.bad`，响应由前端丢弃。
- 单文件上限：实现侧未设硬限，建议 ≤ 1 MiB；超限风险在注释中保留。
- 前端 SDK 约定（与 `前端网页/app` HTTP API 对齐）：REST 包 `{ok, data|error}`，
  SSE `data:{plugin,topic,payload}` ——文件协议字段名与之一致（ok/err/payload/seq/op）。
