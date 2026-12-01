# Chapter 30 Homework (threads-cv)

## Q1: main-two-cvs-while.c, understanding the code

Prediction / 预测:
This is the correct solution of Fig 30.14: one mutex, two condition variables (empty, fill), while loops around wait, and a buffer with MAX entries. Each producer produces its items and then puts one end-of-stream marker (-1) per consumer; each consumer loops until it receives a marker. I expect every run to end without an assertion failure, and every item to be consumed exactly once.
这是图 30.14 的正确方案：一把锁、两个条件变量（empty、fill）、wait 外面用 while、缓冲区有 MAX 个槽位。每个生产者生产完自己的数据后，为每个消费者放入一个结束标记（-1）；每个消费者循环到收到标记为止。我预计每次运行都没有断言失败，每个数据恰好被消费一次。

Verified result / 验证结果:
In all runs (data/q2_*.txt, q4 to q7) there was no assertion failure and every consumer finished. The end-of-stream markers are added by main, not by the producers: main-common.c puts one END_OF_STREAM per consumer after the producers are done (lines 102-108), and the -v trace shows "[main: added end-of-stream marker]".
所有运行（data/q2_*.txt、q4 到 q7）都没有断言失败，所有消费者都正常结束。结束标记由 main 放入，而不是生产者：生产者结束后，main-common.c 为每个消费者放入一个 END_OF_STREAM（第 102 到 108 行），-v 输出里也有 "[main: added end-of-stream marker]"。

Analysis / 分析:
The prediction was correct except for one detail: I wrote that each producer puts the end markers, but it is main (in main-common.c) that does it. Everything else matched: one mutex, two condition variables, while loops, and no failures.
预测除了一个细节外都正确：我写的是每个生产者放入结束标记，实际是 main（在 main-common.c 里）放入的。其余都符合：一把锁、两个条件变量、while 循环，没有失败。


## Q2: 1 producer, 1 consumer, buffer size 1 vs 3, consumer sleep at c6

Prediction / 预测:
With no sleep, the producer and the consumer take turns quickly, so num_full moves between 0 and m, and a larger buffer lets the producer put several values before the consumer runs, but the output and the final result are the same. When the consumer sleeps 1 s at c6 (after unlock), the producer fills the buffer up to m and then sleeps on empty, so num_full stays at m (or m-1 right after a get) while the consumer is busy. The total time is about (loops + 1) seconds (one end marker), because one consumer handles one item per second, no matter how large m is.
没有睡眠时，生产者和消费者很快轮流运行，num_full 在 0 到 m 之间变化；缓冲区越大，生产者能在消费者运行之前放入更多值，但输出和最终结果相同。消费者在 c6（解锁之后）睡眠 1 秒时，生产者很快把缓冲区填满到 m，然后在 empty 上睡眠，所以消费者忙时 num_full 保持在 m（或刚取走一个后的 m-1）。总时间约为 (loops + 1) 秒（多一个结束标记），因为一个消费者每秒处理一个数据，与 m 的大小无关。

Verified result / 验证结果:
-m 1, -m 3 without sleep (data/q2_m1.txt, q2_m3.txt): in the first 30 trace lines NF only toggles between 0 and 1; the maximum NF over the whole file is 1 for -m 1 and 1 for -m 3. -m 3 with the consumer sleeping 1 s at c6 and -l 5 (data/q2_m3_sleep.txt): NF rises to 3 (= m) and stays there; total time 6.00 s.
-m 1、-m 3 无睡眠（data/q2_m1.txt、q2_m3.txt）：跟踪的前 30 行里 NF 只在 0 和 1 之间变化；整个文件中 NF 的最大值是：-m 1 为 1，-m 3 为 1。-m 3、消费者在 c6 睡眠 1 秒、-l 5（data/q2_m3_sleep.txt）：NF 上升到 3（= m）并停在那里；总时间 6.00 秒。

Analysis / 分析:
Partly correct. Correct: with the consumer sleeping at c6, the producer fills the buffer up to m and waits, and the total time is (loops + 1) s = 6 s. Not observed: I expected a larger buffer to let the producer put several values before the consumer runs even without sleep; in the trace the consumer takes each item right after the producer releases the lock, so NF stays low for both buffer sizes. A larger buffer only matters when the consumer is slower than the producer.
部分正确。正确的部分：消费者在 c6 睡眠时，生产者把缓冲区填到 m 然后等待，总时间为 (loops + 1) 秒 = 6 秒。没有观察到的部分：我预期没有睡眠时，更大的缓冲区也能让生产者在消费者运行之前放入多个值；实际跟踪里，消费者在生产者释放锁之后立刻取走每个数据，所以两种缓冲区大小下 NF 都很低。只有消费者比生产者慢时，更大的缓冲区才有作用。

## Q3: different systems

Prediction / 预测:
The program uses only standard POSIX threads (mutex, condition variables), so on any system with pthreads I expect the same logical behavior: the correct version never fails and every item is consumed once. Timings with sleep strings should be nearly the same because the sleeps dominate, but details such as which consumer is woken, and the exact trace, may differ because the scheduler differs.
程序只使用标准的 POSIX 线程（互斥量、条件变量），所以在任何支持 pthread 的系统上，我预计逻辑行为相同：正确版本不会失败，每个数据只被消费一次。带睡眠字符串的计时结果应该几乎相同，因为睡眠占主导；但具体哪个消费者被唤醒、跟踪输出的细节可能因调度器不同而不同。

Reasoning / 推理:
POSIX guarantees correctness, not scheduling order. With Mesa semantics, any woken thread must re-check its condition, so the result does not depend on who wakes first.
POSIX 保证正确性，不保证调度顺序。在 Mesa 语义下，任何被唤醒的线程都必须重新检查条件，所以结果不依赖谁先被唤醒。

Verified result / 验证结果:
I could only run the program on Linux (GitHub Codespaces, <uname -sr output>, <nproc> CPUs). I did not have a second system, so I could not compare across systems. As a small substitute I ran the same command twice on this machine (data/q3_run1.txt, q3_run2.txt): the two traces were different.
我只能在 Linux（GitHub Codespaces，<uname -sr 的输出>，<nproc> 个 CPU）上运行程序，没有第二个系统，所以无法跨系统比较。作为替代，我在这台机器上把同一条命令跑了两次（data/q3_run1.txt、q3_run2.txt）：两次跟踪不同。

Analysis / 分析:
The cross-system part of the prediction is not tested. The same-machine runs only show that <the schedule can change from run to run on one system / the schedule was the same in these two runs>, which is consistent with, but not proof of, the prediction that scheduling details are not guaranteed.
预测中跨系统的部分没有验证。同一台机器上的两次运行只能说明<同一系统上每次运行的调度也可能不同 / 这两次运行的调度相同>，这与"调度细节没有保证"的预测一致，但不能作为证明。

## Q4-Q7: 1 producer, 3 consumers, 10 items, sleep 1 s per consumer

Prediction / 预测:
Q4 (-m 1, sleep at c3): about 13 seconds. c3 is reached while the consumer still holds the lock, so each get is preceded by a 1 s sleep inside the critical section, and the three consumers and the producer are serialized. The program handles 10 items plus 3 end markers = 13 gets, so 13 x 1 s.
Q5 (-m 3, sleep at c3): about 13 seconds, no real change. The sleep is under the lock, so a bigger buffer does not allow any overlap.
Q6 (-m 1, sleep at c6): about 5 seconds. c6 is after the unlock, so the three consumers sleep at the same time. 13 gets shared by 3 consumers means the busiest consumer handles 5 items, so about 5 s.
Q7 (-m 3, sleep at c6): about 5 seconds. The consumers, not the buffer, are the bottleneck.
Q4（-m 1，在 c3 睡眠）：约 13 秒。到达 c3 时消费者仍持有锁，所以每次 get 之前都在临界区内睡眠 1 秒，三个消费者和生产者被串行化。程序共处理 10 个数据加 3 个结束标记 = 13 次 get，所以是 13 x 1 秒。
Q5（-m 3，在 c3 睡眠）：约 13 秒，没有实质变化。睡眠发生在持有锁期间，缓冲区更大也无法产生重叠。
Q6（-m 1，在 c6 睡眠）：约 5 秒。c6 在解锁之后，所以三个消费者同时睡眠。13 次 get 由 3 个消费者分担，最忙的消费者处理 5 个，所以约 5 秒。
Q7（-m 3，在 c6 睡眠）：约 5 秒。瓶颈是消费者而不是缓冲区。

Reasoning / 推理:
Sleeping while holding the lock blocks everyone else from the critical section; sleeping after releasing it lets the other consumers work in parallel.
持有锁时睡眠会让其他所有线程进不了临界区；释放锁之后睡眠，其他消费者可以并行工作。

Verified result / 验证结果:
Ran main-two-cvs-while -p 1 -c 3 -C <sleep strings> -l 10 -t. Total time: Q4 (-m 1, sleep at c3) 13.01 s, Q5 (-m 3, c3) 12.01 s, Q6 (-m 1, c6) 5.00 s, Q7 (-m 3, c6) 5.00 s. Outputs saved in data/q4.txt to data/q7.txt.
运行 main-two-cvs-while -p 1 -c 3 -C <睡眠字符串> -l 10 -t。总时间：Q4（-m 1，c3 睡眠）13.01 秒，Q5（-m 3，c3）12.01 秒，Q6（-m 1，c6）5.00 秒，Q7（-m 3，c6）5.00 秒。输出保存在 data/q4.txt 到 data/q7.txt。

Analysis / 分析:
Q4, Q6 and Q7 matched my predictions. Q5 did not: I predicted about 13 s and measured 12.01 s. My first explanation (one get found data in the buffer and skipped a wait) was only a guess, and the verbose trace data/q5_v.txt shows a different picture. The pause at c3 sits right after Cond_wait returns, so it is reached only by a consumer that has just been woken up, and that consumer sleeps 1 s while holding the lock. In the trace, C0 consumed all 10 items (C0 -> 10, C1 -> 0, C2 -> 0). Most of the c3 sleeps were done by C1 and C2: each time the producer signalled, one of them was woken, slept 1 s under the lock, found the buffer already emptied by C0, and went back to wait (c2). So the total time equals the number of c3 sleeps: 12 lines with c3 in the trace, 12 s. This is the chapter's point that being woken does not mean the condition is true, which is why wait must be inside a while loop. The main conclusion stays: a sleep under the lock serializes the producer and all consumers, so a larger buffer gives almost no speedup (13.01 s vs 12.01 s). A sleep at c6 is after the unlock, so the three consumers sleep in parallel: 13 gets shared by 3 consumers give about 5 s, and the buffer size does not matter because the consumers are the bottleneck.
Q4、Q6、Q7 与预测一致。Q5 不一致：我预测约 13 秒，实测 12.01 秒。我最初的解释（有一次 get 发现缓冲区里已有数据而跳过 wait）只是猜测，详细跟踪 data/q5_v.txt 显示的是另一种情况。c3 的暂停就在 Cond_wait 返回之后，所以只有刚被唤醒的消费者才会走到 c3，并且持锁睡 1 秒。在跟踪里，10 个数据全由 C0 消费（C0 -> 10，C1 -> 0，C2 -> 0）。大部分 c3 睡眠是 C1 和 C2 完成的：生产者每次发信号，就有一个消费者被唤醒，持锁睡 1 秒，醒来发现缓冲区已被 C0 取空，于是回到 wait（c2）。所以总时间等于 c3 睡眠的次数：跟踪里有 12 行 c3，即 12 秒。这正是本章强调的：被唤醒不等于条件为真，所以 wait 必须放在 while 循环里。主要结论不变：持锁睡眠会让生产者和所有消费者串行执行，所以更大的缓冲区几乎没有加速（13.01 秒对 12.01 秒）。c6 的睡眠在解锁之后，所以三个消费者并行睡眠：13 次 get 由 3 个消费者分担，约 5 秒，缓冲区大小无关，因为瓶颈在消费者。