#ifndef _LIST_H_
#define _LIST_H_

#include <stddef.h>

// doubly linked list with sentinel node
typedef struct List {
  struct List* pred;
  struct List* succ;
  unsigned int value;
} ListT;

ListT* list_create();
void list_destroy(ListT* list);
void list_prepend(ListT* list, unsigned int value);
void list_append(ListT* list, unsigned int value);
void list_remove(ListT* list, struct List* node);
int list_empty(ListT* list);
size_t list_length(ListT* list);
struct List* list_find_first(ListT* list, unsigned int value);
struct List* list_find_last(ListT* list, unsigned int value);
unsigned int list_pop_front(ListT* list);
unsigned int list_pop_back(ListT* list);
void list_for_each(ListT* list, void (*action)(unsigned int*));

#endif
