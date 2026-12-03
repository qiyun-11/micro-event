## RFC[before_first_commit]

1. 目录
- core:框架核心
- docs:架构文档，每个版本的RFC
- include:公共头文件
- misc:杂项
- port:平台适配层，适配新平台只要修改port无需修改核心

2. API:
- event.h:  typedef:eventType_t事件枚举，event_t事件结构体
            function:   event_publish(event_t evt) 事件发布函数

- dispatcher.h  类型定义:none
                函数定义:dispatcher_start(void) 从事件队列中取出事件，到订阅表中进行查询，最后执行hanlder

- quene.h   类型定义:none
            变量:全局静态环形缓冲区event_t quene_pool[]
            函数定义:quene_pool_Push(),quene_pool_Pop()

- subseriber.h  类型定义:suberciber_t 订阅者类型
                        Handler_fn 回调函数指针
                变量:subseriber_t suberriber_pool[] 静态订阅者池，idx订阅者池写入指针
                函数定义:subscriber_publish(subscriber_t subseriber)

3. 其他
- V0.1 暂时规定订阅者在系统初始化阶段注册，运行期间不允许修改订阅表。这样可以避免遍历订阅表时发生注册、注销导致的数据一致性问题

- 错误处理：抽象成事件，但是错误事件不能依赖发生故障的全局队列

- 空闲事件队列：暂不增加删除功能，因为全局静态数组不方便删除，但是侵入式链表会大量增加内存占用

- 队列可以容纳 255 个事件，事件编号可以约定最大为 254,因为subscriber初始化填充为0xFF，初始化为0或者其他靠前的数字会被取到其他事件。