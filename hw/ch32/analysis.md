# Chapter 32 Homework (threads-bugs)
## Q1: vector-deadlock -n 2 -l 1 -v

Explanation / 说明 (written after running and reading the code, so it is not a prediction):
With -v, the program prints "->add(a, b)" when a thread enters vector_add and "<-add(a, b)" when it leaves; I take a and b to be the numbers of the two vectors (confirmed afterwards in main-common.c: print_info prints the numbers of the two vectors and indents the line by thread_id). The lines of the second thread are indented, so the two threads can be told apart. Without -d, both threads call vector_add(0, 1) with the vectors in the same order, so there is nothing to deadlock on. In my run (data/q1_run1.txt) the output was: ->add(0, 1), <-add(0, 1), then the indented ->add(0, 1), <-add(0, 1). Five runs gave the same md5sum, so the output was identical every time. With one loop each, the work is so short that thread 0 seems to be finished before thread 1 starts, so the lines do not interleave (my interpretation, not measured).
加 -v 后，线程进入 vector_add 时打印 "->add(a, b)"，离开时打印 "<-add(a, b)"；我理解 a、b 是两个向量的编号（之后在 main-common.c 里确认了：print_info 打印两个向量的编号，并按线程编号缩进该行）。第二个线程的行有缩进，所以能分清两个线程。不加 -d 时，两个线程都以相同的顺序调用 vector_add(0, 1)，所以不会死锁。我的这次运行（data/q1_run1.txt）输出是：->add(0, 1)、<-add(0, 1)，然后是带缩进的 ->add(0, 1)、<-add(0, 1)。5 次运行的 md5sum 相同，所以输出每次都一样。每个线程只循环 1 次，工作量很小，线程 0 似乎在线程 1 开始之前就做完了，所以各行没有交错（这是我的解释，没有测量）。

Addendum / 补充 (-l 100):
Ten runs of ./vector-deadlock -n 2 -l 100 -v gave 5 different md5sums (counts 2, 1, 1, 5, 1), so with 100 loops the printed output is not the same from run to run, unlike -l 1, where five runs were identical. I take the difference to be the order in which the lines of the two threads are interleaved; I did not diff the outputs to confirm it.
对 ./vector-deadlock -n 2 -l 100 -v 运行 10 次，得到 5 种不同的 md5sum（次数 2、1、1、5、1），所以循环 100 次时输出每次运行都不完全相同，而 -l 1 时 5 次是完全相同的。我认为差别在于两个线程的输出行交错的顺序；我没有用 diff 去确认。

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
## Q5-Q6: vector-global-order timing (-t)

Prediction / 预测:
Q5: ./vector-global-order -t -n 2 -l 100000 -d finishes in well under 1 second. With 10 times more loops (-l 1000000) the time grows about 10 times, because the work is simply 10 times larger. With 4 threads on the same two vectors (-n 4) the time is about twice that of n=2 or more, because the threads need the same two locks, so their additions cannot overlap and the total work doubles.
Q6: With -p each thread gets its own vectors, so the threads do not share any lock. The machine has 2 CPUs, so I expect -p to be at least about 2 times faster than the same-vector runs for both -n 2 and -n 4 (it cannot be better than the number of CPUs for the parallelism, but a contended lock is slower than an uncontended one, so more than 2 is possible).
Q5：./vector-global-order -t -n 2 -l 100000 -d 在远少于 1 秒的时间内结束。循环增加 10 倍（-l 1000000）时，时间大约增长 10 倍，因为工作量就是 10 倍。4 个线程使用同样两个向量（-n 4）时，时间大约是 n=2 的 2 倍或更多，因为线程需要同样的两把锁，加法无法重叠，总工作量翻倍。
Q6：加 -p 后，每个线程有自己的向量，线程之间不共享任何锁。这台机器有 2 个 CPU，所以我预计 -n 2 和 -n 4 的 -p 版本都至少比同一向量的版本快约 2 倍（并行度不会超过 CPU 数，但有竞争的锁比无竞争的锁更慢，所以也可能超过 2 倍）。

Note / 说明: I had read the results on class slide 34 (measured on another machine) before I wrote these predictions, so they are not independent of that slide. The numbers I report below are my own measurements.
说明：我写这些预测之前已经看过课件第 34 页的结果（在另一台机器上测得），所以这些预测并不独立于那张幻灯片。下面报告的数字都是我自己测的。

Reasoning / 推理:
Without -p all threads add to the same destination vector and read the same source vector, and each addition holds both locks for its whole duration, so the threads run one after the other. With -p there are different locks for each thread, so the work can really run at the same time on the CPUs.
不加 -p 时，所有线程对同一个目标向量做加法，读同一个源向量，而每次加法在整个过程中都持有两把锁，所以线程是一个接一个运行的。加 -p 时每个线程有不同的锁，所以工作可以在 CPU 上真正同时运行。

Verified result / 验证结果:
Median of 5 runs of ./PROGRAM -t -n N [-p] -l L -d, in seconds (data/q5_10_times_100000.txt and q5_10_times_1000000.txt). The timer prints only two decimals, so 0.01 to 0.03 are coarse; the -l 1000000 numbers are more reliable.
-l 100000, n=2 / n=2 -p / n=4 / n=4 -p: global-order 0.03 / 0.01 / 0.15 / 0.02; try-wait 0.06 / 0.01 / 0.20 / 0.02; avoid-hold-and-wait 0.03 / 0.01 / 0.05 / 0.02; nolock 0.14 / 0.03 / 0.26 / 0.06.
-l 1000000, n=2 / n=2 -p / n=4 / n=4 -p: global-order 0.35 / 0.10 / 2.13 / 0.20; try-wait 0.62 / 0.11 / 2.70 / 0.20; avoid-hold-and-wait 0.62 / 0.11 / 0.40 / 0.24; nolock 1.70 / 0.30 / 2.60 / 0.59.
For vector-global-order: -n 2 -l 100000 took 0.03 s and -l 1000000 took 0.35 s (about 12 times longer for 10 times the loops). With -n 4 (same vectors) it took 0.15 s and 2.13 s, 5 and 6 times the n=2 time. With -p: n=2 took 0.01 s and 0.10 s, n=4 took 0.02 s and 0.20 s, so -p made n=2 run 3.0 and 3.5 times faster and n=4 run 7.5 and 10.7 times faster.
5 次运行的中位数，./程序 -t -n N [-p] -l L -d，单位秒（data/q5_10_times_100000.txt 和 q5_10_times_1000000.txt）。计时器只打印两位小数，所以 0.01 到 0.03 很粗糙；-l 1000000 的数字更可靠。
-l 100000，n=2 / n=2 -p / n=4 / n=4 -p：global-order 0.03 / 0.01 / 0.15 / 0.02；try-wait 0.06 / 0.01 / 0.20 / 0.02；avoid-hold-and-wait 0.03 / 0.01 / 0.05 / 0.02；nolock 0.14 / 0.03 / 0.26 / 0.06。
-l 1000000，n=2 / n=2 -p / n=4 / n=4 -p：global-order 0.35 / 0.10 / 2.13 / 0.20；try-wait 0.62 / 0.11 / 2.70 / 0.20；avoid-hold-and-wait 0.62 / 0.11 / 0.40 / 0.24；nolock 1.70 / 0.30 / 2.60 / 0.59。
对 vector-global-order：-n 2 -l 100000 用了 0.03 秒，-l 1000000 用了 0.35 秒（循环多 10 倍，时间约为 12 倍）。-n 4（同样的向量）用了 0.15 秒和 2.13 秒，是 n=2 的 5 倍和 6 倍。加 -p：n=2 用了 0.01 秒和 0.10 秒，n=4 用了 0.02 秒和 0.20 秒，所以 -p 让 n=2 快了 3.0 和 3.5 倍，让 n=4 快了 7.5 和 10.7 倍。

Analysis / 分析:
Q5 and Q6 were mostly correct. Q5: the run takes far less than 1 s, and the time grows with the loops (about 12 times for n=2). For n=4 it grew about 14 times, more than the 10 times I predicted; I did not investigate why. With 4 threads on the same vectors the time was 5 to 6 times that of 2 threads, I had predicted about 2 times or more: the direction was right but the size was larger than the doubling of the work. A possible reason is the cost of the threads waiting for each other's locks (4 threads on, I assume, 2 CPUs: git reported 2 threads and I did not run nproc); I did not measure it. Q6: with -p each thread has its own two vectors, so no lock is shared, and the speed-up was 3 to 3.5 times for n=2 and 7.5 to 10.7 times for n=4, more than the "at least about 2 times" I predicted, which fits my note that a contended lock is slower than an uncontended one. With -p the n=4 time is about twice the n=2 time (0.20 s against 0.10 s), which fits 4 threads of work on 2 CPUs. I had read class slide 34 before I wrote the predictions, so they were not independent of it.
Q5 和 Q6 大部分正确。Q5：运行远少于 1 秒，时间随循环增加而增长（n=2 时约 12 倍）。n=4 时增长了约 14 倍，比我预测的 10 倍多，我没有研究原因。4 个线程使用同样的向量时，时间是 2 个线程的 5 到 6 倍，我预测的是约 2 倍或更多：方向对，但幅度比工作量翻倍要大。可能的原因是线程互相等待对方的锁的开销（4 个线程跑在我认为是 2 个 CPU 上：git 显示 2 个线程，我没有运行 nproc）；我没有测量。Q6：加 -p 后每个线程有自己的两个向量，不共享任何锁，加速在 n=2 时是 3 到 3.5 倍，n=4 时是 7.5 到 10.7 倍，比我预测的"至少约 2 倍"更多，这与我之前写的"有竞争的锁比没有竞争的锁更慢"一致。加 -p 时 n=4 的时间约是 n=2 的 2 倍（0.20 秒对 0.10 秒），符合 4 个线程的工作跑在 2 个 CPU 上。我写预测之前已经看过课件第 34 页，所以预测并不独立于它。

## Q7: vector-try-wait.c

Prediction / 预测:
(a) The first pthread_mutex_trylock (line 16) is not needed: a thread that holds no lock cannot be part of a deadlock while it waits for its first lock, so a plain pthread_mutex_lock on v_dst would be correct too, and it would sleep instead of spinning. (b) With -n 1, "Retries" is 0, because no trylock can fail. (c) The number of retries grows quickly with the number of threads: few retries for -n 2, many more for -n 4 and -n 8, because more threads compete for the same two locks. (d) Speed: with -n 2 it is about as fast as vector-global-order; with -n 4 on the same vectors (no -p) it is clearly slower, because each failed second trylock costs an unlock and a new attempt; with -p there is no contention and it is about as fast as global-order. The printed "Retries" may be a little too low in a contended run, because retry++ runs while only the destination lock is held, so two threads holding different destination locks (as with -d) can increment it at the same time.
(a) 第一次 pthread_mutex_trylock（第 16 行）不是必需的：不持有任何锁的线程在等待第一把锁时不会参与死锁，所以对 v_dst 直接用普通的 pthread_mutex_lock 也是正确的，而且它会睡眠而不是空转。(b) -n 1 时 "Retries" 为 0，因为没有 trylock 会失败。(c) 重试次数随线程数增长很快：-n 2 时很少，-n 4 和 -n 8 时多得多，因为更多线程争夺同样的两把锁。(d) 速度：-n 2 时与 vector-global-order 差不多快；-n 4 且使用同样的向量（不加 -p）时明显更慢，因为每次第二个 trylock 失败都要付出一次解锁和一次重新尝试的代价；加 -p 时没有竞争，与 global-order 差不多快。竞争激烈时打印的 "Retries" 可能偏低，因为 retry++ 是在只持有目标向量锁的时候执行的，所以持有不同目标锁的两个线程（如 -d 时）可能同时给它加 1。

Reasoning / 推理:
trylock never waits, so a thread never holds one lock while sleeping for another: the hold-and-wait condition is broken and there is no deadlock. The price is that a thread that fails the second trylock gives up the first lock and starts again, which wastes CPU and, in the worst case, can make threads keep getting in each other's way without progress (livelock).
trylock 从不等待，所以线程不会在持有一把锁的同时睡眠等待另一把锁：打破了持有并等待的条件，不会死锁。代价是第二次 trylock 失败的线程要放弃第一把锁并重新开始，这浪费 CPU，最坏情况下线程会不断相互妨碍而没有进展（活锁）。

Verified result / 验证结果:
./vector-try-wait -n N -l 100000 -d, median of 5 runs (data/q7_retries.txt; the Retries and the Time values come from different runs, because Time needs -t): -n 1: 0 retries, 0.01 s; -n 2: 776740 retries, 0.06 s; -n 3: 1241972, 0.09 s; -n 4: 2126369, 0.22 s; -n 8: 11959504, 1.18 s. Divided by the number of vector_add calls (threads x loops), this is about 3.9, 4.1, 5.3 and 15.0 retries per call for n = 2, 3, 4, 8. An earlier single run with -n 2 gave 546744 retries and 0.05 s, so the count varies a lot between runs. Compared with vector-global-order (timing data in Q5-Q6): n=2: 0.06 against 0.03 s and 0.62 against 0.35 s (1.8 to 2.0 times slower); n=4: 0.20 against 0.15 s and 2.70 against 2.13 s (about 1.3 times slower); with -p the times were the same (0.01 and 0.01, 0.02 and 0.02, 0.11 and 0.10, 0.20 and 0.20). All measurements finished.
./vector-try-wait -n N -l 100000 -d，5 次运行的中位数（data/q7_retries.txt；Retries 和 Time 来自不同的运行，因为 Time 需要 -t）：-n 1：0 次重试，0.01 秒；-n 2：776740 次，0.06 秒；-n 3：1241972，0.09 秒；-n 4：2126369，0.22 秒；-n 8：11959504，1.18 秒。除以 vector_add 的调用次数（线程数 x 循环数），n = 2、3、4、8 时大约是每次调用 3.9、4.1、5.3 和 15.0 次重试。之前 -n 2 的一次单独运行是 546744 次重试、0.05 秒，所以重试次数在不同运行之间变化很大。与 vector-global-order 相比（计时数据在 Q5-Q6 里）：n=2：0.06 对 0.03 秒，0.62 对 0.35 秒（慢 1.8 到 2.0 倍）；n=4：0.20 对 0.15 秒，2.70 对 2.13 秒（慢约 1.3 倍）；加 -p 时时间相同（0.01 对 0.01，0.02 对 0.02，0.11 对 0.10，0.20 对 0.20）。所有测量都正常结束。

Analysis / 分析:
(b) was correct: with one thread there are no retries. (c) was correct in direction, the retries grow quickly with the threads (n=8 has about 15 times the retries of n=2), but I predicted "few" for n=2, and 776740 retries for 200000 calls is about 4 per call, which is not few. (d) was only partly correct: I predicted that try-wait is about as fast as global-order for n=2, but it was 1.8 to 2.0 times slower; for n=4 I predicted "clearly slower" and it was about 1.3 times slower, less than I expected; with -p it was as fast as global-order, as predicted. Why it is slower, from the code: when the second trylock fails, the thread unlocks the first lock and starts again, so it burns CPU time spinning instead of sleeping, and every retry repeats work. No run hung, so I did not see a livelock, although the code allows one in principle. The Retries counter is incremented without a lock, so the printed number may be a little too low; I did not test that. (a) The first trylock: see the experiment below.
(b) 正确：一个线程时没有重试。(c) 方向正确，重试随线程数快速增长（n=8 的重试次数约是 n=2 的 15 倍），但我预测 n=2 时"很少"，而 200000 次调用有 776740 次重试，约每次调用 4 次，并不少。(d) 只有一部分正确：我预测 n=2 时 try-wait 与 global-order 差不多快，实际慢了 1.8 到 2.0 倍；n=4 时我预测"明显更慢"，实际约慢 1.3 倍，比我预想的少；加 -p 时与 global-order 一样快，和预测相同。慢的原因，从代码看：第二次 trylock 失败时，线程放掉第一把锁再重新开始，所以它是在空转烧 CPU 而不是睡眠，而且每次重试都要重复工作。没有运行卡住，所以我没有看到活锁，尽管代码在原则上允许。Retries 计数器是在没有锁的情况下加 1 的，所以打印出的数字可能略微偏低；我没有测试这一点。(a) 第一次 trylock：见下面的实验。
Experiment (a): I made a copy in which the first trylock (lines 16 to 18) is replaced by a plain pthread_mutex_lock(&v_dst->lock) (no separate data file saved; for -n 2, 4, and 8 with -l 100000 -d, retries were 4418, 332447, and 5500676, times were 0.04, 0.18, and 0.46 s, and all exit codes were 0 with no hang). So the first trylock is not needed for correctness, as predicted.
实验 (a)：我做了一份副本，把第一次 trylock（第 16 到 18 行）换成普通的 pthread_mutex_lock(&v_dst->lock)（未单独保存数据文件；在 -n 2、4、8 加 -l 100000 -d 下，重试次数分别为 4418、332447、5500676，耗时分别为 0.04、0.18、0.46 秒，退出码全为 0 且没有卡住）。所以第一次 trylock 对正确性不是必需的，与预测相同。

## Q8: vector-avoid-hold-and-wait.c

Prediction / 预测:
Main problems: (1) a thread must know all the locks it will need before it starts and take them all at once, which does not work well in large programs, where a function does not know what the functions it calls will lock (an encapsulation problem); (2) the global lock is taken on every call, so all threads queue on it even when they work on different vectors, and a thread that waits for a vector lock while holding the global lock holds up all the others; (3) the global mutex becomes a bottleneck when there are more threads. Performance: without -p it is about as fast as vector-global-order (the additions on the same two vectors are serial anyway). With -p, much of the benefit is lost: it should be clearly slower than global-order with -p, and -p should speed it up much less than it speeds up global-order (less than 2x at -n 4).
主要问题：(1) 线程必须在开始之前知道自己需要的所有锁，并一次全部拿到，这在大型程序里很难做到，因为一个函数不知道它调用的函数会锁什么（封装问题）；(2) 每次调用都要拿全局锁，所以即使线程处理不同的向量也都要在它上面排队，而一个持有全局锁、等待某个向量锁的线程会拖住所有其他线程；(3) 线程多时全局互斥量成为瓶颈。性能：不加 -p 时与 vector-global-order 差不多快（对同样两个向量的加法本来就是串行的）。加 -p 时大部分好处都没了：它应该明显比加了 -p 的 global-order 慢，-p 对它的加速也远不如对 global-order 的加速（-n 4 时不到 2 倍）。

Reasoning / 推理:
The global lock is only held while the vector locks are being taken, not during the addition, so it is held for a short time, but it is shared by all threads and all calls, so even with -p the threads still meet at this one mutex.
全局锁只在拿向量锁的时候持有，加法期间不持有，所以持有时间很短，但它被所有线程和所有调用共享，所以即使加了 -p，线程仍然会在这一个互斥量上相遇。

Verified result / 验证结果:
Timing data in Q5-Q6. Without -p, avoid-hold-and-wait against global-order: n=2: 0.03 against 0.03 s (-l 100000) and 0.62 against 0.35 s (-l 1000000); n=4: 0.05 against 0.15 s and 0.40 against 2.13 s, so it was 3 to 5.3 times faster than global-order. With -p: n=2: 0.01 and 0.11 s, the same as global-order (0.01 and 0.10); n=4: 0.02 and 0.24 s against 0.02 and 0.20 s. The speed-up from -p was, for avoid-hold-and-wait, 3.0 and 5.6 times (n=2) and 2.5 and 1.7 times (n=4); for global-order, 3.0 and 3.5 times (n=2) and 7.5 and 10.7 times (n=4).
计时数据在 Q5-Q6 里。不加 -p 时，avoid-hold-and-wait 对 global-order：n=2：0.03 对 0.03 秒（-l 100000）和 0.62 对 0.35 秒（-l 1000000）；n=4：0.05 对 0.15 秒和 0.40 对 2.13 秒，所以它比 global-order 快 3 到 5.3 倍。加 -p：n=2：0.01 和 0.11 秒，与 global-order（0.01 和 0.10）相同；n=4：0.02 和 0.24 秒对 0.02 和 0.20 秒。-p 带来的提速，avoid-hold-and-wait 是 3.0 和 5.6 倍（n=2）、2.5 和 1.7 倍（n=4）；global-order 是 3.0 和 3.5 倍（n=2）、7.5 和 10.7 倍（n=4）。

Analysis / 分析:
My performance predictions were mostly wrong. I predicted that without -p it would be about as fast as global-order; this held for n=2 at -l 100000 only (at -l 1000000 it was 1.8 times slower), and for n=4 it was much faster (3 to 5.3 times). I predicted that with -p it would be clearly slower than global-order with -p; it was the same or at most 1.2 times slower (0.24 against 0.20 s), so the global lock cost much less than I expected. I predicted that -p would speed it up much less than it speeds up global-order, with less than 2 times at n=4: this held for n=4 (2.5 and 1.7 times against 7.5 and 10.7 times), but not for n=2, where the speed-up was the same or larger. I do not know why it is faster than global-order at n=4 without -p; one guess is that the global lock makes the threads queue up before they touch the vector locks, so fewer threads sleep and wake on the vector locks, but I did not test it. The main problems of this approach come from reasoning, not from my measurements: a thread must know all the locks it needs before it starts, which does not work well when a function does not know what the functions it calls will lock (encapsulation), and the global lock is shared by all threads and all calls, so it can become a bottleneck with many threads (in my data the loss was small).
我对性能的预测大部分是错的。我预测不加 -p 时与 global-order 差不多快；只有 n=2、-l 100000 时成立（-l 1000000 时慢 1.8 倍），n=4 时它快得多（3 到 5.3 倍）。我预测加 -p 时明显比加了 -p 的 global-order 慢；实际是相同或最多慢 1.2 倍（0.24 对 0.20 秒），所以全局锁的代价比我预想的小得多。我预测 -p 对它的提速远小于对 global-order 的提速，n=4 时不到 2 倍：n=4 时成立（2.5 和 1.7 倍对 7.5 和 10.7 倍），n=2 时不成立，那里的提速相同或更大。我不知道为什么它在 n=4、不加 -p 时比 global-order 快；一个猜测是全局锁让线程在碰向量锁之前先排队，所以在向量锁上睡眠和唤醒的线程更少，但我没有测试。这种方法的主要问题来自推理，不是来自我的测量：线程必须在开始之前知道自己需要的所有锁，当一个函数不知道它调用的函数会锁什么时（封装问题）这很难做到；全局锁被所有线程和所有调用共享，线程多时可能成为瓶颈（在我的数据里损失很小）。

## Q9: vector-nolock.c

Prediction / 预测:
No, the semantics are not exactly the same. Each element is added with an atomic fetch-and-add (lock; xaddl), but the whole vector_add is not atomic: another thread can see a vector that is half updated, and the source values can change while they are being added. When two threads do v0 += v1 and v1 += v0 at the same time (which is what -d produces), the result can differ from both of the two possible serial orders. The lock-based versions run each vector_add as a whole, so their result always equals some serial order. I did not test this, because I have not read how main-common.c prints or checks the vectors.
不，语义并不完全相同。每个元素用原子的 fetch-and-add（lock; xaddl）相加，但整个 vector_add 不是原子的：另一个线程可能看到更新到一半的向量，源向量的值也可能在相加的过程中发生变化。当两个线程同时做 v0 += v1 和 v1 += v0（-d 就会这样）时，结果可能与两种可能的串行顺序都不同。基于锁的版本把每个 vector_add 作为一个整体运行，所以它们的结果总是等于某一种串行顺序。我没有测试这一点，因为我还没有读 main-common.c 是怎么打印或检查向量的。

Reasoning / 推理:
An atomic instruction protects one memory location. The addition of a whole vector touches many locations, and the lock-based versions make all of them one critical section; here there is no critical section at all, only many small atomic steps.
一条原子指令只保护一个内存位置。整个向量的加法涉及许多位置，基于锁的版本把它们作为一个临界区；而这里根本没有临界区，只有许多个小的原子步骤。

Verified result / 验证结果:
See data/q9_mixed.txt (enabled vector_print in main-common.c): in 5000 runs of -n 2 -l 1 -d, vector-nolock produced a non-uniform v[1] in 16 of 5000 runs, whereas vector-global-order produced a non-uniform v[1] in 0 of 5000 runs.
见 data/q9_mixed.txt（在 main-common.c 中启用 vector_print）：在 -n 2 -l 1 -d 的 5000 次运行中，vector-nolock 有 16 次产生了不均匀的 v[1]，而 vector-global-order 有 0 次不均匀。

Analysis / 分析:
My main prediction was right: vector-nolock does not have the same semantics as the lock-based versions, because individual atomic element updates (lock; xaddl) allow two threads running v0 += v1 and v1 += v0 to interleave mid-vector, producing a mixed state impossible under any serial order. However, my frequency guess in the experiment prediction was slightly too low: I expected 0 to a few non-uniform runs, and actually saw 16 out of 5000 (about 0.32%), showing that thread overlap on a 2-vCPU machine happens more often than I assumed.
我的核心预测是正确的：vector-nolock 的语义与基于锁的版本并不相同，因为单个元素的原子更新（lock; xaddl）允许同时执行 v0 += v1 和 v1 += v0 的两个线程在向量更新到一半时交错，产生任何串行顺序下都不可能出现的混合状态。不过我在实验预测中对频率的估计偏低：我预计 0 到几次不均匀，实际 5000 次中出现了 16 次（约 0.32%），说明在 2 vCPU 机器上两线程重叠执行的概率比我预想的更高。

Experiment prediction / 实验预测:
In 5000 runs of ./vector-nolock -n 2 -l 1 -d (vectors printed with vector_print), the second vector (all 1 at the start) is uniform in nearly all runs, because thread 0 will usually finish its 100 additions before thread 1 even starts; I expect 0 to a few runs where it is not uniform. If I see none, that does not show that the versions have the same semantics, only that the window is small. For vector-global-order I expect 0 non-uniform runs: the result must equal one of the two serial orders, v[1] all 2 or all 1.
在 5000 次 ./vector-nolock -n 2 -l 1 -d 的运行中（用 vector_print 打印向量），第二个向量（开始时全是 1）在几乎所有运行中都是均匀的，因为线程 0 通常会在线程 1 还没开始时就做完它的 100 次加法；我预计有 0 到几次不均匀的运行。如果一次也没看到，并不能说明两个版本的语义相同，只能说明窗口很小。对于 vector-global-order，我预计 0 次不均匀：结果必须等于两种串行顺序之一，即 v[1] 全是 2 或全是 1。

## Q10: vector-nolock.c, performance

Prediction / 预测:
vector-nolock is the slowest version on shared vectors (no -p), because every element addition is a locked instruction on memory that all CPUs are using at the same time. With -p it is much faster than on shared vectors, but I expect it to stay slower than vector-global-order with -p, because it executes VECTOR_SIZE locked operations in each vector_add, while the lock-based versions do two or three lock operations and then plain additions. So "no lock" does not mean "faster".
vector-nolock 在共享向量（不加 -p）上是最慢的版本，因为每个元素的加法都是对所有 CPU 同时使用的内存做的带锁指令。加 -p 时它比共享向量时快得多，但我预计仍比加了 -p 的 vector-global-order 慢，因为它在每次 vector_add 里执行 VECTOR_SIZE 次带锁操作，而基于锁的版本只做两三次加锁操作，然后做普通加法。所以"没有锁"不等于"更快"。

Reasoning / 推理:
A locked read-modify-write has to make sure no other CPU touches the same cache line, and when several CPUs keep writing to the same vector, the cache line moves back and forth between them, which is slow.
带锁的读-改-写必须保证其他 CPU 不碰同一条缓存行，而当几个 CPU 不断写同一个向量时，缓存行在它们之间来回移动，很慢。

Verified result / 验证结果:
Timing data in Q5-Q6. Without -p, nolock took 0.14 s (n=2) and 0.26 s (n=4) at -l 100000 and 1.70 s (n=2) and 2.60 s (n=4) at -l 1000000. It was the slowest of the four versions in all cases but one: at n=4, -l 1000000, try-wait took 2.70 s (nolock 2.60 s, global-order 2.13 s). With -p, nolock took 0.03 s (n=2) and 0.06 s (n=4) at -l 100000 and 0.30 s and 0.59 s at -l 1000000; this is 4.3 to 5.7 times faster than without -p, but still about 3 times slower than global-order with -p (0.01, 0.02, 0.10 and 0.20 s).
计时数据在 Q5-Q6 里。不加 -p 时，nolock 在 -l 100000 下 n=2 用了 0.14 秒、n=4 用了 0.26 秒，在 -l 1000000 下 n=2 用了 1.70 秒、n=4 用了 2.60 秒。在四个版本中，除了一种情况外它都是最慢的：n=4、-l 1000000 时 try-wait 用了 2.70 秒（nolock 2.60 秒，global-order 2.13 秒）。加 -p 时，nolock 在 -l 100000 下 n=2 用了 0.03 秒、n=4 用了 0.06 秒，在 -l 1000000 下是 0.30 秒和 0.59 秒；这比不加 -p 快 4.3 到 5.7 倍，但仍比加了 -p 的 global-order（0.01、0.02、0.10 和 0.20 秒）慢约 3 倍。

Analysis / 分析:
The prediction was correct: nolock is the slowest on shared vectors (the one exception, try-wait at n=4 with -l 1000000, is within 4 percent, which I would not count as a difference with a median of 5 runs), it gains a lot from -p, and it stays about 3 times slower than global-order with -p. So "no lock" does not mean "faster". One reason from the code: vector-header.h sets VECTOR_SIZE to 100 and vector-nolock.c does one locked instruction (lock; xaddl) per element, so 100 locked operations per vector_add, while the lock-based versions do only two or three lock operations and then plain additions. A second reason I expect, but did not test, is that when threads work on the same vectors, the cache lines move between the CPUs and every locked operation has to wait for them.
预测正确：nolock 在共享向量上最慢（唯一的例外，n=4、-l 1000000 时的 try-wait，只差不到 4%，5 次运行的中位数下我不把它算作差别），它从 -p 中得益很多，加 -p 后仍比 global-order 慢约 3 倍。所以"没有锁"并不等于"更快"。从代码看的一个原因：vector-header.h 把 VECTOR_SIZE 设为 100，而 vector-nolock.c 对每个元素执行一条带锁指令（lock; xaddl），所以每次 vector_add 有 100 次带锁操作，而基于锁的版本只做两三次加锁操作，然后做普通加法。我预期但没有测试的第二个原因是：线程处理同样的向量时，缓存行在 CPU 之间来回移动，每次带锁操作都要等它们。