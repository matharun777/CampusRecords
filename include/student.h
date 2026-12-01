#ifndef STUDENT_H
#define STUDENT_H

#define ROLL_LEN  20
#define NAME_LEN  48
#define DEPT_LEN  8
#define PHONE_LEN 12

typedef struct {
    char  roll[ROLL_LEN];     /* eg. CB.EN.U4CSE24001 - unique key */
    char  name[NAME_LEN];
    char  dept[DEPT_LEN];
    int   year;               /* 1 to 4 */
    float cgpa;               /* 0.00 to 10.00 */
    char  phone[PHONE_LEN];
} Student;

/* returns NULL if valid, otherwise a message describing the problem */
const char *student_validate(const Student *s);

void student_print_header(void);
void student_print(const Student *s);

/* comparators used by sorting / trees (qsort style: <0, 0, >0) */
int cmp_by_roll(const Student *a, const Student *b);
int cmp_by_name(const Student *a, const Student *b);
int cmp_by_cgpa_desc(const Student *a, const Student *b);   /* higher CGPA first, then roll */

/* safe string copy that always terminates */
void copy_str(char *dst, const char *src, int size);

/* case-insensitive "does haystack contain needle" */
int contains_ignore_case(const char *haystack, const char *needle);

#endif
