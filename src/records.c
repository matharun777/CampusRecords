#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "records.h"

#define FILE_MAGIC   "CREC"
#define FILE_VERSION 1

const char *rstatus_text(RStatus s)
{
    switch (s) {
    case R_OK:        return "OK";
    case R_INVALID:   return "Invalid data";
    case R_DUPLICATE: return "Roll number already exists";
    case R_NOT_FOUND: return "Student not found";
    case R_NO_MEMORY: return "Out of memory";
    case R_IO_ERROR:  return "File error";
    }
    return "Unknown";
}

int records_init(Records *r)
{
    dlist_init(&r->list);
    r->by_cgpa = NULL;
    stack_init(&r->undo);
    return ht_init(&r->index, 16);
}

void records_free(Records *r)
{
    avl_free(r->by_cgpa);
    r->by_cgpa = NULL;
    ht_free(&r->index);
    dlist_free(&r->list);          /* frees the students too */
}

int records_count(const Records *r) { return r->list.size; }

Student *records_find(const Records *r, const char *roll)
{
    DNode *n = ht_get(&r->index, roll);
    return n ? n->data : NULL;
}

/* the raw operations (no undo) - used by add/delete/update AND by undo itself */
static RStatus raw_add(Records *r, const Student *s)
{
    if (student_validate(s)) return R_INVALID;
    if (ht_get(&r->index, s->roll)) return R_DUPLICATE;

    Student *copy = malloc(sizeof *copy);
    if (!copy) return R_NO_MEMORY;
    *copy = *s;
    DNode *node = dlist_push_back(&r->list, copy);
    if (!node) { free(copy); return R_NO_MEMORY; }
    if (ht_put(&r->index, copy->roll, node) != 1) {
        dlist_unlink(&r->list, node);
        free(copy);
        return R_NO_MEMORY;
    }
    r->by_cgpa = avl_insert(r->by_cgpa, copy);
    return R_OK;
}

static RStatus raw_delete(Records *r, const char *roll, Student *removed)
{
    DNode *node = ht_get(&r->index, roll);
    if (!node) return R_NOT_FOUND;
    r->by_cgpa = avl_delete(r->by_cgpa, node->data);   /* must happen before freeing */
    ht_remove(&r->index, roll);
    Student *s = dlist_unlink(&r->list, node);
    if (removed) *removed = *s;
    free(s);
    return R_OK;
}

static RStatus raw_update(Records *r, const char *roll, const Student *changed, Student *old)
{
    DNode *node = ht_get(&r->index, roll);
    if (!node) return R_NOT_FOUND;
    if (student_validate(changed)) return R_INVALID;
    if (strcmp(roll, changed->roll) != 0 && ht_get(&r->index, changed->roll)) return R_DUPLICATE;

    if (old) *old = *node->data;
    r->by_cgpa = avl_delete(r->by_cgpa, node->data);   /* CGPA is the tree key -> remove first */
    if (strcmp(roll, changed->roll) != 0) {
        ht_remove(&r->index, roll);
        ht_put(&r->index, changed->roll, node);
    }
    *node->data = *changed;
    r->by_cgpa = avl_insert(r->by_cgpa, node->data);
    return R_OK;
}

RStatus records_add(Records *r, const Student *s)
{
    RStatus st = raw_add(r, s);
    if (st == R_OK) {
        UndoItem u = { .op = OP_ADD, .after = *s };
        stack_push(&r->undo, u);
    }
    return st;
}

RStatus records_delete(Records *r, const char *roll)
{
    UndoItem u = { .op = OP_DELETE };
    RStatus st = raw_delete(r, roll, &u.before);
    if (st == R_OK) stack_push(&r->undo, u);
    return st;
}

RStatus records_update(Records *r, const char *roll, const Student *changed)
{
    UndoItem u = { .op = OP_UPDATE, .after = *changed };
    RStatus st = raw_update(r, roll, changed, &u.before);
    if (st == R_OK) stack_push(&r->undo, u);
    return st;
}

RStatus records_undo(Records *r, char *message, int msg_size)
{
    UndoItem u;
    if (!stack_pop(&r->undo, &u)) {
        snprintf(message, (size_t)msg_size, "Nothing to undo");
        return R_NOT_FOUND;
    }
    RStatus st = R_OK;
    switch (u.op) {
    case OP_ADD:
        st = raw_delete(r, u.after.roll, NULL);
        snprintf(message, (size_t)msg_size, "Undid add of %s", u.after.roll);
        break;
    case OP_DELETE:
        st = raw_add(r, &u.before);
        snprintf(message, (size_t)msg_size, "Restored %s", u.before.roll);
        break;
    case OP_UPDATE:
        st = raw_update(r, u.after.roll, &u.before, NULL);
        snprintf(message, (size_t)msg_size, "Reverted changes to %s", u.before.roll);
        break;
    }
    return st;
}

Student **records_to_array(const Records *r, int *n)
{
    *n = r->list.size;
    Student **arr = malloc(sizeof(Student *) * (size_t)(*n > 0 ? *n : 1));
    if (!arr) { *n = 0; return NULL; }
    int i = 0;
    for (DNode *node = r->list.head; node; node = node->next) arr[i++] = node->data;
    return arr;
}

/* ------------------------------------------------------------ files */
RStatus records_save(const Records *r, const char *path)
{
    FILE *f = fopen(path, "wb");
    if (!f) return R_IO_ERROR;
    int version = FILE_VERSION, count = r->list.size;
    int ok = fwrite(FILE_MAGIC, 1, 4, f) == 4 &&
             fwrite(&version, sizeof version, 1, f) == 1 &&
             fwrite(&count, sizeof count, 1, f) == 1;
    for (DNode *n = r->list.head; ok && n; n = n->next)
        ok = fwrite(n->data, sizeof(Student), 1, f) == 1;
    if (fclose(f) != 0) ok = 0;
    return ok ? R_OK : R_IO_ERROR;
}

RStatus records_load(Records *r, const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) return R_IO_ERROR;
    char magic[4];
    int version = 0, count = 0;
    if (fread(magic, 1, 4, f) != 4 || memcmp(magic, FILE_MAGIC, 4) != 0 ||
        fread(&version, sizeof version, 1, f) != 1 || version != FILE_VERSION ||
        fread(&count, sizeof count, 1, f) != 1 || count < 0) {
        fclose(f);
        return R_IO_ERROR;
    }
    for (int i = 0; i < count; i++) {
        Student s;
        if (fread(&s, sizeof s, 1, f) != 1) { fclose(f); return R_IO_ERROR; }
        s.roll[ROLL_LEN - 1] = s.name[NAME_LEN - 1] = s.dept[DEPT_LEN - 1] = s.phone[PHONE_LEN - 1] = '\0';
        raw_add(r, &s);                    /* loading is not an undoable action */
    }
    fclose(f);
    return R_OK;
}

RStatus records_export_csv(const Records *r, const char *path)
{
    FILE *f = fopen(path, "w");
    if (!f) return R_IO_ERROR;
    fprintf(f, "roll,name,dept,year,cgpa,phone\n");
    for (DNode *n = r->list.head; n; n = n->next) {
        const Student *s = n->data;
        fprintf(f, "%s,\"%s\",%s,%d,%.2f,%s\n", s->roll, s->name, s->dept, s->year, s->cgpa, s->phone);
    }
    return fclose(f) == 0 ? R_OK : R_IO_ERROR;
}

/* very small CSV reader: supports "quoted names, with commas" */
static int next_field(char **p, char *out, int size)
{
    int i = 0;
    if (**p == '"') {
        (*p)++;
        while (**p && **p != '"') { if (i < size - 1) out[i++] = **p; (*p)++; }
        if (**p == '"') (*p)++;
    } else {
        while (**p && **p != ',' && **p != '\n' && **p != '\r') { if (i < size - 1) out[i++] = **p; (*p)++; }
    }
    out[i] = '\0';
    if (**p == ',') { (*p)++; return 1; }
    return 0;
}

int records_import_csv(Records *r, const char *path)
{
    FILE *f = fopen(path, "r");
    if (!f) return -1;
    char line[256], year[8], cgpa[16];
    int imported = 0, first = 1;
    while (fgets(line, sizeof line, f)) {
        if (first) { first = 0; if (strncmp(line, "roll", 4) == 0) continue; }
        Student s;
        memset(&s, 0, sizeof s);
        char *p = line;
        next_field(&p, s.roll, ROLL_LEN);
        next_field(&p, s.name, NAME_LEN);
        next_field(&p, s.dept, DEPT_LEN);
        next_field(&p, year, sizeof year);
        next_field(&p, cgpa, sizeof cgpa);
        next_field(&p, s.phone, PHONE_LEN);
        s.year = atoi(year);
        s.cgpa = (float)atof(cgpa);
        if (raw_add(r, &s) == R_OK) imported++;
    }
    fclose(f);
    return imported;
}
