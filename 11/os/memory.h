#ifndef _KOZOS_MEMORY_H_INCLUDED_
#define _KOZOS_MEMORY_H_INCLUDED_

int kzmem_init(void);           /* Initialize the dynamic memory */
void *kzmem_alloc(int size);    /* Allocate dynamic memory */
void kzmem_free(void *mem);     /* Free dynamic memory */

#endif
