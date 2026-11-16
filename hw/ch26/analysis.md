## Q1: loop.s, 1 thread, -i 100, -R dx

Prediction / 预测:
dx starts at 0 (no -a option is given). The instructions run in this order: sub (dx = -1), test, jgte (not taken), halt. dx goes 0 -> -1 and then stays -1. Only 4 instructions run in total, and the loop body runs once.
没有使用 -a 参数，所以 dx 初值为 0。指令执行顺序：sub（dx 变为 -1）、test、jgte（不跳转）、halt。dx 从 0 变为 -1 后保持不变。总共只执行 4 条指令，循环体只执行 1 次。

Reasoning / 推理:
sub $1,%dx computes dx = dx - 1, so dx becomes 0 - 1 = -1. test $0,%dx only compares dx with 0 and sets the condition flags; it does not change dx. jgte .top jumps back only if dx >= 0. Since dx = -1 is less than 0, the jump is not taken and execution falls through to halt. With one thread and -i 100, the interrupt interval (100) is far larger than 4 instructions, so no context switch happens and the interval has no effect.
sub $1,%dx 计算 dx = dx - 1，所以 dx 变为 0 - 1 = -1。test $0,%dx 只是把 dx 与 0 比较并设置条件标志，不改变 dx。jgte .top 只有在 dx >= 0 时才跳回 .top。因为 dx = -1 小于 0，所以不跳转，继续执行 halt。只有一个线程，且 -i 100 的中断间隔远大于 4 条指令，因此不会发生上下文切换，中断间隔在这里没有影响。

Verified result / 验证结果:
Ran: ./x86.py -p loop.s -t 1 -i 100 -R dx -c. dx was 0 at the start, became -1 after sub, and stayed -1 through test, jgte and halt. Only 4 instructions ran and jgte was not taken. Output saved in data/q1.txt.
运行 ./x86.py -p loop.s -t 1 -i 100 -R dx -c。dx 开始为 0，sub 之后变为 -1，经过 test、jgte、halt 一直保持 -1。只执行了 4 条指令，jgte 没有跳转。输出保存在 data/q1.txt。

Analysis / 分析:
The prediction was correct. The loop exits as soon as dx < 0, and a start value of 0 makes dx negative after the first sub. With -a dx=3 the loop would run 4 times (dx = 2, 1, 0, -1) instead of once.
预测正确。dx < 0 时循环立即退出，初值为 0 时第一次 sub 之后 dx 就变为负数。如果用 -a dx=3，循环会执行 4 次（dx = 2、1、0、-1），而不是 1 次。

## Q2: loop.s, 2 threads, -i 100, -a dx=3,dx=3, -R dx

Prediction / 预测:
Each thread starts with its own dx = 3. One thread runs the loop 4 times: dx goes 3 -> 2 -> 1 -> 0 -> -1, then halt. That is 4 x 3 + 1 = 13 instructions per thread. Because the interrupt interval 100 is much larger than 13, Thread 0 runs to its halt first, then Thread 1 runs the same sequence. Both threads end with dx = -1, and the two dx values never affect each other.
每个线程各自从 dx = 3 开始。一个线程循环 4 次：dx 依次为 3 -> 2 -> 1 -> 0 -> -1，然后 halt，每个线程共 4 x 3 + 1 = 13 条指令。因为中断间隔 100 远大于 13，线程 0 会先执行到 halt，然后线程 1 执行同样的序列。两个线程最终 dx 都是 -1，两者的 dx 互不影响。

Reasoning / 推理:
Each thread has its own private registers, which the OS saves and restores on a context switch. So the two dx values are independent copies. The interval 100 never triggers during a 13-instruction run, so no switch happens until Thread 0 halts.
每个线程都有自己私有的寄存器，上下文切换时由操作系统保存和恢复，所以两个 dx 是互相独立的副本。13 条指令的运行期间不会触发 100 的间隔，因此线程 0 halt 之前不会发生切换。

Verified result / 验证结果:
Ran: ./x86.py -p loop.s -t 2 -i 100 -a dx=3,dx=3 -R dx -c. Thread 0 ran 13 instructions (dx: 3, 2, 1, 0, -1) and halted. At "Halt;Switch" the simulator switched to Thread 1, whose dx was shown as 3 again, and Thread 1 ran the same 13 instructions down to -1. No interleaving happened. Output saved in data/q2.txt.
运行 ./x86.py -p loop.s -t 2 -i 100 -a dx=3,dx=3 -R dx -c。线程 0 执行 13 条指令（dx：3、2、1、0、-1）后 halt。在 "Halt;Switch" 处模拟器切换到线程 1，dx 重新显示为 3，线程 1 以同样的 13 条指令递减到 -1。没有发生交错执行。输出保存在 data/q2.txt。

Analysis / 分析:
The prediction was correct. The interval 100 is larger than the 13 instructions of one thread, so each thread runs to completion before the switch. The dx column shows 3 again when Thread 1 starts because each thread has its own private dx, saved and restored by the context switch. Changing one thread's dx cannot change the other's.
预测正确。间隔 100 大于单个线程的 13 条指令，所以每个线程都在切换之前运行完毕。线程 1 开始时 dx 列重新显示 3，是因为每个线程有自己私有的 dx，由上下文切换保存和恢复。修改一个线程的 dx 不会影响另一个线程。

## Q3: loop.s, 2 threads, -i 3 -r, -a dx=3,dx=3, -R dx

Prediction / 预测:
With -r the interrupts come at random points, so the two threads will be interleaved in a different order for each seed, and the order of the lines will look different from Q2. But each thread still runs the same 13 instructions on its own dx, so each dx should still go 3 -> 2 -> 1 -> 0 -> -1, and both end at -1. The interrupt frequency changes only the interleaving, not the values.
使用 -r 时中断发生在随机位置，所以两个线程的交错顺序会随种子而不同，输出行的顺序会和 Q2 不一样。但每个线程仍然在自己的 dx 上执行相同的 13 条指令，每个 dx 仍然依次为 3 -> 2 -> 1 -> 0 -> -1，最终都是 -1。中断频率只改变交错顺序，不改变数值。

Reasoning / 推理:
dx lives in a register, and each thread's registers are saved and restored at every switch. The two threads share no memory in loop.s, so there is no shared data to race on. The result is the same no matter when the switches happen.
dx 保存在寄存器中，每次切换时每个线程的寄存器都会被保存和恢复。loop.s 里两个线程不共享任何内存，没有共享数据可以竞争。无论何时切换，结果都相同。

Verified result / 验证结果:
Ran ./x86.py -p loop.s -t 2 -i 3 -r -a dx=3,dx=3 -R dx -c (seed 0) and the same with -s 1. The two seeds gave different interleavings: with seed 0, Thread 0 ran 3 instructions before the first interrupt, with seed 1 it ran only 1. In both runs, after every interrupt the dx column showed the dx of the thread that was switched in (for example, Thread 1 started with dx = 3 while Thread 0 had dx = 2). Both threads counted down 3, 2, 1, 0, -1 and ended with dx = -1. Outputs saved in data/q3_seed0.txt and data/q3_seed1.txt.
用 seed 0 运行 ./x86.py -p loop.s -t 2 -i 3 -r -a dx=3,dx=3 -R dx -c，再用 -s 1 运行一次。两个种子的交错顺序不同：seed 0 时线程 0 在第一次中断前执行了 3 条指令，seed 1 时只执行了 1 条。两次运行中，每次中断后 dx 列显示的都是被切换进来的线程自己的 dx（例如线程 0 的 dx 是 2 时，线程 1 开始时显示 3）。两个线程都依次递减 3、2、1、0、-1，最终 dx = -1。输出保存在 data/q3_seed0.txt 和 data/q3_seed1.txt。

Analysis / 分析:
The prediction was correct. The interrupt interval (and randomness) changes only when the threads are switched, not the values of dx. The registers are private and saved/restored at each switch, and loop.s touches no shared memory, so there is no race. This contrasts with the next questions, where the threads update a shared memory address and the interleaving does matter.
预测正确。中断间隔（和随机性）只改变线程何时被切换，不改变 dx 的值。寄存器是私有的，每次切换时保存和恢复，而且 loop.s 不访问共享内存，所以没有竞态。这与接下来的题目形成对比：那里的线程会更新共享内存地址，交错顺序就会有影响。

## Q4: looping-race-nolock.s, 1 thread, -M 2000

Prediction / 预测:
bx starts at 0 (no -a option), and the memory at address 2000 starts at 0. The thread runs: mov 2000,%ax (ax = 0), add $1,%ax (ax = 1), mov %ax,2000 (memory at 2000 becomes 1), sub $1,%bx (bx = -1), test $0,%bx, jgt .top (not taken, because bx = -1 is not greater than 0), halt. The value at 2000 goes 0 -> 1 and stays 1. The loop body runs once, 7 instructions in total.
没有使用 -a 参数，所以 bx 初值为 0，地址 2000 处的内存初值也是 0。线程执行：mov 2000,%ax（ax = 0）、add $1,%ax（ax = 1）、mov %ax,2000（地址 2000 的值变为 1）、sub $1,%bx（bx = -1）、test $0,%bx、jgt .top（不跳转，因为 bx = -1 不大于 0）、halt。地址 2000 的值从 0 变为 1 后保持不变。循环体执行 1 次，共 7 条指令。

Reasoning / 推理:
The three instructions mov / add / mov implement x = x + 1 on the shared variable at address 2000: load it into ax, increment ax, store it back. The other three instructions control the loop: bx is the loop counter, sub decrements it, and jgt jumps back only while bx > 0. With bx = 0, the first sub makes it -1, so there is no second iteration. With only one thread, nothing else touches address 2000, so there is no race.
mov / add / mov 三条指令对地址 2000 处的共享变量实现 x = x + 1：先读入 ax，ax 加 1，再写回内存。其余三条指令控制循环：bx 是循环计数器，sub 使它减 1，只有 bx > 0 时 jgt 才跳回。bx = 0 时，第一次 sub 就使它变成 -1，所以没有第二次循环。只有一个线程时，没有其他线程访问地址 2000，因此没有竞态。

Verified result / 验证结果:
Ran: ./x86.py -p looping-race-nolock.s -t 1 -M 2000 -c. The value at address 2000 was 0 at the start, became 1 after mov %ax,2000, and stayed 1 until halt. The loop body ran once (7 instructions in total) because bx started at 0. Output saved in data/q4.txt.
运行 ./x86.py -p looping-race-nolock.s -t 1 -M 2000 -c。地址 2000 的值开始为 0，执行 mov %ax,2000 之后变为 1，直到 halt 一直保持 1。因为 bx 初值为 0，循环体只执行 1 次（共 7 条指令）。输出保存在 data/q4.txt。

Analysis / 分析:
The prediction was correct. With one thread and bx = 0 the program increments the shared variable exactly once. The memory at 2000 is only changed by the store instruction, so it stays 0 until the third instruction. A single thread cannot race with itself, so the result is always 1.
预测正确。单线程且 bx = 0 时，程序恰好对共享变量加 1 一次。地址 2000 的值只会被存储指令修改，所以在第三条指令之前一直是 0。单个线程不会和自己竞争，因此结果总是 1。

## Q5: looping-race-nolock.s, 2 threads, -a bx=3, -M 2000

Prediction / 预测:
Each thread gets its own bx = 3. The loop runs 3 times per thread (bx: 3 -> 2 -> 1 -> 0; jgt jumps back while bx > 0, so it jumps at bx = 2 and bx = 1 and falls through at bx = 0). Each iteration is 6 instructions, plus halt, so 3 x 6 + 1 = 19 instructions per thread. The default interrupt interval is 50, which is larger than 19, so Thread 0 runs to its halt first, then Thread 1 runs. The value at address 2000 goes 0 -> 1 -> 2 -> 3 during Thread 0, then 4 -> 5 -> 6 during Thread 1. The final value is 6.
每个线程各自的 bx 都是 3。每个线程循环 3 次（bx：3 -> 2 -> 1 -> 0；bx > 0 时 jgt 跳回，所以 bx = 2 和 bx = 1 时跳转，bx = 0 时不跳）。每次循环 6 条指令，再加 halt，每个线程共 3 x 6 + 1 = 19 条。默认中断间隔是 50，大于 19，所以线程 0 先执行到 halt，然后线程 1 执行。地址 2000 的值在线程 0 期间依次为 0 -> 1 -> 2 -> 3，线程 1 期间依次为 4 -> 5 -> 6。最终值为 6。

Reasoning / 推理:
-a bx=3 sets bx to 3 in both threads, and each thread keeps its own copy of bx in its own register. So each thread loops 3 times: it executes the critical section (mov / add / mov) once per iteration and adds 1 to the shared variable each time. Since there is no context switch inside the 19 instructions of one thread, the load-add-store sequences never interleave, so no update is lost. Total increments = 2 threads x 3 = 6.
-a bx=3 把两个线程的 bx 都设为 3，每个线程在自己的寄存器里保存自己的 bx，所以每个线程循环 3 次：每次循环执行一次临界区（mov / add / mov），给共享变量加 1。因为一个线程的 19 条指令期间没有上下文切换，取数、加 1、存回的序列不会交错，不会丢失更新。总增量 = 2 个线程 x 3 = 6。

Verified result / 验证结果:
Ran: ./x86.py -p looping-race-nolock.s -t 2 -a bx=3 -M 2000 -c. Thread 0 looped 3 times (19 instructions) and the value at 2000 went 0 -> 1 -> 2 -> 3, then it halted and the simulator switched ("Halt;Switch"). Thread 1 started by loading 3, looped 3 times (19 instructions) and the value went 3 -> 4 -> 5 -> 6. The final value at address 2000 is 6. Output saved in data/q5.txt.
运行 ./x86.py -p looping-race-nolock.s -t 2 -a bx=3 -M 2000 -c。线程 0 循环 3 次（19 条指令），地址 2000 的值依次为 0 -> 1 -> 2 -> 3，然后 halt，模拟器切换（"Halt;Switch"）。线程 1 开始时读到 3，循环 3 次（19 条指令），值依次为 3 -> 4 -> 5 -> 6。地址 2000 的最终值为 6。输出保存在 data/q5.txt。

Analysis / 分析:
The prediction was correct. Each thread loops three times because -a bx=3 gives each thread its own bx = 3, and the loop runs while bx > 0 (bx = 3, 2, 1). The default interrupt interval of 50 is larger than the 19 instructions of one thread, so no switch happens inside any critical section and no increment is lost: 2 threads x 3 increments = 6. This is correct only because the interrupts did not land inside the mov / add / mov sequence. Thread 1 starts with the value 3 left by Thread 0, which shows that threads share the memory at 2000 but not the registers.
预测正确。每个线程循环三次，因为 -a bx=3 给每个线程各自的 bx = 3，bx > 0 时循环继续（bx = 3、2、1）。默认中断间隔 50 大于单个线程的 19 条指令，所以没有切换发生在临界区内，也没有丢失加 1：2 个线程 x 3 次 = 6。这个结果正确，只是因为中断没有落在 mov / add / mov 序列里面。线程 1 开始时读到线程 0 留下的 3，说明线程共享地址 2000 的内存，但不共享寄存器。

## Q6: looping-race-nolock.s, 2 threads, -a bx=3, -M 2000, -i 4 -r (seeds 0, 1, 2)

Prediction / 预测:
The critical section is the three instructions mov 2000,%ax / add $1,%ax / mov %ax,2000 (load, increment, store of the shared variable). With random interrupts of at most 4 instructions, a switch can land between the load and the store. If it does, both threads can read the same old value and one increment is lost. So I expect the final value to be less than or equal to 6, and to differ with the seed. Some seeds may still give 6 if no switch happens to land inside the critical section.
临界区是 mov 2000,%ax / add $1,%ax / mov %ax,2000 这三条指令（对共享变量的读取、加 1、写回）。随机中断的间隔最多 4 条指令，所以切换可能落在读取和写回之间。如果发生这种情况，两个线程可能读到同一个旧值，丢失一次加 1。因此我预计最终值小于或等于 6，并且会随种子而变。如果碰巧没有切换落在临界区内，个别种子仍可能得到 6。

Reasoning / 推理:
The final value is 6 only if every load-add-store sequence runs without being interleaved with the other thread's sequence on the same variable. A switch after a thread's load or add but before its store lets the other thread read a stale value, and the later store overwrites the other thread's update (a lost update). Each lost update lowers the final value by 1, so the result can never exceed 6.
只有每个 读取-加 1-写回 序列都没有与另一个线程对同一变量的序列交错时，最终值才是 6。线程在读取或加 1 之后、写回之前被切换，另一个线程就会读到过期的值，之后的写回会覆盖对方的更新（丢失更新）。每丢失一次更新，最终值就少 1，所以结果不会超过 6。

Verified result / 验证结果:
Ran ./x86.py -p looping-race-nolock.s -t 2 -a bx=3 -M 2000 -i 4 -r -s N -c for seeds 0, 1 and 2. Final value at address 2000: seed 0 -> 5, seed 1 -> 3, seed 2 -> 6 (expected 6 for all). Outputs saved in data/q6_seed0.txt, q6_seed1.txt and q6_seed2.txt.
用种子 0、1、2 运行 ./x86.py -p looping-race-nolock.s -t 2 -a bx=3 -M 2000 -i 4 -r -s N -c。地址 2000 的最终值：seed 0 -> 5，seed 1 -> 3，seed 2 -> 6（预期都是 6）。输出保存在 data/q6_seed0.txt、q6_seed1.txt 和 q6_seed2.txt。

Analysis / 分析:
The prediction was correct: the result is at most 6 and depends on the seed (seed 0 -> 5, seed 1 -> 3, seed 2 -> 6). The critical section is the three instructions mov 2000,%ax / add $1,%ax / mov %ax,2000 (load, increment, store). The other instructions (sub, test, jgt) only touch bx, a private register, so an interrupt there does no harm.
预测正确：结果不超过 6，并且随种子而变（seed 0 -> 5，seed 1 -> 3，seed 2 -> 6）。临界区是 mov 2000,%ax / add $1,%ax / mov %ax,2000 这三条指令（读取、加 1、写回）。其余指令（sub、test、jgt）只改 bx，而 bx 是私有寄存器，所以在那里发生中断没有危害。

In seed 1 (data/q6_seed1.txt) three updates were lost. Example (lines 17-25): Thread 0 loaded 0 and was interrupted before its store. Thread 1 then did a full load-add-store and wrote 1. When Thread 0 resumed, its ax still held the stale value, so it added 1 to 0 and wrote 1 back, overwriting Thread 1's result. Two increments produced only one. The same pattern happened at lines 35-42 and lines 49-57. Out of 6 stores only 3 increments survived, so the final value was 3.
在 seed 1（data/q6_seed1.txt）中丢失了 3 次更新。例子（第 17–25 行）：线程 0 读到 0，在写回之前被中断。线程 1 随后完整执行了读取、加 1、写回，写入 1。线程 0 恢复时，ax 里仍是过期的值，于是对 0 加 1 并写回 1，覆盖了线程 1 的结果。两次加 1 只产生了一次增量。第 35–42 行和第 49–57 行出现了同样的模式。6 次写回中只有 3 次增量保留下来，所以最终值是 3。

A bad result needs an interrupt between a thread's load and its store while the other thread updates the same variable. Seed 2 gave 6 only because no switch happened to fall inside a critical section in a harmful way, not because the code is safe.
要得到错误结果，需要一个线程在读取和写回之间被中断，而另一个线程在这期间更新同一个变量。seed 2 得到 6，只是因为碰巧没有切换以有害的方式落在临界区里，并不是代码本身安全。

## Q7: looping-race-nolock.s, 2 threads, -a bx=1, -M 2000, fixed -i 1 to 8

Prediction / 预测:
With bx=1 each thread runs 7 instructions: 1 mov (load), 2 add, 3 mov (store), 4 sub, 5 test, 6 jgt, 7 halt. The critical section is instructions 1-3. A fixed -i N switches after every N instructions. If a switch lands after instruction 1 or 2 (between load and store), the other thread reads a stale value and one update is lost.
-i 1: both threads load 0 before either stores -> final value 1. -i 2: both load 0 and both add before either stores -> final value 1. -i 3 and larger: the first switch comes after the store (instruction 3), so Thread 0 finishes its update before Thread 1 loads -> final value 2.
bx=1 时每个线程执行 7 条指令：1 mov（读）、2 add、3 mov（写回）、4 sub、5 test、6 jgt、7 halt。临界区是第 1–3 条。固定 -i N 表示每执行 N 条指令切换一次。如果切换落在第 1 或第 2 条之后（读与写回之间），另一个线程会读到过期值，丢失一次更新。
-i 1：两个线程都在对方写回之前读到 0 -> 最终值 1。-i 2：两个线程都在对方写回之前读到 0 并加 1 -> 最终值 1。-i 3 及以上：第一次切换发生在第 3 条（写回）之后，线程 0 完成更新后线程 1 才读取 -> 最终值 2。

Verified result / 验证结果:
Ran ./x86.py -p looping-race-nolock.s -t 2 -a bx=1 -M 2000 -i N -c for N = 1..8 (summary in data/q7_bx1.txt, full traces in data/q7_i1.txt and data/q7_i3.txt). Final value at 2000: -i 1 -> 1, -i 2 -> 1, -i 3 to 8 -> 2 (expected 2).
用 N = 1 到 8 运行 ./x86.py -p looping-race-nolock.s -t 2 -a bx=1 -M 2000 -i N -c（汇总在 data/q7_bx1.txt，完整输出在 data/q7_i1.txt 和 data/q7_i3.txt）。地址 2000 的最终值：-i 1 -> 1，-i 2 -> 1，-i 3 到 8 -> 2（预期 2）。

Analysis / 分析:
The prediction was correct. With -i 1 or -i 2 the first switch comes after the load (or after the load and add), so Thread 1 loads the old value 0 before Thread 0 stores; both then store 1 and one update is lost. With -i 3 or larger, the first switch comes after Thread 0's store (instruction 3), so Thread 0 finishes its critical section before Thread 1 loads and the result is the correct 2. For -i 4 to 8, Thread 0 also runs past the store before the switch, and each thread runs its whole critical section in one turn, so no switch lands inside it. A larger interval does not mean the program is safe, it only means no switch happened to land inside the critical section.
预测正确。-i 1 或 -i 2 时，第一次切换发生在读取之后（或读取和加 1 之后），所以线程 1 在线程 0 写回之前读到旧值 0；两个线程都写回 1，丢失一次更新。-i 3 或更大时，第一次切换发生在线程 0 写回（第 3 条）之后，线程 0 在线程 1 读取之前就完成了临界区，结果是正确的 2。-i 4 到 8 时，线程 0 在切换之前也已经执行过写回，每个线程在一个时间片内执行完整个临界区，没有切换落在临界区内。间隔变大并不等于程序安全，只说明碰巧没有切换落在临界区内。

## Q8: same program, -a bx=100, -i 1 to 12

Prediction / 预测:
Each thread runs 100 iterations of 6 instructions, plus halt. A thread's instruction count within an iteration is 1-6, and a switch after position 1 or 2 is harmful. Switch points fall at multiples of N. If N is a multiple of 3, the positions are always 0 or 3 (mod 6), which are outside the critical section, so the result is correct (200). Otherwise some multiple of N lands on position 1 or 2 (mod 6) (for example N=4 reaches 2, N=5 reaches 2, N=7 reaches 1, N=8 reaches 2), so updates are lost and the result is below 200. The exact wrong values are hard to predict by hand.
每个线程执行 100 次循环，每次 6 条指令，再加 halt。线程在一次循环里的位置是 1–6，在位置 1 或 2 之后切换会有害。切换点落在 N 的倍数处。N 是 3 的倍数时，位置对 6 取余总是 0 或 3，在临界区之外，所以结果正确（200）。否则 N 的某个倍数会落在对 6 取余为 1 或 2 的位置（例如 N=4 会到 2，N=5 会到 2，N=7 会到 1，N=8 会到 2），更新丢失，结果小于 200。具体的错误值很难手算。

Verified result / 验证结果:
Ran the same program with -a bx=100 and -i N for N = 1..12 (summary in data/q8_bx100.txt). Final value at 2000: -i 1 -> 100, 2 -> 100, 3 -> 200, 4 -> 150, 5 -> 160, 6 -> 200, 7 -> 157, 8 -> 150, 9 -> 200, 10 -> 160, 11 -> 164, 12 -> 200 (expected 200).
用 N = 1 到 12、-a bx=100 运行同一个程序（汇总在 data/q8_bx100.txt）。地址 2000 的最终值：-i 1 -> 100，2 -> 100，3 -> 200，4 -> 150，5 -> 160，6 -> 200，7 -> 157，8 -> 150，9 -> 200，10 -> 160，11 -> 164，12 -> 200（预期 200）。

Analysis / 分析:
The prediction was partly confirmed: the result is correct (200) exactly when -i is a multiple of 3 (3, 6, 9, 12), and below 200 for every other interval. The reason is that one loop iteration is 6 instructions and the critical section is the first 3. When -i is a multiple of 3, each thread's switch points always fall at position 0 or 3 of the 6-instruction loop, i.e. never between the load and the store. For other values, some switch point lands at position 1 or 2 and updates are lost. I did not predict the exact wrong values (100, 150, 160, 157, 164 ...) because they depend on how the switch positions drift across the 100 iterations, which is hard to work out by hand; I only predicted that they would be below 200. For -i 1 and -i 2 the result is exactly 100, half the expected value, which suggests that the two threads run in lockstep and lose one update in every iteration (my interpretation, not separately traced).
预测得到部分证实：只有当 -i 是 3 的倍数时（3、6、9、12）结果才正确（200），其余间隔都小于 200。原因是一次循环 6 条指令，临界区是前 3 条。-i 是 3 的倍数时，每个线程的切换点总是落在 6 条指令循环的位置 0 或 3，也就是不会出现在读取和写回之间。其他取值时，某个切换点会落在位置 1 或 2，导致更新丢失。我没有预测具体的错误数值（100、150、160、157、164……），因为它们取决于切换位置在 100 次循环中的漂移，手算很困难；我只预测了它们小于 200。-i 1 和 -i 2 的结果恰好是 100，即预期值的一半，这说明两个线程可能是同步前进、每次循环都丢失一次更新（这是我的解释，没有单独逐步追踪过）。

## Q9: wait-for-me.s, -a ax=1,ax=0, -R ax,cx, -M 2000

Prediction / 预测:
Thread 0 has ax=1, so it is the signaller: test, je (taken), mov $1,2000, halt (4 instructions). It sets the flag at address 2000 from 0 to 1. After its halt the simulator switches to Thread 1 (ax=0), the waiter: test, je (not taken), mov 2000,%cx (cx = 1), test $1,%cx, jne (not taken because cx = 1), halt (6 instructions). The waiter does not spin at all. The final value at address 2000 is 1.
线程 0 的 ax=1，所以它是发信号的线程：test、je（跳转）、mov $1,2000、halt（共 4 条指令）。它把地址 2000 的标志从 0 设为 1。halt 之后模拟器切换到线程 1（ax=0），它是等待的线程：test、je（不跳转）、mov 2000,%cx（cx = 1）、test $1,%cx、jne（不跳转，因为 cx = 1）、halt（共 6 条指令）。等待线程完全没有空转。地址 2000 的最终值为 1。

Reasoning / 推理:
Address 2000 is used as a flag for signalling between the threads. Because the interrupt interval (50) is far larger than the 4 instructions of the signaller, the signaller sets the flag before the waiter ever runs, so the waiter finds the flag already set.
地址 2000 被用作线程之间传递信号的标志。因为中断间隔（50）远大于发信号线程的 4 条指令，所以发信号线程在等待线程运行之前就设好了标志，等待线程一读就发现标志已经设置。

Verified result / 验证结果:
Ran ./x86.py -p wait-for-me.s -t 2 -a ax=1,ax=0 -R ax,cx -M 2000 -c. Thread 0 (ax=1) ran test, je (taken, it jumped from 1001 to 1006), mov $1,2000 (the flag at 2000 became 1) and halt: 4 instructions. After "Halt;Switch", Thread 1 (ax=0) ran test, je (not taken), mov 2000,%cx (cx = 1), test $1,%cx, jne (not taken) and halt: 6 instructions, no spinning. Final value at 2000: 1. Output saved in data/q9.txt.
运行 ./x86.py -p wait-for-me.s -t 2 -a ax=1,ax=0 -R ax,cx -M 2000 -c。线程 0（ax=1）执行 test、je（跳转，从 1001 跳到 1006）、mov $1,2000（地址 2000 的标志变成 1）、halt：共 4 条指令。"Halt;Switch" 之后，线程 1（ax=0）执行 test、je（不跳转）、mov 2000,%cx（cx = 1）、test $1,%cx、jne（不跳转）、halt：共 6 条指令，没有空转。地址 2000 的最终值：1。输出保存在 data/q9.txt。

Analysis / 分析:
The prediction was correct. The value of ax decides the role: ax=1 makes je jump to .signaller, ax=0 makes the thread fall through to .waiter. Address 2000 is a flag used to send a signal from one thread to the other. Here the signaller runs first and sets the flag before the waiter ever reads it, so the waiter finds cx = 1 on its first read, jne is not taken and it halts without spinning. This is the "lucky" order: it works only because the signaller happened to run first. In Q10 the roles are swapped and the waiter runs first, which wastes CPU time.
预测正确。ax 的值决定线程的角色：ax=1 时 je 跳转到 .signaller，ax=0 时线程继续顺序执行进入 .waiter。地址 2000 是一个标志，用来把信号从一个线程传给另一个线程。这里发信号的线程先运行，在等待线程读取标志之前就把它设好了，所以等待线程第一次读取就得到 cx = 1，jne 不跳转，直接 halt，没有空转。这是"幸运"的顺序：只是因为发信号线程碰巧先运行才这样。Q10 中角色互换，等待线程先运行，就会浪费 CPU 时间。

## Q10: wait-for-me.s, -a ax=0,ax=1 (values switched), -R ax,cx, -M 2000

Prediction / 预测:
Now Thread 0 is the waiter and Thread 1 is the signaller. With the default interval 50, Thread 0 runs first and spins: after test and je (2 instructions) it repeats the 3-instruction loop mov / test / jne, and the flag is still 0, so jne is always taken. The 50 instructions are used up after 2 + 16 x 3 = 50, i.e. about 16 wasted spin iterations. Then the switch gives the CPU to Thread 1, which sets the flag (4 instructions) and halts. Thread 0 resumes, reads 1, and finishes. The final value at 2000 is 1, but about 50 instructions of Thread 0 were wasted. The program does not use the CPU efficiently. A longer interval (for example -i 1000) wastes more (about 330 spin iterations), and a very short interval (-i 1) wastes almost nothing (jne runs only twice), because the signaller gets to run almost immediately.
现在线程 0 是等待线程，线程 1 是发信号线程。默认间隔 50 时，线程 0 先运行并空转：执行 test 和 je（2 条）之后，反复执行 3 条指令的循环 mov / test / jne，而标志仍是 0，所以 jne 总是跳转。50 条指令用完时恰好是 2 + 16 x 3 = 50，即大约 16 次白白空转。然后切换到线程 1，它设置标志（4 条指令）并 halt。线程 0 恢复运行，读到 1，结束。地址 2000 的最终值是 1，但线程 0 浪费了大约 50 条指令，程序没有高效使用 CPU。间隔更长（例如 -i 1000）浪费更多（约 330 次空转），间隔很短（-i 1）几乎不浪费（jne 只执行 2 次），因为发信号线程几乎马上就能运行。

Reasoning / 推理:
A spinning waiter burns CPU time doing nothing useful: it re-reads the flag over and over until its time slice ends, and only the signaller can change the flag, but the signaller cannot run while the waiter holds the CPU. How much is wasted depends on the interrupt interval. Spinning is the opposite of sleeping: a better design lets the waiter sleep until it is woken (condition variables, Chapter 30).
空转的等待线程在白白消耗 CPU 时间：它不断重新读取标志直到时间片用完，而只有发信号线程能修改标志，但等待线程占着 CPU 时发信号线程无法运行。浪费多少取决于中断间隔。自旋与睡眠相反：更好的设计是让等待线程睡眠，等被唤醒再继续（条件变量，第 30 章）。

Verified result / 验证结果:
Ran ./x86.py -p wait-for-me.s -t 2 -a ax=0,ax=1 -R ax,cx -M 2000 -c (default -i 50). Thread 0 (ax=0) is the waiter and ran first: test, je (not taken), then repeated the 3-instruction loop mov 2000,%cx / test $1,%cx / jne .waiter with cx = 0 and the flag at 2000 still 0. Number of jne executions by interval (data/q10_intervals.txt): -i 1 -> 2, -i 5 -> 2, -i 50 -> 17, -i 100 -> 34, -i 1000 -> 334. Full trace in data/q10.txt.
运行 ./x86.py -p wait-for-me.s -t 2 -a ax=0,ax=1 -R ax,cx -M 2000 -c（默认 -i 50）。线程 0（ax=0）是等待线程，先运行：test、je（不跳转），然后反复执行 3 条指令的循环 mov 2000,%cx / test $1,%cx / jne .waiter，此时 cx = 0，地址 2000 的标志仍是 0。不同间隔下 jne 的执行次数（data/q10_intervals.txt）：-i 1 -> 2，-i 5 -> 2，-i 50 -> 17，-i 100 -> 34，-i 1000 -> 334。完整输出在 data/q10.txt。

Analysis / 分析:
The prediction was correct (-i 1 -> 2, -i 50 -> 17, -i 1000 -> about 330, measured 334). The waiter spins on the flag: it keeps re-reading address 2000 and jumping back, and the flag cannot change while it holds the CPU, because only the signaller sets it. The number of wasted spin iterations is roughly the interval divided by 3, since one spin is 3 instructions. So the CPU is not used efficiently: at -i 1000 about 330 spins were pure waste, while at -i 1 or -i 5 almost nothing is wasted because the signaller runs almost immediately. The answer is the same in every case (the flag ends as 1 and both threads halt); only the amount of wasted CPU time changes. Spinning does not make the program wrong, it makes it wasteful. A better design lets the waiter sleep until it is woken up by the signaller (condition variables, Chapter 30).
预测正确（-i 1 -> 2，-i 50 -> 17，-i 1000 -> 约 330，实测 334）。等待线程在标志上自旋：它不断重新读取地址 2000 并跳回，而它占着 CPU 时标志无法改变，因为只有发信号线程能设置它。白白空转的次数大约是间隔除以 3，因为一次空转是 3 条指令。所以 CPU 没有被高效利用：-i 1000 时约 330 次空转完全浪费，而 -i 1 或 -i 5 时几乎没有浪费，因为发信号线程几乎马上就能运行。每种情况下的结果相同（标志最终是 1，两个线程都 halt），变化的只是浪费的 CPU 时间。自旋不会让程序出错，只会让它浪费。更好的设计是让等待线程睡眠，由发信号线程唤醒它（条件变量，第 30 章）。