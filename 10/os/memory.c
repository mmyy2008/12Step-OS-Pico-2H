#include "defines.h"
#include "kozos.h"
#include "lib.h"
#include "memory.h"

/*
 * Memory block
 * (each allocated area starts with this structure)
 */
typedef struct _kzmem_block {
  struct _kzmem_block *next;
  int size;
} kzmem_block;

/* Memory pool */
typedef struct _kzmem_pool {
  int size;
  int num;
  kzmem_block *free;
} kzmem_pool;

/* Memory pools (block size and number of blocks) */
static kzmem_pool pool[] = {
  { 16, 8, NULL }, { 32, 8, NULL }, { 64, 4, NULL },
};

#define MEMORY_AREA_NUM (sizeof(pool) / sizeof(*pool))

/* Initialize a memory pool */
static int kzmem_init_pool(kzmem_pool *p)
{
  int i;
  kzmem_block *mp;
  kzmem_block **mpp;
  extern char freearea; /* Free area defined in ld.scr */
  static char *area = &freearea;

  mp = (kzmem_block *)area;

  /* Link all the blocks to the free list */
  mpp = &p->free;
  for (i = 0; i < p->num; i++) {
    *mpp = mp;
    memset(mp, 0, sizeof(*mp));
    mp->size = p->size;
    mpp = &(mp->next);
    mp = (kzmem_block *)((char *)mp + p->size);
    area += p->size;
  }

  return 0;
}

/* Initialize the dynamic memory */
int kzmem_init(void)
{
  int i;
  for (i = 0; i < MEMORY_AREA_NUM; i++) {
    kzmem_init_pool(&pool[i]); /* Initialize each memory pool */
  }
  return 0;
}

/* Allocate dynamic memory */
void *kzmem_alloc(int size)
{
  int i;
  kzmem_block *mp;
  kzmem_pool *p;

  for (i = 0; i < MEMORY_AREA_NUM; i++) {
    p = &pool[i];
    if (size <= p->size - sizeof(kzmem_block)) {
      if (p->free == NULL) { /* No free block (out of memory) */
	kz_sysdown();
	return NULL;
      }
      /* Take a block from the free list */
      mp = p->free;
      p->free = p->free->next;
      mp->next = NULL;

      /*
       * The usable area starts right after the memory block
       * structure, so return that address.
       */
      return mp + 1;
    }
  }

  /* No memory pool can hold the requested size */
  kz_sysdown();
  return NULL;
}

/* Free dynamic memory */
void kzmem_free(void *mem)
{
  int i;
  kzmem_block *mp;
  kzmem_pool *p;

  /* The memory block structure is (should be) right before the area */
  mp = ((kzmem_block *)mem - 1);

  for (i = 0; i < MEMORY_AREA_NUM; i++) {
    p = &pool[i];
    if (mp->size == p->size) {
      /* Put the block back to the free list */
      mp->next = p->free;
      p->free = mp;
      return;
    }
  }

  kz_sysdown();
}
