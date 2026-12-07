#include "defines.h"
#include "kozos.h"
#include "intr.h"
#include "interrupt.h"
#include "syscall.h"
#include "memory.h"
#include "lib.h"

#define THREAD_NUM 6
#define PRIORITY_NUM 16
#define THREAD_NAME_SIZE 15

/* Thread context */
typedef struct _kz_context {
  uint32 sp; /* Stack pointer (the other registers are on the stack) */
} kz_context;

/* Task control block (TCB) */
typedef struct _kz_thread {
  struct _kz_thread *next;
  char name[THREAD_NAME_SIZE + 1]; /* Thread name */
  int priority; /* Priority */
  char *stack; /* Stack */
  uint32 flags; /* Flags */
#define KZ_THREAD_FLAG_READY (1 << 0)

  struct { /* Parameters for the thread start-up (thread_init()) */
    kz_func_t func; /* Thread main function */
    int argc;       /* argc for the main function */
    char **argv;    /* argv for the main function */
  } init;

  struct { /* System call buffer */
    kz_syscall_type_t type;
    kz_syscall_param_t *param;
  } syscall;

  kz_context context; /* Context */
} kz_thread;

/* Ready queue */
static struct {
  kz_thread *head;
  kz_thread *tail;
} readyque[PRIORITY_NUM];

static kz_thread *current; /* Current thread */
static kz_thread threads[THREAD_NUM]; /* Task control blocks */
static kz_handler_t handlers[SOFTVEC_TYPE_NUM]; /* Interrupt handlers */

void dispatch(kz_context *context); /* In startup.s */

/* Remove the current thread from the ready queue */
static int getcurrent(void)
{
  if (current == NULL) {
    return -1;
  }
  if (!(current->flags & KZ_THREAD_FLAG_READY)) {
    /* Already removed: ignore */
    return 1;
  }

  /* The current thread is always at the head */
  readyque[current->priority].head = current->next;
  if (readyque[current->priority].head == NULL) {
    readyque[current->priority].tail = NULL;
  }
  current->flags &= ~KZ_THREAD_FLAG_READY;
  current->next = NULL;

  return 0;
}

/* Add the current thread to the tail of the ready queue */
static int putcurrent(void)
{
  if (current == NULL) {
    return -1;
  }
  if (current->flags & KZ_THREAD_FLAG_READY) {
    /* Already in the queue: ignore */
    return 1;
  }

  /* Add to the tail of the ready queue */
  if (readyque[current->priority].tail) {
    readyque[current->priority].tail->next = current;
  } else {
    readyque[current->priority].head = current;
  }
  readyque[current->priority].tail = current;
  current->flags |= KZ_THREAD_FLAG_READY;

  return 0;
}

static void thread_end(void)
{
  kz_exit();
}

/* Thread start-up */
static void thread_init(kz_thread *thp)
{
  /* Call the thread's main function */
  thp->init.func(thp->init.argc, thp->init.argv);
  thread_end();
}

/* System call: kz_run() (start a thread) */
static kz_thread_id_t thread_run(kz_func_t func, char *name, int priority,
				 int stacksize, int argc, char *argv[])
{
  int i;
  kz_thread *thp;
  uint32 *sp;
  extern char userstack; /* Defined in ld.scr */
  static char *thread_stack = &userstack;

  /* Find a free TCB */
  for (i = 0; i < THREAD_NUM; i++) {
    thp = &threads[i];
    if (!thp->init.func) /* Found */
      break;
  }
  if (i == THREAD_NUM) /* Not found */
    return -1;

  memset(thp, 0, sizeof(*thp));

  /* Set up the TCB */
  strcpy(thp->name, name);
  thp->next = NULL;
  thp->priority = priority;
  thp->flags = 0;

  thp->init.func = func;
  thp->init.argc = argc;
  thp->init.argv = argv;

  /* Allocate the stack */
  memset(thread_stack, 0, stacksize);
  thread_stack += stacksize;

  thp->stack = thread_stack; /* Top of the stack */

  /*
   * Build the same frame an interrupt leaves on the stack,
   * so that dispatch() can start the thread.
   */
  sp = (uint32 *)thp->stack;

  /* Frame pushed by the CPU on exception entry */
  *(--sp) = 0x01000000;                    /* xPSR: Thumb bit */
  *(--sp) = (uint32)thread_init & ~1UL;    /* PC: the thread starts here */
  *(--sp) = (uint32)thread_end;            /* LR */
  *(--sp) = 0; /* R12 */
  *(--sp) = 0; /* R3 */
  *(--sp) = 0; /* R2 */
  *(--sp) = 0; /* R1 */
  *(--sp) = (uint32)thp; /* R0: argument of thread_init() */

  /* Frame pushed by intr.S */
  *(--sp) = 0xfffffff9; /* LR: EXC_RETURN (thread mode, main stack) */
  for (i = 12; i >= 4; i--)
    *(--sp) = 0; /* R12-R4 */

  /* Save the context */
  thp->context.sp = (uint32)sp;

  /* Put the thread that issued the system call back to the ready queue */
  putcurrent();

  /* Add the new thread to the ready queue */
  current = thp;
  putcurrent();

  return (kz_thread_id_t)current;
}

/* System call: kz_exit() (end the thread) */
static int thread_exit(void)
{
  /*
   * The stack should be freed for reuse, but this is omitted.
   * Threads cannot be created and deleted repeatedly.
   */
  puts(current->name);
  puts(" EXIT.\n");
  memset(current, 0, sizeof(*current));
  return 0;
}

/* System call: kz_wait() (give up the CPU) */
static int thread_wait(void)
{
  putcurrent();
  return 0;
}

/* System call: kz_sleep() (sleep the thread) */
static int thread_sleep(void)
{
  return 0;
}

/* System call: kz_wakeup() (wake up a thread) */
static int thread_wakeup(kz_thread_id_t id)
{
  /* Put the calling thread back to the ready queue */
  putcurrent();

  /* Put the given thread to the ready queue (wake it up) */
  current = (kz_thread *)id;
  putcurrent();

  return 0;
}

/* System call: kz_getid() (get the thread ID) */
static kz_thread_id_t thread_getid(void)
{
  putcurrent();
  return (kz_thread_id_t)current;
}

/* System call: kz_chpri() (change the priority) */
static int thread_chpri(int priority)
{
  int old = current->priority;
  if (priority >= 0)
    current->priority = priority; /* Change the priority */
  putcurrent(); /* Put it in the queue of the new priority */
  return old;
}

/* System call: kz_kmalloc() (allocate dynamic memory) */
static void *thread_kmalloc(int size)
{
  putcurrent();
  return kzmem_alloc(size);
}

/* System call: kz_kmfree() (free dynamic memory) */
static int thread_kmfree(char *p)
{
  kzmem_free(p);
  putcurrent();
  return 0;
}

static void thread_intr(softvec_type_t type, unsigned long sp);

/* Register an interrupt handler */
static int setintr(softvec_type_t type, kz_handler_t handler)
{
  /* The OS entry point thread_intr() goes into the software interrupt vector */
  softvec_setintr(type, thread_intr);

  handlers[type] = handler; /* Handler called by the OS */

  return 0;
}

/* Call the function for each system call */
static void call_functions(kz_syscall_type_t type, kz_syscall_param_t *p)
{
  /* Note: current changes during a system call */
  switch (type) {
  case KZ_SYSCALL_TYPE_RUN: /* kz_run() */
    p->un.run.ret = thread_run(p->un.run.func, p->un.run.name,
			       p->un.run.priority, p->un.run.stacksize,
			       p->un.run.argc, p->un.run.argv);
    break;
  case KZ_SYSCALL_TYPE_EXIT: /* kz_exit() */
    /* The TCB is cleared, so do not write a return value */
    thread_exit();
    break;
  case KZ_SYSCALL_TYPE_WAIT: /* kz_wait() */
    p->un.wait.ret = thread_wait();
    break;
  case KZ_SYSCALL_TYPE_SLEEP: /* kz_sleep() */
    p->un.sleep.ret = thread_sleep();
    break;
  case KZ_SYSCALL_TYPE_WAKEUP: /* kz_wakeup() */
    p->un.wakeup.ret = thread_wakeup(p->un.wakeup.id);
    break;
  case KZ_SYSCALL_TYPE_GETID: /* kz_getid() */
    p->un.getid.ret = thread_getid();
    break;
  case KZ_SYSCALL_TYPE_CHPRI: /* kz_chpri() */
    p->un.chpri.ret = thread_chpri(p->un.chpri.priority);
    break;
  case KZ_SYSCALL_TYPE_KMALLOC: /* kz_kmalloc() */
    p->un.kmalloc.ret = thread_kmalloc(p->un.kmalloc.size);
    break;
  case KZ_SYSCALL_TYPE_KMFREE: /* kz_kmfree() */
    p->un.kmfree.ret = thread_kmfree(p->un.kmfree.p);
    break;
  default:
    break;
  }
}

/* System call processing */
static void syscall_proc(kz_syscall_type_t type, kz_syscall_param_t *p)
{
  /*
   * The calling thread is removed from the ready queue before the
   * function is called. To keep it running, the function must call
   * putcurrent().
   */
  getcurrent();
  call_functions(type, p);
}

/* Thread scheduling */
static void schedule(void)
{
  int i;

  /*
   * Search the ready queues from the highest priority
   * (smallest value) for a thread that can run.
   */
  for (i = 0; i < PRIORITY_NUM; i++) {
    if (readyque[i].head) /* Found */
      break;
  }
  if (i == PRIORITY_NUM) /* Not found */
    kz_sysdown();

  current = readyque[i].head; /* Becomes the current thread */
}

static void syscall_intr(void)
{
  syscall_proc(current->syscall.type, current->syscall.param);
}

static void softerr_intr(void)
{
  puts(current->name);
  puts(" DOWN.\n");
  getcurrent(); /* Remove from the ready queue */
  thread_exit(); /* End the thread */
}

/* Interrupt entry point of the OS */
static void thread_intr(softvec_type_t type, unsigned long sp)
{
  /* Save the current thread's context */
  current->context.sp = sp;

  /*
   * Handle the interrupt. For SOFTVEC_TYPE_SYSCALL and
   * SOFTVEC_TYPE_SOFTERR, syscall_intr() and softerr_intr()
   * are registered as handlers.
   */
  if (handlers[type])
    handlers[type]();

  schedule(); /* Choose the next thread */

  /*
   * Dispatch the thread
   * (dispatch() is written in assembler in startup.s)
   */
  dispatch(&current->context);
  /* Never returns here */
}

void kz_start(kz_func_t func, char *name, int priority, int stacksize,
	      int argc, char *argv[])
{
  kzmem_init(); /* Initialize the dynamic memory */

  /*
   * The library functions called below may look at current,
   * so set it to NULL first.
   */
  current = NULL;

  memset(readyque, 0, sizeof(readyque));
  memset(threads, 0, sizeof(threads));
  memset(handlers, 0, sizeof(handlers));

  /* Register the interrupt handlers */
  setintr(SOFTVEC_TYPE_SYSCALL, syscall_intr); /* System call */
  setintr(SOFTVEC_TYPE_SOFTERR, softerr_intr); /* Fault */

  /* System calls cannot be used yet, so call the function directly */
  current = (kz_thread *)thread_run(func, name, priority, stacksize,
				       argc, argv);

  /* Start the first thread */
  dispatch(&current->context);

  /* Never returns here */
}

void kz_sysdown(void)
{
  puts("system error!\n");
  while (1)
    ;
}

/* Library function for system calls */
void kz_syscall(kz_syscall_type_t type, kz_syscall_param_t *param)
{
  current->syscall.type = type;
  current->syscall.param = param;
  __asm__ volatile ("svc #0" ::: "memory"); /* Raise the SVCall exception */
}
