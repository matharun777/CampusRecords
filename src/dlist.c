#include <stdlib.h>
#include <string.h>

#include "dlist.h"

void dlist_init(DList *l)
{
    l->head = l->tail = NULL;
    l->size = 0;
}

DNode *dlist_push_back(DList *l, Student *s)
{
    DNode *node = malloc(sizeof *node);
    if (!node) return NULL;
    node->data = s;
    node->next = NULL;
    node->prev = l->tail;
    if (l->tail) l->tail->next = node;
    else         l->head = node;
    l->tail = node;
    l->size++;
    return node;
}

Student *dlist_unlink(DList *l, DNode *node)
{
    Student *s = node->data;
    if (node->prev) node->prev->next = node->next;
    else            l->head = node->next;
    if (node->next) node->next->prev = node->prev;
    else            l->tail = node->prev;
    free(node);
    l->size--;
    return s;
}

DNode *dlist_find(const DList *l, const char *roll)
{
    for (DNode *n = l->head; n; n = n->next)
        if (strcmp(n->data->roll, roll) == 0)
            return n;
    return NULL;
}

void dlist_free(DList *l)
{
    DNode *n = l->head;
    while (n) {
        DNode *next = n->next;
        free(n->data);
        free(n);
        n = next;
    }
    dlist_init(l);
}
