// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2023 MediaTek Inc.
 * Copyright (c) 2026 rodin project.
 */

#include <linux/module.h>
#include "task_turbo_api.h"

void init_task_turbo_hook(void)
{
	tt_vip_algo_hook = tt_vip_algo;
	disable_tt_vip_hook = disable_tt_vip;
	wi_add_tgid_hook = wi_add_tgid;
	wi_del_tgid_hook = wi_del_tgid;
	is_target_found_hook = is_target_found;
	set_td_hook = set_task_basic_vip;
	unset_td_hook = unset_task_basic_vip;
	set_tgd_hook = set_tgid_vip;
	unset_tgd_hook = unset_tgid_vip;
	turn_on_tgd_hook = turn_on_tgid_vip;
	turn_off_tgd_hook = turn_off_tgid_vip;
	set_tdtgd_hook = set_tid_tgid_vip;
	unset_tdtgd_hook = unset_tid_tgid_vip;
	binder_start_vip_inherit_hook = tt_binder_start_vip_inherit;
	binder_stop_vip_inherit_hook = tt_binder_stop_vip_inherit;
}
