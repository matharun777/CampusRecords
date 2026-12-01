/* Unit tests for CampusRecords. Run:  make test */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "graph.h"
#include "records.h"

static int passed = 0, failed = 0;

#define CHECK(cond) do { \
    if (cond) passed++; \
    else { failed++; printf("  FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } \
} while (0)

static Student make(const char *roll, const char *name, float cgpa)
{
    Student s;
    memset(&s, 0, sizeof s);
    copy_str(s.roll, roll, ROLL_LEN);
    copy_str(s.name, name, NAME_LEN);
    copy_str(s.dept, "CSE", DEPT_LEN);
    s.year = 2;
    s.cgpa = cgpa;
    return s;
}

static void test_validation(void)
{
    printf("validation\n");
    Student s = make("CB.EN.U4CSE24001", "Ravi", 8.5f);
    CHECK(student_validate(&s) == NULL);
    s.cgpa = 11;               CHECK(student_validate(&s) != NULL);
    s.cgpa = 8; s.year = 5;    CHECK(student_validate(&s) != NULL);
    s.year = 2; copy_str(s.phone, "12345", PHONE_LEN);   CHECK(student_validate(&s) != NULL);
    copy_str(s.phone, "9876543210", PHONE_LEN);         CHECK(student_validate(&s) == NULL);
    copy_str(s.roll, "AB C", ROLL_LEN);                  CHECK(student_validate(&s) != NULL);
    CHECK(contains_ignore_case("Keerthana Nair", "NAIR"));
    CHECK(!contains_ignore_case("Keerthana Nair", "menon"));
}

static void test_hashtable(void)
{
    printf("hash table\n");
    HashTable ht;
    DNode dummy[100];
    char key[ROLL_LEN];
    ht_init(&ht, 4);
    for (int i = 0; i < 100; i++) {
        snprintf(key, sizeof key, "R%03d", i);
        CHECK(ht_put(&ht, key, &dummy[i]) == 1);
    }
    CHECK(ht.size == 100);
    CHECK(ht.capacity >= 128);                      /* grew from 4 */
    CHECK(ht_load_factor(&ht) <= 0.75);
    CHECK(ht_get(&ht, "R042") == &dummy[42]);
    CHECK(ht_put(&ht, "R042", &dummy[0]) == 0);     /* duplicate */
    CHECK(ht_remove(&ht, "R042") == 1);
    CHECK(ht_get(&ht, "R042") == NULL);
    CHECK(ht_remove(&ht, "R042") == 0);
    ht_free(&ht);
}

static void test_avl(void)
{
    printf("AVL tree\n");
    Student s[200];
    AVLNode *root = NULL;
    char roll[ROLL_LEN];
    for (int i = 0; i < 200; i++) {                  /* sorted input = worst case for a plain BST */
        snprintf(roll, sizeof roll, "R%03d", i);
        s[i] = make(roll, "X", (float)(i % 100) / 10.0f);
        root = avl_insert(root, &s[i]);
    }
    CHECK(avl_count(root) == 200);
    CHECK(avl_is_balanced(root));
    CHECK(avl_height(root) <= 11);                   /* 1.44 * log2(200) ~ 11 */
    for (int i = 0; i < 200; i += 2) root = avl_delete(root, &s[i]);
    CHECK(avl_count(root) == 100);
    CHECK(avl_is_balanced(root));
    avl_free(root);
}

static void collect(Student *s, void *ctx)
{
    float *last = ctx;
    if (s->cgpa > *last + 1e-6f) last[1] = 1;        /* order broken */
    last[0] = s->cgpa;
    last[2] += 1;
}

static void test_records(void)
{
    printf("records (list + hash + AVL in sync)\n");
    Records r;
    records_init(&r);
    Student a = make("A01", "Anu", 9.1f), b = make("B02", "Bala", 7.4f), c = make("C03", "Chitra", 8.2f);
    CHECK(records_add(&r, &a) == R_OK);
    CHECK(records_add(&r, &b) == R_OK);
    CHECK(records_add(&r, &c) == R_OK);
    CHECK(records_add(&r, &a) == R_DUPLICATE);
    Student bad = make("D04", "", 5);
    CHECK(records_add(&r, &bad) == R_INVALID);
    CHECK(records_count(&r) == 3);
    CHECK(avl_count(r.by_cgpa) == 3);

    float st[3] = {11, 0, 0};                        /* last cgpa, broken flag, count */
    avl_inorder(r.by_cgpa, collect, st);
    CHECK(st[1] == 0 && st[2] == 3);                 /* descending order */

    float range[3] = {11, 0, 0};
    avl_range(r.by_cgpa, 8.0f, 9.5f, collect, range);
    CHECK(range[2] == 2);                            /* Anu 9.1 and Chitra 8.2 */

    Student b2 = b;
    b2.cgpa = 9.9f;
    CHECK(records_update(&r, "B02", &b2) == R_OK);
    CHECK(records_find(&r, "B02")->cgpa > 9.8f);
    CHECK(avl_is_balanced(r.by_cgpa) && avl_count(r.by_cgpa) == 3);

    Student renamed = c;
    copy_str(renamed.roll, "C09", ROLL_LEN);
    CHECK(records_update(&r, "C03", &renamed) == R_OK);
    CHECK(records_find(&r, "C03") == NULL && records_find(&r, "C09") != NULL);

    CHECK(records_delete(&r, "A01") == R_OK);
    CHECK(records_find(&r, "A01") == NULL);
    CHECK(records_delete(&r, "A01") == R_NOT_FOUND);
    CHECK(records_count(&r) == 2 && avl_count(r.by_cgpa) == 2);

    char msg[80];
    CHECK(records_undo(&r, msg, sizeof msg) == R_OK);    /* undo delete */
    CHECK(records_find(&r, "A01") != NULL);
    CHECK(records_undo(&r, msg, sizeof msg) == R_OK);    /* undo roll rename */
    CHECK(records_find(&r, "C03") != NULL && records_find(&r, "C09") == NULL);
    CHECK(records_undo(&r, msg, sizeof msg) == R_OK);    /* undo cgpa update */
    CHECK(records_find(&r, "B02")->cgpa < 7.5f);
    CHECK(avl_count(r.by_cgpa) == records_count(&r));
    records_free(&r);
}

static void test_files(void)
{
    printf("binary + CSV files\n");
    Records r, r2, r3;
    records_init(&r);
    Student a = make("A01", "Anu, Sr", 9.1f), b = make("B02", "Bala", 7.4f);
    records_add(&r, &a);
    records_add(&r, &b);
    CHECK(records_save(&r, "tests/tmp.dat") == R_OK);
    CHECK(records_export_csv(&r, "tests/tmp.csv") == R_OK);

    records_init(&r2);
    CHECK(records_load(&r2, "tests/tmp.dat") == R_OK);
    CHECK(records_count(&r2) == 2);
    CHECK(strcmp(records_find(&r2, "A01")->name, "Anu, Sr") == 0);

    records_init(&r3);
    CHECK(records_import_csv(&r3, "tests/tmp.csv") == 2);
    CHECK(strcmp(records_find(&r3, "A01")->name, "Anu, Sr") == 0);   /* quoted comma survived */

    FILE *f = fopen("tests/tmp.dat", "wb");
    fputs("JUNK", f);
    fclose(f);
    Records r4;
    records_init(&r4);
    CHECK(records_load(&r4, "tests/tmp.dat") == R_IO_ERROR);         /* bad magic rejected */

    remove("tests/tmp.dat");
    remove("tests/tmp.csv");
    records_free(&r); records_free(&r2); records_free(&r3); records_free(&r4);
}

static int is_sorted(Student **a, int n, CmpFn cmp)
{
    for (int i = 1; i < n; i++) if (cmp(a[i - 1], a[i]) > 0) return 0;
    return 1;
}

static void test_sorting(void)
{
    printf("sorting, binary search, heap\n");
    enum { N = 300 };
    Student s[N];
    Student *base[N], *work[N];
    char roll[ROLL_LEN];
    srand(42);
    for (int i = 0; i < N; i++) {
        snprintf(roll, sizeof roll, "R%04d", rand() % 10000);
        s[i] = make(roll, "X", (float)(rand() % 1000) / 100.0f);
        snprintf(s[i].roll, ROLL_LEN, "R%04d", i * 7919 % 10007);   /* unique, shuffled */
        base[i] = &s[i];
    }
    void (*sorts[])(Student **, int, CmpFn, SortStats *) =
        { bubble_sort, insertion_sort, merge_sort, quick_sort, heap_sort };
    long comps[5];
    for (int k = 0; k < 5; k++) {
        memcpy(work, base, sizeof base);
        SortStats st;
        sorts[k](work, N, cmp_by_roll, &st);
        CHECK(is_sorted(work, N, cmp_by_roll));
        comps[k] = st.comparisons;
    }
    CHECK(comps[2] < comps[0] / 5);                 /* merge sort is far cheaper than bubble sort */

    int steps;
    CHECK(binary_search_roll(work, N, work[123]->roll, &steps) == 123);
    CHECK(steps <= 9);                               /* ceil(log2(300)) */
    CHECK(binary_search_roll(work, N, "ZZZ", &steps) == -1);

    Student *top[5];
    CHECK(top_k_by_cgpa(base, N, 5, top) == 5);
    for (int i = 0; i < N; i++) CHECK(s[i].cgpa <= top[0]->cgpa);
    CHECK(top[0]->cgpa >= top[1]->cgpa && top[3]->cgpa >= top[4]->cgpa);
}

static void test_stack_queue(void)
{
    printf("stack + circular queue\n");
    UndoStack st;
    stack_init(&st);
    UndoItem u = { .op = OP_ADD };
    for (int i = 0; i < UNDO_MAX + 5; i++) { u.after.year = i; stack_push(&st, u); }
    CHECK(st.top == UNDO_MAX);
    CHECK(stack_pop(&st, &u) && u.after.year == UNDO_MAX + 4);       /* LIFO, newest kept */

    RollQueue q;
    char out[ROLL_LEN];
    queue_init(&q);
    CHECK(!queue_dequeue(&q, out));
    for (int round = 0; round < 3; round++) {                         /* wrap around several times */
        for (int i = 0; i < QUEUE_CAP; i++) CHECK(queue_enqueue(&q, "X"));
        CHECK(!queue_enqueue(&q, "full"));
        for (int i = 0; i < QUEUE_CAP; i++) CHECK(queue_dequeue(&q, out));
    }
    queue_enqueue(&q, "first");
    queue_enqueue(&q, "second");
    CHECK(queue_dequeue(&q, out) && strcmp(out, "first") == 0);       /* FIFO */
}

static void test_graph(void)
{
    printf("course graph\n");
    CourseGraph g;
    graph_init(&g);
    CHECK(graph_load(&g, "data/courses.txt"));
    int order[MAX_COURSES], pos[MAX_COURSES];
    int n = graph_topo_order(&g, order);
    CHECK(n == g.count);
    for (int i = 0; i < n; i++) pos[order[i]] = i;
    /* every prerequisite comes before the course that needs it */
    for (int u = 0; u < g.count; u++)
        for (Edge *e = g.out[u]; e; e = e->next) CHECK(pos[u] < pos[e->to]);

    int pre[MAX_COURSES];
    int k = graph_all_prereqs(&g, graph_find(&g, "23CSE211"), pre);
    int has_cps = 0;
    for (int i = 0; i < k; i++) if (strcmp(g.code[pre[i]], "23CSE101") == 0) has_cps = 1;
    CHECK(has_cps);                                  /* indirect prerequisite found */

    graph_add_prereq(&g, "23CSE214", "23CSE101");    /* create a cycle */
    CHECK(graph_topo_order(&g, order) == -1);
    graph_free(&g);
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    test_validation();
    test_hashtable();
    test_avl();
    test_records();
    test_files();
    test_sorting();
    test_stack_queue();
    test_graph();
    printf("\n%d passed, %d failed\n", passed, failed);
    return failed ? 1 : 0;
}
