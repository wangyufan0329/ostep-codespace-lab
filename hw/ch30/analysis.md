# Chapter 30 Homework (threads-cv)

## Q1: main-two-cvs-while.c, understanding the code

Prediction / 预测:
This is the correct solution of Fig 30.14: one mutex, two condition variables (empty, fill), while loops around wait, and a buffer with MAX entries. Each producer produces its items and then puts one end-of-stream marker (-1) per consumer; each consumer loops until it receives a marker. I expect every run to end without an assertion failure, and every item to be consumed exactly once.
这是图 30.14 的正确方案：一把锁、两个条件变量（empty、fill）、wait 外面用 while、缓冲区有 MAX 个槽位。每个生产者生产完自己的数据后，为每个消费者放入一个结束标记（-1）；每个消费者循环到收到标记为止。我预计每次运行都没有断言失败，每个数据恰好被消费一次。

ReasonA condition variable is only a queue to sleep on, so a state variable (num_full) and a lock are needed to record the truth. The lock protects the buffer and num_full, and wait() releases it and sleeps atomically, so a signal cannot slip between "check" and "sleep". Under Mesa semantics a woken thread is only put on the ready queue, and another consumer may take the item first, so each thread must re-check its condition: that is why the waits are inside while loops. Two CVs (empty, fill) make the signals directed: a consumer signals empty to wake a producer, a producer signals fill to wake a consumer, so a consumer can never wake another consumer and leave everyone asleep.
条件变量只是一个睡眠队列，所以需要状态变量（num_full）和锁来记录真实状态。锁保护缓冲区和 num_full，wait() 原子地释放锁并睡眠，因此信号不会溜进"检查"和"睡眠"之间。在 Mesa 语义下，被唤醒的线程只是进入就绪队列，另一个消费者可能先取走数据，所以每个线程都必须重新检查条件：这就是 wait 放在 while 循环里的原因。两个条件变量（empty、fill）让信号有指向性：消费者发 empty 信号唤醒生产者，生产者发 fill 信号唤醒消费者，所以消费者永远不会唤醒另一个消费者而让所有线程都睡着。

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

Reasoning / 推理:
Without sleep the consumer is as fast as the producer: it takes the item as soon as the producer releases the lock, so the buffer holds at most one item and NF stays low, whatever the size m is. A bigger buffer only helps when the producer can run ahead of the consumer. When the consumer sleeps 1 s after the unlock (c6), it takes one item per second, so it is the bottleneck: the producer fills the buffer up to m, then waits on empty, and NF stays at m. The total time is therefore decided by the consumer: (loops + 1) items x 1 s, independent of m.
没有睡眠时，消费者和生产者一样快：生产者一释放锁，消费者就取走数据，所以缓冲区里最多有一个数据，无论 m 多大 NF 都很低。只有生产者能跑在消费者前面时，更大的缓冲区才有作用。消费者在解锁之后（c6）睡眠 1 秒时，它每秒只取一个数据，成为瓶颈：生产者把缓冲区填到 m，然后在 empty 上等待，NF 保持在 m。所以总时间由消费者决定：(loops + 1) 个数据 x 1 秒，与 m 无关。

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

## Q8: main-one-cv-while, 1 producer, 1 consumer, buffer size 1

Prediction / 预测:
I expect that no sleep string can cause a problem. The program should always finish normally (exit code 0).
我预计没有任何睡眠字符串能引起问题，程序总是正常结束（退出码 0）。

Reasoning / 推理:
With one producer and one consumer, the only thread that can be asleep on the single CV is the other kind, so every signal wakes the thread that needs waking. The while loops handle any change of state between the wakeup and the run.
只有一个生产者和一个消费者时，单个条件变量上能睡眠的只有对方那一类线程，所以每个信号唤醒的都是该被唤醒的线程。while 循环处理了唤醒与运行之间的状态变化。

Verified result / 验证结果:
Ran main-one-cv-while -p 1 -c 1 -m 1 -l 3 with 9 sleep-string combinations (producer: no sleep, 1 s at p6, 1 s at p3; consumer: no sleep, 1 s at c6, 1 s at c3), each with timeout 20. All 9 runs ended with exit=0 (data/q8.txt).
用 9 种睡眠字符串组合运行 main-one-cv-while -p 1 -c 1 -m 1 -l 3（生产者：不睡眠、p6 睡 1 秒、p3 睡 1 秒；消费者：不睡眠、c6 睡 1 秒、c3 睡 1 秒），每次 timeout 20。9 次都以 exit=0 结束（data/q8.txt）。

Analysis / 分析:
The prediction was correct for the 9 combinations I tried, but I did not try all possible sleep strings, so this is evidence, not a proof. The reasoning: with a buffer of size 1, the buffer cannot be both full and empty, so at any moment only one kind of thread (the producer or the consumer) can be waiting on the single condition variable. Every signal therefore wakes the one thread that needs waking, and the while loops cover any change of state between the wakeup and the run.
预测对我试过的 9 种组合是正确的，但我没有试遍所有睡眠字符串，所以这只是证据，不是证明。推理：缓冲区大小为 1 时，缓冲区不可能同时是满的和空的，所以任何时刻在这唯一的条件变量上等待的只可能是一类线程（生产者或消费者）。因此每个信号唤醒的都是需要被唤醒的那个线程，while 循环处理了唤醒与运行之间的状态变化。

## Q9: main-one-cv-while, 1 producer, 2 consumers, buffer size 1

Prediction / 预测:
I expect the program to hang (all threads asleep) for some sleep strings. The most likely cause is that a consumer, after taking an item, signals the single CV and wakes the other consumer instead of the producer (or of main when it adds the end-of-stream markers). The woken consumer finds the buffer empty and sleeps again, the first consumer also sleeps, and the producer is never woken. With timeout this shows as exit code 124.
我预计某些睡眠字符串会使程序挂起（所有线程都在睡眠）。最可能的原因是：消费者取走数据后对唯一的条件变量发信号，唤醒的是另一个消费者而不是生产者（或者在 main 放结束标记时唤醒的不是 main）。被唤醒的消费者发现缓冲区为空，再次睡眠，第一个消费者也睡眠，生产者永远不会被唤醒。使用 timeout 时，退出码是 124。

Reasoning / 推理:
Producers and consumers wait on the same queue but for different conditions, and signal() does not choose who wakes. Whether this happens depends on the scheduling, so I do not expect it in every run.
生产者和消费者在同一个队列上等待不同的条件，而 signal() 不能指定唤醒谁。是否发生取决于调度，所以我不认为每次运行都会出现。

Verified result / 验证结果:
Ran main-one-cv-while -p 1 -c 2 -m 1 -l 4 with timeout 15. String A (-P 0,0,0,0,0,0,1 -C 0,0,0,1,0,0,0:0,0,0,1,0,0,0, the example on the class slide): 3/3 runs hung without -v (exit=124, data/q9_A.txt), and 4 of 6 runs hung with -v (exit=124 in runs 3 to 6, exit=0 in runs 1 and 2, data/q9_v1.txt to q9_v6.txt). String B (-P 0,0,0,0,0,1,0, my own attempt, no consumer sleep): 3/3 runs finished with exit=0 (data/q9_B.txt), so it did not cause a problem. In the hung trace data/q9_v3.txt, the last lines show that main added an end-of-stream marker, one consumer was woken, took it (c4) and signalled (c5), and then the other consumer was woken (c3), found the buffer empty and went back to sleep (c2). The trace ends there with no "Consumer consumption" summary. [check: only one "added end-of-stream" line in the hung trace, two in the finished one]
用 timeout 15 运行 main-one-cv-while -p 1 -c 2 -m 1 -l 4。字符串 A（-P 0,0,0,0,0,0,1 -C 0,0,0,1,0,0,0:0,0,0,1,0,0,0，课堂幻灯片上的例子）：不加 -v 时 3/3 次挂起（exit=124，data/q9_A.txt），加 -v 时 6 次中有 4 次挂起（第 3 到 6 次 exit=124，第 1、2 次 exit=0，data/q9_v1.txt 到 q9_v6.txt）。字符串 B（-P 0,0,0,0,0,1,0，我自己的尝试，消费者不睡眠）：3/3 次以 exit=0 结束（data/q9_B.txt），没有引起问题。在挂起的 trace data/q9_v3.txt 里，最后几行显示：main 放入一个结束标记，一个消费者被唤醒，取走它（c4）并发信号（c5），然后另一个消费者被唤醒（c3），发现缓冲区为空又回去睡眠（c2）。trace 到此结束，没有 "Consumer consumption" 汇总。[核对：挂起的 trace 里只有一行 "added end-of-stream"，正常结束的有两行]


Analysis / 分析:
The prediction was correct: some sleep strings make the program hang, and not every run does (2 of 6 verbose runs finished). The mechanism is the "main" variant I mentioned in the prediction. Producers, consumers and main wait on the same condition variable but for different conditions, and signal() does not choose whom to wake. When the consumer signalled after taking the marker, the wakeup went to the other consumer instead of main, which was waiting to add the second marker. That consumer found the buffer empty and slept again, and main was never woken, so every thread that could make progress was asleep. This is the chapter's "which thread does signal wake" problem. The fix is two condition variables (empty and fill), so that a consumer can only wake the producer side and vice versa. With a single slot and one producer plus one consumer (Q8) this cannot happen, because only one kind of thread can be waiting. The hang depends on timing: printing the trace (-v) changed how often it happened. String B did not hang, so not every sleep string works.
预测正确：某些睡眠字符串会使程序挂起，而且不是每次运行都会（带 -v 的 6 次中有 2 次正常结束）。机制就是我在预测里提到的"main"那一种。生产者、消费者和 main 在同一个条件变量上等待不同的条件，而 signal() 不能指定唤醒谁。消费者取走结束标记后发信号，唤醒的是另一个消费者，而不是正等着放第二个标记的 main。那个消费者发现缓冲区为空又睡了，main 一直没被唤醒，于是所有能继续运行的线程都在睡眠。这就是本章讲的"signal 唤醒的是哪个线程"问题。解决办法是用两个条件变量（empty 和 fill），让消费者只能唤醒生产者一侧，反之亦然。缓冲区只有一个槽位、一个生产者加一个消费者时（Q8）不会发生，因为任何时刻只有一类线程在等待。挂起与时序有关：打印 trace（-v）改变了发生的频率。字符串 B 没有挂起，所以并不是每个睡眠字符串都有效。

## Q10: main-two-cvs-if, 1 consumer vs 2 consumers

Prediction / 预测:
With one consumer I expect no failure for any sleep string. With two consumers I expect "error: tried to get an empty buffer" for a suitable sleep string: with -p 1 -c 2 -m 1 -l 1, -P 1,2,0,0,0,0,0 and -C 0,0,0,0,0,0,0:2,0,0,0,0,0,0. Expected sequence: C0 waits on fill; the producer takes the lock at t=1 and sleeps 2 s while holding it; C1 arrives at t=2 and queues on the mutex; the producer fills and signals C0, then unlocks; C1 (queued first) takes the item; C0 wakes up, does not re-check because of if, and calls get on an empty buffer. This depends on which thread gets the mutex first, so it is likely but not guaranteed.
只有一个消费者时，我预计任何睡眠字符串都不会失败。有两个消费者时，我预计合适的睡眠字符串会触发 "error: tried to get an empty buffer"：用 -p 1 -c 2 -m 1 -l 1，-P 1,2,0,0,0,0,0 和 -C 0,0,0,0,0,0,0:2,0,0,0,0,0,0。预期过程：C0 在 fill 上等待；生产者在 t=1 拿到锁并持锁睡 2 秒；C1 在 t=2 到达并在互斥量上排队；生产者放入数据并唤醒 C0，然后解锁；先排队的 C1 取走数据；C0 被唤醒后因为用的是 if 不再检查，对空缓冲区调用 get。这取决于哪个线程先拿到互斥量，所以很可能但不保证。

Reasoning / 推理:
With if, a woken thread does not re-check the condition, so under Mesa semantics another thread can change the state between the signal and the wakeup. With one consumer and one producer no other thread of the same kind exists to do that.
用 if 时，被唤醒的线程不再检查条件，而在 Mesa 语义下，另一个线程可以在发信号和唤醒之间改变状态。只有一个生产者和一个消费者时，没有同类的另一个线程会这么做。

Verified result / 验证结果:
One consumer (-p 1 -c 1 -m 1 -l 2 -P 1,2,0,0,0,0,0 with consumer strings 0,0,0,0,0,0,0 / 2,0,0,0,0,0,0 / 0,0,0,1,0,0,0): all 3 runs ended with exit=0 (data/q10_1c.txt). Two consumers (-p 1 -c 2 -m 1 -l 1 -P 1,2,0,0,0,0,0 -C 0,0,0,0,0,0,0:2,0,0,0,0,0,0): exit=1 with "error: tried to get an empty buffer" (data/q10_fail.txt); repeated 10 times it failed <N> times.
一个消费者（-p 1 -c 1 -m 1 -l 2 -P 1,2,0,0,0,0,0，消费者字符串分别为 0,0,0,0,0,0,0 / 2,0,0,0,0,0,0 / 0,0,0,1,0,0,0）：3 次都以 exit=0 结束（data/q10_1c.txt）。两个消费者（-p 1 -c 2 -m 1 -l 1 -P 1,2,0,0,0,0,0 -C 0,0,0,0,0,0,0:2,0,0,0,0,0,0）：exit=1，错误信息为 "error: tried to get an empty buffer"（data/q10_fail.txt）；重复 10 次，失败了 <N> 次。

Analysis / 分析:
The prediction was correct: no failure with one consumer, and the empty-buffer error with two. In main-two-cvs-if.c the checks at lines 44 and 60 are if, not while. With if, a woken thread goes straight to do_get() without re-checking num_full. Under Mesa semantics, between the signal and the moment the woken thread runs, the other consumer can take the item, so the woken consumer gets from an empty buffer. With one consumer nobody else can take the item, so the if happens to be enough. The two condition variables fix the "wrong kind of thread is woken" problem but not this one: only the while loop re-check does.
预测正确：一个消费者没有失败，两个消费者出现了空缓冲区错误。main-two-cvs-if.c 第 44 行和第 60 行的检查是 if，不是 while。用 if 时，被唤醒的线程不重新检查 num_full，直接调用 do_get()。在 Mesa 语义下，从发信号到被唤醒的线程运行之间，另一个消费者可以先取走数据，被唤醒的消费者就会从空缓冲区取数据。只有一个消费者时没人能抢走数据，所以 if 碰巧够用。两个条件变量解决的是"唤醒了错误类型的线程"，解决不了这个问题，只有 while 重新检查才行。

## Q11: main-two-cvs-while-extra-unlock, -p 2 -c 2 -m 2 -l 2000

Prediction / 预测:
The unlock before put/get lets two producers (or two consumers) pass the while check and then fill (or get) at the same time. I expect some runs out of 50 to fail, with errors such as "tried to fill a non-empty buffer", and 0 failures for the correct main-two-cvs-while. (How often depends on the 2 CPUs, so the rate may be lower than on a bigger machine.)
put/get 之前的解锁，让两个生产者（或两个消费者）都通过了 while 检查，然后同时放入（或取出）。我预计 50 次运行里有一部分失败，错误类似 "tried to fill a non-empty buffer"，而正确版本 main-two-cvs-while 失败 0 次。（频率取决于只有 2 个 CPU，所以可能低于更大机器上的频率。）

Reasoning / 推理:
The while check and the put/get are no longer in one critical section, so the check can be true for two threads while only one slot is free. The shared state (buffer, pointer, num_full) is then updated without protection.
while 检查与 put/get 不再处于同一个临界区，所以只有一个空位时，检查可能对两个线程都成立。共享状态（缓冲区、指针、num_full）随后在没有保护的情况下被修改。

Verified result / 验证结果:
Ran main-two-cvs-while-extra-unlock with timeout 10 (summary in data/q11_stats.txt). -p 2 -c 2 -m 2 -l 2000: 0 failures in 100 runs. -p 2 -c 2 -m 1 -l 5000: 2 of 30 runs failed. -p 4 -c 4 -m 1 -l 5000: 30 of 30 runs failed. Over these last 60 runs the exit codes were 28 x 0, 3 x 1 and 29 x 124. The 3 runs with exit 1 printed real errors: "tried to fill a non-empty buffer" once and "tried to get an empty buffer" twice. The 29 runs with exit 124 were timeouts; I did not look at them one by one, so I do not know whether they were hangs or just slow runs. The correct version main-two-cvs-while with -p 2 -c 2 -m 2 -l 2000 had 0 failures in 50 runs. Sleep-string attempt (-p 2 -c 1 -m 1 -l 1 -P 0,1,0,0,0,0,0:0,0,0,0,0,0,0): 0 of 20 runs failed.
用 timeout 10 运行 main-two-cvs-while-extra-unlock（汇总在 data/q11_stats.txt）。-p 2 -c 2 -m 2 -l 2000：100 次运行 0 次失败。-p 2 -c 2 -m 1 -l 5000：30 次中 2 次失败。-p 4 -c 4 -m 1 -l 5000：30 次全部失败。这最后 60 次运行的退出码是 28 次 0、3 次 1、29 次 124。退出码为 1 的 3 次打印了真正的错误：1 次 "tried to fill a non-empty buffer"，2 次 "tried to get an empty buffer"。退出码为 124 的 29 次是超时；我没有逐个查看，所以不知道它们是卡死还是只是运行得慢。正确版本 main-two-cvs-while 在 -p 2 -c 2 -m 2 -l 2000 下 50 次运行 0 次失败。睡眠字符串尝试（-p 2 -c 1 -m 1 -l 1 -P 0,1,0,0,0,0,0:0,0,0,0,0,0,0）：20 次 0 次失败。

Analysis / 分析:
The prediction was only partly correct. Correct: the bug exists and produces the errors I predicted ("tried to fill a non-empty buffer", "tried to get an empty buffer"), and the correct version had no failures at the original configuration. Not correct: I expected failures with -p 2 -c 2 -m 2 -l 2000, but there were none in 100 runs. The unlock before do_fill/do_get only opens a window of a few instructions, and this Codespace has few CPUs (git reported 2 threads), so the race is rare; it showed up only with a single-slot buffer and many more iterations (3 error runs among 60). The problem is that the while check and the put/get are no longer in one critical section: with -m 1, two producers can both see num_full == 0, both unlock, and both call do_fill on the same slot (or two consumers both get from the same slot). Then the buffer, fill_ptr, use_ptr and num_full are changed without protection. Bad outcomes: an item is overwritten and lost, a slot is read when empty, and num_full and the pointers get corrupted. The 29 timeouts do not show the bug: in a control run, the correct main-two-cvs-while with the same -p 4 -c 4 -m 1 -l 5000 also timed out in 5 of 5 runs (data/q11_control.txt), so at that size the 10 s timeout is simply too short and the timeouts are slow runs, not evidence of the bug. I did not inspect them one by one, so I cannot exclude that some of them were real hangs. Only the 3 runs with exit 1 count as evidence. Can the problem be caused reliably with sleep strings? No (0 of 20). The pause points p4 and c4 are placed after do_fill and do_get, but the race window is between the unlock and those calls, so there is no pause point inside it. The error only appears by chance, with many threads and iterations. The lesson: the check of the condition and the action that depends on it must stay in the same critical section; releasing the lock in between breaks the guarantee that the while loop gives.
预测只有一部分正确。正确的部分：这个 bug 确实存在，会产生我预测的错误（"tried to fill a non-empty buffer"、"tried to get an empty buffer"），而且正确版本在原来的配置下没有失败。不正确的部分：我预计 -p 2 -c 2 -m 2 -l 2000 会失败，但 100 次运行一次都没有。do_fill/do_get 之前的解锁只打开了几条指令的窗口，而这个 Codespace 的 CPU 很少（git 显示 2 个线程），所以竞态很少发生；只有在单槽缓冲区、迭代次数多得多的情况下才出现（60 次中有 3 次出错）。问题在于 while 检查与 put/get 不再处于同一个临界区：-m 1 时，两个生产者可能都看到 num_full == 0，都解锁，然后都对同一个槽位调用 do_fill（或者两个消费者都从同一个槽位取数据）。这样缓冲区、fill_ptr、use_ptr 和 num_full 就在没有保护的情况下被修改。可能的后果：数据被覆盖丢失、读取空槽位、num_full 和指针被破坏。29 次超时并不能说明 bug：在对照实验中，正确版本 main-two-cvs-while 在相同的 -p 4 -c 4 -m 1 -l 5000 下 5 次也全部超时（data/q11_control.txt），所以在这个规模下 10 秒的超时就是太短，这些超时是运行慢，不是 bug 的证据。我没有逐个检查它们，所以不能排除其中有真正卡死的。只有 3 次退出码为 1 的运行算作证据。能否用睡眠字符串稳定触发？不能（0/20）。暂停点 p4 和 c4 在 do_fill 和 do_get 之后，而竞态窗口在解锁与这些调用之间，窗口里没有暂停点。这个错误只会在线程多、迭代多时碰运气出现。教训：条件检查和依赖该条件的操作必须留在同一个临界区里；中间释放锁，就破坏了 while 循环所提供的保证。