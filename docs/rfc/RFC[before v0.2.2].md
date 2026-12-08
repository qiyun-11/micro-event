## RFC[before_v0.2.2]

1. scriber:
- 增加 subscriber ID 字段，以适配subscriber动态删除功能。仅靠传入subscribe_evt和handler无法精确定位一个subscriber。uint8_t id;放在    eventType_t subscribe_evt;后面，利用结构体内存对齐实现增加字段不增加结构体大小
- 修改 subscriber_pool 为紧凑数组，使用一次遍历完成稳定压缩，而不是每删除一个元素就单独移动一次数组。删除O(n)时间复杂度，以保证不改变分发顺序

2. IDLE:
- 同样增加IDLE_pool del功能，根据传入的回调函数指针搜索对应的槽位进行删除
- 使用紧凑数组以保证顺序

3. 调用约定：订阅增删 API 只能由主循环在分发之外调用。ISR 照常可以打断 Dispatcher，进行sub的增删。若 ISR 或分发回调违规增删订阅，本轮分发可能漏掉其他订阅者，正常的分发会从下轮起生效。

4. 框架不提供id分发，由调用者自行保证id，如id相同那删除视为对所有相同id槽位进行的操作。