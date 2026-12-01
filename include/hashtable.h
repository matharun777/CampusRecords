#ifndef HASHTABLE_H
#define HASHTABLE_H

#include "dlist.h"

/*
 * Hash table: roll number -> list node.  Separate chaining.
 * Gives O(1) average search instead of O(n) list scan.
 * Table doubles when load factor goes above 0.75.
 */
typedef struct HEntry {
    char           key[ROLL_LEN];
    DNode         *value;
    struct HEntry *next;
} HEntry;

typedef struct {
    HEntry **buckets;
    int      capacity;
    int      size;
    long     collisions;     /* inserts that landed in a non-empty bucket (for the report) */
} HashTable;

unsigned long hash_djb2(const char *str);

int    ht_init(HashTable *ht, int capacity);
int    ht_put(HashTable *ht, const char *key, DNode *value);  /* 1 = inserted, 0 = key exists, -1 = no memory */
DNode *ht_get(const HashTable *ht, const char *key);
int    ht_remove(HashTable *ht, const char *key);             /* 1 = removed */
double ht_load_factor(const HashTable *ht);
int    ht_longest_chain(const HashTable *ht);
void   ht_free(HashTable *ht);

#endif
