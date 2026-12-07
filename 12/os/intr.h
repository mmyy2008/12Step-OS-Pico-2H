#ifndef _INTR_H_INCLUDED_
#define _INTR_H_INCLUDED_

/* Software interrupt vector types (also used from intr.S) */
#define SOFTVEC_TYPE_NUM     3

#define SOFTVEC_TYPE_SOFTERR 0  /* Software error */
#define SOFTVEC_TYPE_SYSCALL 1  /* System call */
#define SOFTVEC_TYPE_SERINTR 2  /* Serial interrupt */

#endif
