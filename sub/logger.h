#ifndef _LOGGER_H_
#define _LOGGER_H_

// 启动日志系统
// 参数: logger_stream - 是否启用普通日志流（非零为启用）
//      debug_stream   - 是否启用调试日志流（非零为启用）
//      priority_stream - 是否启用优先级日志流（非零为启用）
void logger_start(int logger_stream, int debug_stream, int priority_stream);

// 停止日志系统并清理资源
void logger_stop();

// 写入普通日志消息（带编号）
// 参数: message - 要写入的日志消息
void logger_write(char const* message);

// 写入调试日志消息
// 参数: message - 要写入的调试消息
void debug_write(char const* message);

// 写入优先级日志消息
// 参数: message - 要写入的优先级消息
void priority_write(char const* message);

#endif
