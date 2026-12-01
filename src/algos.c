#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "algos.h"

/* ------------------------------------------------------------ helpers */
static long g_cmp;          /* comparison counter for the running sort */
static CmpFn g_fn;

static int counted(const Student *a, const Student *b)
{
    g_cmp++;
    return g_fn(a, b);
}

static void swap(Student **a, Student **b)
{
    Student *t = *a;
    *a = *b;
    *b = t;
}

static double now_ms(void)
{
    return (double)clock() * 1000.0 / CLOCKS_PER_SEC;
}

#define BEGIN(label) g_cmp = 0; g_fn = cmp; double _t0 = now_ms(); if (st) st->name = label;
#define END()        if (st) { st->comparisons = g_cmp; st->millis = now_ms() - _t0; }

/* ------------------------------------------------------------ bubble */
void bubble_sort(Student **a, int n, CmpFn cmp, SortStats *st)
{
    BEGIN("Bubble sort")
    for (int i = 0; i < n - 1; i++) {
        int swapped = 0;
        for (int j = 0; j < n - 1 - i; j++)
            if (counted(a[j], a[j + 1]) > 0) { swap(&a[j], &a[j + 1]); swapped = 1; }
        if (!swapped) break;                     /* already sorted -> stop early */
    }
    END()
}

/* ------------------------------------------------------------ insertion */
void insertion_sort(Student **a, int n, CmpFn cmp, SortStats *st)
{
    BEGIN("Insertion sort")
    for (int i = 1; i < n; i++) {
        Student *key = a[i];
        int j = i - 1;
        while (j >= 0 && counted(a[j], key) > 0) {
            a[j + 1] = a[j];
            j--;
        }
        a[j + 1] = key;
    }
    END()
}

/* ------------------------------------------------------------ merge */
static void merge(Student **a, Student **tmp, int lo, int mid, int hi)
{
    int i = lo, j = mid, k = lo;
    while (i < mid && j < hi)
        tmp[k++] = (counted(a[i], a[j]) <= 0) ? a[i++] : a[j++];   /* <= keeps it stable */
    while (i < mid) tmp[k++] = a[i++];
    while (j < hi)  tmp[k++] = a[j++];
    for (k = lo; k < hi; k++) a[k] = tmp[k];
}

static void merge_rec(Student **a, Student **tmp, int lo, int hi)
{
    if (hi - lo < 2) return;
    int mid = lo + (hi - lo) / 2;
    merge_rec(a, tmp, lo, mid);
    merge_rec(a, tmp, mid, hi);
    merge(a, tmp, lo, mid, hi);
}

void merge_sort(Student **a, int n, CmpFn cmp, SortStats *st)
{
    BEGIN("Merge sort")
    Student **tmp = malloc(sizeof(Student *) * (size_t)(n > 0 ? n : 1));
    if (tmp) {
        merge_rec(a, tmp, 0, n);
        free(tmp);
    }
    END()
}

/* ------------------------------------------------------------ quick */
static int partition(Student **a, int lo, int hi)
{
    int mid = lo + (hi - lo) / 2;                 /* median-of-three avoids O(n^2) on sorted input */
    if (counted(a[mid], a[lo]) < 0) swap(&a[mid], &a[lo]);
    if (counted(a[hi], a[lo]) < 0)  swap(&a[hi], &a[lo]);
    if (counted(a[hi], a[mid]) < 0) swap(&a[hi], &a[mid]);
    swap(&a[mid], &a[hi]);                        /* pivot to the end (Lomuto) */
    Student *pivot = a[hi];
    int i = lo;
    for (int j = lo; j < hi; j++)
        if (counted(a[j], pivot) < 0) swap(&a[i++], &a[j]);
    swap(&a[i], &a[hi]);
    return i;
}

static void quick_rec(Student **a, int lo, int hi)
{
    while (lo < hi) {
        int p = partition(a, lo, hi);
        /* recurse on the smaller half -> stack depth O(log n) */
        if (p - lo < hi - p) { quick_rec(a, lo, p - 1); lo = p + 1; }
        else                 { quick_rec(a, p + 1, hi); hi = p - 1; }
    }
}

void quick_sort(Student **a, int n, CmpFn cmp, SortStats *st)
{
    BEGIN("Quick sort")
    quick_rec(a, 0, n - 1);
    END()
}

/* ------------------------------------------------------------ heap */
static void sift_down(Student **a, int n, int i)
{
    for (;;) {
        int largest = i, l = 2 * i + 1, r = 2 * i + 2;
        if (l < n && counted(a[l], a[largest]) > 0) largest = l;
        if (r < n && counted(a[r], a[largest]) > 0) largest = r;
        if (largest == i) return;
        swap(&a[i], &a[largest]);
        i = largest;
    }
}

void heap_sort(Student **a, int n, CmpFn cmp, SortStats *st)
{
    BEGIN("Heap sort")
    for (int i = n / 2 - 1; i >= 0; i--) sift_down(a, n, i);     /* build max-heap O(n) */
    for (int end = n - 1; end > 0; end--) {
        swap(&a[0], &a[end]);
        sift_down(a, end, 0);
    }
    END()
}

/* ------------------------------------------------------------ binary search */
int binary_search_roll(Student **a, int n, const char *roll, int *steps)
{
    int lo = 0, hi = n - 1;
    if (steps) *steps = 0;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        if (steps) (*steps)++;
        int c = strcmp(a[mid]->roll, roll);
        if (c == 0) return mid;
        if (c < 0) lo = mid + 1;
        else       hi = mid - 1;
    }
    return -1;
}

/* ------------------------------------------------------------ top k */
/* comparator for a max-heap on CGPA: "bigger" = higher CGPA */
static int higher_cgpa(const Student *a, const Student *b) { return -cmp_by_cgpa_desc(a, b); }

int top_k_by_cgpa(Student **a, int n, int k, Student **out)
{
    if (k > n) k = n;
    Student **heap = malloc(sizeof(Student *) * (size_t)(n > 0 ? n : 1));
    if (!heap) return 0;
    memcpy(heap, a, sizeof(Student *) * (size_t)n);
    g_fn = higher_cgpa;
    for (int i = n / 2 - 1; i >= 0; i--) sift_down(heap, n, i);
    int size = n;
    for (int i = 0; i < k; i++) {
        out[i] = heap[0];
        heap[0] = heap[--size];
        sift_down(heap, size, 0);
    }
    free(heap);
    return k;
}

/* ------------------------------------------------------------ stack */
void stack_init(UndoStack *s) { s->top = 0; }
int  stack_is_empty(const UndoStack *s) { return s->top == 0; }

void stack_push(UndoStack *s, UndoItem item)
{
    if (s->top == UNDO_MAX) {                     /* forget the oldest change */
        memmove(&s->items[0], &s->items[1], sizeof(UndoItem) * (UNDO_MAX - 1));
        s->top--;
    }
    s->items[s->top++] = item;
}

int stack_pop(UndoStack *s, UndoItem *out)
{
    if (s->top == 0) return 0;
    *out = s->items[--s->top];
    return 1;
}

/* ------------------------------------------------------------ circular queue */
void queue_init(RollQueue *q) { q->front = 0; q->count = 0; }
int  queue_size(const RollQueue *q) { return q->count; }

int queue_enqueue(RollQueue *q, const char *roll)
{
    if (q->count == QUEUE_CAP) return 0;
    int rear = (q->front + q->count) % QUEUE_CAP;   /* wraps around */
    copy_str(q->roll[rear], roll, ROLL_LEN);
    q->count++;
    return 1;
}

int queue_dequeue(RollQueue *q, char *out)
{
    if (q->count == 0) return 0;
    copy_str(out, q->roll[q->front], ROLL_LEN);
    q->front = (q->front + 1) % QUEUE_CAP;
    q->count--;
    return 1;
}

const char *queue_peek_at(const RollQueue *q, int i)
{
    return q->roll[(q->front + i) % QUEUE_CAP];
}
