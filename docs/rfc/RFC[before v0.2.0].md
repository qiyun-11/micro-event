## RFC[before_v0.2.0]

1. 重构部分内核api:去除 void* last_payload 载荷，由priv存储私有数据，载荷由函数指针传入，清理冗余状态。last_payload目前唯一额外提供的能力是：回调结束后，应用还能通过订阅句柄轮询上一次的载荷指针。如果以后有订阅者需要保留最新读数，让它在回调里把值存到 context 指向的应用状态即可。这样，缓存和载荷的生命周期都由实际使用它的订阅者管理。预计节约至少64b ram占用
2. 补全testbench，要求覆盖各边界条件，现在只有一个happy path三个事件。重点测：队列满，队列空，无订阅者事件，同事件多订阅者，回调内再发布事件，idle队列。
3. 修改外部api，新增Framework_Step，语义为只运行单次Framework_loop的循环，避免框架内部独占循环，便于集成到其他框架内部，如FreeRTOS单任务内部使用。修改Port_1ms_wakeup_config到Framework_init内部，明确各模块职责边界，避免反复调用1ms唤醒初始化。