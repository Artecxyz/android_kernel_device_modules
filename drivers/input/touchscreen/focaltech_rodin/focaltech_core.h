/*
 *
 * FocalTech TouchScreen driver.
 *
 * Copyright (c) 2012-2020, Focaltech Ltd. All rights reserved.
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 */
/*****************************************************************************
 *
 * File Name: focaltech_core.h

 * Author: Focaltech Driver Team
 *
 * Created: 2016-08-08
 *
 * Abstract:
 *
 * Reference:
 *
*****************************************************************************/
#ifndef __LINUX_FOCALTECH_CORE_H__
#define __LINUX_FOCALTECH_CORE_H__
#pragma once
/*****************************************************************************
* Included header files
*****************************************************************************/
#include <linux/kernel.h>
#include <linux/device.h>
#include <linux/i2c.h>
#include <linux/spi/spi.h>
#include <linux/input.h>
#include <linux/input/mt.h>
#include <linux/interrupt.h>
#include <linux/irq.h>
#include <linux/delay.h>
#include <linux/slab.h>
#include <linux/vmalloc.h>
#include <linux/gpio.h>
#include <linux/regulator/consumer.h>
#include <linux/pinctrl/consumer.h>
#include <linux/uaccess.h>
#include <linux/firmware.h>
#include <linux/debugfs.h>
#include <linux/mutex.h>
#include <linux/workqueue.h>
#include <linux/wait.h>
#include <linux/time.h>
#include <linux/jiffies.h>
#include <linux/fs.h>
#include <linux/proc_fs.h>
#include <linux/version.h>
#include <linux/types.h>
#include <linux/sched.h>
#include <linux/kthread.h>
#include <linux/pm_qos.h>
#include <linux/dma-mapping.h>
#include <linux/rtc.h>
#include <linux/time.h>
#include <linux/time64.h>
//#include <linux/string.h>
#include "focaltech_common.h"
#include <xiaomi_touch.h>
#include "./focaltech_test/focaltech_test_ini.h"

/*****************************************************************************
* Private constant and macro definitions using #define
*****************************************************************************/
#define FTS_MAX_POINTS_SUPPORT              10 /* constant value, can't be changed */
#define FTS_MAX_KEYS                        4
#define FTS_KEY_DIM                         10
#define FTS_COORDS_ARR_SIZE                 4
#define FTS_ONE_TCH_LEN                     6
//#define FTS_TOUCH_DATA_LEN   (64+((ROW_NUM_MAX + 2) * COL_NUM_NAX+(ROW_NUM_MAX + 2 +COL_NUM_NAX) * 2) * 2 + 48 + 8)//(FTS_MAX_POINTS_SUPPORT * FTS_ONE_TCH_LEN + 2)

#define FTS_ONE_TCH_LEN_V2                  8
//#define FTS_TOUCH_DATA_LEN_V2  (64+((ROW_NUM_MAX + 2) * COL_NUM_NAX + (ROW_NUM_MAX + 2 + COL_NUM_NAX) * 2) * 2 + 48 + 8)//(FTS_MAX_POINTS_SUPPORT * FTS_ONE_TCH_LEN_V2 + 11)
#define FTS_HI_RES_X_MAX                    16

#define FTS_GESTURE_POINTS_MAX              6
#define FTS_GESTURE_DATA_LEN               (FTS_GESTURE_POINTS_MAX * 4 + 4)

#define FTS_SIZE_PEN                        15
#define FTS_SIZE_DEFAULT                    15

#define FTS_MAX_ID                          0x0A
#define FTS_TOUCH_OFF_E_XH                  0
#define FTS_TOUCH_OFF_XL                    1
#define FTS_TOUCH_OFF_ID_YH                 2
#define FTS_TOUCH_OFF_YL                    3
#define FTS_TOUCH_OFF_PRE                   4
#define FTS_TOUCH_OFF_AREA                  5
#define FTS_TOUCH_OFF_MINOR                 6
#define FTS_TOUCH_E_NUM                     1
#define FTS_X_MIN_DISPLAY_DEFAULT           0
#define FTS_Y_MIN_DISPLAY_DEFAULT           0
#define FTS_X_MAX_DISPLAY_DEFAULT           1220
#define FTS_Y_MAX_DISPLAY_DEFAULT           2712

#define FTS_TOUCH_DOWN                      0
#define FTS_TOUCH_UP                        1
#define FTS_TOUCH_CONTACT                   2
#define EVENT_DOWN(flag)                    ((flag == FTS_TOUCH_DOWN) || (flag == FTS_TOUCH_CONTACT))
#define EVENT_UP(flag)                      (flag == FTS_TOUCH_UP)

/*#define FTS_MAX_COMPATIBLE_TYPE             4*/
#define FTS_MAX_COMMMAND_LENGTH             16

#define FTS_MAX_TOUCH_BUF                   4096
#define FTS_XIAOMI_TOUCHFEATURE
#define FTS_TOUCHSCREEN_FOD
#define FTS_LOCKDOWN_INFO_SIZE               8
#define EXPERT_ARRAY_SIZE          3
#define PANEL_ORIENTATION_DEGREE_0          0   /* normal portrait orientation */
#define PANEL_ORIENTATION_DEGREE_90         1   /* anticlockwise 90 degrees */
#define PANEL_ORIENTATION_DEGREE_180        2   /* anticlockwise 180 degrees */
#define PANEL_ORIENTATION_DEGREE_270        3   /* anticlockwise 270 degrees */
#define FTS_FRAME_DATA_ADDR                 0x01
#define TOUCH_DUMP_TIC_SUPPORT
#define TOUCH_FOD_SUPPORT

#define FOCAL_DRIVER_VERSION "FT3383-2025.07.04-01"
#define TX_NUM                              9
#define RX_NUM                              14
#define ROW_NUM_MAX                         20
#define COL_NUM_MAX                         41

#define DEBUG_BUF_SIZE                      48
#define RESERVES_BIG_BUF_SIZE               8
#define MAX_DATA_LEN                        256

#define ROW_NUM_CURRENT_POS					9
#define COL_NUM_CURRENT_POS					14
#define RAW_MAX_SIZE						((ROW_NUM_MAX + 2) * COL_NUM_MAX + (ROW_NUM_MAX + 2 + COL_NUM_MAX) * 2)
#define FRAME_MAX_SIZE						(64 + RAW_MAX_SIZE * 2 + 200 + 800)
#define RESERVES_TOUCH_DATA_SIZE			(RAW_MAX_SIZE - ((ROW_NUM_CURRENT_POS + 2) * COL_NUM_CURRENT_POS + (ROW_NUM_CURRENT_POS + 2 + COL_NUM_CURRENT_POS) * 2))
#define FTS_TOUCH_DATA_LEN				FRAME_MAX_SIZE
#define FTS_TOUCH_DATA_LEN_V2				FRAME_MAX_SIZE

#ifdef TOUCH_DUMP_TIC_SUPPORT
#define FTS_DEBUG_DATA_ADDR					0x3D
#endif /* TOUCH_DUMP_TIC_SUPPORT */

/*
 * Big-Endian/Little-Endian
 */
#define SOC_LITTLE_ENDIAN                       1
//#define THP_FRAMEDATA_DEBUG
#define FTS_HTC_FRAMEDATA_SWAP
#define TOUCH_ENABLE_RAW_CRC
#define FOCALTECH_XM_HTC
#define FOCALTECH_THP_PRAME_SIZE 4096
#define CRC32_POLYNOMIAL         0xE89061DB
#define BIG_SMALL_CHANGE
#define TOUCH_ID         (0)
/*for global*/
extern struct fts_test *fts_ftest;
extern hardware_operation_t hardware_operation;
extern int fts_read_and_report_foddata(struct fts_ts_data *data);
struct scp_tp_params {
	u32 param0;
	u32 unknown_04;
	u32 field_08;
	u32 unknown_0c;
	u32 field_10;
	u32 unknown_14[5];
	u32 gesture_type;	/* 0x28 SCP->AP: type */
	u32 gesture_len;
	u8  gesture_data[64];	/* 0x30 SCP->AP: data */
};				/* sizeof == 112 (0x70) */

extern struct scp_tp_params fts_scp_tp_param;   /* focaltech_scp_tp.c */
int fts_scp_tp_init(void);
void fts_scp_tp_exit(void);
int fts_scp_tp_switch(u32 mode);
int fts_htc_set_double_scan(u8 value);
int fts_gesture_10diff_reg_write(u8 value);
extern int fts_scp_tp_ipi_send(u32 arg0, u32 arg1, u32 arg2, u32 arg3);
extern bool fts_scp_tp_mistouch_close;
int fts_read_and_report_foddata(struct fts_ts_data *data);
int fts_charger_on(struct fts_ts_data *ts_data, bool on);
extern hardware_param_t hardware_param;
// extern int touch_mode[DATA_MODE_45][VALUE_TYPE_SIZE];
/*****************************************************************************
*  Alternative mode (When something goes wrong, the modules may be able to solve the problem.)
*****************************************************************************/
/*
 * For commnication error in PM(deep sleep) state
 */
#define FTS_PATCH_COMERR_PM                 1
#define FTS_TIMEOUT_COMERR_PM               700
/*****************************************************************************
* Private enumerations, structures and unions using typedef
*****************************************************************************/

struct ftxxxx_proc {
        struct proc_dir_entry *proc_entry;
        u8 opmode;
        u8 cmd_len;
        u8 cmd[FTS_MAX_COMMMAND_LENGTH];
};

struct fts_ts_platform_data {
	u32 irq_gpio;
	u32 irq_gpio_flags;
	u32 reset_gpio;
	u32 reset_gpio_flags;
	int avdd_gpio;
	u32 avdd_gpio_flags;
	char avdd_reg_name[40];
	char iovdd_reg_name[40];
	bool have_key;
	u32 key_number;
	u32 keys[FTS_MAX_KEYS];
	u32 key_x_coords[FTS_MAX_KEYS];
	u32 key_y_coords[FTS_MAX_KEYS];
	u32 x_max;
	u32 y_max;
	u32 x_min;
	u32 y_min;
	u32 max_touch_number;
	u32 super_resolution_factors;
	u32 touch_range_array[5];
	u32 touch_def_array[4];
	u32 touch_expert_array[4 * EXPERT_ARRAY_SIZE];
};
_Static_assert(sizeof(struct fts_ts_platform_data) == 0x10C, "_b583b-B10 sizeof(pdata)==0x10C (blob probe 0x10660 kmalloc_trace)");
_Static_assert(__builtin_offsetof(struct fts_ts_platform_data, irq_gpio) == 0x00, "_b583b-B10 irq_gpio@0x00");
_Static_assert(__builtin_offsetof(struct fts_ts_platform_data, reset_gpio) == 0x08, "_b583b-B10 reset_gpio@0x08");
_Static_assert(__builtin_offsetof(struct fts_ts_platform_data, avdd_gpio) == 0x10, "_b583b-B10 avdd_gpio@0x10");
_Static_assert(__builtin_offsetof(struct fts_ts_platform_data, avdd_reg_name) == 0x18, "_b583b-B10 avdd_reg_name@0x18 (probe 0x10A94 strncpy)");
_Static_assert(__builtin_offsetof(struct fts_ts_platform_data, iovdd_reg_name) == 0x40, "_b583b-B10 iovdd_reg_name@0x40 (probe 0x10AFC strncpy)");
_Static_assert(__builtin_offsetof(struct fts_ts_platform_data, have_key) == 0x68, "_b583b-B10 have_key@0x68 (probe 0x108F0 STRB)");
_Static_assert(__builtin_offsetof(struct fts_ts_platform_data, key_number) == 0x6C, "_b583b-B10 key_number@0x6C (probe 0x108F8)");
_Static_assert(__builtin_offsetof(struct fts_ts_platform_data, keys) == 0x70, "_b583b-B10 keys@0x70 (probe 0x10928)");
_Static_assert(__builtin_offsetof(struct fts_ts_platform_data, key_x_coords) == 0x80, "_b583b-B10 key_x_coords@0x80 (VK print 0x10990)");
_Static_assert(__builtin_offsetof(struct fts_ts_platform_data, key_y_coords) == 0x90, "_b583b-B10 key_y_coords@0x90 (VK print 0x10968)");
_Static_assert(__builtin_offsetof(struct fts_ts_platform_data, x_max) == 0xA0, "_b583b-B10 x_max@0xA0 (abs_params max=0xA0)");
_Static_assert(__builtin_offsetof(struct fts_ts_platform_data, y_max) == 0xA4, "_b583b-B10 y_max@0xA4");
_Static_assert(__builtin_offsetof(struct fts_ts_platform_data, x_min) == 0xA8, "_b583b-B10 x_min@0xA8 (abs_params min=0xA8)");
_Static_assert(__builtin_offsetof(struct fts_ts_platform_data, y_min) == 0xAC, "_b583b-B10 y_min@0xAC");
_Static_assert(__builtin_offsetof(struct fts_ts_platform_data, max_touch_number) == 0xB0, "_b583b-B10 max_touch_number@0xB0 (probe 0x10BB0)");
_Static_assert(__builtin_offsetof(struct fts_ts_platform_data, super_resolution_factors) == 0xB4, "_b583b-B10 super_resolution_factors@0xB4 (probe 0x10B5C)");
_Static_assert(__builtin_offsetof(struct fts_ts_platform_data, touch_range_array) == 0xB8, "_b583b-B10 touch_range_array@0xB8 (probe 0x10BDC)");
_Static_assert(__builtin_offsetof(struct fts_ts_platform_data, touch_def_array) == 0xCC, "_b583b-B10 touch_def_array@0xCC (probe 0x10BBC)");
_Static_assert(__builtin_offsetof(struct fts_ts_platform_data, touch_expert_array) == 0xDC, "_b583b-B10 touch_expert_array@0xDC (probe 0x10BFC)");
/*thp struct tp_raw*/
#if 0
#ifdef THP_FRAMEDATA_DEBUG
#define HAL_ROW_NUM             17
#define HAL_COL_NUM             38
#define HAL_NODE_NUM            ((HAL_ROW_NUM) * (HAL_COL_NUM))
#define HAL_SNODE_NUM           2 * ((HAL_ROW_NUM) + (HAL_COL_NUM))
#pragma pack(1)
struct tp_raw {
    uint16_t signature;
    uint16_t head_count;
    int32_t crc;
    int32_t crc_len;
    int32_t crc_r;
    int32_t crc_r_len;
    char data_state;
    char err_info;
    char event_info;
    char noise_level;
    char scan_mode;
    char scan_rate;
    uint16_t scan_freq;
    uint16_t frame_index;
    uint16_t drop_frame_no;
    uint16_t noise_r0;
    uint16_t noise_r1;
    uint16_t noise_r2;
    uint16_t noise_r3;
    int32_t reserved1;
    uint16_t reserved2;
    uint16_t next_frame_len;
    char col_num;
    char row_num;
    uint16_t ic_ms_time;
    uint16_t scan_rate_hz;
    char scan_freq_num;
    char reserved;
    char frame_data_type;
    uint16_t flg_buf;
    char debug_buf_size;
    uint16_t reserved_big_buf_size;
    uint16_t tail_cnt;
    int16_t mc_raw[HAL_NODE_NUM];
    int16_t sc_raw[HAL_SNODE_NUM];
    char debug_buf[48];
};
#pragma pack()
#endif
#endif

/*thp struct tp_frame*/
#pragma pack(1)

#ifdef TOUCH_DUMP_TIC_SUPPORT
struct ST_RepotDbgBufThp {
	uint16_t frame_no;
	uint16_t frame_data[RAW_MAX_SIZE];
};
#endif /* TOUCH_DUMP_TIC_SUPPORT */

struct tp_frame {
	s64 time_ns;
	u64 frame_cnt;
	int fod_pressed;
	int fod_trackingId;
	char thp_frame_buf[PAGE_SIZE];
#ifdef TOUCH_DUMP_TIC_SUPPORT
	int dump_type;
	char thp_dbg_buf[sizeof(struct ST_RepotDbgBufThp)];
#endif /* TOUCH_DUMP_TIC_SUPPORT */
};

struct frame_afe_data{
    uint8_t protocol_type;
    uint8_t protocol_version;
    uint16_t head_cnt;
    int32_t crc;
    int32_t crc_len;
    int32_t n_crc;
    int32_t n_crc_len;
    uint8_t scan_saturation_state;
    uint8_t data_type;
    uint8_t event_info;
    uint8_t noise_lvl;
    uint8_t scan_mode;
    uint8_t scan_rate;
    uint16_t scan_freq;
    uint16_t frame_no;
    uint16_t drop_frame_no;
    uint16_t noise_r0;
    uint16_t noise_r1;
    uint16_t noise_r2;
    uint16_t noise_r3;
    uint16_t noise_r4;
    uint16_t noise_r5;
    uint16_t cur_frame_len;
    uint16_t next_frame_len;
    uint8_t numCol;
    uint8_t numRow;
    uint16_t ic_ms_time;
    uint16_t reserved_scan_rate;
    uint8_t reserved_scan_freq;
    uint8_t  write_cmd_cnt;
    uint8_t frame_data_type;
    uint8_t flg_buf_high;
    uint8_t flg_buf_low;
    uint8_t debug_buf_size;
    uint16_t  reserved_big_buf_size;
    uint16_t  write_cmd;
    uint16_t mc_data[(ROW_NUM_MAX + 2) * COL_NUM_MAX];
    uint16_t scap_raw[ROW_NUM_MAX + COL_NUM_MAX + 2];
    uint16_t scap2_raw[ROW_NUM_MAX + COL_NUM_MAX +2];
    uint8_t debug_buf[DEBUG_BUF_SIZE];
    uint8_t reserved_big_buf[RESERVES_BIG_BUF_SIZE];
};

/* report this */
struct frame_thp_data{
    uint8_t protocol_type;
    uint8_t protocol_version;
    uint16_t head_cnt;
    int32_t crc;
    int32_t crc_len;
    int32_t n_crc;
    int32_t n_crc_len;
    uint8_t scan_saturation_state;
    uint8_t data_type;
    uint8_t event_info;
    uint8_t noise_lvl;
    uint8_t scan_mode;
    uint8_t scan_rate;
    uint16_t scan_freq;
    uint16_t frame_no;
    uint16_t drop_frame_no;
    uint16_t noise_r0;
    uint16_t noise_r1;
    uint16_t noise_r2;
    uint16_t noise_r3;
    uint16_t noise_r4;
    uint16_t noise_r5;
    uint16_t cur_frame_len;
    uint16_t next_frame_len;
    uint8_t numCol;
    uint8_t numRow;
    uint16_t ic_ms_time;
    uint16_t reserved_scan_rate;
    uint8_t reserved_scan_freq;
    uint8_t  write_cmd_cnt;
    uint8_t frame_data_type;
    uint8_t flg_buf_low;
    uint8_t flg_buf_high;
    uint8_t debug_buf_size;
    uint16_t  reserved_big_buf_size;
    uint16_t  write_cmd;
    uint16_t mc_data[TX_NUM * RX_NUM];
    uint16_t scap_raw[TX_NUM + RX_NUM];
    uint16_t scap2_raw[TX_NUM + RX_NUM];
    uint8_t debug_buf[DEBUG_BUF_SIZE];
    uint8_t reserved_big_buf[RESERVES_BIG_BUF_SIZE];
};
#pragma pack()

struct ts_event {
        int x;      /*x coordinate */
        int y;      /*y coordinate */
        int p;      /* pressure */
        int flag;   /* touch event flag: 0 -- down; 1-- up; 2 -- contact */
        int id;     /*touch ID */
        int area;
	int minor;
};

struct pen_event {
        int down;
        int inrange;
        int tip;
        int x;      /*x coordinate */
        int y;      /*y coordinate */
        int p;      /* pressure */
        int flag;   /* touch event flag: 0 -- down; 1-- up; 2 -- contact */
        int id;     /*touch ID */
        int tilt_x;
        int tilt_y;
        int azimuth;
        int tool_type;
};

struct fts_ts_data {
        struct i2c_client *client;
        struct spi_device *spi;
        struct device *dev;
        struct input_dev *input_dev;
	struct class *fts_tp_class;
        struct input_dev *pen_dev;
	u64 front_slot_reserved;
        struct fts_ts_platform_data *pdata;
        struct ts_ic_info ic_info;
        struct workqueue_struct *ts_workqueue;
        struct work_struct fwupg_work;
        u8 rodin_pad_fwupg[16];
        struct delayed_work esdcheck_work;
        u8 rodin_pad_esd[32];
        struct delayed_work prc_work;
        u8 rodin_pad_prc[32];
	int charger_status;
        wait_queue_head_t ts_waitqueue;
        struct ftxxxx_proc proc;
        struct ftxxxx_proc proc_ta;
        spinlock_t irq_lock;
        struct mutex report_mutex;
        u8 rodin_pad_rmutex[8];
        struct mutex bus_lock;
        u8 rodin_pad_bmutex[8];
        struct pm_qos_request pm_qos_req_irq;
        unsigned long intr_jiffies;
        int irq;
        int log_level;
        int fw_is_running;      /* confirm fw is running when using spi:default 0 */
        int dummy_byte;
#if defined(CONFIG_PM) && FTS_PATCH_COMERR_PM
        struct completion pm_completion;
        bool pm_suspend;
#endif
        bool suspended;
        bool fw_loading;
        bool irq_disabled;
        bool power_disabled;
        bool glove_mode;
        bool cover_mode;
        bool charger_mode;
        bool touch_analysis_support;
        bool prc_support;
        bool prc_mode;
        bool esd_support;

        bool gesture_support;   /* gesture enable or disable, default: disable */
        u8 gesture_bmode;       /*gesture buffer mode*/

        u8 old_point_id;
        u8 pen_etype;
        struct pen_event pevent;
        struct ts_event events[FTS_MAX_POINTS_SUPPORT];    /* multi-touch */
        u8 touch_addr;
        u32 touch_size;
	u8 touch_fod_addr;
	u32 touch_fod_size;
        u8 *touch_buf;
        int touch_event_num;
        int touch_points;
        int key_state;
        int ta_flag;
        u32 ta_size;
        u8 *ta_buf;

	u8 reserved_frame_zone[0x660];
        u8 *bus_tx_buf;
        u8 *bus_rx_buf;
        int bus_type;
	struct regulator *iovdd;
	struct regulator *avdd;
	u8 lockdown_info[FTS_LOCKDOWN_INFO_SIZE];
#if FTS_PINCTRL_EN
        struct pinctrl *pinctrl;
        struct pinctrl_state *pins_active;
        struct pinctrl_state *pins_suspend;
        struct pinctrl_state *pins_release;
	struct pinctrl_state *pinctrl_state_spimode;
	struct pinctrl_state *pinctrl_dvdd_enable;
	struct pinctrl_state *pinctrl_dvdd_disable;
	struct pinctrl_state *pinctrl_state_cs_gpiomode;
	struct pinctrl_state *pinctrl_state_cs_spimode;
	struct pinctrl_state *pinctrl_touch_mode_ap;
	struct pinctrl_state *pinctrl_touch_mode_scp;
#endif
#ifdef FTS_TOUCHSCREEN_FOD
	bool finger_in_fod;
	bool fod_finger_skip;
	int overlap_area;
	int fod_status;
	u8 reserved_fod[0x2C];
	bool point_id_changed;
#endif
	struct mutex cmd_update_mutex;
	u8 rodin_pad_bb8[8];
	int nonui_status;
	int doubletap_status;
	int aod_status;
	u8 reserved_bd0[12];
	int palm_status;
	bool poweroff_on_sleep;
	u8 gesture_status;
	struct dentry *tpdbg_dentry;
	bool gamemode_enabled;
	bool power_status;
	bool is_expert_mode;
	u8 gesture_cmd;
	bool gesture_cmd_delay;
	int report_rate_status;
	int current_fps;
	u8 reserved_mid[0x90];
	bool enable_touch_raw;
	struct delayed_work thp_signal_work;
	u8 rodin_pad_cd8[32];
	int dump_type;
};

_Static_assert(__builtin_offsetof(struct ftxxxx_proc, opmode) == 0x08, "_b582-TEST opmode@0x08");
_Static_assert(sizeof(struct ftxxxx_proc) == 0x20, "_b582-TEST sizeof(ftxxxx_proc)==0x20");
_Static_assert(__builtin_offsetof(struct fts_ts_data, proc_ta)
               - __builtin_offsetof(struct fts_ts_data, proc) == 0x20,
               "_b582-TEST proc_ta-proc==0x20 (blob 0x1e8-0x1c8)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, proc) == 0x1c8,
               "_b582-INTA proc@0x1c8 (blob fts_create_apk_debug_channel 0xa40c)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, proc_ta) == 0x1e8,
               "_b582-INTA proc_ta@0x1e8 (blob fts_create_apk_debug_channel 0xa438)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, pm_qos_req_irq) == 0x270,
               "_b582-INTA pm_qos_req_irq@0x270 (blob fts_irq_handler 0x5e2c)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, log_level) == 0x2ac,
               "_b582-INTA log_level@0x2ac (blob fts_log_level_store 0xc9ec)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, pdata) == 0x38,
               "_b582-INTA pdata@0x38 (blob fts_ts_probe 0x7778)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, ic_info) == 0x40,
               "_b582-INTA ic_info@0x40 (blob fts_get_ic_information 0x40/0x44/0x4c)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, irq) == 0x2a8,
               "_b582-INTA irq@0x2a8 (blob fts_ts_remove 0x8b8c free_irq)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, pm_completion) == 0x2b8,
               "_b583-FTS pm_completion@0x2b8 (blob fts_ts_probe 0x8890 str wzr)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, pm_suspend) == 0x2d8,
               "_b583-FTS pm_suspend@0x2d8 (blob fts_update_touchmode_data ldrb [x19,#0x2d8])");
_Static_assert(__builtin_offsetof(struct fts_ts_data, suspended) == 0x2d9,
               "_b583-FTS suspended@0x2d9 (blob fts_fod_recovery ldrb [x8,#0x2d9])");
_Static_assert(__builtin_offsetof(struct fts_ts_data, fw_loading) == 0x2da,
               "_b583-FTS fw_loading@0x2da (blob fts_fwupg_work strb)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, irq_disabled) == 0x2db,
               "_b583-FTS irq_disabled@0x2db (blob fts_irq_disable/enable ldrb+strb)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, power_disabled) == 0x2dc,
               "_b583-FTS power_disabled@0x2dc (blob fts_power_source_ctrl+simplify)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, glove_mode) == 0x2dd,
               "_b583-FTS glove_mode@0x2dd (blob fts_glove_mode_show/store)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, cover_mode) == 0x2de,
               "_b583-FTS cover_mode@0x2de (blob fts_cover_mode_store/ex_mode_recovery)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, charger_mode) == 0x2df,
               "_b583-FTS charger_mode@0x2df (blob fts_charger_mode_store/ex_mode_init)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, touch_analysis_support) == 0x2e0,
               "touch_analysis_support@0x2e0");
_Static_assert(__builtin_offsetof(struct fts_ts_data, prc_support) == 0x2e1,
               "_b583-FTS prc_support@0x2e1 (blob fts_prc_show/store/point_report_check_init)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, prc_mode) == 0x2e2,
               "_b583-FTS prc_mode@0x2e2 (blob fts_prc_queue_work ldrb+strb)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, esd_support) == 0x2e3,
               "_b583-FTS esd_support@0x2e3 (blob fts_esdcheck_*)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, gesture_support) == 0x2e4,
               "_b583-FTS gesture_support@0x2e4 (blob fts_gesture_readdata ldrb [x0,#0x2e4])");
_Static_assert(__builtin_offsetof(struct fts_ts_data, gesture_bmode) == 0x2e5,
               "_b583-FTS gesture_bmode@0x2e5 (blob fts_gesture_bm_show/store)");

_Static_assert(sizeof(struct pen_event) == 48, "sizeof(pen_event)==48");
_Static_assert(sizeof(struct mutex) == 0x28, "sizeof(mutex)==0x28");
_Static_assert(sizeof(struct delayed_work) == 0x68, "sizeof(delayed_work)==0x68");
_Static_assert(__builtin_offsetof(struct fts_ts_data, old_point_id) == 0x2e6, "_b583b-B8 old_point_id@0x2e6");
_Static_assert(__builtin_offsetof(struct fts_ts_data, pen_etype) == 0x2e7, "_b583b-B8 pen_etype@0x2e7 (blob fts_pen_show/store ldrb/strb)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, pevent) == 0x2e8, "_b583b-B8 pevent@0x2e8");
_Static_assert(__builtin_offsetof(struct fts_ts_data, events) == 0x318, "_b583b-B8 events@0x318 (blob irq_handler ADD X8,X19,#0x318 → input_report_b)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, touch_addr) == 0x430, "_b583b-B8 touch_addr@0x430 (blob irq_handler STRB 0xEEA0)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, touch_size) == 0x434, "_b583b-B8 touch_size@0x434 (blob touch_size_show 0x15C1C)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, touch_fod_addr) == 0x438, "_b583b-B8 touch_fod_addr@0x438 (blob fod STRB 0x438)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, touch_fod_size) == 0x43c, "_b583b-B8 touch_fod_size@0x43c (blob fod STR 0x43c)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, touch_buf) == 0x440, "_b583b-B8 touch_buf@0x440 (blob probe 0x1125C/irq 0xEE50)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, touch_event_num) == 0x448, "_b583b-B8 touch_event_num@0x448 (blob irq 0xF3E4/report_b LDRSW 0x100C0)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, touch_points) == 0x44c, "_b583b-B8 touch_points@0x44c (blob report_b ldr/str)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, key_state) == 0x450, "_b583b-B8 key_state@0x450 (blob report_b 0x10164..)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, ta_flag) == 0x454, "_b583b-B8 ta_flag@0x454 (blob ta_open/ta_read/irq 0xFA54..0xFA60)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, ta_size) == 0x458, "ta_size@0x458");
_Static_assert(__builtin_offsetof(struct fts_ts_data, ta_buf) == 0x460, "ta_buf@0x460");
_Static_assert(__builtin_offsetof(struct fts_ts_data, bus_tx_buf) == 0xac8, "_b583b-B8 bus_tx_buf@0xac8 (blob fts_bus_init/write/probe 0x11460)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, bus_rx_buf) == 0xad0, "_b583b-B8 bus_rx_buf@0xad0 (blob fts_read/fts_bus_exit)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, bus_type) == 0xad8, "_b583b-B8 bus_type@0xad8 (blob hid2std/ft5008_upgrade LDR W)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, iovdd) == 0xae0, "_b583b-B8 iovdd@0xae0 (blob power_source_* 0xae0)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, avdd) == 0xae8, "_b583b-B8 avdd@0xae8 (blob power_source_* 0xae8)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, lockdown_info) == 0xaf0, "lockdown_info@0xaf0");
#if FTS_PINCTRL_EN
_Static_assert(__builtin_offsetof(struct fts_ts_data, pinctrl) == 0xaf8, "_b583b-B8 pinctrl@0xaf8 (blob power_source_exit 0x1275C)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, pins_active) == 0xb00, "_b583b-B8 pins_active@0xb00 (blob init 0x11F10/power 0x12184)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, pins_suspend) == 0xb08, "_b583b-B8 pins_suspend@0xb08");
_Static_assert(__builtin_offsetof(struct fts_ts_data, pins_release) == 0xb10, "_b583b-B8 pins_release@0xb10 (blob power_source_exit 0x12768)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, pinctrl_state_spimode) == 0xb18, "_b583b-B8 spimode@0xb18 (blob power 0x121A4)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, pinctrl_dvdd_enable) == 0xb20, "dvdd_enable@0xb20");
_Static_assert(__builtin_offsetof(struct fts_ts_data, pinctrl_dvdd_disable) == 0xb28, "dvdd_disable@0xb28");
_Static_assert(__builtin_offsetof(struct fts_ts_data, pinctrl_state_cs_gpiomode) == 0xb30, "cs_gpio@0xb30");
_Static_assert(__builtin_offsetof(struct fts_ts_data, pinctrl_state_cs_spimode) == 0xb38, "cs_spi@0xb38");
_Static_assert(__builtin_offsetof(struct fts_ts_data, pinctrl_touch_mode_ap) == 0xb40, "_b583b-B8 touch_ap@0xb40");
_Static_assert(__builtin_offsetof(struct fts_ts_data, pinctrl_touch_mode_scp) == 0xb48, "_b583b-B8 touch_scp@0xb48");
#endif
#ifdef FTS_TOUCHSCREEN_FOD
_Static_assert(__builtin_offsetof(struct fts_ts_data, finger_in_fod) == 0xb50, "_b583b-B8 finger_in_fod@0xb50 (blob irq 0xF5DC → tp_frame.fod_pressed)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, fod_finger_skip) == 0xb51, "fod_finger_skip@0xb51");
_Static_assert(__builtin_offsetof(struct fts_ts_data, overlap_area) == 0xb54, "overlap_area@0xb54");
_Static_assert(__builtin_offsetof(struct fts_ts_data, point_id_changed) == 0xb88, "point_id_changed@0xb88");
#endif
_Static_assert(__builtin_offsetof(struct fts_ts_data, palm_status) == 0xbd8, "_b583b-B8 palm_status@0xbd8 (blob palm_sensor_write 0xDDA8 / irq 0x9410)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, poweroff_on_sleep) == 0xbdc, "poweroff_on_sleep@0xbdc");
_Static_assert(__builtin_offsetof(struct fts_ts_data, gesture_status) == 0xbdd, "_b583b-B8 gesture_status@0xbdd (blob update_gesture_state 0xEBA4..0xECB4)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, tpdbg_dentry) == 0xbe0, "tpdbg_dentry@0xbe0");
_Static_assert(__builtin_offsetof(struct fts_ts_data, gamemode_enabled) == 0xbe8, "_b583b-B8 gamemode_enabled@0xbe8 (blob 0x93E4/0xE900/0xDD28)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, is_expert_mode) == 0xbea, "_b583b-B8 is_expert_mode@0xbea (blob game_mode_update 0xD218)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, gesture_cmd) == 0xbeb, "_b583b-B8 gesture_cmd@0xbeb (blob update_gesture_state 0xEBB4)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, gesture_cmd_delay) == 0xbec, "_b583b-B8 gesture_cmd_delay@0xbec (blob update_gesture_state 0xEBF4)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, current_fps) == 0xbf4, "_b583b-B8 current_fps@0xbf4 (blob probe 0x10D8C/game_mode_update 0xD260)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, enable_touch_raw) == 0xc88, "_b583b-B8 enable_touch_raw@0xc88 (blob 0xB410/0xD194/0xF614)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, thp_signal_work) == 0xc90, "_b583b-B8 thp_signal_work@0xc90 (blob probe INIT_DELAYED_WORK 0x106E0..0x10718)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, dump_type) == 0xd18, "_b583b-B8 dump_type@0xd18 (blob irq 0xF5EC → tp_frame+0x1018)");
_Static_assert(sizeof(struct fts_ts_data) == 0xd20, "_b583b-B8 sizeof(fts_ts_data)==0xd20 (blob probe 0x10660 kmalloc_trace w2=0xD20)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, ts_workqueue) == 0x60, "_b583b-B8 ts_workqueue@0x60 (blob probe 0x10CF8)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, charger_status) == 0x1a8, "_b583b-B8 charger_status@0x1a8 (blob set_charge_state 0xCD8C/charger_on 0xAA30)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, ts_waitqueue) == 0x1b0, "_b583b-B8 ts_waitqueue@0x1b0 (blob irq_handler wake_up ADD X0,X19,#0x1B0)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, irq_lock) == 0x208, "_b583b-B8 irq_lock@0x208 (blob probe spin_lock_init 0x10D1C STR WZR)");
_Static_assert(__builtin_offsetof(struct fts_ts_data, report_mutex) == 0x210, "_b583b-B8 report_mutex@0x210 (blob irq_handler mutex_lock ADD X21,X19,#0x210)");

enum GESTURE_MODE_TYPE {
	GESTURE_DOUBLETAP,
	GESTURE_AOD,
	GESTURE_FOD,
        GESTURE_WEAK_DOUBLETAP,
};

enum THP_IC_MODE_COMD_TYPE {
	SET_IDLE_THD_TYPE 						= 0x10,
	SET_IDLE_RATE_TYPE 						= 0x11,
	SET_REPORT_RATE_TYPE 					= 0x13,
	SET_SCAN_FREQ_TYPE 						= 0x14,
	SET_SCAN_FREQ_HOPPING_EN_TYPE 			= 0x15,
	SET_AFE_EN_TYPE 						= 0x16,
	SET_MC_SCAN_EN_TYPE 					= 0x17,
	SET_SC_SCAN_EN_TYPE 					= 0x18,
	SET_MC_CALIBRATION_EN_TYPE 				= 0x19,
	SET_SC_CALIBRATION_EN_TYPE 				= 0x1a,
	SET_INT_STATE_TYPE 						= 0x1b,
	SET_BASE_REFRESH_EN_TYPE 				= 0x1c,
	SET_FRAME_DATA_TYPE_TYPE 				= 0x1d,
	SET_CHLICK_GESTURE_EN_TYPE 				= 0x21,
	SET_DOUBLE_CHLICK_EN_TYPE 				= 0x22,
	SET_FLAG_BUF_TYPE 						= 0x23,
	SET_IC_LOG_LEVEL_TYPE 					= 0x24,
	SET_IC_CALIBRATEION_TYPE 				= 0x25,
	SET_IC_SELF_TEST_TYPE 					= 0x26,
	SET_IC_SOFT_RETEST_TYPE 				= 0x27,
	SET_SCAN_SLOPE_TYPE 					= 0x28,
	SET_SCAN_VOLTAGE_TYPE 					= 0x29,
	SET_SCAN_NUM_TYPE 						= 0x2a,
	SET_SCAN_FREQ_NUM_TYPE 					= 0x2b,
	SET_FILTER_LEVEL_TYPE 					= 0x2d,
	SET_RAW_TYPE_TYPE 						= 0x2e,
	SET_IC_RUN_STEP_TYPE 					= 0x2F,
	SET_CRC_EN_TYPE 						= 0x30,
	SET_OPEN_TRANSPORT_MODE_TYPE 			= 0x31, //set_spi_data
	SET_POS_GESTURE_EN_TYPE 				= 0x32,
	SET_IDLE_BASE_TYPE 						= 0x33,

	SET_IDLE_HIGH_BASE_EN_TYPE 				= 0x35,
	SET_IDLE_HIGH_BASE_T_TYPE 				= 0x36,
	SET_IDLE_HIGH_BASE_KEEP_TIME_TYPE 		= 0x37,
	SET_IDLE_PERCENTAGE_THD_TYPE 			= 0x38,
	SET_TOUCH_IC_INFO_TYPE 					= 0x3b,
	SET_CHARGING_STATUS_EN_TYPE 			= 0x8B,
        SET_CAMERA_STATUS_REPORT_RATE		= 0x92,
	SET_EMPTY_INT_EN_TYPE					= 0x94,
	SET_DOWN_UP_THD_TYPE					= 0x95,
	SET_TEMPERATURE_STATUS_EN_TYPE			= 0x97,
        SET_IC_GESTRUE_FEEDBACK                                 =0X98,
	SET_GAME_MODE_EN_TYPE 					= 0x99,
	SET_THP_MODE_EN_TYPE					= 0x9E,
	SET_IC_WORK_MODE_TYPE 					= 0xA5,
	SET_ID_G_HOST_RST_FLAG                                  = 0xB6,
	SET_GLOVE_EN_TYPE						= 0xC0,
	SET_FOD_EN_TYPE 						= 0xCF,
	SET_GESTURE_EN_TYPE 					= 0xD0,
	SET_DOUBLE_AND_CHLICK_GESTURE_EN_TYPE 	= 0xD1,

	SET_LINE_SHIRT_EN_TYPE 					= 0xFF,
	SET_ACTIVE_STYLUS_PROTOCOL_TYPE 		= 0xFF,
	ACTIVE_STYLUS_EN_TYPE 					= 0xFF,
	ACTIVE_STYLUS_ONLY_EN_TYPE 				= 0xFF,
	ACTIVE_STYLUS_TOUCH_SIMULTANEOUSLY_TYPE = 0xFF,
	ACTIVE_STYLUS_SYNC_SUCESS_TYPE 			= 0xFF,
	ACTIVE_STYLUS_GESTURE_MODE_TYPE 		= 0xFF,
	SET_NULL_MODE_TYPE 						= 0xFF,
	SET_ENTER_SLEEP_MODE_TYPE 				= 0xFF,
	SET_VSYNC_EN_TYPE 						= 0xFF,
	SET_HSYNC_EN_TYPE 						= 0xFF,
	SET_MC_RAW_MAX_TYPE 					= 0xFF,
	SET_SC_RAW_MAX_TYPE 					= 0xFF,
	SET_PEN_RAW_MAX_TYPE 					= 0xFF,
};

enum _FTS_BUS_TYPE {
    BUS_TYPE_NONE,
    BUS_TYPE_I2C,
    BUS_TYPE_SPI,
    BUS_TYPE_SPI_V2,
};

enum _FTS_RAW_EN_TYPE {
    TYPE_TIC = 0x00,
    TYPE_THP = 0x41,
};

enum _FTS_TOUCH_ETYPE {
    TOUCH_DEFAULT = 0x00,
    TOUCH_PROTOCOL_v2 = 0x02,
    TOUCH_EXTRA_MSG = 0x08,
    TOUCH_PEN = 0x0B,
    TOUCH_GESTURE = 0x80,
    TOUCH_FW_INIT = 0x81,
    TOUCH_IGNORE = 0xFE,
    TOUCH_ERROR = 0xFF,
};

enum _FTS_STYLUS_ETYPE {
    STYLUS_DEFAULT,
    STYLUS_HOVER,
};

enum _FTS_GESTURE_BMODE {
    GESTURE_BM_REG,
    GESTURE_BM_TOUCH,
};

/*****************************************************************************
* Global variable or extern global variabls/functions
*****************************************************************************/
extern struct fts_ts_data *fts_data;

/* communication interface */
int fts_read(u8 *cmd, u32 cmdlen, u8 *data, u32 datalen);
int fts_read_reg(u8 addr, u8 *value);
int fts_write(u8 *writebuf, u32 writelen);
int fts_write_reg(u8 addr, u8 value);
void fts_hid2std(void);
int fts_write_cmd(u8 reg);
void fts_reset_for_upgrade(void);
int fts_bus_init(struct fts_ts_data *ts_data);
int fts_bus_exit(struct fts_ts_data *ts_data);
int fts_spi_transfer_direct(u8 *writebuf, u32 writelen, u8 *readbuf, u32 readlen);
int fts_enable_touch_raw(int en);
int fts_get_x_resolution(void);
int fts_get_y_resolution(void);
int fts_get_rx_num(void);
int fts_get_tx_num(void);
u8 fts_get_super_resolution_factor(void);
int fts_ic_self_test(char *type, int *result);
int fts_resume_suspend(bool resume, u8 gesture_type);
int fts_get_system_info(char *buf);
int fts_get_ito_raw(char *data_dump_buf);
int fts_get_mutual_raw(char *data_dump_buf);
int fts_get_mutual_raw_lp(char *data_dump_buf);
int fts_ic_fw_version(char *fw_version_buf);
int fts_ic_data_collect(char *data, int *length);
int fts_get_ic_lockdown_info(u8 lockdown_info[8]);
int fts_get_ss_raw(char *data_dump_buf);
int fts_get_ss_raw_lp(char *data_dump_buf);
int fts_get_mutual_cx_lp(char *data_dump_buf);
int fts_get_ss_ix(char *data_dump_buf);
void fts_init_hardware_param(void);
void fts_init_xiaomi_touchfeature_v3(struct fts_ts_data *ts_data);
int fts_htc_ic_getModeValue(common_data_t *common_data);
int fts_htc_ic_setModeValue(common_data_t *common_data);
u8 focal_get_ic_self_test_mode(void);

/* Gesture functions */
int fts_gesture_init(struct fts_ts_data *ts_data);
int fts_gesture_exit(struct fts_ts_data *ts_data);
void fts_gesture_recovery(struct fts_ts_data *ts_data);
int fts_gesture_readdata(struct fts_ts_data *ts_data, u8 *data);
int fts_gesture_suspend(struct fts_ts_data *ts_data);
int fts_gesture_resume(struct fts_ts_data *ts_data);
int fts_gesture_reg_write(u8 mask, bool enable);
#ifdef FTS_TOUCHSCREEN_FOD
int fts_fod_reg_write(u8 mask, bool enable);
void fts_fod_recovery(void);
#endif

/* Apk and functions */
int fts_create_proc(struct fts_ts_data *ts_data);
void fts_remove_proc(struct fts_ts_data *ts_data);
int fts_create_apk_debug_channel(struct fts_ts_data *ts_data);
void fts_release_apk_debug_channel(struct fts_ts_data *ts_data);

/* ADB functions */
int fts_create_sysfs(struct fts_ts_data *ts_data);
int fts_remove_sysfs(struct fts_ts_data *ts_data);

/* ESD */
int fts_esdcheck_init(struct fts_ts_data *ts_data);
int fts_esdcheck_exit(struct fts_ts_data *ts_data);
void fts_esdcheck_switch(struct fts_ts_data *ts_data, bool enable);
void fts_esdcheck_proc_busy(struct fts_ts_data *ts_data, bool proc_debug);
void fts_esdcheck_suspend(struct fts_ts_data *ts_data);
void fts_esdcheck_resume(struct fts_ts_data *ts_data);

/* Host test */
#if FTS_TEST_EN
int fts_test_init(struct fts_ts_data *ts_data);
int fts_test_exit(struct fts_ts_data *ts_data);
#endif
int fts_test_malloc_free_thr(struct fts_test *tdata, bool allocate);

/* Point Report Check*/
int fts_point_report_check_init(struct fts_ts_data *ts_data);
int fts_point_report_check_exit(struct fts_ts_data *ts_data);
void fts_prc_queue_work(struct fts_ts_data *ts_data);

/* FW upgrade */
int fts_fwupg_init(struct fts_ts_data *ts_data);
int fts_fwupg_exit(struct fts_ts_data *ts_data);
int fts_upgrade_bin(char *fw_name, bool force);
int fts_enter_test_environment(bool test_state);
int fts_flash_read(u32 addr, u8 *buf, u32 len);
int fts_read_lockdown_info(u8 *buf);
int fts_read_lockdown_info_proc(u8 *buf);
/*int fts_fw_recovery(void);*/

/* Other */
int fts_thp_ic_write_interfaces(u8 addr, s32* value, int value_len);
int fts_reset_proc(int hdelayms);
int fts_recover_after_reset(void);
int fts_check_cid(struct fts_ts_data *ts_data, u8 id_h);
int fts_wait_tp_to_valid(void);
void fts_release_all_finger(void);
void fts_tp_state_recovery(struct fts_ts_data *ts_data);
int fts_ex_mode_init(struct fts_ts_data *ts_data);
int fts_ex_mode_exit(struct fts_ts_data *ts_data);
int fts_ex_mode_recovery(struct fts_ts_data *ts_data);

void fts_irq_disable(void);
void fts_irq_enable(void);

int fts_get_lockdown_information(struct fts_ts_data *ts_data);

extern int mi_disp_set_fod_queue_work(u32 fod_btn, bool from_touch);
extern int update_fod_press_status_common(int value);
#endif /* __LINUX_FOCALTECH_CORE_H__ */
