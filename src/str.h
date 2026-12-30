#ifndef STR_H
#define STR_H

// Small replacements for the standard string functions, which are not linked

int str_equal(const char *a, const char *b);    // 1 if equal, otherwise 0
unsigned int str_length(const char *s);         // Without the '\0'

#endif
