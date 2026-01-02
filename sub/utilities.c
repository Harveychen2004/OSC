#include "utilities.h"

#include <assert.h>

// 带检查的内存分配函数
// 如果 malloc 失败（返回 NULL），则调用 abort() 终止程序
void* checked_malloc(size_t size) {
  void* result = malloc(size);
  if(!result) abort();
  return result;
}

// 带检查的内存释放函数
// 确保传入的地址不为 NULL 后再释放
void checked_free(void* addr) {
  assert(addr);
  free(addr);
}
