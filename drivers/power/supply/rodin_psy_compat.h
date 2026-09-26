/* SPDX-License-Identifier: GPL-2.0 */
#ifndef RODIN_PSY_COMPAT_H
#define RODIN_PSY_COMPAT_H

#include <linux/power_supply.h>

#define devm_power_supply_get_by_phandle(dev, property) \
	devm_power_supply_get_by_reference((dev), (property))

#endif /* RODIN_PSY_COMPAT_H */
