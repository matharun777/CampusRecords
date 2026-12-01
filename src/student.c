#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "student.h"

void copy_str(char *dst, const char *src, int size)
{
    strncpy(dst, src, (size_t)size - 1);
    dst[size - 1] = '\0';
}

const char *student_validate(const Student *s)
{
    if (strlen(s->roll) < 3)
        return "Roll number is too short";
    for (const char *p = s->roll; *p; p++)
        if (!isalnum((unsigned char)*p) && *p != '.')
            return "Roll number can only have letters, digits and '.'";
    if (strlen(s->name) == 0)
        return "Name is required";
    if (strlen(s->dept) == 0)
        return "Department is required";
    if (s->year < 1 || s->year > 4)
        return "Year must be between 1 and 4";
    if (s->cgpa < 0.0f || s->cgpa > 10.0f)
        return "CGPA must be between 0 and 10";
    if (s->phone[0] != '\0') {
        if (strlen(s->phone) != 10)
            return "Phone number must have 10 digits";
        for (const char *p = s->phone; *p; p++)
            if (!isdigit((unsigned char)*p))
                return "Phone number must have only digits";
    }
    return NULL;
}

void student_print_header(void)
{
    printf("%-18s %-24s %-5s %-4s %-5s %-10s\n", "Roll No", "Name", "Dept", "Year", "CGPA", "Phone");
    printf("------------------------------------------------------------------------\n");
}

void student_print(const Student *s)
{
    printf("%-18s %-24.24s %-5s %-4d %-5.2f %-10s\n",
           s->roll, s->name, s->dept, s->year, s->cgpa, s->phone[0] ? s->phone : "-");
}

int cmp_by_roll(const Student *a, const Student *b)
{
    return strcmp(a->roll, b->roll);
}

int cmp_by_name(const Student *a, const Student *b)
{
    int c = strcmp(a->name, b->name);
    return c != 0 ? c : strcmp(a->roll, b->roll);
}

int cmp_by_cgpa_desc(const Student *a, const Student *b)
{
    if (a->cgpa > b->cgpa) return -1;
    if (a->cgpa < b->cgpa) return 1;
    return strcmp(a->roll, b->roll);     /* tie breaker keeps keys unique */
}

int contains_ignore_case(const char *haystack, const char *needle)
{
    size_t n = strlen(needle);
    if (n == 0) return 1;
    for (; *haystack; haystack++) {
        size_t i = 0;
        while (i < n && haystack[i] &&
               tolower((unsigned char)haystack[i]) == tolower((unsigned char)needle[i]))
            i++;
        if (i == n) return 1;
    }
    return 0;
}
