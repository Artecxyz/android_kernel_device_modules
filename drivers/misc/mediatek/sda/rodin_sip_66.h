/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _RODIN_SIP_66_H
#define _RODIN_SIP_66_H

/* SDA */
#define MTK_SIP_SDA_CONTROL \
	MTK_SIP_SMC_CMD(0x525)

#define MTK_SIP_KERNEL_GIC_DUMP \
	MTK_SIP_SMC_CMD(0x526)

/* Debug feature and ATF related (aed) */
#define MTK_SIP_KERNEL_WDT \
	MTK_SIP_SMC_CMD(0x200)

#endif
