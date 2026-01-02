#ifndef _LIST_H_
#define _LIST_H_

#include <stddef.h>

// 双向链表节点结构体
// 使用哨兵节点（sentinel）实现循环双向链表
typedef struct List {
  struct List* pred;      // 前驱节点指针
  struct List* succ;      // 后继节点指针
  unsigned int value;     // 节点存储的值
} ListT;

// 创建一个空链表（返回哨兵节点）
// 返回: 指向哨兵节点的指针
ListT* list_create();

// 销毁链表并释放所有内存
// 参数: list - 要销毁的链表（哨兵节点）
void list_destroy(ListT* list);

// 在链表前端插入值
// 参数: list - 链表（哨兵节点）
//      value - 要插入的值
void list_prepend(ListT* list, unsigned int value);

// 在链表末尾插入值
// 参数: list - 链表（哨兵节点）
//      value - 要插入的值
void list_append(ListT* list, unsigned int value);

// 从链表中移除指定节点并释放其内存
// 参数: list - 链表（哨兵节点）
//      node - 要移除的节点（不能是哨兵节点）
void list_remove(ListT* list, struct List* node);

// 检查链表是否为空（常数时间复杂度）
// 参数: list - 链表（哨兵节点）
// 返回: 1 如果为空，0 如果不为空
int list_empty(ListT* list);

// 计算链表长度（线性时间复杂度）
// 参数: list - 链表（哨兵节点）
// 返回: 链表中元素的数量
size_t list_length(ListT* list);

// 查找链表中第一个匹配值的节点
// 参数: list - 链表（哨兵节点）
//      value - 要查找的值
// 返回: 指向匹配节点的指针，如果未找到返回 NULL
struct List* list_find_first(ListT* list, unsigned int value);

// 查找链表中最后一个匹配值的节点
// 参数: list - 链表（哨兵节点）
//      value - 要查找的值
// 返回: 指向匹配节点的指针，如果未找到返回 NULL
struct List* list_find_last(ListT* list, unsigned int value);

// 移除并返回链表第一个元素（如果链表为空行为未定义）
// 参数: list - 链表（哨兵节点）
// 返回: 被移除元素的值
unsigned int list_pop_front(ListT* list);

// 移除并返回链表最后一个元素（如果链表为空行为未定义）
// 参数: list - 链表（哨兵节点）
// 返回: 被移除元素的值
unsigned int list_pop_back(ListT* list);

// 对链表中的每个元素执行指定操作
// 参数: list - 链表（哨兵节点）
//      action - 对每个元素执行的函数指针
void list_for_each(ListT* list, void (*action)(unsigned int*));

#endif
