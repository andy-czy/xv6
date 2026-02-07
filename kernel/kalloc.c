// Physical memory allocator, for user processes,
// kernel stacks, page-table pages,
// and pipe buffers. Allocates whole 4096-byte pages.

#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "riscv.h"
#include "defs.h"

void freerange(void *pa_start, void *pa_end);

extern char end[]; // first address after kernel.
                   // defined by kernel.ld.

struct run {
  struct run *next;
};

struct {
  struct spinlock lock;
  struct run *freelist;
} kmem;

int cow_count[COW_COUNT_SIZE];

void
kup(uint64 pa)
{
  if (PAGETOIDX(pa) >= COW_COUNT_SIZE) {
    printf("kup pa: %p\n", pa);
    panic("pa too large\n");
  }
  acquire(&kmem.lock);
  cow_count[PAGETOIDX(pa)]++;
  release(&kmem.lock);
}

int
kdown(uint64 pa)
{
  int count;
  if (PAGETOIDX(pa) >= COW_COUNT_SIZE) {
    printf("kdown pa: %p\n", pa);
    panic("pa too large\n");
  }
  acquire(&kmem.lock);
  cow_count[PAGETOIDX(pa)]--;
  count = cow_count[PAGETOIDX(pa)];
  release(&kmem.lock);
  return count;
}

int
kget(uint64 pa)
{
  int count;
  if (PAGETOIDX(pa) >= COW_COUNT_SIZE) {
    printf("kget pa: %p\n", pa);
    panic("pa too large\n");
  }
  acquire(&kmem.lock);
  count = cow_count[PAGETOIDX(pa)];
  release(&kmem.lock);
  return count;
}

void
kinit()
{
  initlock(&kmem.lock, "kmem");
  for (int i = 0; i < COW_COUNT_SIZE; i++) {
    cow_count[i] = 1;
  }
  freerange(end, (void*)PHYSTOP);
}

void
freerange(void *pa_start, void *pa_end)
{
  char *p;
  p = (char*)PGROUNDUP((uint64)pa_start);
  for(; p + PGSIZE <= (char*)pa_end; p += PGSIZE)
    kfree(p);
}

// Free the page of physical memory pointed at by v,
// which normally should have been returned by a
// call to kalloc().  (The exception is when
// initializing the allocator; see kinit above.)
void
kfree(void *pa)
{
  struct run *r;

  if(((uint64)pa % PGSIZE) != 0 || (char*)pa < end || (uint64)pa >= PHYSTOP)
    panic("kfree");

  // acquire(&kmem.lock);
  // if (cow_count[PAGETOIDX(pa)] > 1) {
  //   cow_count[PAGETOIDX(pa)]--;
  //   release(&kmem.lock);
  //   return;
  // }
  // cow_count[PAGETOIDX(pa)] = 0;
  // release(&kmem.lock);
  if (kdown((uint64)pa) > 0) {
    return;
  }
  // Fill with junk to catch dangling refs.
  memset(pa, 1, PGSIZE);

  r = (struct run*)pa;

  acquire(&kmem.lock);
  r->next = kmem.freelist;
  kmem.freelist = r;
  release(&kmem.lock);
}

// Allocate one 4096-byte page of physical memory.
// Returns a pointer that the kernel can use.
// Returns 0 if the memory cannot be allocated.
void *
kalloc(void)
{
  struct run *r;

  acquire(&kmem.lock);
  r = kmem.freelist;
  if(r)
    kmem.freelist = r->next;
  release(&kmem.lock);

  if(r) {
    memset((char*)r, 5, PGSIZE); // fill with junk
    if ((uint64)r < (uint64)end) {
      printf("r: %p\n", r);
    }
    kup((uint64)r);
  }
  return (void*)r;
}
