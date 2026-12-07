# Chapter 32 Homework (threads-bugs)

## Q2: vector-deadlock -n 2 -d, increasing -l

Prediction / 预测:
Without -d the program should not deadlock (to be checked by running it). With -d and -n 2, the number of deadlocked runs out of 20 grows with -l: close to 0 at -l 1, and close to 20 at -l 1000 and above. A run is "deadlocked" if it does not finish within a 2 s timeout (exit code 124). The program does not always deadlock, because a deadlock needs a particular interleaving.
没有 -d 时程序不应死锁（需要运行验证）。加上 -d 且 -n 2 时，20 次运行中死锁的次数随 -l 增大：-l 1 时接近 0，-l 1000 及以上接近 20。"死锁"指运行在 2 秒超时内没有结束（退出码 124）。程序并不总是死锁，因为死锁需要特定的交错执行。

Reasoning / 推理:
A deadlock needs the two threads to take their locks in opposite orders and to be interrupted between the first and the second lock, so that each one holds the lock the other one wants. This is possible in every loop iteration, but with a low probability each time, so more iterations give more chances of hitting it.
死锁需要两个线程以相反的顺序加锁，并且都在拿到第一把锁之后、拿第二把锁之前被打断，于是每个线程都持有对方想要的锁。每次循环都有这种可能，但每次的概率很低，所以循环越多，碰上的机会越多。

Verified result / 验证结果:
(运行之后再填)

Analysis / 分析:
(运行之后再填)

## Q3: vector-deadlock, changing -n

Prediction / 预测:
With -n 1 there is only one thread, so it cannot deadlock: all runs finish. With -n 2 or more and -d, a deadlock is possible, and more threads make it more likely to happen sooner. I do not expect any value of -n larger than 1 to guarantee that no deadlock occurs.
-n 1 时只有一个线程，不可能死锁：所有运行都能结束。-n 2 或更大并加 -d 时，死锁是可能的，线程越多越容易更早发生。我不认为大于 1 的任何 -n 值能保证不死锁。

Reasoning / 推理:
A deadlock needs at least two threads, each holding one lock and waiting for the other. With more threads, more pairs of threads can end up in that situation, and there are more interleavings.
死锁至少需要两个线程，各自持有一把锁并等待对方的锁。线程越多，能陷入这种局面的线程对越多，交错执行的可能也越多。

Verified result / 验证结果:
(运行之后再填)

Analysis / 分析:
(运行之后再填)