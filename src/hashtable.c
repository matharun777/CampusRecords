#include <stdlib.h>
#include <string.h>

#include "hashtable.h"

/* djb2 by Dan Bernstein: hash = hash * 33 + c */
unsigned long hash_djb2(const char *str)
{
    unsigned long hash = 5381;
    int c;
    while ((c = (unsigned char)*str++))
        hash = ((hash << 5) + hash) + (unsigned long)c;
    return hash;
}

int ht_init(HashTable *ht, int capacity)
{
    ht->buckets = calloc((size_t)capacity, sizeof(HEntry *));
    if (!ht->buckets) return 0;
    ht->capacity = capacity;
    ht->size = 0;
    ht->collisions = 0;
    return 1;
}

static int ht_resize(HashTable *ht, int new_capacity)
{
    HEntry **fresh = calloc((size_t)new_capacity, sizeof(HEntry *));
    if (!fresh) return 0;
    for (int i = 0; i < ht->capacity; i++) {
        HEntry *e = ht->buckets[i];
        while (e) {                              /* move each entry, no new malloc */
            HEntry *next = e->next;
            unsigned long idx = hash_djb2(e->key) % (unsigned long)new_capacity;
            e->next = fresh[idx];
            fresh[idx] = e;
            e = next;
        }
    }
    free(ht->buckets);
    ht->buckets = fresh;
    ht->capacity = new_capacity;
    return 1;
}

int ht_put(HashTable *ht, const char *key, DNode *value)
{
    if (ht_get(ht, key)) return 0;
    if ((double)(ht->size + 1) / ht->capacity > 0.75)
        ht_resize(ht, ht->capacity * 2);

    unsigned long idx = hash_djb2(key) % (unsigned long)ht->capacity;
    HEntry *e = malloc(sizeof *e);
    if (!e) return -1;
    copy_str(e->key, key, ROLL_LEN);
    e->value = value;
    if (ht->buckets[idx]) ht->collisions++;
    e->next = ht->buckets[idx];
    ht->buckets[idx] = e;
    ht->size++;
    return 1;
}

DNode *ht_get(const HashTable *ht, const char *key)
{
    unsigned long idx = hash_djb2(key) % (unsigned long)ht->capacity;
    for (HEntry *e = ht->buckets[idx]; e; e = e->next)
        if (strcmp(e->key, key) == 0)
            return e->value;
    return NULL;
}

int ht_remove(HashTable *ht, const char *key)
{
    unsigned long idx = hash_djb2(key) % (unsigned long)ht->capacity;
    HEntry **link = &ht->buckets[idx];          /* pointer-to-pointer: no special case for head */
    while (*link) {
        if (strcmp((*link)->key, key) == 0) {
            HEntry *dead = *link;
            *link = dead->next;
            free(dead);
            ht->size--;
            return 1;
        }
        link = &(*link)->next;
    }
    return 0;
}

double ht_load_factor(const HashTable *ht)
{
    return (double)ht->size / ht->capacity;
}

int ht_longest_chain(const HashTable *ht)
{
    int best = 0;
    for (int i = 0; i < ht->capacity; i++) {
        int len = 0;
        for (HEntry *e = ht->buckets[i]; e; e = e->next) len++;
        if (len > best) best = len;
    }
    return best;
}

void ht_free(HashTable *ht)
{
    for (int i = 0; i < ht->capacity; i++) {
        HEntry *e = ht->buckets[i];
        while (e) {
            HEntry *next = e->next;
            free(e);
            e = next;
        }
    }
    free(ht->buckets);
    ht->buckets = NULL;
    ht->capacity = ht->size = 0;
}
