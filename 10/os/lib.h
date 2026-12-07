#ifndef _LIB_H_INCLUDED_
#define _LIB_H_INCLUDED_

void *memset(void *b, int c, long len);                  /* Fill memory */
void *memcpy(void *dst, const void *src, long len);      /* Copy memory */
int memcmp(const void *b1, const void *b2, long len);    /* Compare memory */
int strlen(const char *s);                               /* String length */
char *strcpy(char *dst, const char *src);                /* Copy string */
int strcmp(const char *s1, const char *s2);              /* Compare strings */
int strncmp(const char *s1, const char *s2, int len);    /* Compare strings (with length) */

int putc(unsigned char c);                       /* Send one character */
unsigned char getc(void);                        /* Receive one character */
int puts(unsigned char *str);                    /* Send a string */
int gets(unsigned char *buf);                    /* Receive one line */
int putxval(unsigned long value, int column);    /* Print a value in hex */

#endif
