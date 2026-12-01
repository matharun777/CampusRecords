/*
 * CampusRecords - student records system in C
 * Menu driven program that uses: doubly linked list, hash table, AVL tree,
 * stack (undo), circular queue, heap (top-k), 5 sorting algorithms,
 * binary search, graph (course prerequisites) and binary/CSV files.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "graph.h"
#include "records.h"

#define DATA_FILE    "data/students.dat"
#define SEED_CSV     "data/students.csv"
#define COURSES_FILE "data/courses.txt"
#define EXPORT_CSV   "data/export.csv"

/* ---------------------------------------------------------------- input helpers */
static void read_line(const char *prompt, char *buf, int size)
{
    printf("%s", prompt);
    fflush(stdout);
    if (!fgets(buf, size, stdin)) { buf[0] = '\0'; return; }
    size_t n = strlen(buf);
    if (n && buf[n - 1] == '\n') buf[n - 1] = '\0';
    else { int c; while ((c = getchar()) != '\n' && c != EOF) ; }   /* drop the rest of a long line */
}

static int read_int(const char *prompt, int fallback)
{
    char buf[32], *end;
    read_line(prompt, buf, sizeof buf);
    long v = strtol(buf, &end, 10);
    return (end == buf) ? fallback : (int)v;
}

static float read_float(const char *prompt, float fallback)
{
    char buf[32], *end;
    read_line(prompt, buf, sizeof buf);
    float v = strtof(buf, &end);
    return (end == buf) ? fallback : v;
}

static void pause_screen(void)
{
    char tmp[4];
    read_line("\nPress Enter to continue...", tmp, sizeof tmp);
}

static void print_visit(Student *s, void *ctx)
{
    int *rank = ctx;
    if (rank) printf("%3d. ", ++*rank);
    student_print(s);
}

/* ---------------------------------------------------------------- menu actions */
static void add_student(Records *r)
{
    Student s;
    memset(&s, 0, sizeof s);
    read_line("Roll number : ", s.roll, ROLL_LEN);
    read_line("Name        : ", s.name, NAME_LEN);
    read_line("Department  : ", s.dept, DEPT_LEN);
    s.year = read_int("Year (1-4)  : ", 0);
    s.cgpa = read_float("CGPA        : ", -1);
    read_line("Phone (opt) : ", s.phone, PHONE_LEN);

    const char *err = student_validate(&s);
    if (err) { printf("X %s\n", err); return; }
    RStatus st = records_add(r, &s);
    printf(st == R_OK ? "Student added.\n" : "X %s\n", rstatus_text(st));
}

static void list_all(const Records *r)
{
    if (records_count(r) == 0) { printf("No students yet.\n"); return; }
    student_print_header();
    for (DNode *n = r->list.head; n; n = n->next) student_print(n->data);
    printf("\n%d student(s)\n", records_count(r));
}

static void search_roll(const Records *r)
{
    char roll[ROLL_LEN];
    read_line("Roll number: ", roll, ROLL_LEN);
    Student *s = records_find(r, roll);
    if (!s) { printf("Not found.\n"); return; }
    student_print_header();
    student_print(s);
}

static void search_name(const Records *r)
{
    char q[NAME_LEN];
    int found = 0;
    read_line("Name contains: ", q, NAME_LEN);
    for (DNode *n = r->list.head; n; n = n->next)
        if (contains_ignore_case(n->data->name, q)) {
            if (!found++) student_print_header();
            student_print(n->data);
        }
    printf("%d match(es)\n", found);
}

static void update_student(Records *r)
{
    char roll[ROLL_LEN], buf[NAME_LEN];
    read_line("Roll number to update: ", roll, ROLL_LEN);
    Student *cur = records_find(r, roll);
    if (!cur) { printf("Not found.\n"); return; }

    Student s = *cur;
    printf("Press Enter to keep the current value.\n");
    printf("Name [%s]: ", s.name);             read_line("", buf, NAME_LEN);  if (*buf) copy_str(s.name, buf, NAME_LEN);
    printf("Department [%s]: ", s.dept);       read_line("", buf, DEPT_LEN);  if (*buf) copy_str(s.dept, buf, DEPT_LEN);
    printf("Year [%d]: ", s.year);             s.year = read_int("", s.year);
    printf("CGPA [%.2f]: ", s.cgpa);           s.cgpa = read_float("", s.cgpa);
    printf("Phone [%s]: ", s.phone);           read_line("", buf, PHONE_LEN); if (*buf) copy_str(s.phone, buf, PHONE_LEN);

    RStatus st = records_update(r, roll, &s);
    const char *err = student_validate(&s);
    printf(st == R_OK ? "Updated.\n" : "X %s\n", err ? err : rstatus_text(st));
}

static void delete_student(Records *r)
{
    char roll[ROLL_LEN], yes[4];
    read_line("Roll number to delete: ", roll, ROLL_LEN);
    Student *s = records_find(r, roll);
    if (!s) { printf("Not found.\n"); return; }
    printf("Delete %s (%s)? (y/n): ", s->name, s->roll);
    read_line("", yes, sizeof yes);
    if (yes[0] == 'y' || yes[0] == 'Y') {
        records_delete(r, roll);
        printf("Deleted. (You can undo this.)\n");
    }
}

static void rank_list(const Records *r)
{
    int rank = 0;
    printf("\nRank list (AVL tree in-order traversal)\n     ");
    student_print_header();
    avl_inorder(r->by_cgpa, print_visit, &rank);
}

static void count_visit(Student *s, void *ctx) { (void)s; (*(int *)ctx)++; }

static void cgpa_range_menu(const Records *r)
{
    float lo = read_float("Minimum CGPA: ", 0), hi = read_float("Maximum CGPA: ", 10);
    int count = 0;
    student_print_header();
    avl_range(r->by_cgpa, lo, hi, print_visit, NULL);
    avl_range(r->by_cgpa, lo, hi, count_visit, &count);
    printf("%d student(s) between %.2f and %.2f\n", count, lo, hi);
}

static void top_k(const Records *r)
{
    int n, k = read_int("How many toppers? ", 5);
    Student **arr = records_to_array(r, &n);
    if (!arr || n == 0 || k <= 0) { free(arr); printf("Nothing to show.\n"); return; }
    Student **out = malloc(sizeof(Student *) * (size_t)k);
    int got = top_k_by_cgpa(arr, n, k, out);
    printf("\nTop %d using a max-heap\n     ", got);
    student_print_header();
    for (int i = 0; i < got; i++) { printf("%3d. ", i + 1); student_print(out[i]); }
    free(out);
    free(arr);
}

static void sort_compare(const Records *r)
{
    printf("Sort by: 1) Roll  2) Name  3) CGPA (high first)\n");
    int key = read_int("Choice: ", 1);
    CmpFn cmp = key == 2 ? cmp_by_name : key == 3 ? cmp_by_cgpa_desc : cmp_by_roll;

    void (*sorts[])(Student **, int, CmpFn, SortStats *) =
        { bubble_sort, insertion_sort, merge_sort, quick_sort, heap_sort };
    int n;
    Student **base = records_to_array(r, &n);
    if (!base) return;

    printf("\n%-16s %12s %10s   (n = %d)\n", "Algorithm", "Comparisons", "Time(ms)", n);
    printf("---------------------------------------------\n");
    Student **work = malloc(sizeof(Student *) * (size_t)(n > 0 ? n : 1));
    for (int i = 0; i < 5; i++) {
        memcpy(work, base, sizeof(Student *) * (size_t)n);   /* every algorithm gets the same input */
        SortStats st;
        sorts[i](work, n, cmp, &st);
        printf("%-16s %12ld %10.3f\n", st.name, st.comparisons, st.millis);
    }
    printf("\nSorted result:\n");
    student_print_header();
    for (int i = 0; i < n; i++) student_print(work[i]);
    free(work);
    free(base);
}

static void binary_search_demo(const Records *r)
{
    char roll[ROLL_LEN];
    int n, steps;
    read_line("Roll number: ", roll, ROLL_LEN);
    Student **arr = records_to_array(r, &n);
    if (!arr) return;
    merge_sort(arr, n, cmp_by_roll, NULL);
    int idx = binary_search_roll(arr, n, roll, &steps);
    if (idx >= 0) { student_print_header(); student_print(arr[idx]); }
    else printf("Not found.\n");
    int linear = 0;
    for (int i = 0; i < n; i++) { linear++; if (strcmp(arr[i]->roll, roll) == 0) break; }
    printf("Binary search: %d steps   |   Linear search: %d steps\n", steps, linear);
    free(arr);
}

static void queue_menu(const Records *r, RollQueue *q)
{
    printf("Document verification queue (%d waiting)\n", queue_size(q));
    for (int i = 0; i < queue_size(q); i++) {
        const Student *s = records_find(r, queue_peek_at(q, i));
        printf("  %2d. %s %s\n", i + 1, queue_peek_at(q, i), s ? s->name : "");
    }
    printf("1) Join queue  2) Serve next  0) Back\n");
    int c = read_int("Choice: ", 0);
    if (c == 1) {
        char roll[ROLL_LEN];
        read_line("Roll number: ", roll, ROLL_LEN);
        if (!records_find(r, roll)) printf("No such student.\n");
        else printf(queue_enqueue(q, roll) ? "Added to queue.\n" : "Queue is full.\n");
    } else if (c == 2) {
        char roll[ROLL_LEN];
        if (queue_dequeue(q, roll)) printf("Now serving: %s\n", roll);
        else printf("Queue is empty.\n");
    }
}

static void course_planner(void)
{
    CourseGraph g;
    graph_init(&g);
    if (!graph_load(&g, COURSES_FILE)) { printf("Could not open %s\n", COURSES_FILE); return; }

    int order[MAX_COURSES];
    int n = graph_topo_order(&g, order);
    if (n < 0) {
        printf("The curriculum has a cycle - check %s\n", COURSES_FILE);
    } else {
        printf("\nA valid order to take the courses (topological sort):\n");
        for (int i = 0; i < n; i++) printf("  %2d. %-10s %s\n", i + 1, g.code[order[i]], g.title[order[i]]);
    }
    char code[CODE_LEN];
    read_line("\nCourse code to see all its prerequisites (Enter to skip): ", code, CODE_LEN);
    if (*code) {
        int c = graph_find(&g, code);
        if (c < 0) printf("Unknown course.\n");
        else {
            int pre[MAX_COURSES];
            int k = graph_all_prereqs(&g, c, pre);
            printf("Before %s you need %d course(s):\n", g.code[c], k);
            for (int i = 0; i < k; i++) printf("  - %-10s %s\n", g.code[pre[i]], g.title[pre[i]]);
        }
    }
    graph_free(&g);
}

static void statistics(const Records *r)
{
    int n = records_count(r);
    if (n == 0) { printf("No data.\n"); return; }
    double sum = 0;
    int per_year[5] = {0};
    char depts[16][DEPT_LEN];
    int dept_count[16] = {0}, nd = 0;
    for (DNode *node = r->list.head; node; node = node->next) {
        const Student *s = node->data;
        sum += s->cgpa;
        per_year[s->year]++;
        int j;
        for (j = 0; j < nd && strcmp(depts[j], s->dept) != 0; j++) ;
        if (j == nd && nd < 16) copy_str(depts[nd++], s->dept, DEPT_LEN);
        if (j < 16) dept_count[j]++;
    }
    printf("\nStudents       : %d\n", n);
    printf("Average CGPA   : %.2f\n", sum / n);
    printf("Per year       : 1st=%d  2nd=%d  3rd=%d  4th=%d\n", per_year[1], per_year[2], per_year[3], per_year[4]);
    printf("Per department :");
    for (int j = 0; j < nd; j++) printf("  %s=%d", depts[j], dept_count[j]);
    printf("\n\nData structure report\n");
    printf("Hash table     : %d buckets, load factor %.2f, longest chain %d, collisions %ld\n",
           r->index.capacity, ht_load_factor(&r->index), ht_longest_chain(&r->index), r->index.collisions);
    printf("AVL tree       : %d nodes, height %d (a plain BST could be as tall as %d)\n",
           avl_count(r->by_cgpa), avl_height(r->by_cgpa), n);
    printf("Undo stack     : %d change(s) can be undone\n", r->undo.top);
}

/* ---------------------------------------------------------------- main */
int main(void)
{
    Records r;
    RollQueue q;
    if (!records_init(&r)) { fprintf(stderr, "Out of memory\n"); return 1; }
    queue_init(&q);

    if (records_load(&r, DATA_FILE) == R_OK)
        printf("Loaded %d students from %s\n", records_count(&r), DATA_FILE);
    else {
        int n = records_import_csv(&r, SEED_CSV);
        if (n > 0) printf("First run: imported %d students from %s\n", n, SEED_CSV);
    }

    for (;;) {
        printf("\n========== CampusRecords ==========\n");
        printf(" 1. Add student            9. Students in CGPA range\n");
        printf(" 2. List all               10. Top K toppers (heap)\n");
        printf(" 3. Search by roll (hash)  11. Sort + compare algorithms\n");
        printf(" 4. Search by name         12. Binary vs linear search\n");
        printf(" 5. Update student         13. Verification queue\n");
        printf(" 6. Delete student         14. Course planner (graph)\n");
        printf(" 7. Undo last change       15. Statistics\n");
        printf(" 8. Rank list (AVL)        16. Export CSV\n");
        printf(" 0. Save and exit\n");
        int choice = read_int("Choice: ", -1);
        char msg[80];

        switch (choice) {
        case 1:  add_student(&r); break;
        case 2:  list_all(&r); break;
        case 3:  search_roll(&r); break;
        case 4:  search_name(&r); break;
        case 5:  update_student(&r); break;
        case 6:  delete_student(&r); break;
        case 7:  records_undo(&r, msg, sizeof msg); printf("%s\n", msg); break;
        case 8:  rank_list(&r); break;
        case 9:  cgpa_range_menu(&r); break;
        case 10: top_k(&r); break;
        case 11: sort_compare(&r); break;
        case 12: binary_search_demo(&r); break;
        case 13: queue_menu(&r, &q); break;
        case 14: course_planner(); break;
        case 15: statistics(&r); break;
        case 16:
            printf(records_export_csv(&r, EXPORT_CSV) == R_OK ? "Exported to %s\n" : "Could not write %s\n", EXPORT_CSV);
            break;
        case 0:
            printf(records_save(&r, DATA_FILE) == R_OK ? "Saved to %s. Bye!\n" : "Could not save %s\n", DATA_FILE);
            records_free(&r);
            return 0;
        default:
            printf("Invalid choice.\n");
            continue;
        }
        if (choice != 0) pause_screen();
    }
}
