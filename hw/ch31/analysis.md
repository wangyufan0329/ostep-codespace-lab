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
(运行之后再填)

Analysis / 分析:
(运行之后再填)

## Q3: barrier.c

Prediction / 预测:
For ./barrier N, all N "before" lines are printed before any "after" line, in any order within each group. The solution uses an integer count, a mutex semaphore (initial 1) that protects count, and a turnstile semaphore (initial 0). Each thread increments count under the mutex; the last one to arrive posts the turnstile; every thread then does sem_wait(turnstile) followed by sem_post(turnstile).
对于 ./barrier N，N 条 "before" 都在任何 "after" 之前打印，每一组内部的顺序不限。方案用到一个整数 count、一个保护 count 的互斥信号量（初始 1）和一个闸门信号量（初始 0）。每个线程在互斥量保护下给 count 加 1；最后到达的线程对闸门 post；然后每个线程先对闸门 wait 再对闸门 post。

Reasoning / 推理:
The first N-1 threads block on the turnstile (value 0). The last thread posts it, so one waiting thread wakes up, and that thread posts it again for the next one, so the threads pass through one after another like a chain. The mutex is needed because count++ and the comparison are a critical section; the "am I the last" test is made inside the mutex so that it uses the right value. This barrier can be used only once: when everybody has passed, the turnstile is left at 1.
前 N-1 个线程在闸门（值为 0）上阻塞。最后一个线程对它 post，于是一个等待的线程被唤醒，这个线程再 post 一次放行下一个，线程们就像链条一样一个接一个通过。互斥量是必须的，因为 count++ 和比较是临界区；"我是不是最后一个"的判断放在互斥量里面，这样用到的是正确的值。这个屏障只能用一次：所有线程通过后，闸门的值停在 1。

Verified result / 验证结果:
(运行之后再填)

Analysis / 分析:
(运行之后再填)