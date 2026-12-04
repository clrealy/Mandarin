// SPDX-License-Identifier: GPL-2.0-or-later
/* Canonical native allocation lookup and actual RCU retirement. No Linux
 * allocator-private slab/page/vmalloc layout is assigned to native storage. */
#include <linux/mm.h>
#include <linux/rcupdate.h>
#include <linux/slab.h>
#include <linux/vmalloc.h>
#include <mandarin/allocation.h>
#include <mandarin/linux.h>

void mandarin_original_kvfree_call_rcu(struct rcu_head *, void *);
void kvfree_rcu_cb(struct rcu_head *);

bool mandarin_linux_allocation_range(const void *pointer, size_t bytes,
                                 struct mandarin_linux_allocation *out)
{
 return mandarin_linux_kmalloc_range(pointer, bytes, out) ||
        mandarin_linux_cache_range(pointer, bytes, out);
}

#ifdef CONFIG_PRINTK
void mem_dump_obj(void *object)
{
 if (kmem_dump_obj(object))
  return;

 const char *type = "untracked pointer";
 if (is_vmalloc_addr(object))
  type = "vmalloc memory";
 else if (!object)
  type = "NULL pointer";
 else if (object == ZERO_SIZE_PTR)
  type = "zero-size pointer";
 pr_cont(" %s\n", type);
}
#endif

void kvfree(const void *pointer)
{
 /* kfree resolves actual canonical raw-heap and opaque-cache allocations. */
 if (is_vmalloc_addr(pointer))
  vfree(pointer);
 else
  kfree(pointer);
}

void kvfree_atomic(const void *pointer)
{
 if (is_vmalloc_addr(pointer))
  vfree_atomic(pointer);
 else
  kfree(pointer);
}

void kvfree_rcu_cb(struct rcu_head *head)
{
 struct mandarin_linux_allocation allocation;
 if (!mandarin_linux_rcu_callback_current(head) ||
     !mandarin_linux_allocation_range(head, sizeof(*head), &allocation) ||
     (unsigned long)head - (unsigned long)allocation.object >= 4096)
  __builtin_trap();
 kvfree(allocation.object);
}

void kvfree_call_rcu(struct rcu_head *head, void *pointer)
{
 (void)mandarin_linux_owner();
 if (head) {
  struct mandarin_linux_allocation allocation;
  if (!mandarin_linux_allocation_range(head, sizeof(*head), &allocation) ||
      allocation.object != pointer ||
      (unsigned long)head - (unsigned long)pointer >= 4096)
   __builtin_trap();
 } else {
  /* might_sleep is diagnostic in a non-debug Linux image; the native boundary
   * must reject an actual reader/atomic callback before grace/free effects. */
  if (!mandarin_linux_quiescent()) __builtin_trap();
  if (!ZERO_OR_NULL_PTR(pointer)) {
   struct mandarin_linux_allocation allocation;
   if (!mandarin_linux_allocation_range(pointer, 1, &allocation) ||
       allocation.object != pointer) __builtin_trap();
  }
 }
 mandarin_original_kvfree_call_rcu(head, pointer);
}
