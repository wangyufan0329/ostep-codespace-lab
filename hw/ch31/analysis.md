# Chapter 31 Homework (threads-sema)

## Q1: fork-join.c

Prediction / 预测:
Without a semaphore the parent prints "parent: begin", creates the child, and does not wait: it prints "parent: end" and returns from main, which ends the whole process while the child is still sleeping, so "child" is never printed. With the semaphore (initial value 0, sem_post in the child after it prints, sem_wait in the parent before "parent: end") the output is always: parent: begin, child, parent: end.Note: the skeleton's child() does not sleep, so I added sleep(1) at the start of child() (as on the class slide) to make the problem visible; without the sleep, whether "child" appears would depend on timing.
没有信号量时，父线程打印 "parent: begin"，创建子线程后不等待：它直接打印 "parent: end" 并从 main 返回，整个进程在子线程还在睡眠时就结束了，所以 "child" 永远不会被打印。加上信号量（初始值 0，子线程打印后 sem_post，父线程在 "parent: end" 之前 sem_wait）后，输出总是：parent: begin、child、parent: end。说明：骨架里的 child() 没有 sleep，所以我在 child() 开头加了 sleep(1)（和课堂幻灯片一致）来让问题显现；没有 sleep 的话，"child" 是否出现取决于时序。

Reasoning / 推理:
The initial value must be 0: sem_wait decrements the value and sleeps only if the result is negative, so with an initial value of 1 the parent would pass at once and not wait. With 0, the parent sleeps until the child's sem_post. If the child runs first and posts before the parent waits, the value is already 1 and the parent's wait returns immediately: unlike a condition-variable signal, a semaphore remembers the post, so no separate state variable is needed.
初始值必须是 0：sem_wait 先把值减 1，结果为负才睡眠，所以初始值为 1 时父线程会直接通过而不等待。初始值为 0 时，父线程睡眠到子线程 sem_post 为止。如果子线程先运行并在父线程 wait 之前就 post，值已经是 1，父线程的 wait 立刻返回：与条件变量的信号不同，信号量会"记住"这次 post，所以不需要另外的状态变量。

Verified result / 验证结果:
With sleep(1) added at the start of child(): without a semaphore (data/q1_before.txt) only "parent: begin" and "parent: end" were printed and "child" never appeared. With Sem_init(&s, 0), Sem_post(&s) in the child and Sem_wait(&s) in the parent (data/q1_after.txt) the output was parent: begin, child, parent: end. Five more runs printed the same order every time.
在 child() 开头加了 sleep(1) 的情况下：没有信号量时（data/q1_before.txt）只打印了 "parent: begin" 和 "parent: end"，"child" 没有出现。加上 Sem_init(&s, 0)、子线程里的 Sem_post(&s) 和父线程里的 Sem_wait(&s) 之后（data/q1_after.txt），输出是 parent: begin、child、parent: end。另外 5 次运行每次的顺序都相同。

Analysis / 分析:
The prediction was correct. Without the semaphore the parent does not wait: it returns from main while the child is still sleeping, and the process ends before the child prints. With the semaphore initialised to 0, sem_wait in the parent has to wait until the child calls sem_post, so "parent: end" always comes after "child". The semaphore is used for ordering, and its value (0 = "child not done yet", 1 = "child done") plays the role of the state variable that a condition variable needs. I did not test the case where the child posts before the parent waits; that is argued by reasoning only: the value is then already 1, so the parent's sem_wait returns at once.
预测正确。没有信号量时父线程不等待：它在子线程还在睡眠时就从 main 返回，进程在子线程打印之前就结束了。信号量初始值为 0 时，父线程的 sem_wait 要等到子线程调用 sem_post 才能返回，所以 "parent: end" 总在 "child" 之后。这里信号量用于排序，它的值（0 表示"子线程还没完成"，1 表示"已完成"）起到了条件变量所需的状态变量的作用。子线程先于父线程 wait 就 post 的情况我没有测试，只是推理得出：这时值已经是 1，所以父线程的 sem_wait 立刻返回。

## Q2: rendezvous.c

Prediction / 预测:
Both "before" lines are always printed before either "after" line. The order of the two "before" lines, and of the two "after" lines, may differ from run to run. The solution is: child 1 does sem_post(&s1) then sem_wait(&s2); child 2 does sem_post(&s2) then sem_wait(&s1), with both semaphores starting at 0.
两条 "before" 总是在任何一条 "after" 之前打印。两条 "before" 之间、两条 "after" 之间的顺序每次运行可能不同。方案是：线程 1 先 sem_post(&s1) 再 sem_wait(&s2)；线程 2 先 sem_post(&s2) 再 sem_wait(&s1)，两个信号量初始值都是 0。

Reasoning / 推理:
Each thread first announces "I have arrived" on its own semaphore, and then waits for the other thread's announcement. The order matters: if both threads waited first, child 1 would sleep on s2 and child 2 would sleep on s1, and neither would ever post, a deadlock. Posting first is safe because the semaphore remembers the post even if the other thread has not waited yet.
每个线程先在自己的信号量上宣布"我到了"，再等待对方的宣布。顺序很重要：如果两个线程都先 wait，线程 1 会在 s2 上睡眠、线程 2 会在 s1 上睡眠，谁也不会 post，形成死锁。先 post 是安全的，因为即使对方还没 wait，信号量也会记住这次 post。

Verified result / 验证结果:
After adding Sem_init(&s1, 0) and Sem_init(&s2, 0) in main, "Sem_post(&s1); Sem_wait(&s2);" in child_1 and "Sem_post(&s2); Sem_wait(&s1);" in child_2: in 5 runs both "before" lines were printed before both "after" lines. The order of the two "before" lines changed (child 1 first in 4 runs, child 2 first in 1 run). An automatic check over 50 runs found no violation (data/q2.txt shows one run). Experiments: (a) child 1 sleeps 1 s at its start (data/q2_late.txt): child 2: before, child 1: before, child 1: after, child 2: after, so child 2 waited for the late child 1. (b) With wait and post swapped in both children (data/q2_dead.txt): "parent: begin", the two "before" lines, then the program hung and was killed by timeout 3 (exit=124).
在 main 里加入 Sem_init(&s1, 0) 和 Sem_init(&s2, 0)，child_1 里加 "Sem_post(&s1); Sem_wait(&s2);"，child_2 里加 "Sem_post(&s2); Sem_wait(&s1);" 之后：5 次运行中两条 "before" 都在两条 "after" 之前打印。两条 "before" 的顺序会变（4 次是线程 1 在前，1 次是线程 2 在前）。50 次自动检查没有发现违反（data/q2.txt 是其中一次）。实验：(a) 线程 1 一开始睡 1 秒（data/q2_late.txt）：child 2: before、child 1: before、child 1: after、child 2: after，说明线程 2 等待了晚到的线程 1。(b) 两个线程里把 wait 和 post 对调（data/q2_dead.txt）：打印了 "parent: begin" 和两条 "before"，然后程序卡住，被 timeout 3 杀掉（exit=124）。

Analysis / 分析:
The prediction was correct. Each thread first posts its own semaphore ("I have arrived") and then waits on the other's, and both semaphores start at 0, so neither thread can print "after" before the other has printed "before". The swapped version shows why the order matters: if both threads wait first, child 1 sleeps on s2 and child 2 sleeps on s1, and each is waiting for a post that only the other could make, so the program deadlocks. Posting first is safe because a semaphore remembers the post even if the other thread has not waited yet. In my five runs "child 2: after" was always printed before "child 1: after"; the program does not guarantee any order between the two "after" lines, and I did not investigate why this happened.
预测正确。每个线程先对自己的信号量 post（"我到了"），再对对方的信号量 wait，两个信号量初始值都是 0，所以任何一个线程都不可能在对方打印 "before" 之前打印 "after"。对调的版本说明了顺序为什么重要：如果两个线程都先 wait，线程 1 睡在 s2 上，线程 2 睡在 s1 上，各自等待只有对方才能做的 post，程序死锁。先 post 是安全的，因为即使对方还没有 wait，信号量也会记住这次 post。在我的 5 次运行里，"child 2: after" 总是在 "child 1: after" 之前打印；程序不保证两条 "after" 之间的顺序，我也没有研究为什么会这样。

## Q3: barrier.c

Prediction / 预测:
For ./barrier N, all N "before" lines are printed before any "after" line, in any order within each group. The solution uses an integer count, a mutex semaphore (initial 1) that protects count, and a turnstile semaphore (initial 0). Each thread increments count under the mutex; the last one to arrive posts the turnstile; every thread then does sem_wait(turnstile) followed by sem_post(turnstile).
对于 ./barrier N，N 条 "before" 都在任何 "after" 之前打印，每一组内部的顺序不限。方案用到一个整数 count、一个保护 count 的互斥信号量（初始 1）和一个闸门信号量（初始 0）。每个线程在互斥量保护下给 count 加 1；最后到达的线程对闸门 post；然后每个线程先对闸门 wait 再对闸门 post。

Reasoning / 推理:
The first N-1 threads block on the turnstile (value 0). The last thread posts it, so one waiting thread wakes up, and that thread posts it again for the next one, so the threads pass through one after another like a chain. The mutex is needed because count++ and the comparison are a critical section; the "am I the last" test is made inside the mutex so that it uses the right value. This barrier can be used only once: when everybody has passed, the turnstile is left at 1.
前 N-1 个线程在闸门（值为 0）上阻塞。最后一个线程对它 post，于是一个等待的线程被唤醒，这个线程再 post 一次放行下一个，线程们就像链条一样一个接一个通过。互斥量是必须的，因为 count++ 和比较是临界区；"我是不是最后一个"的判断放在互斥量里面，这样用到的是正确的值。这个屏障只能用一次：所有线程通过后，闸门的值停在 1。

Verified result / 验证结果:
barrier.c uses an integer count, a mutex semaphore (initial 1) and a turnstile semaphore (initial 0). ./barrier 4, ./barrier 8 and ./barrier 1 (data/q3_n4.txt, q3_n8.txt, q3_n1.txt): all "before" lines were printed before any "after" line; the order inside each group was not fixed (for N=4 the "after" order was 3, 1, 2, 0; for N=8 it was 7, 0, 2, 3, 4, 5, 6, 1). N=1 finished without hanging. An automatic check over 50 runs of ./barrier 4 found no violation. My first "late arrival" experiment (data/q3_late_sleep_after_before.txt) put the sleep after the "before" line, so it did not delay the "before" messages and shows nothing about waiting; its "before" order (3, 0, 1, 2) also differed from my prediction (0, 1, 2, 3).
barrier.c 用了一个整数 count、一个互斥信号量（初始 1）和一个闸门信号量（初始 0）。./barrier 4、./barrier 8 和 ./barrier 1（data/q3_n4.txt、q3_n8.txt、q3_n1.txt）：所有 "before" 都在任何 "after" 之前打印；每一组内部的顺序不固定（N=4 时 "after" 的顺序是 3、1、2、0；N=8 时是 7、0、2、3、4、5、6、1）。N=1 没有卡住。对 ./barrier 4 的 50 次自动检查没有发现违反。我第一次做的"晚到"实验（data/q3_late_sleep_after_before.txt）把 sleep 放在了 "before" 这一行之后，所以并没有推迟 "before" 的输出，说明不了等待；它的 "before" 顺序（3、0、1、2）也和我的预测（0、1、2、3）不同。

Analysis / 分析:
The prediction was correct. The first N-1 threads that reach the barrier increment count under the mutex and then block on the turnstile, which starts closed (0). The last thread sees count == N and posts the turnstile; the woken thread passes and posts it again for the next one, so the threads go through one after another. Because no thread can pass until the last one has arrived, no "after" can be printed before all "before" lines. The mutex semaphore is needed because count++ and the comparison form a critical section; I compute the "am I the last" flag inside the mutex so the comparison uses the right value. This barrier works only once: after everybody has passed, the turnstile stays at 1 and count stays at N, so a second round would let threads through without waiting. I did not test reuse; that is reasoning only. The sleep experiment I designed first was wrong (see the verified result), and I redid it below.
预测正确。最先到达屏障的 N-1 个线程在互斥量保护下给 count 加 1，然后在初始为关闭（0）的闸门上阻塞。最后一个线程发现 count == N，对闸门 post；被唤醒的线程通过后再 post 一次放行下一个，线程就一个接一个地通过。因为最后一个线程到达之前没有线程能通过，所以任何 "after" 都不可能出现在所有 "before" 之前。互斥信号量是必需的，因为 count++ 和比较构成临界区；我把"我是不是最后一个"的标志放在互斥量里面计算，这样比较用的是正确的值。这个屏障只能用一次：所有线程通过之后，闸门停在 1，count 停在 N，第二轮会让线程不等待就通过。我没有测试重复使用，这只是推理。我最先设计的睡眠实验是错的（见验证结果），在下面重做了。

Extra experiment (late arrival) / 补充实验（晚到）:
Prediction / 预测:
If thread i sleeps i seconds before its "before" message, the "before" lines appear at about 0, 1, 2 and 3 seconds (child 0, 1, 2, 3 in that order), and all four "after" lines appear at about the 3-second mark, together with "child 3: before", because the barrier opens only when the last thread arrives.
如果线程 i 在打印 "before" 之前睡 i 秒，"before" 会大约在第 0、1、2、3 秒出现（按 child 0、1、2、3 的顺序），而四条 "after" 都在大约第 3 秒出现，与 "child 3: before" 同时，因为只有最后一个线程到达时屏障才会打开。

Verified result / 验证结果:
I ran a copy of barrier.c with sleep(t->thread_id) at the start of child(), so thread i reaches its "before" message i seconds late (data/q3_late.txt, with timestamps). child 0: before at 06:54:19, child 1: before at :20, child 2: before at :21, child 3: before at :22; then the four "after" lines (order 3, 0, 1, 2) and "parent: end" all at :22. No thread passed the barrier until the last one had arrived, and all "after" lines came in the same second as "child 3: before". The prediction was correct.
我运行了一份在 child() 开头加了 sleep(t->thread_id) 的 barrier.c 副本，所以线程 i 晚 i 秒才打印 "before"（data/q3_late.txt，带时间戳）。child 0: before 在 06:54:19，child 1: before 在 :20，child 2: before 在 :21，child 3: before 在 :22；然后四条 "after"（顺序 3、0、1、2）和 "parent: end" 全部在 :22。最后一个线程到达之前没有线程通过屏障，所有 "after" 与 "child 3: before" 在同一秒内出现。预测正确。

## Q4: reader-writer.c (basic reader-writer lock) and starvation

Prediction / 预测:
(a) With the empty skeleton there is no mutual exclusion, so two writers can run value++ at the same time and "end: value" may be smaller than num_writers x loops (for ./reader-writer 2 4 100000, smaller than 400000), but this is not guaranteed in every run. (b) With the lock, "end: value" always equals num_writers x loops, and the values printed in the whole output ("read N" and "write N") never go down, because no reader can be inside while a writer changes value. (c) Starvation: if the readers overlap in time so that at least one reader always holds the lock, the writer cannot get in until all readers have finished, so the first "write" line appears after all "read" lines.
(a) 空骨架没有互斥，两个写者可能同时执行 value++，所以 "end: value" 可能小于 写者数 x 循环数（./reader-writer 2 4 100000 时小于 400000），但不保证每次都出现。(b) 加上锁之后，"end: value" 总是等于 写者数 x 循环数，整个输出里打印的值（"read N" 和 "write N"）永远不会减小，因为写者修改 value 时不可能有读者在里面。(c) 饿死：如果读者在时间上相互重叠，使得总有读者持有锁，写者在所有读者结束之前都进不去，所以第一条 "write" 出现在所有 "read" 之后。

Reasoning / 推理:
The lock semaphore protects the readers counter; writelock is a binary semaphore that is held by one writer, or by the group of readers as a whole. The first reader takes writelock and the last reader releases it, so readers can share the lock but a writer needs it alone. A writer that is waiting does not stop new readers from coming in, which is why readers can starve a writer (this is what Q5 fixes).
lock 信号量保护读者计数；writelock 是二值信号量，由一个写者持有，或者由读者作为一个整体持有。第一个读者获取 writelock，最后一个读者释放它，所以读者可以共享，写者必须独占。正在等待的写者不会阻止新的读者进入，所以读者可能饿死写者（Q5 要解决的就是这一点）。

Verified result / 验证结果:
Empty skeleton (data/q4_before.txt), ./reader-writer 2 4 100000, 5 runs: "end: value" was 399904, 399860, 399446, 399851 and 399783, all below 400000 (96 to 554 updates lost). With the reader-writer lock from the lecture (data/q4_after.txt): all 5 runs ended with 400000. Small run ./reader-writer 3 2 5 (data/q4_small.txt): 15 "read 0" lines, then write 1 to write 10, end: value 10. A check of 5 runs of ./reader-writer 4 4 2000 found that the printed values never decreased. Starvation demo rw-starve-demo.c (4 readers started 25 ms apart, each holding the read lock for 100 ms, 1 writer, 20 loops; data/q4_starve.txt): 80 "read" lines, and the first "write" is on line 82, after all the reads.
空骨架（data/q4_before.txt），./reader-writer 2 4 100000，5 次运行："end: value" 分别是 399904、399860、399446、399851、399783，全部小于 400000（丢失了 96 到 554 次更新）。使用课件里的读者-写者锁（data/q4_after.txt）：5 次运行全部是 400000。小测试 ./reader-writer 3 2 5（data/q4_small.txt）：15 条 "read 0"，然后 write 1 到 write 10，end: value 10。对 ./reader-writer 4 4 2000 运行 5 次的检查发现，打印出的值从不减小。饿死演示 rw-starve-demo.c（4 个读者每隔 25 毫秒启动，每次持读锁 100 毫秒，1 个写者，20 次循环；data/q4_starve.txt）：有 80 条 "read"，第一条 "write" 在第 82 行，在所有读之后。

Analysis / 分析:
All three predictions were correct. (a) Without a lock, value++ is a load, an add and a store, so two writers can read the same old value and one update is lost, exactly as in Chapter 26; all 5 runs lost updates. (b) With the lock, a writer holds writelock alone and the readers hold it as a group, so no update is lost and no reader can see a half-finished change; the total is always num_writers x loops. The 5-run check is evidence, not a proof. In the small run (3 2 5) all reads came before the writes only because the readers were created first and finished quickly, which is not starvation, and I do not use it as evidence. (c) In the demo, the readers overlap so that at every moment at least one reader is inside: the count "readers" never drops to 0, so the last reader never calls sem_post(&writelock), and the writer waits in sem_wait(&writelock) until all readers have finished (about 2 s by my calculation: 20 loops x 100 ms; I did not measure it). New readers do not look at a waiting writer: they only take "lock" and increment "readers", so they keep getting in. This is why this simple lock can starve writers. The demo uses sleeps to force an extreme schedule, so it shows that starvation is possible, not that it is likely in a normal run. Q5 asks for a version that fixes this.
三个预测都正确。(a) 没有锁时，value++ 是读取、加 1、写回三步，两个写者可能读到同一个旧值，丢失一次更新，和第 26 章完全一样；5 次运行全都丢了更新。(b) 有了锁，写者独占 writelock，读者作为一个整体持有它，所以不会丢更新，读者也不会看到改了一半的结果；总数总是 写者数 x 循环数。5 次检查只是证据，不是证明。在小测试（3 2 5）里，所有读都在写之前，只是因为读者先创建、跑得快，这不是饿死，我不把它当证据。(c) 在演示程序里，读者的时间重叠，使得任何时刻至少有一个读者在里面：计数 "readers" 永远不会降到 0，所以最后一个读者永远不会调用 sem_post(&writelock)，写者一直在 sem_wait(&writelock) 里等到所有读者结束（按我的计算约 2 秒：20 次循环 x 100 毫秒；我没有测量）。新来的读者不看有没有写者在等：他们只获取 "lock" 并给 "readers" 加 1，所以总能进去。这就是这种简单的锁会饿死写者的原因。演示程序用睡眠制造了极端的调度，所以它说明饿死是可能的，不是说在正常运行中很容易发生。Q5 要求写一个解决这个问题的版本。

## Q5: reader-writer-nostarve.c

Prediction / 预测:
(a) Correctness is the same as in Q4: "end: value" equals num_writers x loops and the printed values never decrease. (b) In the schedule that starved the writer in Q4 (4 readers started 25 ms apart, each holding the read lock for 100 ms, 1 writer arriving after 50 ms, 20 loops), the writer now gets in as soon as the readers that were already inside have left: the first "write" appears within the first 5 lines of the output (after at most 3 "read" lines) instead of on line 82. All 80 "read" and all 20 "write" lines still appear. (c) No deadlock: ./reader-writer-nostarve 8 8 20000 finishes with exit code 0.
(a) 正确性与 Q4 相同："end: value" 等于 写者数 x 循环数，打印出的值不会减小。(b) 在 Q4 里让写者饿死的调度下（4 个读者每隔 25 毫秒启动，每次持读锁 100 毫秒，1 个写者在 50 毫秒后到达，20 次循环），写者现在只要等已经在里面的读者离开就能进去：第一条 "write" 出现在输出的前 5 行之内（最多 3 条 "read" 之后），而不是第 82 行。80 条 "read" 和 20 条 "write" 仍然都会出现。(c) 没有死锁：./reader-writer-nostarve 8 8 20000 以退出码 0 结束。

Reasoning / 推理:
I add a third semaphore, a turnstile (initial value 1). A reader passes through it by doing wait and then post right away. A writer takes the turnstile with wait and keeps it until it has finished writing. So while a writer is waiting for the readers inside to leave, every new reader is blocked at the turnstile: the number of readers can only go down, reaches 0, and the writer gets writelock. When no writer is around, a reader only does a quick wait and post on the turnstile, so readers still run in parallel. The guarantee has a limit: when several threads are waiting for the turnstile, the order in which they are woken is up to the semaphore implementation, and POSIX does not promise FIFO, so I cannot prove that a stream of writers can never delay a reader.
我增加了第三个信号量，闸门（初始值 1）。读者通过闸门的方式是先 wait 再马上 post。写者用 wait 拿住闸门，直到写完才释放。所以当写者在等里面的读者离开时，所有新来的读者都被挡在闸门外：读者数只会减少，降到 0，写者就拿到 writelock。没有写者时，读者只是在闸门上快速地 wait 再 post，所以读者之间仍然并行。这个保证是有限度的：多个线程在闸门上等待时，被唤醒的顺序由信号量的实现决定，POSIX 并不保证先进先出，所以我不能证明一连串写者永远不会拖延某个读者。

Verified result / 验证结果:
(运行之后再填)

Analysis / 分析:
(运行之后再填)

## Q6: mutex-nostarve.c

Prediction / 预测:
(a) With the ticket mutex, ./mutex-nostarve N L ends with exit code 0, "counter" equals N x L, and "grants" equals N x L. (b) The mutex is granted in exactly the order of the tickets: the assertion m.serving == grants, checked inside the critical section on every acquisition, never fails. (c) Without the mutex (a copy with the acquire and release calls and the assertion removed), the counter is smaller than N x L, but this is not guaranteed in every run.
(a) 使用取号互斥量时，./mutex-nostarve N L 以退出码 0 结束，"counter" 等于 N x L，"grants" 也等于 N x L。(b) 互斥量严格按照取号顺序授予：每次获取互斥量后在临界区里检查的断言 m.serving == grants 永远不会失败。(c) 没有互斥量时（去掉 acquire、release 调用和断言的副本），counter 小于 N x L，但不保证每次都出现。

Reasoning / 推理:
Each thread takes a ticket number t under a guard semaphore and then waits on its own semaphore slot[t % NS_MAX]. Only slot 0 starts at 1, so ticket 0 enters at once. The holder releases by posting the slot of the next ticket, serving + 1, so the order of entry is fixed by the ticket numbers and does not depend on which waiting thread the semaphore implementation would wake up. No starvation: a thread with ticket t has only the tickets before t ahead of it, and since every thread holds at most one ticket, there are at most N - 1 of them; each of those threads gets the mutex once and releases it. If the next ticket's thread has not even arrived, the post is remembered by the semaphore (value 1), so a late thread passes at once. The ring has NS_MAX slots, which is enough as long as there are at most NS_MAX threads.
每个线程在 guard 信号量保护下取一个号码 t，然后在自己的信号量 slot[t % NS_MAX] 上等待。只有 slot 0 初始为 1，所以 0 号票立刻进入。持有者释放时对下一个号码 serving + 1 的 slot 做 post，所以进入的顺序由号码决定，不取决于信号量的实现唤醒哪个等待线程。不会饿死：持有 t 号票的线程前面只有比 t 小的票，而每个线程最多持有一张票，所以最多有 N - 1 个；这些线程各自获得一次互斥量并释放。如果下一个号码的线程还没到，post 会被信号量记住（值为 1），所以晚到的线程直接通过。环有 NS_MAX 个槽位，只要线程数不超过 NS_MAX 就够用。

Verified result / 验证结果:
(运行之后再填)

Analysis / 分析:
(运行之后再填)