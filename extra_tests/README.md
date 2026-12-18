# 额外测试样例

这里补充了 27 个 Y86-64 测试用例，用来覆盖原 `test/` 中没有涉及到的边界情况。
原始 `test/` 与 `answer/` 保持不动；每个用例的期望结果由独立实现的 Y86-64
顺序模拟器生成，没有使用 `cpu.c` 的输出作为答案。`expected/` 是本地生成的
标准答案，不随仓库提交；仓库里提交的是 `.yo` 用例和运行脚本。

运行方式（需要本地保留 `expected/`，仓库里不提交它）：

```sh
make test-extra
# 或者
python3 extra_tests/run_extra_tests.py --bin ./cpu
# 只跑某几个：
python3 extra_tests/run_extra_tests.py --bin ./cpu --case of-subq --case adr-fetch
```

## 覆盖范围

| 用例 | 重点 |
| --- | --- |
| `of-addq` | `addq` 有符号溢出时的 OF/SF/ZF 及 `jg` |
| `of-subq` | `subq` 向正方向溢出（`INT64_MIN - 1`），`jl` 的 SF^OF |
| `of-subq-neg` | `subq` 向负方向溢出（`INT64_MAX - (-1)`），`jge` 的 SF^OF |
| `of-logic` | `andq` 必须清除先前 `addq` 置起的 OF |
| `cc-non-alu` | 非 ALU 指令不修改条件码 |
| `cmov-zf` | ZF=1 时六个 `cmovXX` 的取舍 |
| `cmov-sf` | SF=1、OF=0 时六个 `cmovXX` 的取舍 |
| `jcc-zf` | ZF=1、SF^OF=0 时的六种条件跳转 |
| `jcc-sf` | ZF=0、SF^OF=1 时的六种条件跳转 |
| `jcc-of` | ZF=0、SF^OF=0 时的六种条件跳转 |
| `jcc-zf-of` | ZF=1、SF^OF=1（`INT64_MIN + INT64_MIN = 0`）时的条件跳转 |
| `alu-wrap` | `addq`/`subq` 的 64 位回绕及逻辑指令清零 OF |
| `memory-endian` | 8 字节小端存储与非对齐读回 |
| `negative-disp` | 负位移立即数的符号扩展 |
| `stack-roundtrip` | `pushq`/`popq` 往返及 SP 恢复 |
| `nested-call` | 多层 `call`/`ret` 与非零栈 |
| `sum-loop` | 循环、条件跳转、SP 无关寄存器运算 |
| `invalid-opcode` | 非法 icode `0xC0` 触发 INS |
| `invalid-alu-ifun` | OPq 的非法 ifun 触发 INS |
| `invalid-reg` | 需要寄存器处出现 `RNONE` 触发 INS |
| `adr-store` | 向地址 8192 写内存触发 ADR |
| `adr-load` | 从地址 8192 读内存触发 ADR，且写回仍执行 |
| `adr-call` | SP=0 时 `call` 写栈触发 ADR，SP 已递减 |
| `adr-ret` | SP=8192 时 `ret` 读栈触发 ADR，SP 已递增 |
| `adr-fetch` | 跳到地址 8192 后取指触发 ADR |
| `adr-fetch-partial` | 位于 8191 的 2 字节指令只取到第 1 字节 |
| `adr-boundary` | 8184 处 8 字节访问合法，跨到 8192 非法 |

每个 `.yo` 文件的第一行是说明，其余行保留了汇编文本，方便对照。
