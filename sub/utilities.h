#ifndef _UTILITIES_H_
#define _UTILITIES_H_

#include <stdlib.h>

// 带检查的内存分配函数
// 如果分配失败会调用 abort() 终止程序
// 参数: size - 要分配的内存大小（字节）
// 返回: 指向分配内存的指针（不会返回 NULL）
void* checked_malloc(size_t size);

// 带检查的内存释放函数
// 参数: addr - 要释放的内存地址（不能为 NULL）
void checked_free(void* addr);

#endif
