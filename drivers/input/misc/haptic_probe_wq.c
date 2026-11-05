// SPDX-License-Identifier: GPL-2.0
#include <linux/export.h>
#include <linux/init.h>
#include <linux/workqueue.h>

static struct workqueue_struct *haptic_probe_wq;

void haptic_probe_queue_work(struct work_struct *work)
{
	if (unlikely(!haptic_probe_wq)) {
		schedule_work(work);
		return;
	}

	queue_work(haptic_probe_wq, work);
}
EXPORT_SYMBOL_GPL(haptic_probe_queue_work);

static int __init haptic_probe_wq_init(void)
{
	haptic_probe_wq = alloc_ordered_workqueue("haptic_probe_wq", 0);

	return haptic_probe_wq ? 0 : -ENOMEM;
}
fs_initcall(haptic_probe_wq_init);
