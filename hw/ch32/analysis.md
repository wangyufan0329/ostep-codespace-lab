# Chapter 32 Homework (threads-bugs)
## Q1: vector-deadlock -n 2 -l 1 -v

Explanation / 说明 (written after running and reading the code, so it is not a prediction):
With -v, the program prints "->add(a, b)" when a thread enters vector_add and "<-add(a, b)" when it leaves; I take a and b to be the numbers of the two vectors (I did not read main-common.c to confirm). The lines of the second thread are indented, so the two threads can be told apart. Without -d, both threads call vector_add(0, 1) with the vectors in the same order, so there is nothing to deadlock on. In my run (data/q1_run1.txt) the output was: ->add(0, 1), <-add(0, 1), then the indented ->add(0, 1), <-add(0, 1). Five runs gave the same md5sum, so the output was identical every time. With one loop each, the work is so short that thread 0 seems to be finished before thread 1 starts, so the lines do not interleave (my interpretation, not measured).
加 -v 后，线程进入 vector_add 时打印 "->add(a, b)"，离开时打印 "<-add(a, b)"；我理解 a、b 是两个向量的编号（没有读 main-common.c 去确认）。第二个线程的行有缩进，所以能分清两个线程。不加 -d 时，两个线程都以相同的顺序调用 vector_add(0, 1)，所以不会死锁。我的这次运行（data/q1_run1.txt）输出是：->add(0, 1)、<-add(0, 1)，然后是带缩进的 ->add(0, 1)、<-add(0, 1)。5 次运行的 md5sum 相同，所以输出每次都一样。每个线程只循环 1 次，工作量很小，线程 0 似乎在线程 1 开始之前就做完了，所以各行没有交错（这是我的解释，没有测量）。

## Q2: vector-deadlock -n 2 -d, increasing -l

Prediction / 预测:
Without -d the program should not deadlock (to be checked by running it). With -d and -n 2, the number of deadlocked runs out of 20 grows with -l: close to 0 at -l 1, and close to 20 at -l 1000 and above. A run is "deadlocked" if it does not finish within a 2 s timeout (exit code 124). The program does not always deadlock, because a deadlock needs a particular interleaving.
没有 -d 时程序不应死锁（需要运行验证）。加上 -d 且 -n 2 时，20 次运行中死锁的次数随 -l 增大：-l 1 时接近 0，-l 1000 及以上接近 20。"死锁"指运行在 2 秒超时内没有结束（退出码 124）。程序并不总是死锁，因为死锁需要特定的交错执行。

Reasoning / 推理:
A deadlock needs the two threads to take their locks in opposite orders and to be interrupted between the first and the second lock, so that each one holds the lock the other one wants. This is possible in every loop iteration, but with a low probability each time, so more iterations give more chances of hitting it.
死锁需要两个线程以相反的顺序加锁，并且都在拿到第一把锁之后、拿第二把锁之前被打断，于是每个线程都持有对方想要的锁。每次循环都有这种可能，但每次的概率很低，所以循环越多，碰上的机会越多。

Verified result / 验证结果:
Without -d: ./vector-deadlock -n 2 -l 1000, 10 runs with timeout 2: all 10 ended with exit code 0. With -d and -n 2, 20 runs per setting; a run counts as deadlocked when the 2 s timeout killed it (exit code 124). Deadlocked runs: -l 1: 0/20, -l 10: 0/20, -l 100: 0/20, -l 1000: 20/20, -l 10000: 20/20 (data/q2_deadlock.txt). One more run of -l 1 -d ended with exit code 0.
不加 -d：./vector-deadlock -n 2 -l 1000 用 timeout 2 跑 10 次，10 次的退出码都是 0。加 -d 且 -n 2，每个设置跑 20 次；被 2 秒超时杀掉（退出码 124）的运行算作死锁。死锁的次数：-l 1：0/20，-l 10：0/20，-l 100：0/20，-l 1000：20/20，-l 10000：20/20（data/q2_deadlock.txt）。另外再跑一次 -l 1 -d，退出码为 0。

Analysis / 分析:
The prediction was mostly correct: no deadlock without -d, almost none at -l 1, and (almost) every run deadlocked at -l 1000 and above, so the code does not always deadlock but with enough loops it practically always does. What I did not predict was how sharp the change is: 0/20 at -l 100 and 20/20 at -l 1000, not a gradual growth. My interpretation is that with a short loop the first thread can finish before the second thread has even started, so the two threads never overlap; this I did not measure. The mechanism, from the code: vector_add locks the destination vector and then the source vector, and with -d every other thread calls it with the vectors swapped. If thread 0 holds the lock of v1 and waits for v2 while thread 1 holds v2 and waits for v1, nobody can continue. The window between the two lock calls is only a few instructions, so one iteration rarely hits it, but the many iterations of a long run almost surely do. I treat a timeout as a deadlock because without -d the program finishes at once; I did not attach a debugger to confirm it.
预测大体正确：不加 -d 不会死锁，-l 1 时几乎没有，-l 1000 及以上（几乎）每次都死锁，所以代码并不总是死锁，但循环足够多时几乎必然死锁。我没有预测到的是变化这么陡：-l 100 时 0/20，-l 1000 时 20/20，而不是平滑增长。我的解释是：循环很短时，第一个线程可能在第二个线程还没启动时就做完了，两个线程从未重叠；这一点我没有测量。从代码看机制：vector_add 先锁目标向量再锁源向量，加 -d 后每隔一个线程把两个向量的顺序对调。如果线程 0 持有 v1 的锁并等待 v2，同时线程 1 持有 v2 的锁并等待 v1，谁也无法继续。两次加锁调用之间的窗口只有几条指令，所以一次循环很少碰上，但长时间运行的大量循环几乎必然碰上。我把超时当作死锁，是因为不加 -d 时程序立刻结束；我没有用调试器去确认。

## Q3: vector-deadlock, changing -n

Prediction / 预测:
With -n 1 there is only one thread, so it cannot deadlock: all runs finish. With -n 2 or more and -d, a deadlock is possible, and more threads make it more likely to happen sooner. I do not expect any value of -n larger than 1 to guarantee that no deadlock occurs.
-n 1 时只有一个线程，不可能死锁：所有运行都能结束。-n 2 或更大并加 -d 时，死锁是可能的，线程越多越容易更早发生。我不认为大于 1 的任何 -n 值能保证不死锁。

Reasoning / 推理:
A deadlock needs at least two threads, each holding one lock and waiting for the other. With more threads, more pairs of threads can end up in that situation, and there are more interleavings.
死锁至少需要两个线程，各自持有一把锁并等待对方的锁。线程越多，能陷入这种局面的线程对越多，交错执行的可能也越多。

Verified result / 验证结果:
./vector-deadlock -n N -l 1000 -d, 20 runs for each N, deadlocked = killed by the 2 s timeout: -n 1: 0/20, -n 2: 19/20, -n 3: 20/20, -n 4: 19/20, -n 8: 20/20 (data/q3_threads.txt). The same setting -n 2 -l 1000 -d gave 20/20 in the Q2 experiment and 19/20 here.
./vector-deadlock -n N -l 1000 -d，每个 N 跑 20 次，被 2 秒超时杀掉算作死锁：-n 1：0/20，-n 2：19/20，-n 3：20/20，-n 4：19/20，-n 8：20/20（data/q3_threads.txt）。同样的设置 -n 2 -l 1000 -d 在 Q2 的实验里是 20/20，这里是 19/20。

Analysis / 分析:
The prediction was correct for what I could test: with one thread nothing deadlocks, and every value of -n above 1 deadlocked in most or all runs, so no -n above 1 guarantees safety. The README says -d makes every other thread call vector_add with the vectors in a different order, so for -n 3 thread 1 uses the opposite order of threads 0 and 2 and a deadlock is possible, which agrees with 20/20. I predicted that more threads make a deadlock more likely, but at -l 1000 the rate is already close to 100% for -n 2, so these numbers cannot show an effect of more threads (19, 20, 19 and 20 out of 20 differ only by one run, which the Q2 repeat shows can happen by chance). To see that effect I would need a smaller -l, which I did not test. With -n 1 there is no other thread, so no lock can be held by someone else; 0/20 agrees with that, but 20 runs are evidence and the reasoning is what shows it cannot happen.
就我能测试的部分而言预测是正确的：只有一个线程时不会死锁，-n 大于 1 的每个取值在大多数或全部运行中都死锁了，所以没有大于 1 的 -n 能保证安全。README 说 -d 让每隔一个线程用不同的顺序调用 vector_add，所以 -n 3 时线程 1 的顺序与线程 0、2 相反，可能死锁，与 20/20 一致。我预测线程越多越容易死锁，但在 -l 1000 时 -n 2 的比例已经接近 100%，所以这些数字显示不出线程变多的影响（19、20、19、20 次相差只有一次，Q2 的重复实验说明这种差别可能只是偶然）。要看到这个影响，需要用更小的 -l，我没有测试。-n 1 时没有别的线程，不会有锁被别人持有；0/20 与此一致，但 20 次运行只是证据，说明不可能发生的是推理。

## Q4: vector-global-order.c (reading the code)

Explanation / 说明 (from reading the code, not a prediction):
vector_add compares the addresses of the two vectors (lines 13 to 18) and always locks the vector with the lower address first, whichever order the arguments come in. So every thread takes any two locks in the same order, and with a fixed total order there can be no cycle of threads waiting for each other: the circular-wait condition of a deadlock cannot happen. This is why -d, which swaps the order of the arguments, no longer matters. The special case is v_dst == v_src (lines 19 to 22 and 28 to 29): then the code takes the lock only once and also unlocks it only once. If it locked both, it would lock the same mutex twice, and an ordinary (non-recursive) mutex would block the thread on itself forever. I did not run an experiment on the special case.
vector_add 比较两个向量的地址（第 13 到 18 行），无论参数以什么顺序传入，总是先锁地址较小的向量。所以每个线程对任意两把锁的加锁顺序都相同，而在固定的全序下不可能出现线程相互等待的环：死锁的循环等待条件不会发生。这就是为什么对调参数顺序的 -d 不再有影响。特殊情况是 v_dst == v_src（第 19 到 22 行和第 28 到 29 行）：此时代码只加一次锁，也只解一次锁。如果两把都锁，就会把同一个互斥量锁两次，而普通（非递归）互斥量会让线程永远阻塞在自己身上。我没有对这个特殊情况做实验。