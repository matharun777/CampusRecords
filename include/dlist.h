#ifndef DLIST_H
#define DLIST_H

#include "student.h"

/* Doubly linked list - the main storage. Each node OWNS its Student. */
typedef struct DNode {
    Student       *data;
    struct DNode  *prev;
    struct DNode  *next;
} DNode;

typedef struct {
    DNode *head;
    DNode *tail;
    int    size;
} DList;

void   dlist_init(DList *l);
DNode *dlist_push_back(DList *l, Student *s);     /* O(1) */
Student *dlist_unlink(DList *l, DNode *node);     /* O(1), returns the student (caller frees) */
DNode *dlist_find(const DList *l, const char *roll); /* O(n) */
void   dlist_free(DList *l);                      /* frees nodes AND students */

#endif
