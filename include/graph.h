#ifndef GRAPH_H
#define GRAPH_H

/*
 * Directed graph of course prerequisites (adjacency list).
 * Edge  A -> B  means "A must be completed before B".
 *  - topological sort (Kahn's algorithm, uses a queue) gives a valid study order
 *  - DFS on the reverse edges lists everything needed before a course
 *  - a cycle means the curriculum file is wrong
 */
#define MAX_COURSES 64
#define CODE_LEN    12
#define TITLE_LEN   48

typedef struct Edge {
    int          to;
    struct Edge *next;
} Edge;

typedef struct {
    int   count;
    char  code[MAX_COURSES][CODE_LEN];
    char  title[MAX_COURSES][TITLE_LEN];
    Edge *out[MAX_COURSES];     /* course -> courses that need it */
    Edge *in[MAX_COURSES];      /* course -> its prerequisites   */
} CourseGraph;

void graph_init(CourseGraph *g);
int  graph_add_course(CourseGraph *g, const char *code, const char *title);  /* returns index */
int  graph_find(const CourseGraph *g, const char *code);
int  graph_add_prereq(CourseGraph *g, const char *before, const char *after);
int  graph_load(CourseGraph *g, const char *path);   /* lines: CODE|Title|PRE1,PRE2 */

/* fills order[] with course indexes, returns count; returns -1 if there is a cycle */
int  graph_topo_order(const CourseGraph *g, int *order);
/* all direct + indirect prerequisites of a course (DFS). returns count */
int  graph_all_prereqs(const CourseGraph *g, int course, int *out);
void graph_free(CourseGraph *g);

#endif
