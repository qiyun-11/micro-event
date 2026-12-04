## RFC[before_v0.1.1]

fix some known problems.

1. 配置边界确实需要编译期校验.复现了 MAX_EVENTS=256 时 300 次发布全部返回队满，以及 MAX_SUBSCRIBERS=256 时 300 次注册全部成功、计数回绕到 44。`MAX_IDLE_EVENTS=0` 的取模也被 GCC 确认为除零。另外，传入 -DMAX_EVENTS=32 后，预处理结果仍是 16。

2. 初始化确实有缺陷，两张表注册满后再次调用 Framework_init()，表内容被清掉，下一次注册仍报满。也测了正常启动后发布 (eventType_t)-1，没有触发非法回调。原因是分发器只走已注册槽。要触发 DeepSeek 描述的非法调用，还需要索引与表内容失配，例如重复初始化清了表，但旧索引仍把那些槽算作已注册。另一个细节是，`0xFFFFFFFF` 是实测位模式，解释成 -1 还是无符号最大值取决于枚举的底层类型。 目前暂不修改，只改成
初始化不填充0xFF，指针清0，约定所有初始化只调一次。
3. SystemCoreClockUpdate() 移进 STM32F1 Port，并把临界区契约写清楚

4. FreeRTOS 的 queue.h 确实也用 QUEUE_H。模拟让这个宏先定义，再包含framework.h，结果本项目的队列声明被整个跳过，`Event_publish()` 编译失败。
5. 顺带一提，这份RFC其实是改完了之后再补的