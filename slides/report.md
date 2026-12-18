# Y86-Simulator 实验报告

林诗航 24300240228

### 0. `make test` 运行结果截图

![test_result](test_result.png)

### 1. 指令分类（用自己的语言来说）

![SEQ](SEQ.png)

尽管指令分类的标准有很多种，但是事实上在实现 CPU 时，可以明显的分为不需要访存的，需要访存的但是仅操作栈，需要访存的但是任意访存，`halt` 与 `nop` 较特殊，因此再划一类。

事实上可以按照有没有立即数再分一轮，但是太麻烦了，代码实现上差别不大。

下文使用课本记法 `Mx[p]` 表示从 p 开始的 x 字节内存，`R[x]` 表示第 x 个寄存器，以及 `SP` `PC` 直接代表栈顶指针以及当前指令地址。

由于取值阶段完全就是各 `icode` 各取所需的 `ifun` `rA` `rB` 与立即数 `valC`，各自更新 `valP`，判掉非法访存，然后判掉 `ifun` 与 `rA` `rB` 不合法的情况，因此省略。

##### 1. `halt` `nop`

`halt` 与 `nop` 都是在取指阶段判一下 `ifun` 就结束了，然后 `halt` 时在取指阶段末尾设置状态为 `HLT` 即可，`nop` 也就只剩下 `PC = valP`。

##### 2. 不需要访存

- `rrmovq`, `cmovXX`
- `irmovq`
- `addq`, `subq`, `andq`, `xorq`
- `jmp`, `jXX` (甚至不需要访问除了 `PC` 的寄存器)

| 环节 | `rrmovq`, `cmovXX` | `irmovq` | `addq`, `subq`, `andq`, `xorq` | `jmp`, `jXX` |
| --- | --- | --- | --- | --- |
| 译码 | `valA = R[rA]` <br> ` ` | | `valA = R[rA]` <br> `valB = R[rB]` | |
| 执行 | `valE = 0 + valA` <br> 用 `ifun` 更新 `cnd` | `valE = 0 + valC` <br> ` ` | `valE = valB OP valA` <br> 设置条件码 | <br> 用 `ifun` 更新 `cnd` |
| 写回 | `if (cnd) R[rB] = valE` | `R[rB] = valE` | `R[rB] = valE` | |
| 更新 | `PC = valP` | `PC = valP` | `PC = valP` | `PC = cnd ? valC : valP` |

根据硬件构造，寄存器、立即数不能直接写回寄存器，须经过 ALU，`0 + valA` 的写法体现硬件上的顺序。

##### 3. 需要访存，仅操作栈

- `call`
- `ret`
- `pushq`
- `popq`

| 环节 | `call` | `ret` | `pushq` | `popq` |
| --- | --- | --- | --- | --- |
| 译码 |  <br> `valB = SP` | `valA = SP` <br> `valB = SP` | `valA = R[rA]` <br> `valB = SP` | `valA = SP` <br> `valB = SP` |
| 执行 | `valE = valB - 8` | `valE = valB + 8` | `valE = valB - 8` | `valE = valB + 8` |
| 访存 | `M8[valE] = valP` | `valM = M8[valA]` | `M8[valE] = valA` | `valM = M8[valE]` |
| 写回 | <br> `SP = valE` | <br> `SP = valE` | <br> `SP = valE` | `R[rA] = valM` <br> `SP = valE` |
| 更新 | `PC = valC` | `PC = valM` | `PC = valP` | `PC = valP` |

`call` `pushq` 与 `ret` `popq` 这两个组合内做的事情比较类似。

值得注意的是 `ALU B` 只能用寄存器堆读出，那么 `valB = SP`，`ALU A` 为常数 8，但是 `valB` 不能直接访存，因此 `valA = SP`，因此 `ret` 与 `popq` 会使用 `valA = valB = SP`。

##### 4. 需要访存，任意访存

- `rmmovq`
- `mrmovq`

| 环节 | `rmmovq` | `mrmovq` |
| --- | --- | --- |
| 译码 | `valA = R[rA]` <br> `valB = R[rB]` | <br> `valB = R[rB]` |
| 执行 | `valE = valB + valC` | `valE = valB + valC` |
| 访存 | `M8[valE] = valA` | `valM = M8[valE]` |
| 写回 | | `R[rA] = valM` |
| 更新 | `PC = valP` | `PC = valP` |

### 2. 描述在实现过程中，有什么印象深刻的地方？

1. 寄存器 `%r15` 的处理方法，由于我在大二下学期学过逆向工程原理，所以对 ARM64 比较熟悉，ARM64 有恒零寄存器 `xzr`；但是不清楚本次 `Y86-64` 对这种的处理方法，CS:APP 仅说明这个寄存器不存在，但是 CPU 结构体的定义为 `uint64_t reg[16]`，因此我不知道该怎么处理 `reg[15]` 或者，于是我干脆将其视为恒零，象征性的在译码阶段开头与写回阶段末尾将 `reg[15]` 初始化为 0，并且在取指阶段严格判定哪个 `rA` `rB` 应该为 `F`，哪些不能。

2. 我绝大部分时间事实上花在看仓库已有的代码以及在查询取指阶段的判定规则上，课本以及那个单页 pdf 仅说明 ifun 为多少的时候对应什么，而没有说明不对应就是 `INS = Invalid Instruction`，而且我不清楚 `nop` `halt` 这种指令的 ifun 不为 0 的时候应该如何处理，在搜索无果后选择直接借助 Deepseek 查找。写取指阶段的时候也在想如何精简代码（虽然听起来比较没必要）

3. 我不知道 cpu 的初始化是怎么样的，课本与 pdf 文档没有讲，因此我在取指阶段将 `rA` `rB` 初始化为 `RNONE`，将立即数 `valC` 初始化为 `0`；在译码阶段将 `valA` `valB` 初始化为 `0` 等等。

4. 我有点忘了 `zf` `sf` `of` 这三个条件码寄存器是在什么指令什么阶段更新的，也不知道 `cpu->cnd` 需不需要每周期都初始化；最终在课本中发现 `zf` `sf` `of` 仅在 `I_ALU` 时更新，其他情况不清零，且只有在加法减法的时候更新 `of`；而 `cpu->cnd` 是在每周期初始化为 0，在 `I_RRMOVQ` 与 `I_JMP` 的时候才用 `ifun` 更新 `cnd`。

5. `valA = valB = SP` 并非多此一举：值得注意的是 `ALU B` 只能用寄存器堆读出，那么 `valB = SP`，`ALU A` 为常数 8，但是 `valB` 不能直接访存，因此 `valA = SP`，因此 `ret` 与 `popq` 会使用 `valA = valB = SP`。


### 3. 讲解 `abs-asum-jmp.yo` 的功能与控制流

功能即计算整个整型数组的每个数的绝对值之和；功能上与 `abs-asum-cmov.yo` 一致；但是 `jmp` 使用条件跳转，`cmov` 使用条件寄存器赋值。

```
# Execution begins at address 0
	.pos 0
	irmovq stack, %rsp  	# Set up stack pointer
	call main		# Execute main program
	halt			# Terminate program

# Array of 4 elements
	.align 8
array:	.quad 0x0000000d000d000d
	.quad 0xffffff3fff3fff40  # -0x000000c000c000c0
	.quad 0x00000b000b000b00
	.quad 0xffff5fff5fff6000  # -0x0000a000a000a000

main:	irmovq array,%rdi
	irmovq $4,%rsi
	call absSum		# absSum(array, 4)
	ret
/* $begin abs-sum-jmp-ys */
# long absSum(long *start, long count)
# start in %rdi, count in %rsi
absSum:
	irmovq $8,%r8           # Constant 8
	irmovq $1,%r9	        # Constant 1
	xorq %rax,%rax		# sum = 0
	andq %rsi,%rsi		# Set condition codes
	jmp  test
loop:
	mrmovq (%rdi),%r10	# x = *start
	xorq %r11,%r11          # Constant 0
	subq %r10,%r11		# -x
	jle pos			# Skip if -x <= 0
	rrmovq %r11,%r10	# x = -x
pos:
	addq %r10,%rax          # Add to sum
	addq %r8,%rdi           # start++
	subq %r9,%rsi           # count--
test:
	jne    loop             # Stop when 0
	ret
/* $end abs-sum-jmp-ys */

# The stack starts here and grows to lower addresses
	.pos 0x200
stack:
```

从地址 0 进入程序，然后调用 `main`；`main` 将第一参数 `%rdi` 设为数组指针，第二参数 `%rsi` 设为元素个数，然后调用 `absSum`；

将 `%r8` `%r9` 定为常数，初始化返回值 `%rax` 为 0，然后以数组元素个数初始化条件码，随后无条件跳转至 `test`，若个数不为 0，通过条件跳转进入循环。

从数组取值 `x`，通过算术操作 `subq` 得到 `0 - x` 的条件码，`jle` 即若 `0 <= x` 则跳转，无需取反 `x`，然后将 `x` 加进答案；

随后指针加 8（1 个长整型），个数减 1，通过减 1 时得到的 Z，在个数为 0 的时候不跳转

### 4. 工具使用情况

代码部分以及本文档全部自己独立完成。

参考书目为 CS:APP。

使用 Deepseek-v4.1-flash 询问 `%r15` 的处理方法是否与 ARM64 的恒零寄存器 `xzr` 一致，以及取指阶段对于 `ifun` 与 `rA` `rB` 为 `F` 情况的判定：即，严格判定，没有对应的就是 `INS`。制造更多测试样例，以及基于此文档创建 beamer 演示文档。