# Chapter 32 Homework (threads-bugs)
## Q1: vector-deadlock -n 2 -l 1 -v

Explanation / 说明 (written after running and reading the code, so it is not a prediction):
With -v, the program prints "->add(a, b)" when a thread enters vector_add and "<-add(a, b)" when it leaves; I take a and b to be the numbers of the two vectors (I did not read main-common.c to confirm). The lines of the second thread are indented, so the two threads can be told apart. Without -d, both threads call vector_add(0, 1) with the vectors in the same order, so there is nothing to deadlock on. In my run (data/q1_run1.txt) the output was: ->add(0, 1), <-add(0, 1), then the indented ->add(0, 1), <-add(0, 1). Five runs gave the same md5sum, so the output was identical every time. With one loop each, the work is so short that thread 0 seems to be finished before thread 1 starts, so the lines do not interleave (my interpretation, not measured).
加 -v 后，线程进入 vector_add 时打印 "->add(a, b)"，离开时打印 "<-add(a, b)"；我理解 a、b 是两个向量的编号（没有读 main-common.c 去确认）。第二个线程的行有缩进，所以能分清两个线程。不加 -d 时，两个线程都以相同的顺序调用 vector_add(0, 1)，所以不会死锁。我的这次运行（data/q1_run1.txt）输出是：->add(0, 1)、<-add(0, 1)，然后是带缩进的 ->add(0, 1)、<-add(0, 1)。5 次运行的 md5sum 相同，所以输出每次都一样。每个线程只循环 1 次，工作量很小，线程 0 似乎在线程 1 开始之前就做完了，所以各行没有交错（这是我的解释，没有测量）。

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
(运行之后再填)

Analysis / 分析:
(运行之后再填)

## Q7: vector-try-wait.c

Prediction / 预测:
(a) The first pthread_mutex_trylock (line 16) is not needed: a thread that holds no lock cannot be part of a deadlock while it waits for its first lock, so a plain pthread_mutex_lock on v_dst would be correct too, and it would sleep instead of spinning. (b) With -n 1, "Retries" is 0, because no trylock can fail. (c) The number of retries grows quickly with the number of threads: few retries for -n 2, many more for -n 4 and -n 8, because more threads compete for the same two locks. (d) Speed: with -n 2 it is about as fast as vector-global-order; with -n 4 on the same vectors (no -p) it is clearly slower, because each failed second trylock costs an unlock and a new attempt; with -p there is no contention and it is about as fast as global-order. The printed "Retries" may be a little too low in a contended run, because retry++ runs while only the destination lock is held, so two threads holding different destination locks (as with -d) can increment it at the same time.
(a) 第一次 pthread_mutex_trylock（第 16 行）不是必需的：不持有任何锁的线程在等待第一把锁时不会参与死锁，所以对 v_dst 直接用普通的 pthread_mutex_lock 也是正确的，而且它会睡眠而不是空转。(b) -n 1 时 "Retries" 为 0，因为没有 trylock 会失败。(c) 重试次数随线程数增长很快：-n 2 时很少，-n 4 和 -n 8 时多得多，因为更多线程争夺同样的两把锁。(d) 速度：-n 2 时与 vector-global-order 差不多快；-n 4 且使用同样的向量（不加 -p）时明显更慢，因为每次第二个 trylock 失败都要付出一次解锁和一次重新尝试的代价；加 -p 时没有竞争，与 global-order 差不多快。竞争激烈时打印的 "Retries" 可能偏低，因为 retry++ 是在只持有目标向量锁的时候执行的，所以持有不同目标锁的两个线程（如 -d 时）可能同时给它加 1。

Reasoning / 推理:
trylock never waits, so a thread never holds one lock while sleeping for another: the hold-and-wait condition is broken and there is no deadlock. The price is that a thread that fails the second trylock gives up the first lock and starts again, which wastes CPU and, in the worst case, can make threads keep getting in each other's way without progress (livelock).
trylock 从不等待，所以线程不会在持有一把锁的同时睡眠等待另一把锁：打破了持有并等待的条件，不会死锁。代价是第二次 trylock 失败的线程要放弃第一把锁并重新开始，这浪费 CPU，最坏情况下线程会不断相互妨碍而没有进展（活锁）。

Verified result / 验证结果:
(运行之后再填)

Analysis / 分析:
(运行之后再填)

## Q8: vector-avoid-hold-and-wait.c

Prediction / 预测:
Main problems: (1) a thread must know all the locks it will need before it starts and take them all at once, which does not work well in large programs, where a function does not know what the functions it calls will lock (an encapsulation problem); (2) the global lock is taken on every call, so all threads queue on it even when they work on different vectors, and a thread that waits for a vector lock while holding the global lock holds up all the others; (3) the global mutex becomes a bottleneck when there are more threads. Performance: without -p it is about as fast as vector-global-order (the additions on the same two vectors are serial anyway). With -p, much of the benefit is lost: it should be clearly slower than global-order with -p, and -p should speed it up much less than it speeds up global-order (less than 2x at -n 4).
主要问题：(1) 线程必须在开始之前知道自己需要的所有锁，并一次全部拿到，这在大型程序里很难做到，因为一个函数不知道它调用的函数会锁什么（封装问题）；(2) 每次调用都要拿全局锁，所以即使线程处理不同的向量也都要在它上面排队，而一个持有全局锁、等待某个向量锁的线程会拖住所有其他线程；(3) 线程多时全局互斥量成为瓶颈。性能：不加 -p 时与 vector-global-order 差不多快（对同样两个向量的加法本来就是串行的）。加 -p 时大部分好处都没了：它应该明显比加了 -p 的 global-order 慢，-p 对它的加速也远不如对 global-order 的加速（-n 4 时不到 2 倍）。

Reasoning / 推理:
The global lock is only held while the vector locks are being taken, not during the addition, so it is held for a short time, but it is shared by all threads and all calls, so even with -p the threads still meet at this one mutex.
全局锁只在拿向量锁的时候持有，加法期间不持有，所以持有时间很短，但它被所有线程和所有调用共享，所以即使加了 -p，线程仍然会在这一个互斥量上相遇。

Verified result / 验证结果:
(运行之后再填)

Analysis / 分析:
(运行之后再填)

## Q9: vector-nolock.c

Prediction / 预测:
No, the semantics are not exactly the same. Each element is added with an atomic fetch-and-add (lock; xaddl), but the whole vector_add is not atomic: another thread can see a vector that is half updated, and the source values can change while they are being added. When two threads do v0 += v1 and v1 += v0 at the same time (which is what -d produces), the result can differ from both of the two possible serial orders. The lock-based versions run each vector_add as a whole, so their result always equals some serial order. I did not test this, because I have not read how main-common.c prints or checks the vectors.
不，语义并不完全相同。每个元素用原子的 fetch-and-add（lock; xaddl）相加，但整个 vector_add 不是原子的：另一个线程可能看到更新到一半的向量，源向量的值也可能在相加的过程中发生变化。当两个线程同时做 v0 += v1 和 v1 += v0（-d 就会这样）时，结果可能与两种可能的串行顺序都不同。基于锁的版本把每个 vector_add 作为一个整体运行，所以它们的结果总是等于某一种串行顺序。我没有测试这一点，因为我还没有读 main-common.c 是怎么打印或检查向量的。

Reasoning / 推理:
An atomic instruction protects one memory location. The addition of a whole vector touches many locations, and the lock-based versions make all of them one critical section; here there is no critical section at all, only many small atomic steps.
一条原子指令只保护一个内存位置。整个向量的加法涉及许多位置，基于锁的版本把它们作为一个临界区；而这里根本没有临界区，只有许多个小的原子步骤。

Verified result / 验证结果:
(运行之后再填)

Analysis / 分析:
(运行之后再填)

## Q10: vector-nolock.c, performance

Prediction / 预测:
vector-nolock is the slowest version on shared vectors (no -p), because every element addition is a locked instruction on memory that all CPUs are using at the same time. With -p it is much faster than on shared vectors, but I expect it to stay slower than vector-global-order with -p, because it executes VECTOR_SIZE locked operations in each vector_add, while the lock-based versions do two or three lock operations and then plain additions. So "no lock" does not mean "faster".
vector-nolock 在共享向量（不加 -p）上是最慢的版本，因为每个元素的加法都是对所有 CPU 同时使用的内存做的带锁指令。加 -p 时它比共享向量时快得多，但我预计仍比加了 -p 的 vector-global-order 慢，因为它在每次 vector_add 里执行 VECTOR_SIZE 次带锁操作，而基于锁的版本只做两三次加锁操作，然后做普通加法。所以"没有锁"不等于"更快"。

Reasoning / 推理:
A locked read-modify-write has to make sure no other CPU touches the same cache line, and when several CPUs keep writing to the same vector, the cache line moves back and forth between them, which is slow.
带锁的读-改-写必须保证其他 CPU 不碰同一条缓存行，而当几个 CPU 不断写同一个向量时，缓存行在它们之间来回移动，很慢。

Verified result / 验证结果:
(运行之后再填)

Analysis / 分析:
(运行之后再填)