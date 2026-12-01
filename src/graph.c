#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "graph.h"
#include "student.h"

void graph_init(CourseGraph *g)
{
    memset(g, 0, sizeof *g);
}

int graph_find(const CourseGraph *g, const char *code)
{
    for (int i = 0; i < g->count; i++)
        if (strcmp(g->code[i], code) == 0) return i;
    return -1;
}

int graph_add_course(CourseGraph *g, const char *code, const char *title)
{
    int i = graph_find(g, code);
    if (i >= 0) {
        if (title && *title) copy_str(g->title[i], title, TITLE_LEN);
        return i;
    }
    if (g->count == MAX_COURSES) return -1;
    i = g->count++;
    copy_str(g->code[i], code, CODE_LEN);
    copy_str(g->title[i], title ? title : "", TITLE_LEN);
    return i;
}

static int push_edge(Edge **head, int to)
{
    Edge *e = malloc(sizeof *e);
    if (!e) return 0;
    e->to = to;
    e->next = *head;
    *head = e;
    return 1;
}

int graph_add_prereq(CourseGraph *g, const char *before, const char *after)
{
    int a = graph_add_course(g, before, NULL);
    int b = graph_add_course(g, after, NULL);
    if (a < 0 || b < 0) return 0;
    return push_edge(&g->out[a], b) && push_edge(&g->in[b], a);
}

static void trim(char *s)
{
    char *start = s;
    while (*start == ' ' || *start == '\t') start++;
    memmove(s, start, strlen(start) + 1);
    size_t n = strlen(s);
    while (n && (s[n - 1] == ' ' || s[n - 1] == '\n' || s[n - 1] == '\r' || s[n - 1] == '\t'))
        s[--n] = '\0';
}

int graph_load(CourseGraph *g, const char *path)
{
    FILE *f = fopen(path, "r");
    if (!f) return 0;
    char line[256];
    while (fgets(line, sizeof line, f)) {
        if (line[0] == '#' || line[0] == '\n') continue;
        char *code = strtok(line, "|");
        char *title = strtok(NULL, "|");
        char *pre = strtok(NULL, "|");
        if (!code || !title) continue;
        trim(code);
        trim(title);
        graph_add_course(g, code, title);
        if (pre) {
            /* split "A,B,C" by hand (strtok can't be nested and strtok_r isn't on Windows) */
            char *p = pre;
            while (p && *p) {
                char *comma = strchr(p, ',');
                if (comma) *comma = '\0';
                trim(p);
                if (*p) graph_add_prereq(g, p, code);
                p = comma ? comma + 1 : NULL;
            }
        }
    }
    fclose(f);
    return 1;
}

int graph_topo_order(const CourseGraph *g, int *order)
{
    int indeg[MAX_COURSES] = {0};
    int queue[MAX_COURSES], front = 0, rear = 0, n = 0;

    for (int i = 0; i < g->count; i++)
        for (Edge *e = g->out[i]; e; e = e->next) indeg[e->to]++;
    for (int i = 0; i < g->count; i++)
        if (indeg[i] == 0) queue[rear++] = i;

    while (front < rear) {
        int u = queue[front++];
        order[n++] = u;
        for (Edge *e = g->out[u]; e; e = e->next)
            if (--indeg[e->to] == 0) queue[rear++] = e->to;
    }
    return n == g->count ? n : -1;     /* some course never reached indegree 0 -> cycle */
}

static void dfs_prereq(const CourseGraph *g, int u, int *seen, int *out, int *n)
{
    for (Edge *e = g->in[u]; e; e = e->next) {
        if (seen[e->to]) continue;
        seen[e->to] = 1;
        dfs_prereq(g, e->to, seen, out, n);
        out[(*n)++] = e->to;             /* post-order: deepest prerequisite first */
    }
}

int graph_all_prereqs(const CourseGraph *g, int course, int *out)
{
    int seen[MAX_COURSES] = {0};
    int n = 0;
    seen[course] = 1;
    dfs_prereq(g, course, seen, out, &n);
    return n;
}

static void free_edges(Edge *e)
{
    while (e) {
        Edge *next = e->next;
        free(e);
        e = next;
    }
}

void graph_free(CourseGraph *g)
{
    for (int i = 0; i < g->count; i++) {
        free_edges(g->out[i]);
        free_edges(g->in[i]);
    }
    graph_init(g);
}
