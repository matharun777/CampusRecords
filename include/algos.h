#ifndef ALGOS_H
#define ALGOS_H

#include "student.h"

typedef int (*CmpFn)(const Student *, const Student *);

/* Every sort counts comparisons so we can compare algorithms (asymptotic analysis demo). */
typedef struct {
    const char *name;
    long        comparisons;
    double      millis;
} SortStats;

void bubble_sort(Student **a, int n, CmpFn cmp, SortStats *st);     /* O(n^2)            */
void insertion_sort(Student **a, int n, CmpFn cmp, SortStats *st);  /* O(n^2), O(n) best */
void merge_sort(Student **a, int n, CmpFn cmp, SortStats *st);      /* O(n log n), stable */
void quick_sort(Student **a, int n, CmpFn cmp, SortStats *st);      /* O(n log n) average */
void heap_sort(Student **a, int n, CmpFn cmp, SortStats *st);       /* O(n log n), in place */

/* binary search on an array sorted by roll. returns index or -1 */
int binary_search_roll(Student **a, int n, const char *roll, int *steps);

/* top-k students by CGPA using a max-heap: O(n + k log n) */
int top_k_by_cgpa(Student **a, int n, int k, Student **out);

/* ---------- Stack: undo history ---------- */
typedef enum { OP_ADD, OP_DELETE, OP_UPDATE } OpType;

typedef struct {
    OpType  op;
    Student before;     /* copy of the record before the change (for DELETE / UPDATE) */
    Student after;      /* copy after the change (for ADD / UPDATE) */
} UndoItem;

#define UNDO_MAX 50

typedef struct {
    UndoItem items[UNDO_MAX];
    int      top;       /* number of items */
} UndoStack;

void stack_init(UndoStack *s);
void stack_push(UndoStack *s, UndoItem item);   /* when full, the oldest entry is dropped */
int  stack_pop(UndoStack *s, UndoItem *out);
int  stack_is_empty(const UndoStack *s);

/* ---------- Circular queue: document verification line ---------- */
#define QUEUE_CAP 32

typedef struct {
    char roll[QUEUE_CAP][ROLL_LEN];
    int  front;
    int  count;
} RollQueue;

void queue_init(RollQueue *q);
int  queue_enqueue(RollQueue *q, const char *roll);   /* 0 if full */
int  queue_dequeue(RollQueue *q, char *out);          /* 0 if empty */
int  queue_size(const RollQueue *q);
const char *queue_peek_at(const RollQueue *q, int i);

#endif
