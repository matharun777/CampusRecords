#ifndef RECORDS_H
#define RECORDS_H

#include "algos.h"
#include "avl.h"
#include "dlist.h"
#include "hashtable.h"

/*
 * The "database". One student is stored ONCE (in the linked list) and indexed twice:
 *   - hash table  : roll number  -> O(1) lookup
 *   - AVL tree    : CGPA order   -> rank list, range queries in O(log n + k)
 * Every add / delete / update keeps all three in sync and is pushed on the undo stack.
 */
typedef struct {
    DList     list;
    HashTable index;
    AVLNode  *by_cgpa;
    UndoStack undo;
} Records;

typedef enum { R_OK = 0, R_INVALID, R_DUPLICATE, R_NOT_FOUND, R_NO_MEMORY, R_IO_ERROR } RStatus;

const char *rstatus_text(RStatus s);

int      records_init(Records *r);
void     records_free(Records *r);
int      records_count(const Records *r);

RStatus  records_add(Records *r, const Student *s);
RStatus  records_delete(Records *r, const char *roll);
RStatus  records_update(Records *r, const char *roll, const Student *changed);
Student *records_find(const Records *r, const char *roll);
RStatus  records_undo(Records *r, char *message, int msg_size);

/* copies pointers of all students into a new array (caller frees the array, not the students) */
Student **records_to_array(const Records *r, int *n);

/* binary file: magic "CREC", version, count, then raw Student structs */
RStatus  records_save(const Records *r, const char *path);
RStatus  records_load(Records *r, const char *path);
/* CSV: roll,name,dept,year,cgpa,phone */
RStatus  records_export_csv(const Records *r, const char *path);
int      records_import_csv(Records *r, const char *path);   /* returns rows imported or -1 */

#endif
