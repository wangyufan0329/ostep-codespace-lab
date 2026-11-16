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