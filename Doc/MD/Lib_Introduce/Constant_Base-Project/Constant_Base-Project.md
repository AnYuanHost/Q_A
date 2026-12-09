# Constant_Base-Project

## 归属与桥接架构

- **对应知识库**：Constant_KRS（常量知识库，私域偏移 0x070000，入口 65618）
- **动态库与转发机制**：Constant_Base.dll（经 SvcPMapTable / SvcUmsFwdTable 同模块安全转发）

## 映射集完备性评估

覆盖 Q_A 元素体系全部 6 种基础字面量形态（String 字节流、UInt 无符号整型、SuperIndex 变长超索引、Bool 布尔值、Empty 空占位、8Bit 系统引用槽），构成向任意目标语境（SubEES）幂等注册常量的最小完备原语基；复杂复合常量均可通过这 6 条原语加 E_S_M 序构造组合表达，无需扩张冗余映射。

## 导出原语清单（共 6 项）

| 映射名 | 定义域集合 | 值域集合 | 核心职责 |
| --- | --- | --- | --- |
| [`ConstantLoginString`](./Constant_Base/ConstantLoginString.md) | `ElementOrderSet` | `UIntSet` | 向目标语境幂等登录并写入 UTF-8/字节流常量副本 |
| [`ConstantLoginUInt`](./Constant_Base/ConstantLoginUInt.md) | `ElementOrderSet` | `UIntSet` | 向目标语境幂等登录并写入 32 位无符号整型（UInt）常量 |
| [`ConstantLoginSuperIndex`](./Constant_Base/ConstantLoginSuperIndex.md) | `ElementOrderSet` | `UIntSet` | 向目标语境幂等登录并写入变长超索引（SuperIndex）常量 |
| [`ConstantLoginBool`](./Constant_Base/ConstantLoginBool.md) | `ElementOrderSet` | `UIntSet` | 向目标语境幂等登录并写入布尔（Bool）常量 |
| [`ConstantLoginEmpty`](./Constant_Base/ConstantLoginEmpty.md) | `ElementOrderSet` | `UIntSet` | 在目标语境预注册空占位项（仅建键不赋非空值） |
| [`ConstantLogin8Bit`](./Constant_Base/ConstantLogin8Bit.md) | `ElementOrderSet` | `UIntSet` | 向总环境检索器的 8Bit 系统引用子检索器（SI=0）写入单字节/引用槽 |
