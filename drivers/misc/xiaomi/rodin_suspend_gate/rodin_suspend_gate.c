// SPDX-License-Identifier: GPL-2.0
#include <linux/device.h>
#include <linux/kprobes.h>
#include <linux/module.h>
#include <linux/timer.h>

static unsigned int gate_ms = 2000;
module_param_named(gate_ms, gate_ms, uint, 0644);
MODULE_PARM_DESC(gate_ms, "wakeup-IRQ abort cooldown in ms (0 disables)");

static struct wakeup_source *storm_ws;
static struct timer_list storm_timer;
static struct kprobe storm_kp;

static void storm_timer_fn(struct timer_list *t)
{
	__pm_relax(storm_ws);
}

static int storm_kp_pre(struct kprobe *p, struct pt_regs *regs)
{
	if (!gate_ms)
		return 0;

	mod_timer(&storm_timer, jiffies + msecs_to_jiffies(gate_ms));
	__pm_stay_awake(storm_ws);
	return 0;
}

static int __init rodin_suspend_gate_init(void)
{
	int ret;

	storm_ws = wakeup_source_register(NULL, "rodin_storm_gate");
	if (!storm_ws)
		return -ENOMEM;

	timer_setup(&storm_timer, storm_timer_fn, 0);

	storm_kp.symbol_name = "pm_system_irq_wakeup";
	storm_kp.pre_handler = storm_kp_pre;
	ret = register_kprobe(&storm_kp);
	if (ret) {
		wakeup_source_unregister(storm_ws);
		pr_notice("rodin-suspend-gate: kprobe register failed %d\n", ret);
		return ret;
	}

	pr_notice("rodin-suspend-gate: armed (gate_ms=%u)\n", gate_ms);
	return 0;
}
device_initcall(rodin_suspend_gate_init);

MODULE_LICENSE("GPL");
