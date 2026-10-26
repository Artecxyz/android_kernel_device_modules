/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _RODIN_TAIL_H
#define _RODIN_TAIL_H

#include <linux/sched/task.h>
#include <linux/types.h>

#define RODIN_TAIL_MTK_SIZE 352

struct rodin_mi_task_slot {
	u64 magic;
	u64 ptr;
};

static __always_inline struct rodin_mi_task_slot *mi_task_slot_of(
	const struct task_struct *p)
{
	return (struct rodin_mi_task_slot *)
		((char *)android_task_vendor_data((struct task_struct *)p) +
		 RODIN_TAIL_MTK_SIZE);
}

static __always_inline bool mi_task_slot_ok(void)
{
	extern int arch_task_struct_size;

	return arch_task_struct_size >=
	       (int)(sizeof(struct task_struct) + RODIN_TAIL_MTK_SIZE +
		     sizeof(struct rodin_mi_task_slot));
}

#endif /* _RODIN_TAIL_H */
