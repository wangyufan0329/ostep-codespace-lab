# Chapter 30 Homework (threads-cv)

## Q1: main-two-cvs-while.c, understanding the code

Prediction / 预测:
This is the correct solution of Fig 30.14: one mutex, two condition variables (empty, fill), while loops around wait, and a buffer with MAX entries. Each producer produces its items and then puts one end-of-stream marker (-1) per consumer; each consumer loops until it receives a marker. I expect every run to end without an assertion failure, and every item to be consumed exactly once.
这是图 30.14 的正确方案：一把锁、两个条件变量（empty、fill）、wait 外面用 while、缓冲区有 MAX 个槽位。每个生产者生产完自己的数据后，为每个消费者放入一个结束标记（-1）；每个消费者循环到收到标记为止。我预计每次运行都没有断言失败，每个数据恰好被消费一次。

Reasoning / 推理:


Verified result / 验证结果:


Analysis / 分析:


## Q2: 1 producer, 1 consumer, buffer size 1 vs 3, consumer sleep at c6

Prediction / 预测:
With no sleep, the producer and the consumer take turns quickly, so num_full moves between 0 and m, and a larger buffer lets the producer put several values before the consumer runs, but the output and the final result are the same. When the consumer sleeps 1 s at c6 (after unlock), the producer fills the buffer up to m and then sleeps on empty, so num_full stays at m (or m-1 right after a get) while the consumer is busy. The total time is about (loops + 1) seconds (one end marker), because one consumer handles one item per second, no matter how large m is.
没有睡眠时，生产者和消费者很快轮流运行，num_full 在 0 到 m 之间变化；缓冲区越大，生产者能在消费者运行之前放入更多值，但输出和最终结果相同。消费者在 c6（解锁之后）睡眠 1 秒时，生产者很快把缓冲区填满到 m，然后在 empty 上睡眠，所以消费者忙时 num_full 保持在 m（或刚取走一个后的 m-1）。总时间约为 (loops + 1) 秒（多一个结束标记），因为一个消费者每秒处理一个数据，与 m 的大小无关。

Reasoning / 推理:


Verified result / 验证结果:


Analysis / 分析:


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
Q4, Q6 and Q7 matched my predictions. Q5 did not: I predicted about 13 s but measured 12.01 s. My reasoning was partly wrong: I assumed the c3 pause happens before every get. In the code, c3 is placed right after Cond_wait inside the while loop, so a consumer sleeps there only when it actually had to wait for data, and it sleeps while holding the lock. With -m 1 all 13 gets seem to involve a wait (13.01 s). With -m 3 one get probably found data already in the buffer and skipped the wait, so one 1 s sleep was skipped (12.01 s). This explanation is my interpretation of the code, not traced step by step. The main conclusion is unchanged: a sleep under the lock serializes the consumers and the producer, so a bigger buffer gives almost no speedup (13.01 s vs 12.01 s). A sleep at c6 is after the unlock, so the three consumers sleep in parallel: 13 gets shared by 3 consumers gives about 5 s, and the buffer size does not matter because the consumers are the bottleneck.
Q4、Q6、Q7 与预测一致。Q5 不一致：我预测约 13 秒，实测 12.01 秒。我的推理有一部分是错的：我以为 c3 的暂停发生在每次 get 之前。实际上代码里 c3 在 while 循环内、Cond_wait 返回之后，所以消费者只有在确实需要等待数据时才会在这里睡眠，并且是持有锁睡眠。-m 1 时 13 次 get 看起来都需要等待（13.01 秒）。-m 3 时有一次 get 可能发现缓冲区里已经有数据，跳过了 wait，少睡了一次 1 秒（12.01 秒）。这个解释是我根据代码做的推断，没有逐步追踪验证。主要结论不变：持锁睡眠会让消费者和生产者串行执行，所以更大的缓冲区几乎没有加速（13.01 秒对 12.01 秒）。c6 的睡眠在解锁之后，所以三个消费者并行睡眠：13 次 get 由 3 个消费者分担，约 5 秒，缓冲区大小无关，因为瓶颈在消费者。
