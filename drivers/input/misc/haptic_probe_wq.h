/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _HAPTIC_PROBE_WQ_H
#define _HAPTIC_PROBE_WQ_H

struct work_struct;

void haptic_probe_queue_work(struct work_struct *work);

#endif /* _HAPTIC_PROBE_WQ_H */
