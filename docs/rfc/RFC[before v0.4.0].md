## RFC[before_v0.4.0]

1. 新平台移植：准备移植到avr架构，测试平台为ATtiny13a 64b ram 1kb flash，以验证micro-event在极限资源情况下的可用性

2. 删除冗余变量，比如说ring_buffer_t的size字段以节省空间

3. 增加PLATFORM_CONST宏以支持不同平台的flash指针原语

4. 其实上个版本本来就应该叫v0.4.0的，只是我觉得刚v0.3.0就v0.4不太好