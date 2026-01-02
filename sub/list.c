#include "list.h"

#include <stdlib.h>
#include <assert.h>

// 分配一个新的链表节点
// 返回: 指向新分配节点的指针
struct List* alloc_node() {
  return malloc(sizeof(struct List));
}

// 释放一个链表节点
// 参数: node - 要释放的节点指针（不能为 NULL）
void free_node(struct List* node) {
  assert(node);
  free(node);
}

// 在链表前端插入值
void list_prepend(ListT* list, unsigned int value) {
  assert(list);
  struct List* node = alloc_node();
  assert(node);
  node->value = value;
  // 将新节点插入到哨兵节点之后
  node->succ = list->succ;
  list->succ->pred = node;
  list->succ = node;
  node->pred = list;
}

// 在链表末尾插入值
void list_append(ListT* list, unsigned int value) {
  assert(list);
  struct List* node = alloc_node();
  assert(node);
  node->value = value;
  // 将新节点插入到哨兵节点之前
  node->pred = list->pred;
  list->pred->succ = node;
  list->pred = node;
  node->succ = list;
}

// 从链表中移除指定节点并释放其内存
void list_remove(ListT* list, struct List* node) {
  assert(list);
  assert(node);
  assert(node != list);  // 不能移除哨兵节点
  // 更新前后节点的指针
  node->pred->succ = node->succ;
  node->succ->pred = node->pred;
  free_node(node);
}

// 创建一个空链表（使用哨兵节点实现循环双向链表）
ListT* list_create() {
  ListT* sentinel = alloc_node();
  assert(sentinel);
  sentinel->value = 0;
  // 哨兵节点指向自己，形成循环
  sentinel->succ = sentinel;
  sentinel->pred = sentinel;
  return sentinel;
}

// 检查链表是否为空（如果哨兵节点的后继指向自己，则链表为空）
int list_empty(ListT* list) {
  return list->succ == list;
}

// 销毁链表并释放所有内存
void list_destroy(ListT* list) {
  assert(list);
  // 循环移除所有节点，直到链表为空
  while(!list_empty(list)) {
    list_remove(list, list->succ);
  }
  // 最后释放哨兵节点
  free_node(list);
}

// 计算链表长度（线性时间复杂度）
size_t list_length(ListT* list) {
  assert(list);
  struct List* succ = list->succ;
  assert(succ);
  size_t len = 0;
  // 遍历链表直到回到哨兵节点
  while(succ != list) {
    ++len;
    succ = succ->succ;
    assert(succ);
  }
  return len;
}

// 查找链表中第一个匹配值的节点（从前往后）
struct List* list_find_first(ListT* list, unsigned int value) {
  assert(list);
  struct List* succ = list->succ;
  while(succ != list) {
    if(succ->value == value)
      return succ;
    else {
      succ = succ->succ;
      assert(succ);
    }
  }
  return 0;  // 未找到，返回 NULL
}

// 查找链表中最后一个匹配值的节点（从后往前）
struct List* list_find_last(ListT* list, unsigned int value) {
  assert(list);
  struct List* pred = list->pred;
  while(pred != list) {
    if(pred->value == value)
      return pred;
    else {
      pred = pred->pred;
      assert(pred);
    }
  }
  return 0;  // 未找到，返回 NULL
}

// 移除并返回链表第一个元素
unsigned int list_pop_front(ListT* list) {
  assert(list);
  assert(!list_empty(list));  // 链表不能为空
  int const value = list->succ->value;
  list_remove(list, list->succ);
  return value;
}

// 移除并返回链表最后一个元素
unsigned int list_pop_back(ListT* list) {
  assert(list);
  assert(!list_empty(list));  // 链表不能为空
  int const value = list->pred->value;
  list_remove(list, list->pred);
  return value;
}

// 对链表中的每个元素执行指定操作
void list_for_each(ListT* list, void (*action)(unsigned int*)) {
  assert(list);
  // 遍历链表中的每个节点（不包括哨兵节点）
  for(struct List* node = list->succ;
      node != list;
      node = node->succ) {
    assert(node);
    action(&node->value);
  }
}
