// SPDX-License-Identifier: GPL-2.0

#include "../focaltech_test.h"

/*****************************************************************************
* private constant and macro definitions using #define
*****************************************************************************/
#define FT5672_REG_RAWDIFF_SEL          0x06    /* FACTORY_REG_DATA_SELECT      */
#define FT5672_REG_LINE_ADDR            0x01    /* FACTORY_REG_LINE_ADDR        */
#define FT5672_REG_RAWDATA_ADDR         0x36    /* FACTORY_REG_RAWDATA_ADDR_MC_SC */
#define FT5672_REG_FRE_LIST             0x0A    /* FACTORY_REG_FRE_LIST         */
#define FT5672_REG_DATA_TYPE            0x5B    /* FACTORY_REG_DATA_TYPE        */
#define FT5672_REG_MODE_BD              0xBD
#define FT5672_REG_NORMALIZE            0x16    /* FACTORY_REG_NORMALIZE        */
#define FT5672_REG_NOMAPPING            0x54    /* FACTORY_REG_NOMAPPING        */
#define FT5672_REG_WP_HOLD              0x59
#define FT5672_REG_SCAN_MODE            0x1B
#define FT5672_REG_SHORT2_STATE         0xC3    /* FACTROY_REG_SHORT2_TEST_STATE*/
#define FT5672_REG_CB_H_OFF             0x49    /* FACTORY_REG_MC_SC_CB_H_ADDR_OFF */
#define FT5672_REG_CB_OFF               0x45    /* FACTORY_REG_MC_SC_CB_ADDR_OFF */
#define FT5672_REG_CB_ADDR              0x4E    /* FACTORY_REG_MC_SC_CB_ADDR    */
#define FT5672_REG_NOISE_DATA           0xCE
#define FT5672_REG_NOISE_STATE          0x00

#define FT5672_FAILBUF_PANEL_DIFFER     3
#define FT5672_FAILBUF_RAWSHIFT_PIC     10
#define FT5672_FAILBUF_SHORT            32

#define FT5672_XIAOMI_EVT_PANEL_DIFFER  0x365c0bd1
#define FT5672_XIAOMI_EVT_SHORT         0x365c0bd2
#define FT5672_XIAOMI_MODULE            "focal"

static int ft3658_get_rawdata(bool is_raw, int *data_buffer, int byte_num);
static int ft3658_data_dump(int *rawdata, int *differ_data);
static void free_item_data(struct fts_test *tdata);
static int malloc_item_data(struct fts_test *tdata);
static int fts_open_test(void);
static int fts_short_test(void);
static int fts_spi_test(void);
static int get_cb_ft5672(int *cb_buf, int byte_num);
static int get_noise_ft5672(struct fts_test *tdata, int *noise_data, u8 fre, u8 scan_mode, bool wp);
static int start_scan_ft5672(void);
static int get_null_noise(struct fts_test *tdata);
static int ft5672_short_test(struct fts_test *tdata, bool *test_result);
static int short_test_ch_to_all(struct fts_test *tdata, int *short_res, u8 *ab_ch,
                                u8 *ab_ch_num, bool *ca_result);
static int ft5672_panel_differ_test(struct fts_test *tdata, bool *test_result);
static int ft5672_rawshift_pic_test(struct fts_test *tdata, bool *test_result, u8 pic_type);
static int param_init_ft5672(void);

static int get_rawshift_fre_data(struct fts_test *tdata, int *data, u8 fre, u8 frames, bool *valid);
static int fts_rawshift_fre_test(void);
static int fts_rawshift_pic_black_test(void);
static int fts_rawshift_pic_white_test(void);

/*****************************************************************************
* static functions
*****************************************************************************/

static int ft3658_get_rawdata(bool is_raw, int *data_buffer, int byte_num)
{
    int ret = 0;
    int i = 0;
    u8 data_type = 0;
    u8 data_sel = 0;
    u8 fre = 0;
    u8 *data = NULL;

    data = (u8 *)fts_malloc(byte_num * sizeof(u8));
    if (data == NULL) {
        FTS_TEST_SAVE_ERR("raw/diff data buffer malloc fail\n");
        return -ENOMEM;
    }
    /* select rawdata */
    ret = fts_test_write_reg(FT5672_REG_RAWDIFF_SEL, is_raw ? 0x00 : 0x01);
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("set fir fail,ret=%d\n", ret);
        goto restore_reg;
    }
    ret = start_scan();
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("scan fail\n");
        goto restore_reg;
    }
    ret = fts_test_write_reg(FT5672_REG_LINE_ADDR, TEST_RETVAL_AA);
    if (ret < 0)
        FTS_TEST_SAVE_ERR("write line addr fail\n");
    ret = fts_test_read(FT5672_REG_RAWDATA_ADDR, data, byte_num);
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("read mass data fail\n");
        goto restore_reg;
    }
    for (i = 0; i < byte_num; i = i + 2) {
        data_buffer[i >> 1] = (int)(s16)(((short)(data[i] << 8)) | data[i + 1]);
    }
restore_reg:
    ret = fts_test_write_reg(FT5672_REG_FRE_LIST, fre);
    if (ret < 0)
        FTS_TEST_SAVE_ERR("restore 0x0A fail,ret=%d\n", ret);
    ret = fts_test_write_reg(FT5672_REG_DATA_TYPE, data_type);
    if (ret < 0)
        FTS_TEST_SAVE_ERR("restore 0x5B fail,ret=%d\n", ret);
    ret = fts_test_write_reg(FT5672_REG_RAWDIFF_SEL, data_sel);
    if (ret < 0)
        FTS_TEST_SAVE_ERR("restore 0x06 fail,ret=%d\n", ret);
    fts_free_proc(data);
    return ret;
}

static int ft3658_data_dump(int *rawdata, int *differ_data)
{
    int ret = 0;
    struct fts_test *tdata = fts_ftest;

    FTS_TEST_FUNC_ENTER();
    ret = ft3658_get_rawdata(true, rawdata, tdata->node.node_num * 2);
    if (ret) {
        FTS_TEST_ERROR("get rawdata error!");
        goto out;
    }
    ret = ft3658_get_rawdata(false, differ_data, tdata->node.node_num * 2);
    if (ret) {
        FTS_TEST_ERROR("get differ_data error!");
        goto out;
    }
out:
    FTS_TEST_FUNC_EXIT();
    return ret;
}

static void free_item_data(struct fts_test *tdata)
{
    fts_free(tdata->item1_data);
    fts_free(tdata->item2_data);
    fts_free(tdata->item3_data);
    fts_free(tdata->item4_data);
    fts_free(tdata->item5_data);
    fts_free(tdata->item6_data);
    fts_free(tdata->item7_data);
    fts_free(tdata->item8_data);
}

static int malloc_item_data(struct fts_test *tdata)
{
    if (!tdata->item1_data) {
        tdata->item1_data = (int *)fts_malloc(tdata->node.node_num * sizeof(int));
        if (!tdata->item1_data) {
            FTS_TEST_SAVE_ERR("memory malloc fails");
            return -ENOMEM;
        }
    }
    if (!tdata->item2_data) {
        tdata->item2_data = (int *)fts_malloc(tdata->node.node_num * sizeof(int) * 2);
        if (!tdata->item2_data) {
            FTS_TEST_SAVE_ERR("memory malloc fails");
            return -ENOMEM;
        }
    }
    if (!tdata->item3_data) {
        tdata->item3_data = (int *)fts_malloc(tdata->sc_node.node_num * sizeof(int) * 6);
        if (!tdata->item3_data) {
            FTS_TEST_SAVE_ERR("memory malloc fails");
            return -ENOMEM;
        }
    }
    if (!tdata->item4_data) {
        tdata->item4_data = (int *)fts_malloc(tdata->sc_node.node_num * sizeof(int) * 3);
        if (!tdata->item4_data) {
            FTS_TEST_SAVE_ERR("memory malloc fails");
            return -ENOMEM;
        }
    }
    if (!tdata->item5_data) {
        tdata->item5_data = (int *)fts_malloc(tdata->node.node_num * sizeof(int));
        if (!tdata->item5_data) {
            FTS_TEST_SAVE_ERR("memory malloc fails");
            return -ENOMEM;
        }
    }
    if (!tdata->item6_data) {
        tdata->item6_data = (int *)fts_malloc(tdata->node.node_num * sizeof(int));
        if (!tdata->item6_data) {
            FTS_TEST_SAVE_ERR("memory malloc fails");
            return -ENOMEM;
        }
    }
    if (!tdata->item7_data) {
        tdata->item7_data = (int *)fts_malloc(tdata->node.node_num * sizeof(int) * 6);
        if (!tdata->item7_data) {
            FTS_TEST_SAVE_ERR("memory malloc fails");
            return -ENOMEM;
        }
    }
    if (!tdata->item8_data) {
        tdata->item8_data = (int *)fts_malloc(tdata->node.node_num * 15 * sizeof(int));
        if (!tdata->item8_data) {
            FTS_TEST_SAVE_ERR("memory malloc fails");
            return -ENOMEM;
        }
    }
    return 0;
}

static int fts_open_test(void)
{
    int ret = 0;
    struct fts_test *tdata = fts_ftest;
    struct mc_sc_testitem *test_item = &tdata->ic.mc_sc.u.item;
    bool temp_result = false;
    bool test_result = true;

    FTS_TEST_FUNC_ENTER();
    ret = fts_test_read_reg(0x14, &tdata->fre_num);
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("read fre_num fails");
        return ret;
    }
    FTS_TEST_INFO("fre_num:%d", tdata->fre_num);
    ret = malloc_item_data(tdata);
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("memory malloc fails");
        return -ENOMEM;
    }
    /* panel differ test */
    if (true == test_item->panel_differ_test) {
        ret = ft5672_panel_differ_test(tdata, &temp_result);
        if ((ret < 0) || (false == temp_result))
            test_result = false;
    }
    if (test_result == true)
        ret = SELFTEST_PASS;
    else
        ret = SELFTEST_FAIL;
    fts_test_write_reg(FACTORY_REG_NOMAPPING, tdata->mapping);
    FTS_TEST_FUNC_EXIT();
    return ret;
}

static int fts_short_test(void)
{
    int ret = 0;
    struct fts_test *tdata = fts_ftest;
    struct mc_sc_testitem *test_item = &tdata->ic.mc_sc.u.item;
    bool temp_result = false;
    bool test_result = true;

    FTS_TEST_FUNC_ENTER();
    ret = fts_test_read_reg(0x14, &tdata->fre_num);
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("read fre_num fails");
        return ret;
    }
    FTS_TEST_INFO("fre_num:%d", tdata->fre_num);
    ret = malloc_item_data(tdata);
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("memory malloc fails");
        return -ENOMEM;
    }
    /* short test */
    if (true == test_item->short_test) {
        ret = ft5672_short_test(tdata, &temp_result);
        if ((ret < 0) || (false == temp_result))
            test_result = false;
    }
    if (test_result == true)
        ret = SELFTEST_PASS;
    else
        ret = SELFTEST_FAIL;
    fts_test_write_reg(FACTORY_REG_NOMAPPING, tdata->mapping);
    FTS_TEST_FUNC_EXIT();
    return ret;
}

static int fts_spi_test(void)
{
    int ret = 0;
    struct fts_test *tdata = fts_ftest;
    /*struct mc_sc_testitem *test_item = &tdata->ic.mc_sc.u.item;*/
    u8 chip_id[2] = { 0 };
    int cnt = 0;

    FTS_TEST_FUNC_ENTER();
    ret = fts_test_read_reg(0x14, &tdata->fre_num);
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("read fre_num fails");
        return ret;
    }
    FTS_TEST_INFO("fre_num:%d", tdata->fre_num);
    ret = malloc_item_data(tdata);
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("memory malloc fails");
        return -ENOMEM;
    }
    do {
        ret = fts_read_reg(FTS_REG_CHIP_ID, &chip_id[0]);
        ret = fts_read_reg(FTS_REG_CHIP_ID2, &chip_id[1]);
        if ((ret < 0) || (chip_id[0] == 0x0) || (chip_id[1] == 0x0)) {
            cnt++;
            ret = SELFTEST_FAIL;
            msleep(100);
        } else {
            ret = SELFTEST_PASS;
            FTS_TEST_INFO("spi test success, Device id: 0x%02x%02x",
                          chip_id[0], chip_id[1]);
            break;
        }
    } while (cnt < 10);
    fts_test_write_reg(FACTORY_REG_NOMAPPING, tdata->mapping);
    FTS_TEST_FUNC_EXIT();
    return ret;
}

static int get_cb_ft5672(int *cb_buf, int byte_num)
{
    int ret = 0;
    int i = 0;
    s8 cb[SC_NUM_MAX] = { 0 };

    if (byte_num >= SC_NUM_MAX) {
        FTS_TEST_SAVE_ERR("CB byte(%d)>max(%d)", byte_num, SC_NUM_MAX);
        return -EINVAL;
    }

    ret = fts_test_write_reg(FT5672_REG_CB_H_OFF, 0);
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("write cb_h addr offset fail\n");
        return ret;
    }
    ret = fts_test_write_reg(FT5672_REG_CB_OFF, 0);
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("write cb addr offset fail\n");
        return ret;
    }
    ret = fts_test_read(FT5672_REG_CB_ADDR, (u8 *)cb, byte_num);
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("read cb fail\n");
        return ret;
    }

    for (i = 0; i < byte_num; i++) {
        cb_buf[i] = ((s8)cb[i] < 0) ? -(cb[i] & 0x7F) : (cb[i] & 0x7F);
    }

    return 0;
}

static __attribute__((always_inline)) inline int start_scan_ft5672(void)
{
    struct fts_test *tdata = fts_ftest;
    int ret = 0;
    int retry = 0;
    int frames = tdata->ic.mc_sc.thr.basic.noise_framenum;
    u8 state = 0xc0;

    ret = fts_test_write_reg(FT5672_REG_NOISE_STATE, 0xc0);
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("write start scan mode fail\n");
        return ret;
    }

    for (retry = 0; retry < frames; ) {
        sys_delay(18);                                       /* 0x2a0c8 */
        ret = fts_test_read_reg(FT5672_REG_NOISE_STATE, &state);/* 0x2a0d8 */
        if ((ret >= 0) && (state == 0x40))                   /* 0x2a0e4 */
            break;
        retry++;
        FTS_TEST_DBG("reg%x=%x,retry:%d", FT5672_REG_NOISE_STATE,
                     state, retry);                          /* 0x2a0b0-0x2a0bc */
    }
    if (retry >= frames) {
        FTS_TEST_SAVE_ERR("scan timeout\n");                 /* 0x2a150/0x2a168 */
        return -EIO;
    }

    return 0;
}

static int get_noise_ft5672(struct fts_test *tdata, int *noise_data, u8 fre, u8 scan_mode, bool wp)
{
    int ret = 0;

    FTS_TEST_FUNC_ENTER();
    ret = fts_test_write_reg(FT5672_REG_FRE_LIST, fre);          /* 0x2a00c */
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("set frequecy fail,ret=%d\n", ret);
        goto out;
    }
    ret = wait_state_update(TEST_RETVAL_AA);                     /* 0x2a01c */
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("wait state update fail\n");
        goto out;
    }
    if (wp) {                                                    /* 0x2a028 */
        ret = fts_test_write_reg(FT5672_REG_WP_HOLD, 0x01);      /* R0x59<-1 */
        if (ret < 0) {
            FTS_TEST_SAVE_ERR("set 0x59 to 0x01 fail,ret=%d\n", ret);
            goto out;
        }
        sys_delay(18);                                           /* 0x2a03c */
    }
    ret = fts_test_write_reg(FT5672_REG_SCAN_MODE, scan_mode);   /* 0x2a044 R0x1B */
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("set scan mode fail,ret=%d\n", ret);   /* 0x2a238 */
        goto out;
    }
    if (!fts_ftest || !tdata->func) {                            /* 0x2a05c/0x2a064 */
        FTS_TEST_SAVE_ERR("test/func is null\n");
        ret = -EINVAL;
        goto out;
    }
    ret = start_scan_ft5672();
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("start_scan fail,ret=%d\n", ret);      /* 0x2a454/0x2a478 */
        goto out;
    }
    ret = fts_test_write_reg(FT5672_REG_LINE_ADDR, TEST_RETVAL_AA);/* 0x2a0f8 R0x01<-0xAA */
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("write 0x01 fail,ret=%d\n", ret);      /* 0x2a354 */
        goto out;
    }
    ret = read_mass_data(FT5672_REG_NOISE_DATA, tdata->node.node_num * 2, noise_data);
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("read noise fail\n");                  /* 0x2a3b8 */
        goto out;
    }
out:
    return ret;
}

static int get_null_noise(struct fts_test *tdata)
{
	int ret = 0;
	int total = tdata->node.rx_num * tdata->fre_num + 1;
	int *buf = NULL;

	tdata->csv_item_cnt++;                                 /* 0x2a55c/0x2a560 */
	FTS_TEST_INFO("null noise num:%d", total);

	buf = (int *)kmalloc(total * sizeof(int), GFP_KERNEL); /* 0x2a578 sbfiz*4 + __kmalloc(0xdc0) */
	if (!buf) {
		FTS_TEST_ERROR("null_noise malloc fail");
		return 0;
	}

	ret = fts_test_write_reg(FT5672_REG_LINE_ADDR, 0xB0);  /* 0x2a5a4: w0=1 w1=0xb0 */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("write 0x01 fail,ret=%d\n", ret);
		goto out;
	}
	ret = read_mass_data(FT5672_REG_NOISE_DATA, total * 2, buf);  /* 0x2a620: w1=total*2 */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("read null noise fail\n");
		goto out;
	}
	tdata->null_noise_value = buf[0];                      /* 0x2a6a8 str w3,[x20,#0xe8] */
	FTS_TEST_SAVE_INFO("null noise:%d\n", buf[0]);
	print_buffer(buf + 1, tdata->node.rx_num * tdata->fre_num,
		     tdata->node.rx_num);                      /* 0x2a700: x0=buf+4 w1=rx*fre w2=rx_num */
out:
	kfree(buf);                                            /* 0x2a710/0x2a714 */
	return ret;
}

static __attribute__((always_inline)) inline int short_test_ch_to_all(struct fts_test *tdata, int *short_res,
                                u8 *ab_ch, u8 *ab_ch_num, bool *ca_result)
{
    int ret = 0;
    int i = 0;
    int temp = 0;
    int min_cc = tdata->ic.mc_sc.thr.basic.short_cc;
    int ch_num = tdata->sc_node.tx_num + tdata->sc_node.rx_num;
    int byte_num = ch_num * 2;

    FTS_TEST_DBG("short test:channel to all other\n");
    tdata->fail_buf[FT5672_FAILBUF_SHORT].fail_num = 0;

    /*get resistance data*/
    ret = short_get_adc_data_mc(TEST_RETVAL_AA, byte_num, &short_res[0],
                                FACTROY_REG_SHORT2_CA);
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("get weak short data fail,ret:%d\n", ret);  /* 0x28f40 */
        return ret;
    }
    *ca_result = true;
    for (i = 0; i < ch_num; i++) {
        temp = short_res[i];
        if ((27 - ((temp * 32 / 2047) + 5)) == 0) {
            short_res[i] = 50000;
            continue;
        }
        short_res[i] = fts_abs(((temp * 32 / 2047 + 5) * 200) /
                               (27 - ((temp * 32 / 2047) + 5)));
        if (short_res[i] < min_cc) {
            if (tdata->fail_buf[FT5672_FAILBUF_SHORT].fail_num < 1500) {
                int n = tdata->fail_buf[FT5672_FAILBUF_SHORT].fail_num;
                tdata->fail_buf[FT5672_FAILBUF_SHORT].node[n].tx = i;
                tdata->fail_buf[FT5672_FAILBUF_SHORT].node[n].rx = i;
                tdata->fail_buf[FT5672_FAILBUF_SHORT].node[n].val = short_res[i];
                tdata->fail_buf[FT5672_FAILBUF_SHORT].node[n].min = min_cc;
                tdata->fail_buf[FT5672_FAILBUF_SHORT].fail_num++;
            }
            (*ab_ch_num)++;
            ab_ch[*ab_ch_num] = i;
            *ca_result = false;
        }
    }
    if (*ab_ch_num) {
        print_buffer(short_res, ch_num, ch_num);
        ab_ch[0] = *ab_ch_num;
        pr_info("[FTS_TS]ab_ch:");                        /* 0x29118 */
        for (i = 1; i < *ab_ch_num + 1; i++) {
            pr_info("%2d ", ab_ch[i]);                    /* 0x29138 */
        }
        pr_info("\n");                                    /* 0x29164 */
    }
    return 0;
}

static int ft5672_short_test(struct fts_test *tdata, bool *test_result)
{
    int ret = 0;
    int ch_num = 0;
    u8 ab_ch[SC_NUM_MAX + 1] = { 0 };
    u8 ab_ch_num = 0;
    int short_res[SC_NUM_MAX + 1] = { 0 };
    bool ca_result = false;

    FTS_TEST_FUNC_ENTER();
    FTS_TEST_SAVE_INFO("\n============ Test Item: Short Test\n");
    ch_num = tdata->sc_node.tx_num + tdata->sc_node.rx_num;

    if (ch_num >= SC_NUM_MAX) {
        FTS_TEST_SAVE_ERR("sc_node ch_num(%d)>max(%d)", ch_num, SC_NUM_MAX);
        ca_result = false;
        goto test_err;
    }

    ret = enter_factory_mode();
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("enter factory mode fail,ret=%d\n", ret);
        ca_result = false;
        goto test_err;
    }

    /* short is in no-mapping mode */
    ret = mapping_switch(NO_MAPPING);
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("switch no-mapping fail,ret=%d\n", ret);
        ca_result = false;
        goto test_err;
    }

    ret = short_test_ch_to_all(tdata, short_res, ab_ch, &ab_ch_num, &ca_result);
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("short test of channel to all fails\n");/* 0x28fb0 */
        ca_result = false;
        goto test_err;
    }

test_err:
    ret = fts_test_write_reg(FT5672_REG_SHORT2_STATE, 0x03);
    if (ret < 0) {
        FTS_TEST_SAVE_INFO("write short state c3 03 fail");
    }
    sys_delay(50);

    if (ca_result) {
        *test_result = true;
        FTS_TEST_SAVE_INFO("------ short test PASS\n");
    } else {
        *test_result = false;
        FTS_TEST_SAVE_ERR("------ short test NG\n");
        xiaomi_touch_mievent_report_int_common(FT5672_XIAOMI_EVT_SHORT, 0,
                                              "TpShortTestFail", FT5672_XIAOMI_MODULE, ret);
        FTS_TEST_DBG("------ short test NG");
    }
    FTS_TEST_FUNC_EXIT();
    return ret;
}

static int ft5672_panel_differ_test(struct fts_test *tdata, bool *test_result)
{
    int ret = 0;
    bool tmp_result = false;
    int i = 0;
    u8 fre = 0;
    u8 normalize = 0;
    u8 data_type = 0;
    u8 reg_bd = 0;
    int *panel_differ = NULL;
    struct mc_sc_threshold *thr = &tdata->ic.mc_sc.thr;

    FTS_TEST_FUNC_ENTER();
    FTS_TEST_SAVE_INFO("\n============ Test Item: Panel Differ Test\n");
    panel_differ = tdata->item5_data;
    tdata->csv_item_cnt++;

    if (!panel_differ || !thr->panel_differ_min || !thr->panel_differ_max) {
        FTS_TEST_SAVE_ERR("panel_differ_h_min/max is null\n");
        ret = -EINVAL;
        *test_result = false;
        xiaomi_touch_mievent_report_int_common(FT5672_XIAOMI_EVT_PANEL_DIFFER, 0,
                                              "TpOpenTestFail", FT5672_XIAOMI_MODULE, ret);
        FTS_TEST_DBG("------ panel differ test NG");
        FTS_TEST_FUNC_EXIT();
        return ret;
    }

    ret = enter_factory_mode();
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("failed to enter factory mode,ret=%d\n", ret);
        goto out;
    }

    /* panel differ test in mapping mode */
    ret = mapping_switch(MAPPING);
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("switch mapping fail,ret=%d\n", ret);
        goto out;
    }

    /* save origin value */
    ret = fts_test_read_reg(FT5672_REG_FRE_LIST, &fre);
    if (ret) {
        FTS_TEST_SAVE_ERR("read 0x0A fail,ret=%d\n", ret);
        goto test_err;
    }
    ret = fts_test_read_reg(FT5672_REG_RAWDIFF_SEL, &data_type);
    if (ret) {
        FTS_TEST_SAVE_ERR("read 0x5B fail,ret=%d\n", ret);
        goto test_err;
    }
    ret = fts_test_read_reg(FT5672_REG_MODE_BD, &reg_bd);
    if (ret) {
        FTS_TEST_SAVE_ERR("read regBD fail,ret=%d\n", ret);
        goto test_err;
    }
    ret = fts_test_read_reg(FT5672_REG_NORMALIZE, &normalize);
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("read normalize fail,ret=%d\n", ret);
        goto test_err;
    }

    /* set frequecy high */
    ret = fts_test_write_reg(FT5672_REG_FRE_LIST, 0x81);
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("set frequecy fail,ret=%d\n", ret);
        goto restore_reg;
    }
    ret = wait_state_update(TEST_RETVAL_AA);
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("wait state update fail\n");
        goto restore_reg;
    }

    ret = fts_test_write_reg(FT5672_REG_RAWDIFF_SEL, 0x0);
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("set raw type fail,ret=%d\n", ret);
        goto restore_reg;
    }
    ret = fts_test_write_reg(FT5672_REG_MODE_BD, 0x0);
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("set fir fail,ret=%d\n", ret);
        goto restore_reg;
    }
    ret = wait_state_update(TEST_RETVAL_AA);
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("wait state update fail\n");
        goto restore_reg;
    }

    /* set to overall normalize */
    ret = fts_test_write_reg(FT5672_REG_NORMALIZE, 0x00);
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("write normalize fail,ret=%d\n", ret);
        goto restore_reg;
    }

    /* get rawdata */
    for (i = 0; i < 3; i++) {
        ret = get_rawdata(panel_differ);
        if (ret < 0) {
            FTS_TEST_SAVE_ERR("get rawdata fail\n");
            goto restore_reg;
        }
    }

    tdata->panel_differ_max = 0;
    tdata->panel_differ_min = 0xFFFF;
    for (i = 0; i < tdata->node.node_num; i++) {
        panel_differ[i] = panel_differ[i] / 10;
        if (panel_differ[i] > tdata->panel_differ_max)
            tdata->panel_differ_max = panel_differ[i];
        if (panel_differ[i] < tdata->panel_differ_min)
            tdata->panel_differ_min = panel_differ[i];
    }

    /* show test data */
    show_data(panel_differ, false);

    /* compare */
    tmp_result = compare_array_new(&tdata->fail_buf[FT5672_FAILBUF_PANEL_DIFFER], panel_differ,
                                   thr->panel_differ_min,
                                   thr->panel_differ_max,
                                   false);

restore_reg:
    /* set the origin value */
    ret = fts_test_write_reg(FT5672_REG_FRE_LIST, fre);
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("restore 0x0A fail,ret=%d\n", ret);
    }
    ret = wait_state_update(TEST_RETVAL_AA);
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("wait state update fail\n");
    }
    ret = fts_test_write_reg(FT5672_REG_RAWDIFF_SEL, data_type);
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("set raw type fail,ret=%d\n", ret);
    }
    ret = fts_test_write_reg(FT5672_REG_MODE_BD, reg_bd);
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("restore 0xBD fail,ret=%d\n", ret);
    }
    ret = wait_state_update(TEST_RETVAL_AA);
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("wait state update fail\n");
    }
    ret = fts_test_write_reg(FT5672_REG_NORMALIZE, normalize);
    if (ret < 0) {
        FTS_TEST_SAVE_ERR("restore normalize fail,ret=%d\n", ret);
    }

test_err:
out:
    /* result */
    if (tmp_result) {
        *test_result = true;
        FTS_TEST_SAVE_INFO("------ panel differ test PASS\n");
    } else {
        *test_result = false;
        FTS_TEST_SAVE_ERR("------ panel differ test NG\n");
    }

    FTS_TEST_FUNC_EXIT();
    return ret;
}

static int ft5672_rawshift_pic_test(struct fts_test *tdata, bool *test_result, u8 pic_type)
{
    int ret = 0;
    int i = 0;
    bool black_ok = false;
    bool white_ok = false;
    bool pic_ok = false;
    int *black_data = tdata->rawshift_pic_black_data;
    int *white_data = tdata->rawshift_pic_white_data;
    int *pic_differ = tdata->rawshift_pic_differ_data;
    struct mc_sc_threshold *thr = &tdata->ic.mc_sc.thr;
    u8 frames = thr->basic.rawshift_pic_frames;

    FTS_TEST_FUNC_ENTER();
    FTS_TEST_SAVE_INFO("\n============ Test Item: RawShift PIC Test\n");
    tdata->csv_item_cnt++;

    if (!thr->basic.rawshift_pic || !thr->basic.rawshift_pic_threshold) {
        FTS_TEST_SAVE_ERR("rawshift_pic_data/rawshift_pic/rawshift_pic_threshold is null\n");
        pic_ok = false;
        goto verdict;
    }

    ret = enter_factory_mode();

    if (0 == pic_type) {               /* black */
        tdata->rawshift_result_mask = 0;
        black_ok = true;
        ret = get_rawshift_fre_data(tdata, black_data, 0x81, frames, &black_ok);
        if (ret < 0) {
            pic_ok = false;
            goto verdict;
        }
        tdata->rawshift_result_mask |= 0x01;
        show_data(black_data, false);
        pic_ok = false;
        if (tdata->rawshift_result_mask != 0x03)
            goto verdict;
    } else {                           /* white */
        ret = get_rawshift_fre_data(tdata, white_data, 0x81, frames, &white_ok);
        if (ret < 0) {
            pic_ok = false;
            goto verdict;
        }
        tdata->rawshift_result_mask |= 0x02;
        show_data(white_data, false);
        pic_ok = false;
        if (tdata->rawshift_result_mask != 0x03)
            goto verdict;
    }

    tdata->rawshift_result_mask = 0x07;
    tdata->rawshift_black_max = 0;
    tdata->rawshift_black_min = 0xFFFF;
    tdata->rawshift_white_max = 0;
    tdata->rawshift_white_min = 0xFFFF;
    tdata->rawshift_differ_max = 0;
    tdata->rawshift_differ_min = 0xFFFF;

    for (i = 0; i < tdata->node.node_num; i++)
        pic_differ[i] = fts_abs(black_data[i] - white_data[i]);
    show_data(pic_differ, false);
    pic_ok = compare_data_new(&tdata->fail_buf[FT5672_FAILBUF_RAWSHIFT_PIC], pic_differ, 0,
                              thr->basic.rawshift_pic_threshold, 0, 0, false);
    for (i = 0; i < tdata->node.node_num; i++) {
        if (pic_differ[i] > tdata->rawshift_differ_max)
            tdata->rawshift_differ_max = pic_differ[i];
        if (black_data[i] > tdata->rawshift_black_max)
            tdata->rawshift_black_max = black_data[i];
        if (white_data[i] > tdata->rawshift_white_max)
            tdata->rawshift_white_max = white_data[i];
        if (pic_differ[i] < tdata->rawshift_differ_min)
            tdata->rawshift_differ_min = pic_differ[i];
        if (black_data[i] < tdata->rawshift_black_min)
            tdata->rawshift_black_min = black_data[i];
        if (white_data[i] < tdata->rawshift_white_min)
            tdata->rawshift_white_min = white_data[i];
    }

verdict:
    if (tdata->rawshift_result_mask & 0x04) {
        if (pic_ok) {
            *test_result = true;
            FTS_TEST_SAVE_INFO("rawshift pic is OK\n");
			FTS_TEST_INFO("rawshift pic is OK\n");
        } else {
            *test_result = false;
            FTS_TEST_SAVE_INFO("rawshift pic is NG\n");
			FTS_TEST_INFO("rawshift pic is NG\n");
        }
    } else if (pic_type) {
        if (white_ok) {
            *test_result = true;
            FTS_TEST_SAVE_INFO("rawshift pic white is OK\n");
			FTS_TEST_INFO("rawshift pic white is OK\n");
        } else {
            *test_result = false;
            FTS_TEST_SAVE_INFO("rawshift pic white is NG\n");
			FTS_TEST_INFO("rawshift pic white is NG\n");
        }
    } else {
        if (black_ok) {
            *test_result = true;
            FTS_TEST_SAVE_INFO("rawshift pic black is OK\n");
			FTS_TEST_INFO("rawshift pic black is OK\n");
        } else {
            *test_result = false;
            FTS_TEST_SAVE_INFO("rawshift pic black is NG\n");
			FTS_TEST_INFO("rawshift pic black is NG\n");
        }
    }
    FTS_TEST_FUNC_EXIT();              /* [TODO-VERIFY] __LINE__ */
    return ret;
}

static int param_init_ft5672(void)
{
    struct mc_sc_threshold *thr = &fts_ftest->ic.mc_sc.thr;

    get_keyword_value("Basic_Threshold", "SCapCbTest_ON_Global_Cb_Min", &thr->basic.scap_cb_on_gcb_min);
    get_keyword_value("Basic_Threshold", "SCapCbTest_ON_Global_Cb_Max", &thr->basic.scap_cb_on_gcb_max);
    get_keyword_value("Basic_Threshold", "SCapCbTest_OFF_Global_Cb_Min", &thr->basic.scap_cb_off_gcb_min);
    get_keyword_value("Basic_Threshold", "SCapCbTest_OFF_Global_Cb_Max", &thr->basic.scap_cb_off_gcb_max);
    get_keyword_value("Basic_Threshold", "SCapCbTest_High_Global_Cb_Min", &thr->basic.scap_cb_hi_gcb_min);
    get_keyword_value("Basic_Threshold", "SCapCbTest_High_Global_Cb_Max", &thr->basic.scap_cb_hi_gcb_max);
    FTS_TEST_INFO("GCB,On(%d,%d),Off(%d,%d),High(%d,%d)",
                  thr->basic.scap_cb_on_gcb_min, thr->basic.scap_cb_on_gcb_max,
                  thr->basic.scap_cb_off_gcb_min, thr->basic.scap_cb_off_gcb_max,
                  thr->basic.scap_cb_hi_gcb_min, thr->basic.scap_cb_hi_gcb_max);

    get_keyword_value("Basic_Threshold", "SCapCbTest_ON_Cf_Cb_Min", &thr->basic.scap_cb_on_cf_min);
    get_keyword_value("Basic_Threshold", "SCapCbTest_ON_Cf_Cb_Max", &thr->basic.scap_cb_on_cf_max);
    get_keyword_value("Basic_Threshold", "SCapCbTest_OFF_Cf_Cb_Min", &thr->basic.scap_cb_off_cf_min);
    get_keyword_value("Basic_Threshold", "SCapCbTest_OFF_Cf_Cb_Max", &thr->basic.scap_cb_off_cf_max);
    get_keyword_value("Basic_Threshold", "SCapCbTest_High_Cf_Cb_Min", &thr->basic.scap_cb_hi_cf_min);
    get_keyword_value("Basic_Threshold", "SCapCbTest_High_Cf_Cb_Max", &thr->basic.scap_cb_hi_cf_max);

    get_keyword_value("Basic_Threshold", "NoiseTest_Max", &thr->basic.noise_max);
    get_keyword_value("Basic_Threshold", "NoiseTest_Frames", &thr->basic.noise_framenum);
    get_keyword_value("Basic_Threshold", "NoiseTest_FwNoiseMode", &thr->basic.noise_mode);
    get_keyword_value("Basic_Threshold", "Polling_Frequency", &thr->basic.noise_polling);
    FTS_TEST_INFO("noise_max:%d,frame_num:%d,noise_mode:%d,polling:%d",
                  thr->basic.noise_max, thr->basic.noise_framenum,
                  thr->basic.noise_mode, thr->basic.noise_polling);

    get_keyword_value("Basic_Threshold", "RawShift_PIC", &thr->basic.rawshift_pic);
    get_keyword_value("Basic_Threshold", "RawShift_PIC_Frames", &thr->basic.rawshift_pic_frames);
    get_keyword_value("Basic_Threshold", "RawShift_PIC_Threshold", &thr->basic.rawshift_pic_threshold);

    get_keyword_value("Basic_Threshold", "Auxiliary_Fre_Noise_Test_Scan_Mode", &thr->basic.auxiliary_fre_noise_scan_mode);
    get_keyword_value("Basic_Threshold", "Auxiliary_Fre_Noise_Test_Frames", &thr->basic.auxiliary_fre_noise_framenum);
    get_keyword_value("Basic_Threshold", "Auxiliary_Fre_Noise_Test_Fre0", &thr->basic.auxiliary_fre_noise_test_fre0);
    get_keyword_value("Basic_Threshold", "Auxiliary_Fre_Noise_Test_Fre0_Threshold", &thr->basic.auxiliary_fre_noise_test_fre0_threshold);
    get_keyword_value("Basic_Threshold", "Auxiliary_Fre_Noise_Test_Fre1", &thr->basic.auxiliary_fre_noise_test_fre1);
    get_keyword_value("Basic_Threshold", "Auxiliary_Fre_Noise_Test_Fre1_Threshold", &thr->basic.auxiliary_fre_noise_test_fre1_threshold);
    get_keyword_value("Basic_Threshold", "Auxiliary_Fre_Noise_Test_Fre2", &thr->basic.auxiliary_fre_noise_test_fre2);
    get_keyword_value("Basic_Threshold", "Auxiliary_Fre_Noise_Test_Fre2_Threshold", &thr->basic.auxiliary_fre_noise_test_fre2_threshold);
    get_keyword_value("Basic_Threshold", "Auxiliary_Fre_Noise_Test_Fre3", &thr->basic.auxiliary_fre_noise_test_fre3);
    get_keyword_value("Basic_Threshold", "Auxiliary_Fre_Noise_Test_Fre3_Threshold", &thr->basic.auxiliary_fre_noise_test_fre3_threshold);
    get_keyword_value("Basic_Threshold", "Auxiliary_Fre_Noise_Test_Fre4", &thr->basic.auxiliary_fre_noise_test_fre4);
    get_keyword_value("Basic_Threshold", "Auxiliary_Fre_Noise_Test_Fre4_Threshold", &thr->basic.auxiliary_fre_noise_test_fre4_threshold);
    get_keyword_value("Basic_Threshold", "Auxiliary_Fre_Noise_Test_Fre5", &thr->basic.auxiliary_fre_noise_test_fre5);
    get_keyword_value("Basic_Threshold", "Auxiliary_Fre_Noise_Test_Fre5_Threshold", &thr->basic.auxiliary_fre_noise_test_fre5_threshold);

    get_keyword_value("Basic_Threshold", "Jump_Fre_Noise_Test_Scan_Mode", &thr->basic.jump_fre_noise_scan_mode);
    get_keyword_value("Basic_Threshold", "Jump_Fre_Noise_Test_Frames", &thr->basic.jump_fre_noise_framenum);
    get_keyword_value("Basic_Threshold", "Jump_Fre_Noise_Test_Fre0", &thr->basic.jump_fre_noise_test_fre0);
    get_keyword_value("Basic_Threshold", "Jump_Fre_Noise_Test_Fre1", &thr->basic.jump_fre_noise_test_fre1);
    get_keyword_value("Basic_Threshold", "Jump_Fre_Noise_Test_Fre2", &thr->basic.jump_fre_noise_test_fre2);
    get_keyword_value("Basic_Threshold", "Jump_Fre_Noise_Test_Fre3", &thr->basic.jump_fre_noise_test_fre3);
    get_keyword_value("Basic_Threshold", "Jump_Fre_Noise_Test_Fre4", &thr->basic.jump_fre_noise_test_fre4);
    get_keyword_value("Basic_Threshold", "Jump_Fre_Noise_Test_Fre5", &thr->basic.jump_fre_noise_test_fre5);
    get_keyword_value("Basic_Threshold", "Jump_Fre_Noise_Test_Fre01_Threshold", &thr->basic.jump_fre_noise_test_fre01_threshold);
    get_keyword_value("Basic_Threshold", "Jump_Fre_Noise_Test_Fre02_Threshold", &thr->basic.jump_fre_noise_test_fre02_threshold);
    get_keyword_value("Basic_Threshold", "Jump_Fre_Noise_Test_Fre03_Threshold", &thr->basic.jump_fre_noise_test_fre03_threshold);
    get_keyword_value("Basic_Threshold", "Jump_Fre_Noise_Test_Fre04_Threshold", &thr->basic.jump_fre_noise_test_fre04_threshold);
    get_keyword_value("Basic_Threshold", "Jump_Fre_Noise_Test_Fre05_Threshold", &thr->basic.jump_fre_noise_test_fre05_threshold);
    get_keyword_value("Basic_Threshold", "Jump_Fre_Noise_Test_Fre12_Threshold", &thr->basic.jump_fre_noise_test_fre12_threshold);
    get_keyword_value("Basic_Threshold", "Jump_Fre_Noise_Test_Fre13_Threshold", &thr->basic.jump_fre_noise_test_fre13_threshold);
    get_keyword_value("Basic_Threshold", "Jump_Fre_Noise_Test_Fre14_Threshold", &thr->basic.jump_fre_noise_test_fre14_threshold);
    get_keyword_value("Basic_Threshold", "Jump_Fre_Noise_Test_Fre15_Threshold", &thr->basic.jump_fre_noise_test_fre15_threshold);
    get_keyword_value("Basic_Threshold", "Jump_Fre_Noise_Test_Fre23_Threshold", &thr->basic.jump_fre_noise_test_fre23_threshold);
    get_keyword_value("Basic_Threshold", "Jump_Fre_Noise_Test_Fre24_Threshold", &thr->basic.jump_fre_noise_test_fre24_threshold);
    get_keyword_value("Basic_Threshold", "Jump_Fre_Noise_Test_Fre25_Threshold", &thr->basic.jump_fre_noise_test_fre25_threshold);
    get_keyword_value("Basic_Threshold", "Jump_Fre_Noise_Test_Fre34_Threshold", &thr->basic.jump_fre_noise_test_fre34_threshold);
    get_keyword_value("Basic_Threshold", "Jump_Fre_Noise_Test_Fre35_Threshold", &thr->basic.jump_fre_noise_test_fre35_threshold);
    get_keyword_value("Basic_Threshold", "Jump_Fre_Noise_Test_Fre45_Threshold", &thr->basic.jump_fre_noise_test_fre45_threshold);

    return 0;
}

bool compare_data_new(struct fts_test_fail_buf *out, int *data,
		      int min, int max, int min_vk, int max_vk, bool key)
{
	int i = 0;
	bool result = true;
	struct fts_test *tdata = fts_ftest;
	int rx = tdata->node.rx_num;
	int node_va = tdata->node.node_num - tdata->node.key_num;

	if (!data || !tdata->node_valid) {	/* 135a4 / 135a8 */
		FTS_TEST_SAVE_ERR("data/node_valid is null\n");
		return false;
	}

	out->fail_num = 0;

	for (i = 0; i < node_va; i++) {
		if (0 == tdata->node_valid[i])
			continue;

		if ((data[i] < min) || (data[i] > max)) {
			FTS_TEST_SAVE_ERR("test fail,node(%4d,%4d)=%5d,range=(%5d,%5d)\n",
					  i / rx + 1, i % rx + 1,
					  data[i], min, max);
			out->node[out->fail_num].tx = i / rx + 1;
			out->node[out->fail_num].rx = i % rx + 1;
			out->node[out->fail_num].val = data[i];
			out->node[out->fail_num].min = min;
			out->node[out->fail_num].max = max;
			out->fail_num++;
			result = false;
		}
	}

	if (key) {
		for (i = node_va; i < tdata->node.node_num; i++) {
			if (0 == tdata->node_valid[i])
				continue;

			if ((data[i] < min_vk) || (data[i] > max_vk)) {
				FTS_TEST_SAVE_ERR("test fail,node(%4d,%4d)=%5d,range=(%5d,%5d)\n",
						  i / rx + 1, i % rx + 1,
						  data[i], min_vk, max_vk);
				result = false;
			}
		}
	}

	return result;
}

bool compare_array_new(struct fts_test_fail_buf *out, int *data,
		       int *min, int *max, bool key)
{
	int i = 0;
	bool result = true;
	struct fts_test *tdata = fts_ftest;
	int rx = tdata->node.rx_num;
	int node_num = tdata->node.node_num;

	if (!data || !min || !max || !tdata->node_valid) {
		FTS_TEST_SAVE_ERR("data/min/max/node_valid is null\n");
		return false;
	}

	if (!key)
		node_num -= tdata->node.key_num;

	out->fail_num = 0;

	for (i = 0; i < node_num; i++) {
		if (0 == tdata->node_valid[i])
			continue;

		if ((data[i] < min[i]) || (data[i] > max[i])) {
			FTS_TEST_SAVE_ERR("test fail,node(%4d,%4d)=%5d,range=(%5d,%5d)\n",
					  i / rx + 1, i % rx + 1,
					  data[i], min[i], max[i]);
			out->node[out->fail_num].tx = i / rx + 1;
			out->node[out->fail_num].rx = i % rx + 1;
			out->node[out->fail_num].val = data[i];
			out->node[out->fail_num].min = min[i];
			out->node[out->fail_num].max = max[i];
			out->fail_num++;
			result = false;
		}
	}

	return result;
}

// SPDX-License-Identifier: GPL-2.0

static __attribute__((always_inline)) inline int ft5672_read_lockdown(void)
{
	struct fts_test *tdata = fts_ftest;
	int ret = 0;
	u8 regval[32] = { 0 };
	u8 i = 0;

	FTS_TEST_FUNC_ENTER();

	for (i = 0; i < 3; i++) {
		ret = fts_test_write_reg(0xfc, 0xaa);		/* 0x21534/0x2158c/0x215dc */
		msleep(5);					/* 0x21544 */
		ret = fts_test_write_reg(0xfc, 0x55);		/* 0x21550 */
		msleep(80);					/* 0x21558 */
		ret = fts_test_read(0x90, regval, 2);		/* 0x21568 / 0x215b8 / 0x21608 */
		if (regval[0] == 0x00 || regval[0] == 0xef || regval[0] == 0xff)
			break;
	}
	FTS_TEST_INFO("read boot id: val[0x%x%x]", regval[0], regval[1]);	/* 0x21624-0x21638 */

	regval[0] = 0x01;					/* sturh w8=0xf801 */
	regval[1] = 0xf8;
	regval[2] = 0x00;
	ret = fts_test_write(0xac, regval, 3);			/* 0x21654 */
	if (ret < 0) {
		FTS_TEST_ERROR("set read addr fail!!!");
		goto read_0x90;					/* → 0x21714/0x21760/0x217ac */
	}
	msleep(5);						/* 0x216f4/0x218a8/0x218d0 */
	ret = fts_test_read(0x03, regval, 8);			/* 0x21704 */
	if (ret < 0) {
		FTS_TEST_ERROR("read lockdown info fail!!!");
		goto read_0x90;
	}
	memcpy(&tdata->lockdown_info[0], regval, 8);		/* 0x218fc: str x8,[x20,#0x1158] */
	FTS_TEST_SAVE_INFO("------ read lockdown PASS\n\n");	/* 0x21928 */
	return 0;

read_0x90:
	fts_test_write_reg(0xfc, 0xaa);
	msleep(5);
	fts_test_write_reg(0xfc, 0x55);
	msleep(80);
	fts_test_read(0x90, regval, 2);
	FTS_TEST_ERROR("read 0x90 fail!!!");
	FTS_TEST_SAVE_ERR("------ read lockdown NG\n");
	return -EIO;
}

static __attribute__((always_inline)) inline bool ft5672_ex_rst_test(struct fts_test *tdata, bool *test_result)
{
	int ret = 0;
	u8 value_1 = 0;
	u8 value_2 = 0;
	u8 value_3 = 0;
	int retry = 25;			/* 0x21350: mov w21,#0x19 */
	bool tmp_result = false;

	FTS_TEST_FUNC_ENTER();
	FTS_TEST_SAVE_INFO("\n============ Test Item: RST Test\n");	/* 0x21200 */
	enter_work_mode();						/* 0x21250 */

	ret = fts_test_read_reg(0xad, &value_1);			/* 0x2125c */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("value_1 read reg 0xad fail,ret=%d\n", ret);/* 0x2128c */
		tmp_result = false;
		goto out;
	}
	ret = fts_test_write_reg(0xad, (u8)(value_1 + 1));		/* 0x212c8 */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("write reg 0xad fail,ret=%d\n", ret);	/* 0x212f8 */
		tmp_result = false;
		goto out;
	}

	fts_reset_proc(50);						/* 0x21340/0x21344 */
	msleep(50);							/* 0x21348 */

	do {
		ret = enter_factory_mode();				/* 0x21358 */
		if (ret == 0)
			break;
		ret = fts_test_read_reg(0x9f, &value_2);		/* 0x21370 */
		if (ret < 0) {
			FTS_TEST_SAVE_ERR("value_2 read reg 0x9f fail,ret=%d\n", ret);/*0x213c0*/
			tmp_result = false;
			goto out;
		}
		msleep(20);						/* 0x2137c */
	} while ((value_2 == 0x83 || value_2 == 0x72) && --retry);	/* 0x21384-0x21394 */

	enter_work_mode();						/* 0x213f0 */
	ret = fts_test_read_reg(0xad, &value_3);			/* 0x213fc */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("after read reg 0xad fail,ret=%d\n", ret);/* 0x2142c */
		tmp_result = false;
		goto out;
	}
	FTS_TEST_INFO("value_1 = %x, value_3 = %x\n", value_1, value_3);	/* 0x21964-0x2197c */
	if (value_1 == value_3) {					/* 0x21988 cmp */
		tmp_result = true;
		fts_test_write_reg(0xad, value_1);			/* 0x21990/0x21998 */
		*test_result = tmp_result;
		return tmp_result;
	}
	tmp_result = false;
	FTS_TEST_SAVE_ERR("value_befor = %x, value_after = %x\n",
			  value_1, value_3);

out:
	fts_test_write_reg(0xad, value_1);				/* 0x21468 */
	*test_result = tmp_result;
	return tmp_result;
}

static __attribute__((always_inline)) inline int ft5672_rst_test(struct fts_test *tdata, bool *test_result)
{
	bool tmp_result = false;
	int ret = 0;

	ret = ft5672_ex_rst_test(tdata, &tmp_result);
	if (tmp_result) {
		*test_result = true;
		FTS_TEST_SAVE_INFO("------ RST test PASS\n");		/* 0x219e4 */
	} else {
		*test_result = false;
		FTS_TEST_SAVE_ERR("------ RST test NG\n");		/* 0x214d4 */
	}
	fts_test_write_reg(0x54, tdata->mapping);
	return ret;
}

static __attribute__((always_inline)) inline int scap_cb_ccbypass(struct fts_test *tdata, int *scap_cb, bool *result)
{
	int ret = 0;
	int i = 0, n = 0;
	int mode_off = 0;
	int val = 0;
	u8 wc_sel = 0, hc_sel = 0;
	u8 gcb_rx = 0, gcb_tx = 0;
	bool tx_check = false, rx_check = false;
	bool tmp_on = false, tmp_off = false, tmp_hi = true;
	int *cb_base = NULL;
	struct mc_sc_threshold *thr = &tdata->ic.mc_sc.thr;

	*result = false;
	FTS_TEST_FUNC_ENTER();					/* 0x1ed2c */
	if (!thr->scap_cb_on_min || !thr->scap_cb_on_max ||
	    !thr->scap_cb_off_min || !thr->scap_cb_off_max ||
	    !thr->scap_cb_hi_min || !thr->scap_cb_hi_max) {
		FTS_TEST_SAVE_ERR("scap_cb_on/off/hi_min/max is null\n");/* 0x1ed9c */
		return -EINVAL;					/* w22=-0x16 */
	}
	ret = fts_test_read_reg(FACTORY_REG_WC_SEL, &wc_sel);	/* 0x1ff78 reg 0x09 */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("read water_channel_sel fail,ret=%d\n", ret);/* 0x1ffac */
		return ret;
	}
	ret = fts_test_read_reg(FACTORY_REG_HC_SEL, &hc_sel);	/* 0x201b4 reg 0x0f */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("read high_channel_sel fail,ret=%d\n", ret);/* 0x201ec */
		return ret;
	}

	tdata->scap_cb_on_result_max = 0;			/* +0x1178 */
	tdata->scap_cb_on_result_min = 0xffff;			/* +0x117c */
	tdata->scap_cb_off_result_max = 0;			/* +0x1180 */
	tdata->scap_cb_off_result_min = 0xffff;			/* +0x1184 */

	tmp_on = true;						/* 0x2062c [sp+0x38]=1 */
	if (thr->basic.scap_cb_wp_on_check && get_fw_wp(wc_sel, WATER_PROOF_ON)) {
		tdata->csv_item_cnt += 2;			/* 0x20644 +0xc0 +=2 */
		tdata->csv_item_scb |= 0x01;			/* 0x20654 +0xc4 |= 1 */
		mode_off = 0;					/* 0x20638 [sp+0x30]=0 */
		cb_base = scap_cb;
		ret = fts_test_write_reg(FACTORY_REG_MC_SC_MODE, 1);/* 0x2065c 0x44<-1 */
		if (ret < 0) {
			FTS_TEST_SAVE_ERR("set mc_sc mode fail\n");/* 0x23b9c */
			return ret;
		}
		ret = wait_state_update(TEST_RETVAL_AA);	/* 0x20668 */
		if (ret < 0) {
			FTS_TEST_SAVE_ERR("wait state update fail\n");/* 0x23c00 */
			return ret;
		}
		ret = get_cb_ft5672(cb_base, tdata->sc_node.node_num);/* 0x20678 */
		if (ret < 0) {
			FTS_TEST_SAVE_ERR("read sc_cb fail,ret=%d\n", ret);/* 0x23c84 */
			return ret;
		}
		ret = fts_test_read_reg(0xbe, &gcb_rx);		/* 0x20688 GCB_RX */
		if (ret < 0) {
			FTS_TEST_SAVE_ERR("read GCB_RX fail,ret=%d\n", ret);/* 0x23e04 */
			return ret;
		}
		ret = fts_test_read_reg(0xbc, &gcb_tx);		/* 0x20698 GCB_TX */
		if (ret < 0) {
			FTS_TEST_SAVE_ERR("read GCB_TX fail,ret=%d\n", ret);/* 0x23f44 */
			return ret;
		}
		cb_base[tdata->sc_node.node_num] = gcb_rx;
		cb_base[tdata->sc_node.node_num + tdata->sc_node.rx_num] = gcb_tx;
		FTS_TEST_SAVE_INFO("scap_cb in waterproof on mode:\n");/* 0x206dc SAVE_INFO */
		show_data_mc_sc(cb_base);			/* 0x20724 */
		FTS_TEST_SAVE_INFO("GCB RX:%d,TX:%d\n", gcb_rx, gcb_tx);/* 0x20748+0x20774 */
		tx_check = get_fw_wp(wc_sel, WATER_PROOF_ON_TX);/* 0x20790 */
		rx_check = get_fw_wp(wc_sel, WATER_PROOF_ON_RX);/* 0x207a4 */
		tdata->fail_buf[4].fail_num = 0;		/* 0x207b8 fail_buf[4] */
		if (tdata->sc_node.node_num >= 1) {		/* 0x207b0 */
			for (i = 0; i < tdata->sc_node.node_num; i++) {
				if (0 == tdata->node_valid_sc[i])/* 0x232b4 */
					continue;
				if (rx_check && (i < tdata->sc_node.rx_num))
					val = cb_base[i];
				else if (tx_check && (i >= tdata->sc_node.rx_num))
					val = cb_base[i];
				else
					continue;		/* 0x232d0/0x232a4 */
				if (val > tdata->scap_cb_on_result_max)
					tdata->scap_cb_on_result_max = val;/* 0x232e8 */
				if (val < tdata->scap_cb_on_result_min)
					tdata->scap_cb_on_result_min = val;/* 0x232fc */
				if ((val < thr->scap_cb_on_min[i]) ||
				    (val > thr->scap_cb_on_max[i])) {/* +0x2f0/+0x2f8 */
					FTS_TEST_SAVE_ERR("test fail,CH%d=%5d,range=(%5d,%5d)\n",
						i + 1, val,
						thr->scap_cb_on_min[i],
						thr->scap_cb_on_max[i]);/* 0x23360 */
					if (tdata->fail_buf[4].fail_num < 1500) {/* 0x23254 */
						n = tdata->fail_buf[4].fail_num;
						tdata->fail_buf[4].node[n].tx = i + 1;
						tdata->fail_buf[4].node[n].val = val;
						tdata->fail_buf[4].node[n].min = thr->scap_cb_on_min[i];
						tdata->fail_buf[4].node[n].max = thr->scap_cb_on_max[i];
						tdata->fail_buf[4].fail_num++;
					}
					tmp_on = false;		/* 0x23274 */
				}
			}
		}
		if (rx_check &&
		    !((gcb_rx >= thr->basic.scap_cb_on_gcb_min) &&
		      (gcb_rx <= thr->basic.scap_cb_on_gcb_max))) {/* +0x1a0/+0x1a4 */
			FTS_TEST_SAVE_ERR("test fail,gcb_rx:%5d,range=(%5d,%5d)\n",
				gcb_rx, thr->basic.scap_cb_on_gcb_min,
				thr->basic.scap_cb_on_gcb_max);	/* 0x23578 */
			tmp_on = false;
		}
		if (tx_check &&
		    !((gcb_tx >= thr->basic.scap_cb_on_gcb_min) &&
		      (gcb_tx <= thr->basic.scap_cb_on_gcb_max))) {
			FTS_TEST_SAVE_ERR("test fail,gcb_tx:%5d,range=(%5d,%5d)\n",
				gcb_tx, thr->basic.scap_cb_on_gcb_min,
				thr->basic.scap_cb_on_gcb_max);	/* 0x23610 */
			tmp_on = false;
		}
		mode_off = tdata->sc_node.node_num * 2;		/* 0x23660-0x23668 */
	}

	tmp_off = true;						/* 0x2367c [sp+0x28]=1 */
	if (thr->basic.scap_cb_wp_off_check && get_fw_wp(wc_sel, WATER_PROOF_OFF)) {
		tdata->csv_item_cnt += 2;			/* 0x2368c */
		tdata->csv_item_scb |= 0x02;			/* 0x2369c |= 2 */
		cb_base = scap_cb + mode_off;			/* 0x236c0 x23 = x20+[sp+0x30]*4 */
		ret = fts_test_write_reg(FACTORY_REG_MC_SC_MODE, 0);/* 0x236a4 0x44<-0 */
		if (ret < 0) {
			FTS_TEST_SAVE_ERR("set mc_sc mode fail\n");
			return ret;
		}
		ret = wait_state_update(TEST_RETVAL_AA);	/* 0x236b0 */
		if (ret < 0) {
			FTS_TEST_SAVE_ERR("wait state update fail\n");
			return ret;
		}
		ret = get_cb_ft5672(cb_base, tdata->sc_node.node_num);/* 0x236c8 */
		if (ret < 0) {
			FTS_TEST_SAVE_ERR("read sc_cb fail,ret=%d\n", ret);
			return ret;
		}
		ret = fts_test_read_reg(0xbe, &gcb_rx);		/* 0x236d8 */
		if (ret < 0) {
			FTS_TEST_SAVE_ERR("read GCB_RX fail,ret=%d\n", ret);
			return ret;
		}
		ret = fts_test_read_reg(0xbc, &gcb_tx);		/* 0x236e8 */
		if (ret < 0) {
			FTS_TEST_SAVE_ERR("read GCB_TX fail,ret=%d\n", ret);
			return ret;
		}
		cb_base[tdata->sc_node.node_num] = gcb_rx;	/* 0x236f0-0x236f8 */
		cb_base[tdata->sc_node.node_num + tdata->sc_node.rx_num] = gcb_tx;
		FTS_TEST_SAVE_INFO("scap_cb in waterproof off mode:\n");/* 0x2372c */
		show_data_mc_sc(cb_base);			/* 0x23778 */
		FTS_TEST_SAVE_INFO("GCB RX:%d,TX:%d\n", gcb_rx, gcb_tx);/* 0x2379c+0x237c8 */
		tx_check = get_fw_wp(wc_sel, WATER_PROOF_OFF_TX);/* 0x237e4 */
		rx_check = get_fw_wp(wc_sel, WATER_PROOF_OFF_RX);/* 0x237f8 */
		tdata->fail_buf[5].fail_num = 0;		/* 0x2380c fail_buf[5]=0x25cc4 */
		if (tdata->sc_node.node_num >= 1) {		/* 0x23804 */
			for (i = 0; i < tdata->sc_node.node_num; i++) {
				if (0 == tdata->node_valid_sc[i])/* 0x238bc */
					continue;
				if (rx_check && (i < tdata->sc_node.rx_num))
					val = cb_base[i];
				else if (tx_check && (i >= tdata->sc_node.rx_num))
					val = cb_base[i];
				else
					continue;
				if (val > tdata->scap_cb_off_result_max)
					tdata->scap_cb_off_result_max = val;/* 0x238f0 */
				if (val < tdata->scap_cb_off_result_min)
					tdata->scap_cb_off_result_min = val;/* 0x23904 */
				if ((val < thr->scap_cb_off_min[i]) ||
				    (val > thr->scap_cb_off_max[i])) {/* +0x2e0/+0x2e8 */
					FTS_TEST_SAVE_ERR("test fail,CH%d=%5d,range=(%5d,%5d)\n",
						i + 1, val,
						thr->scap_cb_off_min[i],
						thr->scap_cb_off_max[i]);/* 0x23974 */
					if (tdata->fail_buf[5].fail_num < 1500) {/* 0x23858 */
						n = tdata->fail_buf[5].fail_num;
						tdata->fail_buf[5].node[n].tx = i + 1;
						tdata->fail_buf[5].node[n].val = val;
						tdata->fail_buf[5].node[n].min = thr->scap_cb_off_min[i];
						tdata->fail_buf[5].node[n].max = thr->scap_cb_off_max[i];
						tdata->fail_buf[5].fail_num++;
					}
					tmp_off = false;	/* 0x2387c */
				}
			}
		}
		if (rx_check &&
		    !((gcb_rx >= thr->basic.scap_cb_off_gcb_min) &&
		      (gcb_rx <= thr->basic.scap_cb_off_gcb_max))) {/* +0x1a8/+0x1ac */
			FTS_TEST_SAVE_ERR("test fail,gcb_rx:%5d,range=(%5d,%5d)\n",
				gcb_rx, thr->basic.scap_cb_off_gcb_min,
				thr->basic.scap_cb_off_gcb_max);/* 0x23a4c */
			tmp_off = false;
		}
		if (tx_check &&
		    !((gcb_tx >= thr->basic.scap_cb_off_gcb_min) &&
		      (gcb_tx <= thr->basic.scap_cb_off_gcb_max))) {
			FTS_TEST_SAVE_ERR("test fail,gcb_tx:%5d,range=(%5d,%5d)\n",
				gcb_tx, thr->basic.scap_cb_off_gcb_min,
				thr->basic.scap_cb_off_gcb_max);/* 0x23ae4 */
			tmp_off = false;
		}
		mode_off += tdata->sc_node.node_num * 2;	/* 0x23b34-0x23b40 */
	}

	if (thr->basic.scap_cb_hi_check && (hc_sel & 0x03)) {	/* 0x23b44/0x23b58 */
		tdata->csv_item_cnt += 2;			/* 0x23b5c */
		tdata->csv_item_scb |= 0x04;			/* 0x23b6c |= 4 */
		cb_base = scap_cb + mode_off;
		ret = fts_test_write_reg(FACTORY_REG_MC_SC_MODE, 2);/* 0x23b74 0x44<-2 */
		if (ret < 0) {
			FTS_TEST_SAVE_ERR("set mc_sc mode fail\n");
			return ret;
		}
		ret = wait_state_update(TEST_RETVAL_AA);	/* 0x23bd8 */
		if (ret < 0) {
			FTS_TEST_SAVE_ERR("wait state update fail\n");
			return ret;
		}
		ret = get_cb_ft5672(cb_base, tdata->sc_node.node_num);/* 0x23c54 */
		if (ret < 0) {
			FTS_TEST_SAVE_ERR("read sc_cb fail,ret=%d\n", ret);
			return ret;
		}
		ret = fts_test_read_reg(0xbe, &gcb_rx);		/* 0x23cbc */
		if (ret < 0) {
			FTS_TEST_SAVE_ERR("read GCB_RX fail,ret=%d\n", ret);
			return ret;
		}
		ret = fts_test_read_reg(0xbc, &gcb_tx);		/* 0x23ccc */
		if (ret < 0) {
			FTS_TEST_SAVE_ERR("read GCB_TX fail,ret=%d\n", ret);
			return ret;
		}
		cb_base[tdata->sc_node.node_num] = gcb_rx;	/* 0x23cd4-0x23cdc */
		cb_base[tdata->sc_node.node_num + tdata->sc_node.rx_num] = gcb_tx;
		FTS_TEST_SAVE_INFO("scap_cb in high mode:\n");	/* 0x23d04 */
		show_data_mc_sc(cb_base);			/* 0x23d48 */
		FTS_TEST_SAVE_INFO("GCB RX:%d,TX:%d\n", gcb_rx, gcb_tx);/* 0x23d6c+0x23d98 */
		if (tdata->sc_node.node_num >= 1) {		/* 0x23db0 */
			for (i = 0; i < tdata->sc_node.node_num; i++) {
				if (0 == tdata->node_valid_sc[i])/* 0x23e68 */
					continue;
				if ((hc_sel & 0x02) && (i < tdata->sc_node.rx_num))
					val = cb_base[i];
				else if ((hc_sel & 0x01) && (i >= tdata->sc_node.rx_num))
					val = cb_base[i];
				else
					continue;
				if ((val < thr->scap_cb_hi_min[i]) ||
				    (val > thr->scap_cb_hi_max[i])) {/* +0x300/+0x308 */
					FTS_TEST_SAVE_ERR("test fail,CH%d=%5d,range=(%5d,%5d)\n",
						i + 1, val,
						thr->scap_cb_hi_min[i],
						thr->scap_cb_hi_max[i]);/* 0x23ed8 */
					tmp_hi = false;		/* 0x23e58 w9=0 */
				}
			}
		}
		if ((hc_sel & 0x02) &&
		    !((gcb_rx >= thr->basic.scap_cb_hi_gcb_min) &&
		      (gcb_rx <= thr->basic.scap_cb_hi_gcb_max))) {/* +0x1b0/+0x1b4 */
			FTS_TEST_SAVE_ERR("test fail,gcb_rx:%5d,range=(%5d,%5d)\n",
				gcb_rx, thr->basic.scap_cb_hi_gcb_min,
				thr->basic.scap_cb_hi_gcb_max);	/* 0x23fd4 */
			tmp_hi = false;
		}
		if ((hc_sel & 0x01) &&
		    !((gcb_tx >= thr->basic.scap_cb_hi_gcb_min) &&
		      (gcb_tx <= thr->basic.scap_cb_hi_gcb_max))) {
			FTS_TEST_SAVE_ERR("test fail,gcb_tx:%5d,range=(%5d,%5d)\n",
				gcb_tx, thr->basic.scap_cb_hi_gcb_min,
				thr->basic.scap_cb_hi_gcb_max);	/* 0x2406c */
			tmp_hi = false;
		}
	}
	*result = tmp_on ? (tmp_off && tmp_hi) : false;		/* 0x240bc-0x240cc */
	FTS_TEST_FUNC_EXIT();					/* 0x240d4 Exit(443) */
	return ret;
}

static __attribute__((always_inline)) inline int ft5672_rawdata_test(struct fts_test *tdata, bool *test_result)
{
	int ret = 0;
	int i = 0, j = 0;
	int *temp_rawdata = NULL;
	int *rawdata = NULL;
	u8 fre = 0;
	u8 data_type = 0;
	bool result = false;
	struct mc_sc_threshold *thr = &tdata->ic.mc_sc.thr;

	FTS_TEST_FUNC_ENTER();						/* 0x1ddbc */
	FTS_TEST_SAVE_INFO("\n============ Test Item: rawdata test\n");/* 0x1ddec */
	rawdata = tdata->item1_data;					/* 0x1de3c +0x40 */
	tdata->csv_item_cnt++;						/* 0x1de38-0x1de44 +0xc0 */

	if (!rawdata || !thr->rawdata_h_min || !thr->rawdata_h_max) {	/* 0x1de48-58 */
		FTS_TEST_SAVE_ERR("rawdata_h_min/max is null\n");	/* 0x1de78 */
		ret = -EINVAL;						/* w21=-0x16 */
		goto test_err;
	}
	temp_rawdata = fts_malloc(tdata->node.node_num * sizeof(int));	/* 0x1e3cc */
	if (!temp_rawdata) {
		FTS_TEST_SAVE_ERR("memory temp_rawdata malloc fails");	/* 0x1e3f8 */
		ret = -ENOMEM;
		goto test_err;
	}
	ret = enter_factory_mode();
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("failed to enter factory mode,ret=%d\n", ret);
		goto test_err;
	}
	ret = mapping_switch(MAPPING);
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("switch mapping fail,ret=%d\n", ret);
		goto test_err;
	}
	ret = fts_test_read_reg(FACTORY_REG_FRE_LIST, &fre);		/* 0x0A */
	if (ret) {
		FTS_TEST_SAVE_ERR("read 0x0A fail,ret=%d\n", ret);
		goto test_err;
	}
	ret = fts_test_read_reg(FACTORY_REG_DATA_SELECT, &data_type);	/* 0x06 */
	if (ret) {
		FTS_TEST_SAVE_ERR("read 0x06 fail,ret=%d\n", ret);
		goto test_err;
	}
	ret = fts_test_write_reg(FACTORY_REG_FRE_LIST, 0x81);
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("set frequecy fail,ret=%d\n", ret);
		goto restore_reg;
	}
	ret = wait_state_update(TEST_RETVAL_AA);
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("wait state update fail\n", ret);
		goto restore_reg;
	}
	ret = fts_test_write_reg(FACTORY_REG_DATA_SELECT, 0);
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("set data_sel fail,ret=%d\n", ret);
		goto restore_reg;
	}
	ret = wait_state_update(TEST_RETVAL_AA);
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("wait state update fail\n");
		goto restore_reg;
	}
	ret = fts_test_write_reg(FACTORY_REG_DATA_TYPE, 0x01);
	if (ret) {
		FTS_TEST_SAVE_ERR("set data type fail,ret=%d\n");
		goto restore_reg;
	}
	for (i = 0; i < 3; i++) {
		ret = start_scan();
		if (ret < 0) {
			FTS_TEST_SAVE_ERR("scan fail\n");
			goto restore_reg;
		}
	}
	for (i = 0; i < 3; i++) {
		ret = get_rawdata(temp_rawdata);
		for (j = 0; j < tdata->node.node_num; j++)
			rawdata[j] += temp_rawdata[j];
	}
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("get rawdata fail,ret=%d\n", ret);
		goto restore_reg;
	}
	for (j = 0; j < tdata->node.node_num; j++)
		rawdata[j] = (rawdata[j] / 3);
	show_data(rawdata, false);					/* bl show_data 0x1f314? */
	result = compare_array_new(&tdata->fail_buf[0], rawdata,
				   thr->rawdata_h_min, thr->rawdata_h_max, false);/* 0x1f5ac */

restore_reg:
	ret = fts_test_write_reg(FACTORY_REG_FRE_LIST, fre);
	if (ret < 0)
		FTS_TEST_SAVE_ERR("restore reg0A fail,ret=%d\n", ret);	/* 0x20350 */
	ret = wait_state_update(TEST_RETVAL_AA);
	if (ret < 0)
		FTS_TEST_SAVE_ERR("wait state update fail\n");		/* 0x203b4 */
	ret = fts_test_write_reg(FACTORY_REG_DATA_SELECT, data_type);
	if (ret < 0)
		FTS_TEST_SAVE_ERR("set raw type fail,ret=%d\n", ret);	/* 0x2042c */

test_err:
	fts_free(temp_rawdata);
	if (result) {
		*test_result = true;
		FTS_TEST_SAVE_INFO("------ rawdata test PASS\n");	/* 0x205e0 */
	} else {
		*test_result = false;
		FTS_TEST_SAVE_INFO("------ rawdata test NG\n");	/* 0x1df08 */
	}
	FTS_TEST_FUNC_EXIT();
	return ret;
}

static __attribute__((always_inline)) inline int ft5672_uniformity_test(struct fts_test *tdata, bool *test_result)
{
	int ret = 0, row = 0, col = 1, i = 0;
	int deviation = 0, max = 0, min = 0, uniform = 0;
	int *rawdata = NULL;
	int *rawdata_linearity = NULL;
	int *rl_tmp = NULL;
	int rl_cnt = 0;
	int offset = 0, offset2 = 0;
	int tx_num = 0, rx_num = 0;
	struct mc_sc_threshold *thr = &fts_ftest->ic.mc_sc.thr;
	bool result = false, result2 = false, result3 = false;

	FTS_TEST_FUNC_ENTER();						/* 0x1df78 */
	FTS_TEST_SAVE_INFO("\n============ Test Item: rawdata unfiormity test\n");/*0x1dfa0*/
	ret = enter_factory_mode();
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("failed to enter factory mode,ret=%d\n", ret);/* 0x1e028 str+0xdddd */
		goto test_err;
	}
	memset(tdata->buffer, 0, tdata->buffer_length);			/* 0x1e078 (+0x90,+0x98) */
	rawdata = tdata->item1_data;					/* 0x1e07c */
	tx_num = tdata->node.tx_num;
	rx_num = tdata->node.rx_num;

	rawdata_linearity = tdata->item2_data;				/* 0x1e07c +0x48 */
	if (!rawdata_linearity) {
		FTS_TEST_SAVE_ERR("rawdata_linearity buffer fail");	/* 0x1e0a0 */
		ret = -ENOMEM;						/* w20=-0xc */
		goto test_err;
	}
	if (!thr->tx_linearity_max || !thr->rx_linearity_max ||
	    !tdata->node_valid) {					/* 0x1e0f0/0x1e0f8/0x1e100 */
		FTS_TEST_SAVE_ERR("tx/rx_lmax/node_valid is null\n");	/* 0x1e124 */
		ret = -EINVAL;						/* w20=-0x16 */
		goto test_err;
	}
	print_buffer(rawdata, tdata->node.node_num, tdata->node.rx_num);

	result = true;
	if (thr->basic.uniformity_check_tx) {				/* +0x108 */
		FTS_TEST_SAVE_INFO("Check Tx Linearity\n");		/* 0x1f2ec */
		tdata->csv_item_cnt++;
		rl_tmp = rawdata_linearity + rl_cnt;
		for (row = 0; row < tx_num; row++) {
			for (col = 1; col < rx_num; col++) {
				offset = row * rx_num + col;
				offset2 = row * rx_num + col - 1;
				deviation = abs(rawdata[offset] - rawdata[offset2]);
				max = (rawdata[offset] > rawdata[offset2]) ?
				      rawdata[offset] : rawdata[offset2];
				max = max ? max : 1;
				rl_tmp[offset] = 100 * deviation / max;
			}
		}
		FTS_TEST_SAVE_INFO(" Tx Linearity:\n");		/* 0x1f510 */
		show_data(rl_tmp, false);
		FTS_TEST_SAVE_INFO("\n");
		result = compare_array_new(&tdata->fail_buf[1], rl_tmp,
				thr->tx_linearity_min, thr->tx_linearity_max, false);/*0x1f5ac*/
		rl_cnt += tdata->node.node_num;
	}

	result2 = true;
	if (thr->basic.uniformity_check_rx) {				/* +0x10c */
		FTS_TEST_SAVE_INFO("Check Rx Linearity\n");		/* 0x1f64c */
		tdata->csv_item_cnt++;
		rl_tmp = rawdata_linearity + rl_cnt;
		for (row = 1; row < tx_num; row++) {
			for (col = 0; col < rx_num; col++) {
				offset = row * rx_num + col;
				offset2 = (row - 1) * rx_num + col;
				deviation = abs(rawdata[offset] - rawdata[offset2]);
				max = (rawdata[offset] > rawdata[offset2]) ?
				      rawdata[offset] : rawdata[offset2];
				max = max ? max : 1;
				rl_tmp[offset] = 100 * deviation / max;
			}
		}
		FTS_TEST_SAVE_INFO("Rx Linearity:\n");			/* 0x1f738 */
		show_data(rl_tmp, false);
		FTS_TEST_SAVE_INFO("\n");
		result2 = compare_array_new(&tdata->fail_buf[2], rl_tmp,
				thr->rx_linearity_min, thr->rx_linearity_max, false);/*0x1f7d8*/
		rl_cnt += tdata->node.node_num;
	}

	result3 = true;
	if (thr->basic.uniformity_check_min_max) {
		FTS_TEST_SAVE_INFO("Check Min/Max\n");			/* 0x1f870 */
		min = 100000;
		max = -100000;
		for (i = 0; i < tdata->node.node_num; i++) {
			if (0 == tdata->node_valid[i])
				continue;
			min = (min < rawdata[i]) ? min : rawdata[i];
			max = (max > rawdata[i]) ? max : rawdata[i];
		}
		max = !max ? 1 : max;
		uniform = 100 * abs(min) / abs(max);
		FTS_TEST_SAVE_INFO("min:%d, max:%d, get value of min/max:%d\n",
				   min, max, uniform);
		if (uniform < thr->basic.uniformity_min_max_hole) {
			result3 = false;
			FTS_TEST_SAVE_ERR("min_max out of range, set value: %d\n",
					  thr->basic.uniformity_min_max_hole);
		}
	}

test_err:
	if (result && result2 && result3) {
		*test_result = true;
		FTS_TEST_SAVE_INFO("uniformity test is OK\n");		/* 0x1fdb0 */
	} else {
		*test_result = false;
		FTS_TEST_SAVE_ERR("uniformity test is NG\n");		/* 0x1e190 */
	}
	FTS_TEST_FUNC_EXIT();
	return ret;
}

static __attribute__((always_inline)) inline int ft5672_scap_cb_test(struct fts_test *tdata, bool *test_result)
{
	int ret = 0;
	u8 sc_mode = 0;
	u8 sc_cb[4] = { 0 };
	bool tmp_result = false;
	int *scap_cb = NULL;

	FTS_TEST_FUNC_ENTER();						/* 0x1e224 */
	FTS_TEST_SAVE_INFO("\n============ Test Item: Scap CB Test\n");/* 0x1e250 */
	scap_cb = tdata->item3_data;					/* 0x1e29c +0x50 */
	if (!scap_cb) {
		FTS_TEST_SAVE_ERR("scap_cb fails");			/* 0x1e2c0 */
		ret = -EINVAL;
		goto test_err;
	}
	ret = enter_factory_mode();					/* 0x1e308 */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("enter factory mode fail,ret=%d\n", ret);/* 0x1e338 */
		tmp_result = false;
		goto test_err;
	}
	ret = mapping_switch(NO_MAPPING);				/* 0x1e36c */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("switch no-mapping fail,ret=%d\n", ret);/* 0x1e39c */
		tmp_result = false;
		goto test_err;
	}
	ret = fts_test_read_reg(FACTORY_REG_MC_SC_MODE, &sc_mode);	/* 0x1e450 */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("read sc_mode fail,ret=%d\n", ret);	/* 0x1e480 */
		tmp_result = false;
		goto test_err;
	}
	ret = scap_cb_ccbypass(tdata, scap_cb, &tmp_result);
	if (ret < 0)
		FTS_TEST_SAVE_ERR("scap_cb fail,ret:%d", ret);
	ret = fts_test_write_reg(0x44, sc_mode);
	if (ret) {
		FTS_TEST_SAVE_ERR("restore sc mode fail,ret=%d\n", ret);
		goto test_err;
	}
	ret = wait_state_update(TEST_RETVAL_AA);
	if (ret < 0)
		FTS_TEST_SAVE_ERR("wait state update fail\n");

test_err:
	if (tmp_result) {
		*test_result = true;
		FTS_TEST_SAVE_INFO("\n------ scap cb test PASS\n");	/* 0x1fa90 */
	} else {
		*test_result = false;
		FTS_TEST_SAVE_ERR("\n------ scap cb test NG\n");	/* 0x1e4dc */
	}
	FTS_TEST_FUNC_EXIT();
	return ret;
}

static __attribute__((always_inline)) inline int ft5672_scap_rawdata_test(struct fts_test *tdata, bool *test_result)
{
	int ret = 0;
	int i = 0;
	bool tmp_result = false;
	bool tmp2_result = false;
	bool fw_wp_check = false;
	bool tx_check = false;
	bool rx_check = false;
	int *scap_rawdata = NULL;
	int *srawdata_tmp = NULL;
	int srawdata_cnt = 0;
	u8 wc_sel = 0, hc_sel = 0, data_type = 0;
	struct mc_sc_threshold *thr = &tdata->ic.mc_sc.thr;

	FTS_TEST_FUNC_ENTER();						/* 0x1e578 */
	FTS_TEST_SAVE_INFO("\n============ Test Item: Scap Rawdata Test\n");/*0x1e5a8*/
	scap_rawdata = tdata->item4_data;				/* 0x1e600 +0x58 */
	if (!scap_rawdata) {
		FTS_TEST_SAVE_ERR("scap rawdata fails");		/* 0x1e624 */
		ret = -EINVAL;
		goto test_err;
	}
	if (!thr->scap_rawdata_on_min || !thr->scap_rawdata_on_max ||	/* 0x330/0x338 */
	    !thr->scap_rawdata_off_min || !thr->scap_rawdata_off_max) {	/* 0x320/0x328 */
		FTS_TEST_SAVE_ERR("scap_rawdata_on/off/hi_min/max is null\n");/*0x1e69c*/
		ret = -EINVAL;
		goto test_err;
	}
	ret = enter_factory_mode();
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("enter factory mode fail,ret=%d\n", ret);
		goto test_err;
	}
	ret = mapping_switch(NO_MAPPING);
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("switch no-mapping fail,ret=%d\n", ret);
		goto test_err;
	}
	ret = fts_test_read_reg(FACTORY_REG_WC_SEL, &wc_sel);
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("read water_channel_sel fail,ret=%d\n", ret);
		goto test_err;
	}
	ret = fts_test_read_reg(FACTORY_REG_HC_SEL, &hc_sel);
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("read high_channel_sel fail,ret=%d\n", ret);
		goto test_err;
	}
	ret = fts_test_read_reg(FACTORY_REG_DATA_TYPE, &data_type);
	if (ret) {
		FTS_TEST_SAVE_ERR("read 0x59 fail,ret=%d\n", ret);	/* [TODO-VERIFY] */
		goto test_err;
	}
	ret = fts_test_write_reg(FACTORY_REG_DATA_TYPE, 0x01);
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("set raw type fail,ret=%d\n", ret);
		goto restore_reg;
	}
	for (i = 0; i < 3; i++) {
		ret = start_scan();
		if (ret < 0) {
			FTS_TEST_SAVE_ERR("scan scap rawdata fail\n");	/* 0x1ff3c */
			goto restore_reg;
		}
	}
	ret = start_scan();
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("scan scap rawdata(2) fail\n");	/* 0x20170 */
		goto restore_reg;
	}
	/* --- water proof on --- */
	tmp_result = true;
	fw_wp_check = get_fw_wp(wc_sel, WATER_PROOF_ON);
	if (thr->basic.scap_rawdata_wp_on_check && fw_wp_check) {
		tdata->csv_item_cnt++;
		tdata->csv_item_sraw |= 0x01;				/* +0xc4 */
		srawdata_tmp = scap_rawdata + srawdata_cnt;
		ret = get_rawdata_mc_sc(WATER_PROOF_ON, srawdata_tmp);
		if (ret < 0) {
			FTS_TEST_SAVE_ERR("get scap(WP_ON) rawdata fail\n");/*0x20590*/
			goto restore_reg;
		}
		FTS_TEST_SAVE_INFO("scap_rawdata in waterproof on mode:\n");
		show_data_mc_sc(srawdata_tmp);
		tx_check = get_fw_wp(wc_sel, WATER_PROOF_ON_TX);
		rx_check = get_fw_wp(wc_sel, WATER_PROOF_ON_RX);
		for (i = 0; i < tdata->sc_node.node_num; i++) {
			if (0 == tdata->node_valid_sc[i])
				continue;
			if ((rx_check && (i < tdata->sc_node.rx_num)) ||
			    (tx_check && (i >= tdata->sc_node.rx_num))) {
				if ((srawdata_tmp[i] < thr->scap_rawdata_on_min[i]) ||
				    (srawdata_tmp[i] > thr->scap_rawdata_on_max[i])) {
					FTS_TEST_SAVE_ERR("test fail,CH%d=%5d,range=(%5d,%5d)\n",
						i + 1, srawdata_tmp[i],
						thr->scap_rawdata_on_min[i],
						thr->scap_rawdata_on_max[i]);/*0x21fe4*/
					tmp_result = false;
				}
			}
		}
		srawdata_cnt += tdata->sc_node.node_num;
	}
	/* --- water proof off --- */
	tmp2_result = true;
	fw_wp_check = get_fw_wp(wc_sel, WATER_PROOF_OFF);
	if (thr->basic.scap_rawdata_wp_off_check && fw_wp_check) {
		tdata->csv_item_cnt++;
		tdata->csv_item_sraw |= 0x02;
		srawdata_tmp = scap_rawdata + srawdata_cnt;
		ret = get_rawdata_mc_sc(WATER_PROOF_OFF, srawdata_tmp);
		if (ret < 0) {
			FTS_TEST_SAVE_ERR("get scap(WP_OFF) rawdata fail\n");
			goto restore_reg;
		}
		FTS_TEST_SAVE_INFO("scap_rawdata in waterproof off mode:\n");
		show_data_mc_sc(srawdata_tmp);
		tx_check = get_fw_wp(wc_sel, WATER_PROOF_OFF_TX);
		rx_check = get_fw_wp(wc_sel, WATER_PROOF_OFF_RX);
		for (i = 0; i < tdata->sc_node.node_num; i++) {
			if (0 == tdata->node_valid_sc[i])
				continue;
			if ((rx_check && (i < tdata->sc_node.rx_num)) ||
			    (tx_check && (i >= tdata->sc_node.rx_num))) {
				if ((srawdata_tmp[i] < thr->scap_rawdata_off_min[i]) ||
				    (srawdata_tmp[i] > thr->scap_rawdata_off_max[i])) {
					FTS_TEST_SAVE_ERR("test fail,CH%d=%5d,range=(%5d,%5d)\n",
						i + 1, srawdata_tmp[i],
						thr->scap_rawdata_off_min[i],
						thr->scap_rawdata_off_max[i]);
					tmp2_result = false;
				}
			}
		}
		srawdata_cnt += tdata->sc_node.node_num;
	}

restore_reg:
	ret = fts_test_write_reg(FACTORY_REG_DATA_TYPE, data_type);
	if (ret < 0)
		FTS_TEST_SAVE_ERR("restore 0x0A fail,ret=%d\n", ret);

test_err:
	if (tmp_result && tmp2_result) {
		*test_result = true;
		FTS_TEST_SAVE_INFO("\n------ scap rawdata test PASS\n");
	} else {
		*test_result = false;
		FTS_TEST_SAVE_INFO("\n------ scap rawdata test NG\n");	/* 0x1e714 */
	}
	FTS_TEST_FUNC_EXIT();
	return ret;
}

static __attribute__((always_inline)) inline int ft5672_noise_test(struct fts_test *tdata, bool *test_result)
{
	int ret = 0;
	int i = 0;
	int *noise = NULL;
	bool result = false;
	u8 fre = 0, data_sel = 0, reg1a = 0, reg1b = 0;
	u8 touch_value = 0, framenum = 0, noise_mode = 0;
	struct mc_sc_threshold *thr = &tdata->ic.mc_sc.thr;

	FTS_TEST_FUNC_ENTER();						/* 0x1e7ec */
	FTS_TEST_SAVE_INFO("\n============ Test Item: Noise Test\n");	/* 0x1e82c */
	noise = tdata->item6_data;					/* +0x68 */
	tdata->csv_item_cnt++;						/* 0x1e880-0x1e884 */
	if (!noise || !thr->noise_min || !thr->noise_max) {		/* 0x370/0x378 */
		FTS_TEST_SAVE_ERR("noise/noise_min/noise_max is null\n");/* 0x1e8bc */
		ret = -EINVAL;
		goto test_err;
	}
	ret = enter_factory_mode();					/* 0x1eba4 */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("failed to enter factory mode,ret=%d\n", ret);/* 0x1ebd4 */
		goto test_err;
	}
	ret = mapping_switch(MAPPING);
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("switch mapping fail,ret=%d\n", ret);
		goto test_err;
	}
	ret = fts_test_read_reg(0x0d, &touch_value);			/* 0x1ec04 */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("read touch_value fail,ret=%d\n", ret);
		goto test_err;
	}
	FTS_TEST_INFO("noise(touch) value:%d", touch_value);		/* 0x1ec18 */
	ret = fts_test_read_reg(FACTORY_REG_FRE_LIST, &fre);		/* 0x1ec2c 0x0A */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("read 0x0A fail,ret=%d\n", ret);
		goto test_err;
	}
	ret = fts_test_read_reg(FACTORY_REG_DATA_SELECT, &data_sel);	/* 0x1ec3c 0x06 */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("read 0x06 fail,ret=%d\n", ret);
		goto test_err;
	}
	ret = fts_test_read_reg(0x1a, &reg1a);				/* 0x1ec4c */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("read reg1a fail,ret=%d\n", ret);
		goto test_err;
	}
	ret = fts_test_read_reg(0x1b, &reg1b);				/* 0x1ec5c */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("read reg1b fail,ret=%d\n", ret);	/* 0x1ec94 */
		goto test_err;
	}
	FTS_TEST_INFO("fre:%d,data_sel:%d,reg1a:%d,reg1b:%d",
		      fre, data_sel, reg1a, reg1b);
	ret = fts_test_write_reg(FACTORY_REG_DATA_SELECT, 1);		/* 0x20000 0x06<-1 */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("set data_sel fail,ret=%d\n", ret);
		goto test_err;
	}
	sys_delay(10);							/* 0x2022c */
	ret = fts_test_write_reg(0x1a, 1);				/* 0x20238 */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("set reg1A fail,ret=%d\n", ret);	/* 0x2026c */
		goto test_err;
	}
	framenum = (u8)((u32)thr->basic.noise_framenum >> 8);
	noise_mode = (u8)((u32)thr->basic.noise_framenum & 0xff);
	FTS_TEST_INFO("noise frame num:%d,%d", framenum, noise_mode);	/* 0x207d4 */
	ret = fts_test_write_reg(0x1c, framenum);			/* 0x207f4 */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("write 0x1c fail,ret=%d\n", ret);	/* 0x2082c */
		goto test_err;
	}
	ret = fts_test_write_reg(0x1d, noise_mode);			/* 0x2214c */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("write 0x1d fail,ret=%d\n", ret);
		goto test_err;
	}
	ret = get_noise_ft5672(tdata, noise, 0, 1, false);		/* 0x22d10 w2=0,w3=1,w4=0 */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("get noise fails,ret=%d\n", ret);	/* 0x22d54 */
		result = false;
	} else {
		show_data(noise, false);				/* 0x2315c */
		result = compare_array_new(&tdata->fail_buf[8], noise,
					   thr->noise_min, thr->noise_max, false);/*0x23174*/
		tdata->noise_result_max = 0;
		tdata->noise_result_min = 0xffff;
		for (i = 0; i < tdata->node.node_num; i++) {
			if (noise[i] > tdata->noise_result_max)
				tdata->noise_result_max = noise[i];
			if (noise[i] < tdata->noise_result_min)
				tdata->noise_result_min = noise[i];
		}
		get_null_noise(tdata);
	}
	ret = fts_test_write_reg(0x1a, reg1a);
	if (ret < 0)
		FTS_TEST_SAVE_ERR("restore reg1a fail,ret=%d\n", ret);	/* 0x22dcc */
	ret = fts_test_write_reg(0x1b, reg1b);
	if (ret < 0)
		FTS_TEST_SAVE_ERR("restore reg1b fail,ret=%d\n", ret);	/* 0x22e40 */
test_err:
	if (result) {
		*test_result = true;
		FTS_TEST_SAVE_INFO("------ noise test PASS\n");		/* 0x22ff8 */
	} else {
		*test_result = false;
		FTS_TEST_SAVE_ERR("------ noise test NG\n");		/* 0x1e930 */
	}
	FTS_TEST_FUNC_EXIT();
	return ret;
}

static __attribute__((always_inline)) inline int ft5672_auxiliary_freq_noise_test(struct fts_test *tdata, bool *test_result)
{
	int ret = 0;
	int i = 0, j = 0;
	int *noise = NULL;
	int *buf = NULL;
	int af_max = 0;
	bool result = true;
	u8 fre = 0, data_sel = 0, reg1a = 0, reg1b = 0;
	u8 touch_value = 0;
	struct mc_sc_threshold *thr_b = &tdata->ic.mc_sc.thr;
	int *af_fre[6] = {
		&thr_b->basic.auxiliary_fre_noise_test_fre0,
		&thr_b->basic.auxiliary_fre_noise_test_fre1,
		&thr_b->basic.auxiliary_fre_noise_test_fre2,
		&thr_b->basic.auxiliary_fre_noise_test_fre3,
		&thr_b->basic.auxiliary_fre_noise_test_fre4,
		&thr_b->basic.auxiliary_fre_noise_test_fre5,
	};
	int *af_thr[6] = {
		&thr_b->basic.auxiliary_fre_noise_test_fre0_threshold,
		&thr_b->basic.auxiliary_fre_noise_test_fre1_threshold,
		&thr_b->basic.auxiliary_fre_noise_test_fre2_threshold,
		&thr_b->basic.auxiliary_fre_noise_test_fre3_threshold,
		&thr_b->basic.auxiliary_fre_noise_test_fre4_threshold,
		&thr_b->basic.auxiliary_fre_noise_test_fre5_threshold,
	};

	FTS_TEST_FUNC_ENTER();						/* 0x1e9c4 */
	FTS_TEST_SAVE_INFO("\n============ Test Item: Auxiliary Freq Noise Test\n");/*0x1ea08*/
	noise = tdata->item7_data;
	tdata->csv_item_cnt++;
	if (!noise) {
		FTS_TEST_SAVE_ERR("noise is null\n");			/* 0x1ea98 */
		ret = -EINVAL;
		goto test_err;
	}
	ret = enter_factory_mode();					/* 0x1eae0(IDA 0x27ae4) */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("failed to enter factory mode,ret=%d\n", ret);
		goto test_err;
	}
	ret = mapping_switch(MAPPING);
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("switch mapping fail,ret=%d\n", ret);
		goto test_err;
	}
	ret = fts_test_read_reg(0x0d, &touch_value);			/* 0x1ec04 */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("read touch_value fail,ret=%d\n", ret);
		goto test_err;
	}
	FTS_TEST_INFO("noise(touch) value:%d", touch_value);		/* 0x1ec18 */
	ret = fts_test_read_reg(FACTORY_REG_FRE_LIST, &fre);		/* 0x1ec2c */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("read 0x0A fail,ret=%d\n", ret);
		goto test_err;
	}
	ret = fts_test_read_reg(FACTORY_REG_DATA_SELECT, &data_sel);	/* 0x1ec3c */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("read 0x06 fail,ret=%d\n", ret);
		goto test_err;
	}
	ret = fts_test_read_reg(0x1a, &reg1a);				/* 0x1ec4c */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("read reg1a fail,ret=%d\n", ret);
		goto test_err;
	}
	ret = fts_test_read_reg(0x1b, &reg1b);				/* 0x1ec5c */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("read reg1b fail,ret=%d\n", ret);	/* 0x1ec94 */
		goto test_err;
	}
	FTS_TEST_INFO("fre:%d,data_sel:%d,reg1a:%d,reg1b:%d",
		      fre, data_sel, reg1a, reg1b);
	ret = fts_test_write_reg(FACTORY_REG_DATA_SELECT, 1);		/* 0x1fc04 */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("set data_sel fail,ret=%d\n", ret);
		goto test_err;
	}
	for (i = 0; i < 6; i++) {
		if (*af_fre[i] == 0)
			continue;
		FTS_TEST_INFO("switch to freq %d to test noise", i);
		tdata->csv_item_af_noise |= (1 << i);			/* 0x223ac +0xd4 */
		buf = noise + i * tdata->node.node_num;
		af_max = *af_thr[i] * touch_value;			/* 0x223b0 mul */
		ret = get_noise_ft5672(tdata, buf, i,
				       thr_b->basic.auxiliary_fre_noise_scan_mode,
				       false);
		if (ret < 0) {
			FTS_TEST_SAVE_ERR("get noise fails,ret=%d\n", ret);
			result = false;
			goto restore_reg;
		}
		show_data(buf, false);					/* 0x223e4 */
		if (!compare_data_new(&tdata->fail_buf[11 + i], buf, 0,
				      af_max, 0, 0, 0))			/* 0x22414 */
			result = false;
		tdata->aux_noise_max[i] = 0;
		tdata->aux_noise_min[i] = 0xffff;
		for (j = 0; j < tdata->node.node_num; j++) {
			if (buf[j] > tdata->aux_noise_max[i])
				tdata->aux_noise_max[i] = buf[j];
			if (buf[j] < tdata->aux_noise_min[i])
				tdata->aux_noise_min[i] = buf[j];
		}
	}
restore_reg:
	ret = fts_test_write_reg(0x1a, reg1a);
	if (ret < 0)
		FTS_TEST_SAVE_ERR("restore reg1a fail,ret=%d\n", ret);
	ret = fts_test_write_reg(0x1b, reg1b);
	if (ret < 0)
		FTS_TEST_SAVE_ERR("restore reg1b fail,ret=%d\n", ret);
	ret = fts_test_write_reg(FACTORY_REG_FRE_LIST, fre);
	if (ret < 0)
		FTS_TEST_SAVE_ERR("restore 0x0A fail,ret=%d\n", ret);
	ret = fts_test_write_reg(FACTORY_REG_DATA_SELECT, data_sel);
	if (ret < 0)
		FTS_TEST_SAVE_ERR("restore data_sel fail,ret=%d\n", ret);
test_err:
	if (result) {
		*test_result = true;
		FTS_TEST_SAVE_INFO("------ Auxiliary Freq noise test PASS\n");/*0x20bcc*/
	} else {
		*test_result = false;
		FTS_TEST_SAVE_ERR("------ Auxiliary Freq noise test NG\n");/* 0x20b7c */
	}
	FTS_TEST_FUNC_EXIT();
	return ret;
}

static __attribute__((always_inline)) inline int ft5672_jump_freq_noise_test(struct fts_test *tdata, bool *test_result)
{
	int ret = 0;
	int i = 0, j = 0, k = 0, n = 0;
	int pair = 0;
	int jp_max = 0;
	int val59 = 0;
	int t = 0;
	u8 fre = 0, data_sel = 0;
	u8 reg1a = 0, reg1b = 0;
	u8 touch_value = 0, framenum = 0, jump_mode = 0;
	u8 scan_mode = 0;
	int frame_pack = 0;
	int *noise = NULL;
	int *buf = NULL;
	bool result = true;
	bool pair_ok[15] = { false };
	struct mc_sc_threshold *thr = &tdata->ic.mc_sc.thr;
	int *jp_fre[6] = {
		&thr->basic.jump_fre_noise_test_fre0,
		&thr->basic.jump_fre_noise_test_fre1,
		&thr->basic.jump_fre_noise_test_fre2,
		&thr->basic.jump_fre_noise_test_fre3,
		&thr->basic.jump_fre_noise_test_fre4,
		&thr->basic.jump_fre_noise_test_fre5,
	};
	int *jp_thr[15] = {
		&thr->basic.jump_fre_noise_test_fre01_threshold,
		&thr->basic.jump_fre_noise_test_fre02_threshold,
		&thr->basic.jump_fre_noise_test_fre03_threshold,
		&thr->basic.jump_fre_noise_test_fre04_threshold,
		&thr->basic.jump_fre_noise_test_fre05_threshold,
		&thr->basic.jump_fre_noise_test_fre12_threshold,
		&thr->basic.jump_fre_noise_test_fre13_threshold,
		&thr->basic.jump_fre_noise_test_fre14_threshold,
		&thr->basic.jump_fre_noise_test_fre15_threshold,
		&thr->basic.jump_fre_noise_test_fre23_threshold,
		&thr->basic.jump_fre_noise_test_fre24_threshold,
		&thr->basic.jump_fre_noise_test_fre25_threshold,
		&thr->basic.jump_fre_noise_test_fre34_threshold,
		&thr->basic.jump_fre_noise_test_fre35_threshold,
		&thr->basic.jump_fre_noise_test_fre45_threshold,
	};

	FTS_TEST_FUNC_ENTER();						/* 0x20c5c */
	FTS_TEST_SAVE_INFO("\n============ Test Item: Jump Freq Noise Test\n");/*0x20ca8*/
	noise = tdata->item8_data;					/* 0x20d00 +0x88 */
	scan_mode = (u8)thr->basic.jump_fre_noise_scan_mode;
	frame_pack = thr->basic.jump_fre_noise_framenum;
	framenum = (u8)(frame_pack >> 8);
	jump_mode = (u8)(frame_pack & 0xff);
	if (!noise) {
		FTS_TEST_SAVE_ERR("noise is null\n");			/* 0x20d2c */
		ret = -EINVAL;
		goto test_err;
	}
	ret = enter_factory_mode();					/* 0x20d74 */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("failed to enter factory mode,ret=%d\n", ret);
		goto test_err;
	}
	ret = mapping_switch(MAPPING);
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("switch mapping fail,ret=%d\n", ret);
		goto test_err;
	}
	ret = fts_test_read_reg(0x0d, &touch_value);
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("read touch_value fail,ret=%d\n", ret);
		goto test_err;
	}
	FTS_TEST_INFO("noise(touch) value:%d", touch_value);		/* 0x20e4c */
	ret = fts_test_read_reg(FACTORY_REG_FRE_LIST, &fre);		/* 0x0A */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("read 0x0A fail,ret=%d\n", ret);
		goto test_err;
	}
	ret = fts_test_read_reg(FACTORY_REG_DATA_SELECT, &data_sel);	/* 0x06 */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("read 0x06 fail,ret=%d\n", ret);
		goto test_err;
	}
	ret = fts_test_read_reg(0x1a, &reg1a);
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("read reg1a fail,ret=%d\n", ret);
		goto test_err;
	}
	ret = fts_test_read_reg(0x1b, &reg1b);
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("read reg1b fail,ret=%d\n", ret);
		goto test_err;
	}
	FTS_TEST_INFO("fre:%d,data_sel:%d,reg1a:%d,reg1b:%d",		/* 0x21a78 */
		      fre, data_sel, reg1a, reg1b);
	ret = fts_test_write_reg(FACTORY_REG_DATA_SELECT, 1);		/* 0x06<-1 */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("set data_sel fail,ret=%d\n", ret);
		goto test_err;
	}
	ret = fts_test_write_reg(0x1a, 1);				/* 0x21b74 */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("set reg1A fail,ret=%d\n", ret);	/* 0x21ba8 */
		goto test_err;
	}
	FTS_TEST_INFO("noise frame num:%d,%d", framenum, jump_mode);
	ret = fts_test_write_reg(0x1c, framenum);
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("write 0x1c fail,ret=%d\n", ret);	/* 0x21c34 */
		goto test_err;
	}
	ret = fts_test_write_reg(0x1d, jump_mode);			/* 0x21eb4 */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("write 0x1d fail,ret=%d\n", ret);	/* 0x21ee8 */
		goto test_err;
	}
	for (i = 0; i < 5; i++) {
		if (*jp_fre[i] == 0)
			continue;
		for (j = i + 1; j < 6; j++) {
			if (pair > 0xf)
				break;
			if (*jp_fre[j] == 0)
				continue;
			FTS_TEST_INFO("freq %d jump to freq %d to test noise",
				      i, j);				/* 0x22620 */
			tdata->jump_fre_noise_item_mask |= (1 << pair);	/* 0x22644 +0xd8 */
			ret = fts_test_write_reg(FACTORY_REG_FRE_LIST, (u8)i);/* 0x22664 0x0A<-src */
			if (ret < 0) {
				FTS_TEST_SAVE_ERR("set frequecy fail,ret=%d\n", ret);/* 0x233bc */
				goto restore_reg;
			}
			sys_delay(18);					/* 0x2266c */
			ret = wait_state_update(TEST_RETVAL_AA);	/* 0x22678 */
			if (ret < 0) {
				FTS_TEST_SAVE_ERR("wait state update fail\n");
				goto restore_reg;
			}
			buf = noise + pair * tdata->node.node_num;	/* 0x22694-0x2269c */
			ret = get_noise_ft5672(tdata, buf, j, scan_mode,
					       true);			/* 0x226a0 w3=scan_mode(0x1b), w4=1(wp) */
			if (ret < 0) {
				FTS_TEST_SAVE_ERR("get noise fails,ret=%d\n", ret);
				result = false;
				goto restore_reg;
			}
			FTS_TEST_SAVE_INFO("freq %d jump to freq %d to test noise\n",
					   i, j);			/* 0x226c8+0x226f0 */
			show_data(buf, false);				/* 0x22710 */
			jp_max = *jp_thr[pair] * touch_value;		/* 0x2273c mul */
			pair_ok[pair] = compare_data_new(&tdata->fail_buf[17 + pair],
					buf, 0, jp_max, 0, 0, 0);	/* 0x2274c */
			if (!pair_ok[pair])
				result = false;
			tdata->jump_fre_noise_max[pair] = 0;
			tdata->jump_fre_noise_min[pair] = 0xffff;
			for (k = 0; k < tdata->node.node_num; k++) {
				if (buf[k] > tdata->jump_fre_noise_max[pair])
					tdata->jump_fre_noise_max[pair] = buf[k];
				if (buf[k] < tdata->jump_fre_noise_min[pair])
					tdata->jump_fre_noise_min[pair] = buf[k];
			}
			ret = fts_test_write_reg(0x59, 0);
			if (ret < 0) {
				FTS_TEST_SAVE_ERR("set 0x59 to 0x00 fail,ret=%d\n", ret);/* 0x239cc */
				goto restore_reg;
			}
			sys_delay(18);					/* 0x22778 */
			for (t = 30; t > 0; t--) {			/* 0x2277c w22=0x1e */
				ret = fts_test_read_reg(0x59, (u8 *)&val59);/* 0x227a8 */
				if (ret < 0) {
					FTS_TEST_ERROR("read 0x59 fail,ret=%d\n", ret);
					continue;
				}
				if (0 == val59)				/* 0x227bc */
					break;
				sys_delay(18);				/* 0x227c4 */
			}
			if (t <= 0)
				FTS_TEST_SAVE_ERR("read 0x59 fail, reg59_val=%d\n",
						  val59);		/* 0x23074 */
			pair++;						/* 0x225b4/x26 */
		}
	}
	n = pair;
restore_reg:
	ret = fts_test_write_reg(0x1a, reg1a);
	if (ret < 0)
		FTS_TEST_SAVE_ERR("restore reg1a fail,ret=%d\n", ret);
	ret = fts_test_write_reg(0x1b, reg1b);
	if (ret < 0)
		FTS_TEST_SAVE_ERR("restore reg1b fail,ret=%d\n", ret);
	ret = fts_test_write_reg(FACTORY_REG_FRE_LIST, fre);
	if (ret < 0)
		FTS_TEST_SAVE_ERR("restore 0x0A fail,ret=%d\n", ret);
	ret = fts_test_write_reg(FACTORY_REG_DATA_SELECT, data_sel);
	if (ret < 0)
		FTS_TEST_SAVE_ERR("restore data_sel fail,ret=%d\n", ret);
test_err:
	if (result) {
		*test_result = true;
		FTS_TEST_SAVE_INFO("------ Jump Freq noise test PASS\n");/*0x21168*/
	} else {
		*test_result = false;
		FTS_TEST_SAVE_ERR("------ Jump Freq noise test NG\n");	/* 0x21120 */
	}
	FTS_TEST_FUNC_EXIT();
	return ret;
}

static int start_test_ft5672(void)
{
	int ret = 0;
	struct fts_test *tdata = fts_ftest;
	struct mc_sc_testitem *test_item = &tdata->ic.mc_sc.u.item;
	bool temp_result = false;
	bool test_result = true;
	int i = 0;

	FTS_TEST_FUNC_ENTER();						/* 0x1dc74 */
	tdata->item_fail_flag = 0;					/* 0x1dcac (+0x12bc) */
	FTS_TEST_INFO("test item:0x%x", tdata->ic.mc_sc.u.tmp);		/* 0x1dc94 */

	ret = fts_test_read_reg(0x14, &tdata->fre_num);			/* 0x1dcb0 (+0x37) */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("read fre_num fails");
		return ret;						/* b 0x21868 */
	}
	FTS_TEST_INFO("fre_num:%d", tdata->fre_num);			/* 0x1dd24 */

	ret = malloc_item_data(tdata);					/* 0x1dd3c */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("memory malloc fails");
		return -ENOMEM;						/* w20=-12 → 0x21868 */
	}

	/* 1) bit0 rawdata */
	if (true == test_item->rawdata_test) {				/* 0x1ddb8 */
		ret = ft5672_rawdata_test(tdata, &temp_result);
		if ((ret < 0) || (false == temp_result)) {
			tdata->item_fail_flag |= 0x1;			/* 0x1df64 */
		}
	}
	/* 2) bit1 uniformity */
	if (true == test_item->rawdata_uniformity_test) {		/* 0x1df5c */
		ret = ft5672_uniformity_test(tdata, &temp_result);
		if ((ret < 0) || (false == temp_result)) {
			tdata->item_fail_flag |= 0x2;			/* 0x1e210 */
		}
	}
	/* 3) bit2 scap_cb */
	if (true == test_item->scap_cb_test) {				/* 0x1e208 */
		ret = ft5672_scap_cb_test(tdata, &temp_result);
		if ((ret < 0) || (false == temp_result)) {
			tdata->item_fail_flag |= 0x20;			/* 0x1e564 */
		}
	}
	/* 4) bit3 scap_rawdata */
	if (true == test_item->scap_rawdata_test) {			/* 0x1e55c */
		ret = ft5672_scap_rawdata_test(tdata, &temp_result);
		if ((ret < 0) || (false == temp_result)) {
			tdata->item_fail_flag |= 0x10;			/* 0x1e784 */
		}
	}
	if (true == test_item->short_test) {				/* 0x1e794 */
		ret = ft5672_short_test(tdata, &temp_result);		/* 0x1e7a0 → 0x28aa4 */
		if ((ret < 0) || (false == temp_result)) {
			tdata->item_fail_flag |= 0x40;			/* 0x1e7b0 */
		}
	}
	if (true == test_item->panel_differ_test) {			/* 0x1e7c0 */
		ret = ft5672_panel_differ_test(tdata, &temp_result);	/* 0x1e7cc → 0x29188 */
		if ((ret < 0) || (false == temp_result)) {
			tdata->item_fail_flag |= 0x4;			/* 0x1e7dc */
		}
	}
	/* 7) bit6 noise */
	if (true == test_item->noise_test) {				/* 0x1e7ec */
		ret = ft5672_noise_test(tdata, &temp_result);
		if ((ret < 0) || (false == temp_result)) {
			tdata->item_fail_flag |= 0x8;			/* 0x1e9b0 */
		}
	}
	/* 8) bit10 auxiliary_freq_noise */
	if (true == test_item->auxiliary_freq_noise_test) {		/* 0x1e9a8 */
		ret = ft5672_auxiliary_freq_noise_test(tdata, &temp_result);
		if ((ret < 0) || (false == temp_result)) {
			tdata->item_fail_flag |= 0x200;			/* 0x20c48 */
		}
	}
	if (true == test_item->jump_freq_noise_test) {			/* 0x20c40 */
		ret = ft5672_jump_freq_noise_test(tdata, &temp_result);
		if ((ret < 0) || (false == temp_result)) {
			tdata->item_fail_flag |= 0x400;			/* 0x21328 */
		}
	}
	/* 10) bit8 rst_test */
	if (true == test_item->rst_test) {				/* 0x211dc */
		ret = ft5672_rst_test(tdata, &temp_result);
		if ((ret < 0) || (false == temp_result)) {
			tdata->item_fail_flag |= 0x80;			/* 0x214d8 */
		}
	}
	if (true == test_item->rawshift_test) {				/* 0x214e8 */
		if (tdata->rawshift_pic_white_result == 3 ||			/* +0xc04 */
		    tdata->rawshift_pic_black_result == 3) {			/* +0xc00 */
			tdata->item_fail_flag |= 0x100;			/* 0x21504 */
		}
	}

	ret = fts_test_write_reg(FACTORY_REG_NOMAPPING, tdata->mapping);/* 0x21510 (0x54) */
	ft5672_read_lockdown();
	fts_test_write_command(0x07);
	msleep(200);						/* 0x2181c */
	enter_factory_mode();						/* 0x21828 */
	FTS_TEST_INFO("============Test result: 0x%x", tdata->item_fail_flag);/*0x21838*/
	test_result = (tdata->item_fail_flag == 0);			/* 0x21860 cset eq */
	FTS_TEST_FUNC_EXIT();						/* 0x2184c */
	return test_result;
}

static void save_data_ft5672(char *buf, int *data_length)
{
	struct fts_test *tdata = fts_ftest;
	struct mc_sc_testitem *test_item = &tdata->ic.mc_sc.u.item;
	struct mc_sc_threshold *thr = &fts_ftest->ic.mc_sc.thr;
	u32 cnt = 0;
	u32 tmp_cnt = 0;
	int *tmp_data = NULL;
	int line_num = 11;
	int i = 0;
	int j = 0;
	u8 tx = tdata->node.tx_num;
	u8 rx = tdata->node.rx_num;
	u8 sc_rx = (tdata->sc_node.tx_num > tdata->sc_node.rx_num) ?
		   tdata->sc_node.tx_num : tdata->sc_node.rx_num;

	cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
			"ECC, 85, 170, IC Name, %s, IC Code, %x\n",
			tdata->ic_name, 0);
	cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
			"TestItem Num, %d, ", tdata->csv_item_cnt);	/* +0xc0 */

	if (true == test_item->rawdata_test) {				/* bit0 */
		cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
				"%s, %d, %d, %d, %d, %d, ", "Rawdata Test",
				CODE_M_RAWDATA_TEST, tx, rx, line_num, 2);
		line_num += tx;
	}
	if (true == test_item->rawdata_uniformity_test) {		/* bit1 */
		if (thr->basic.uniformity_check_tx) {			/* +0x108 */
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
					"%s, %d, %d, %d, %d, %d, ",
					"Rawdata Uniformity Test",
					CODE_M_RAWDATA_UNIFORMITY_TEST,
					tx, rx, line_num, 1);
			line_num += tx;
		}
		if (thr->basic.uniformity_check_rx) {			/* +0x10c */
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
					"%s, %d, %d, %d, %d, %d, ",
					"Rawdata Uniformity Test",
					CODE_M_RAWDATA_UNIFORMITY_TEST,
					tx, rx, line_num, 2);
			line_num += tx;
		}
	}
	if (true == test_item->panel_differ_test) {			/* bit5 */
		cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
				"%s, %d, %d, %d, %d, %d, ", "Panel Differ Test",
				CODE_M_PANELDIFFER_TEST, tx, rx, line_num, 1);
		line_num += tx;
	}
	if (true == test_item->noise_test) {				/* bit6 */
		cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
				"%s, %d, %d, %d, %d, %d, ", "Noise Test",
				CODE_M_NOISE_TEST, tx, rx, line_num, 1);
		line_num += tx;
		cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
				"%s, %d, %d, %d, %d, %d, ", "Null Noise",
				41, 1, 1, line_num, 1);
		line_num += 1;
	}
	if (true == test_item->auxiliary_freq_noise_test) {		/* bit10 */
		if (tdata->csv_item_af_noise & 0x01) {			/* +0xd4 */
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
				"%s, %d, %d, %d, %d, %d, ",
				"Auxiliary Freq Noise Test", CODE_M_NOISE_TEST,
				tx, rx, line_num, 1);
			line_num += tx;
		}
		if (tdata->csv_item_af_noise & 0x02) {
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
				"%s, %d, %d, %d, %d, %d, ",
				"Auxiliary Freq Noise Test", CODE_M_NOISE_TEST,
				tx, rx, line_num, 2);
			line_num += tx;
		}
		if (tdata->csv_item_af_noise & 0x04) {
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
				"%s, %d, %d, %d, %d, %d, ",
				"Auxiliary Freq Noise Test", CODE_M_NOISE_TEST,
				tx, rx, line_num, 3);
			line_num += tx;
		}
		if (tdata->csv_item_af_noise & 0x08) {
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
				"%s, %d, %d, %d, %d, %d, ",
				"Auxiliary Freq Noise Test", CODE_M_NOISE_TEST,
				tx, rx, line_num, 4);
			line_num += tx;
		}
		if (tdata->csv_item_af_noise & 0x10) {
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
				"%s, %d, %d, %d, %d, %d, ",
				"Auxiliary Freq Noise Test", CODE_M_NOISE_TEST,
				tx, rx, line_num, 5);
			line_num += tx;
		}
		if (tdata->csv_item_af_noise & 0x20) {
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
				"%s, %d, %d, %d, %d, %d, ",
				"Auxiliary Freq Noise Test", CODE_M_NOISE_TEST,
				tx, rx, line_num, 6);
			line_num += tx;
		}
	}
	if (true == test_item->scap_rawdata_test) {			/* bit3 */
		if (tdata->csv_item_sraw & 0x01) {			/* +0xc4 */
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
				"%s, %d, %d, %d, %d, %d, ",
				"SCAP Rawdata Test", CODE_M_SCAP_RAWDATA_TEST,
				2, sc_rx, line_num, 1);
			line_num += 2;
		}
		if (tdata->csv_item_sraw & 0x02) {
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
				"%s, %d, %d, %d, %d, %d, ",
				"SCAP Rawdata Test", CODE_M_SCAP_RAWDATA_TEST,
				2, sc_rx, line_num, 2);
			line_num += 2;
		}
		if (tdata->csv_item_sraw & 0x04) {
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
				"%s, %d, %d, %d, %d, %d, ",
				"SCAP Rawdata Test", CODE_M_SCAP_RAWDATA_TEST,
				2, sc_rx, line_num, 3);
			line_num += 2;
		}
	}
	if (true == test_item->scap_cb_test) {				/* bit2 */
		if (tdata->csv_item_scb & 0x01) {			/* +0xc8 */
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
				"%s, %d, %d, %d, %d, %d, ",
				"SCAP CB Test", CODE_M_SCAP_CB_TEST,
				2, sc_rx, line_num, 1);
			line_num += 2;
		}
		if (tdata->csv_item_scb & 0x02) {
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
				"%s, %d, %d, %d, %d, %d, ",
				"SCAP CB Test", CODE_M_SCAP_CB_TEST,
				2, sc_rx, line_num, 2);
			line_num += 2;
		}
		if (tdata->csv_item_scb & 0x04) {
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
				"%s, %d, %d, %d, %d, %d, ",
				"SCAP CB Test", CODE_M_SCAP_CB_TEST,
				2, sc_rx, line_num, 3);
			line_num += 2;
		}
	}
	cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt, "\n\n\n\n\n\n\n\n\n");

	if (true == test_item->rawdata_test && tdata->item1_data) {
		for (i = 0; i < tdata->node.node_num; i++) {
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt, "%d,",
					tdata->item1_data[i]);
			if (((i + 1) % tdata->node.rx_num) == 0)
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt, "\n");
		}
	}
	if (true == test_item->rawdata_uniformity_test && tdata->item2_data) {
		tmp_cnt = 0;
		if (thr->basic.uniformity_check_tx) {
			tmp_data = tdata->item2_data + tmp_cnt;
			for (i = 0; i < tdata->node.node_num; i++) {
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
						"%d,", tmp_data[i]);
				if (((i + 1) % tdata->node.rx_num) == 0)
					cnt += snprintf(buf + cnt,
							CSV_BUFFER_LEN - cnt, "\n");
			}
			tmp_cnt += tdata->node.node_num;
		}
		if (thr->basic.uniformity_check_rx) {
			tmp_data = tdata->item2_data + tmp_cnt;
			for (i = 0; i < tdata->node.node_num; i++) {
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
						"%d,", tmp_data[i]);
				if (((i + 1) % tdata->node.rx_num) == 0)
					cnt += snprintf(buf + cnt,
							CSV_BUFFER_LEN - cnt, "\n");
			}
			tmp_cnt += tdata->node.node_num;
		}
	}
	if (true == test_item->panel_differ_test && tdata->item5_data) {
		for (i = 0; i < tdata->node.node_num; i++) {
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt, "%d,",
					tdata->item5_data[i]);
			if (((i + 1) % tdata->node.rx_num) == 0)
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt, "\n");
		}
	}
	if (true == test_item->noise_test && tdata->item6_data) {
		for (i = 0; i < tdata->node.node_num; i++) {
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt, "%d,",
					tdata->item6_data[i]);
			if (((i + 1) % tdata->node.rx_num) == 0)
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt, "\n");
		}
		cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt, "%d,\n",
				tdata->null_noise_value);
	}
	if (true == test_item->scap_rawdata_test && tdata->item4_data) {
		tmp_cnt = 0;
		if (tdata->csv_item_sraw & 0x01) {
			tmp_data = tdata->item4_data + tmp_cnt;
			for (i = 0; i < tdata->sc_node.rx_num; i++)
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
						"%d,", tmp_data[i]);
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt, "\n");
			for (i = tdata->sc_node.rx_num; i < tdata->sc_node.node_num; i++)
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
						"%d,", tmp_data[i]);
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt, "\n");
			tmp_cnt += tdata->sc_node.node_num;
		}
	}
	if (true == test_item->scap_cb_test && tdata->item3_data) {
		tmp_cnt = 0;
		if (tdata->csv_item_scb & 0x01) {
			tmp_data = tdata->item3_data + tmp_cnt;
			for (i = 0; i < tdata->sc_node.rx_num; i++)
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
						"%d,", tmp_data[i]);
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt, "\n");
			for (i = tdata->sc_node.rx_num; i < tdata->sc_node.node_num; i++)
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
						"%d,", tmp_data[i]);
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt, "\n");
			tmp_cnt += tdata->sc_node.node_num;
		}
	}
	cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt, "\n\n\n");

	cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
			(tdata->item_fail_flag == 0) ? "TP test result: OK\n" : "TP test result: NG\n");
	cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt, "IC name: %s\n",
			tdata->ic_name);
	cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt, "Version: 0x%x\n",
			tdata->fw_ver);
	cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt, "Lockdown info: ");
	for (i = 0; i < 8; i++)
		cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt, "0x%x ",
				tdata->lockdown_info[i]);		/* +0x1158 */

	cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
			(tdata->item_fail_flag & 0x1) ? "Item name=\"rawdata test\" reslut=NG\n"
					      : "Item name=\"rawdata test\" reslut=OK\n");
	cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
			(tdata->item_fail_flag & 0x2) ? "Item name=\"uniformity test\" reslut=NG\n"
					      : "Item name=\"uniformity test\" reslut=OK\n");
	cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
			(tdata->item_fail_flag & 0x4) ? "Item name=\"panel diff test\" reslut=NG\n"
					      : "Item name=\"panel diff test\" reslut=OK\n");
	cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
			(tdata->item_fail_flag & 0x8) ? "Item name=\"noise test\" reslut=NG\n"
					      : "Item name=\"noise test\" reslut=OK\n");
	cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
			(tdata->item_fail_flag & 0x10) ? "Item name=\"scap rawdata test\" reslut=NG\n"
					      : "Item name=\"scap rawdata test\" reslut=OK\n");
	cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
			(tdata->item_fail_flag & 0x20) ? "Item name=\"cb test\" reslut=NG\n"
					      : "Item name=\"cb test\" reslut=OK\n");
	cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
			(tdata->item_fail_flag & 0x40) ? "Item name=\"short test\" reslut=NG\n"
					      : "Item name=\"short test\" reslut=OK\n");
	cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
			(tdata->item_fail_flag & 0x80) ? "Item name=\"reset test\" reslut=NG\n"
					      : "Item name=\"reset test\" reslut=OK\n");
	cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
			(tdata->item_fail_flag & 0x100) ? "Item name=\"rawshift test\" reslut=NG\n"
					      : "Item name=\"rawshift test\" reslut=OK\n");
	cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
			(tdata->item_fail_flag & 0x200) ? "Item name=\"auxiliary freq noise test\" reslut=NG\n"
					      : "Item name=\"auxiliary freq noise test\" reslut=OK\n");

#define SAVE_LIMIT_TABLE(start_str, end_str, ptr)			\
	do {								\
		cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,	\
				start_str "\n");			\
		for (i = 0; i < tdata->node.node_num; i++) {		\
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt, "%d,",\
					(ptr)[i]);			\
			if (((i + 1) % tdata->node.rx_num) == 0)	\
				cnt += snprintf(buf + cnt,		\
						CSV_BUFFER_LEN - cnt, "\n");\
		}							\
		cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,	\
				end_str "\n");				\
	} while (0)

	if (true == test_item->rawdata_test && thr->rawdata_h_max)
		SAVE_LIMIT_TABLE("MaxRawdataLimitStart", "MaxRawdataLimitEnd",
				 thr->rawdata_h_max);
	if (true == test_item->rawdata_test && thr->rawdata_h_min)
		SAVE_LIMIT_TABLE("MinRawdataLimitStart", "MinRawdataLimitEnd",
				 thr->rawdata_h_min);
	if (true == test_item->rawdata_uniformity_test && thr->tx_linearity_max)
		SAVE_LIMIT_TABLE("MaxTxLinearityLimitStart", "MaxTxLinearityLimitEnd",
				 thr->tx_linearity_max);
	if (true == test_item->rawdata_uniformity_test && thr->tx_linearity_min)
		SAVE_LIMIT_TABLE("MinTxLinearityLinitStart", "MinTxLinearityLimitEnd",
				 thr->tx_linearity_min);
	if (true == test_item->rawdata_uniformity_test && thr->rx_linearity_max)
		SAVE_LIMIT_TABLE("MaxRxLinearityLimitStart", "MaxRxLinearityLimitEnd",
				 thr->rx_linearity_max);
	if (true == test_item->rawdata_uniformity_test && thr->rx_linearity_min)
		SAVE_LIMIT_TABLE("MinRxLinearityLinitStart", "MinRxLinearityLimitEnd",
				 thr->rx_linearity_min);
	if (true == test_item->scap_cb_test && thr->scap_cb_on_min)
		SAVE_LIMIT_TABLE("MaxScapCBOnLimitStart", "MaxScapCBOnLimitEnd",
				 thr->scap_cb_on_max);
	if (true == test_item->scap_cb_test && thr->scap_cb_on_min)
		SAVE_LIMIT_TABLE("MinScapCBOnLinitStart", "MinScapCBOnLimitEnd",
				 thr->scap_cb_on_min);
	if (true == test_item->scap_cb_test && thr->scap_cb_off_min)
		SAVE_LIMIT_TABLE("MaxScapCBOffLimitStart", "MaxScapCBOffLimitEnd",
				 thr->scap_cb_off_max);
	if (true == test_item->scap_cb_test && thr->scap_cb_off_min)
		SAVE_LIMIT_TABLE("MinScapCBOffLinitStart", "MinScapCBOffLimitEnd",
				 thr->scap_cb_off_min);
	if (true == test_item->scap_rawdata_test && thr->scap_rawdata_on_min)
		SAVE_LIMIT_TABLE("MaxScapRawdataOnLimitStart",
				 "MaxScapRawdataOnLimitEnd", thr->scap_rawdata_on_max);
	if (true == test_item->scap_rawdata_test && thr->scap_rawdata_on_min)
		SAVE_LIMIT_TABLE("MinScapRawdataOnLinitStart",
				 "MinScapRawdataOnLimitEnd", thr->scap_rawdata_on_min);
	if (true == test_item->scap_rawdata_test && thr->scap_rawdata_off_min)
		SAVE_LIMIT_TABLE("MaxScapRawdataOffLimitStart",
				 "MaxScapRawdataOffLimitEnd", thr->scap_rawdata_off_max);
	if (true == test_item->scap_rawdata_test && thr->scap_rawdata_off_min)
		SAVE_LIMIT_TABLE("MinScapRawdataOffLinitStart",
				 "MinScapRawdataOffLimitEnd", thr->scap_rawdata_off_min);
	if (true == test_item->panel_differ_test && thr->panel_differ_min)
		SAVE_LIMIT_TABLE("MaxPanelDiffLimitStart", "MaxPanelDiffLimitEnd",
				 thr->panel_differ_max);
	if (true == test_item->panel_differ_test && thr->panel_differ_min)
		SAVE_LIMIT_TABLE("MinPanelDiffLimitStart", "MinPanelDiffLimitEnd",
				 thr->panel_differ_min);
	if (true == test_item->noise_test && thr->noise_min)
		SAVE_LIMIT_TABLE("MaxNoiseLimitStart", "MaxNoiseLimitEnd",
				 thr->noise_max);
	if (true == test_item->noise_test && thr->noise_min)
		SAVE_LIMIT_TABLE("MinNoiseLimitStart", "MinNoiseLimitEnd",
				 thr->noise_min);
#undef SAVE_LIMIT_TABLE

	cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt, "ItemDataRecord\n");/*0x268e4*/
	if (true == test_item->rawdata_test && tdata->item1_data) {
		cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
				"RawDataRecord max=%d min=%d\n",
				tdata->rawdata_max, tdata->rawdata_min);/*+0x1160 / +0x1164*/
		for (i = 0; i < tdata->node.node_num; i++) {
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt, "%d,",
					tdata->item1_data[i]);
			if (((i + 1) % tdata->node.rx_num) == 0)
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt, "\n");
		}
		if (tdata->fail_buf[0].fail_num >= 1) {			/* 0x2699c */
			struct fts_test_fail_node *nd = &tdata->fail_buf[0].node[0];
			for (i = 0; i < tdata->fail_buf[0].fail_num; i++, nd++) {
				BUG_ON(i >= FTS_TEST_FAIL_NODE_MAX);	/* 0x5dc */
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
					"test fail  node(%4d  %4d)=%5d  range=(%5d  %5d)\n",
					nd->tx, nd->rx, nd->val, nd->min, nd->max);/*0x269b8*/
			}
		}
	}
#define SAVE_REC_ROW(arr) do {						\
		for (i = 0; i < tdata->node.node_num; i++) {		\
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,	\
					"%d,", (arr)[i]);		\
			if (((i + 1) % tdata->node.rx_num) == 0)	\
				cnt += snprintf(buf + cnt,		\
						CSV_BUFFER_LEN - cnt, "\n");\
		}							\
	} while (0)
#define SAVE_FAIL_NODE(fb) do {						\
		if (tdata->fail_buf[fb].fail_num >= 1) {		\
			struct fts_test_fail_node *nd =			\
				&tdata->fail_buf[fb].node[0];		\
			for (i = 0; i < tdata->fail_buf[fb].fail_num; i++, nd++) {\
				BUG_ON(i >= FTS_TEST_FAIL_NODE_MAX);	\
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,\
					"test fail  node(%4d  %4d)=%5d  range=(%5d  %5d)\n",\
					nd->tx, nd->rx, nd->val, nd->min, nd->max);\
			}						\
		}							\
	} while (0)
#define SAVE_FAIL_CH(fb) do {						\
		if (tdata->fail_buf[fb].fail_num >= 1) {		\
			struct fts_test_fail_node *nd =			\
				&tdata->fail_buf[fb].node[0];		\
			for (i = 0; i < tdata->fail_buf[fb].fail_num; i++, nd++) {\
				BUG_ON(i >= FTS_TEST_FAIL_NODE_MAX);	\
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,\
					"test fail  CH%d=%5d  range=(%5d  %5d)\n",\
					nd->tx, nd->val, nd->min, nd->max);\
			}						\
		}							\
	} while (0)

	if (true == test_item->rawdata_uniformity_test && tdata->item2_data) {
		cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
				"RawdataUniformityDataRecord\n");	/* 0x26a18 */
		tmp_cnt = 0;
		if (thr->basic.uniformity_check_tx) {			/* 0x26a24 */
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
					"Txlinearity max=%d min=%d\n",
					tdata->tx_linearity_result_max,
					tdata->tx_linearity_result_min);/*0x1168/0x116c*/
			SAVE_REC_ROW(tdata->item2_data + tmp_cnt);
			SAVE_FAIL_NODE(1);				/* 0x26ad0 */
			tmp_cnt += tdata->node.node_num;
		}
		if (thr->basic.uniformity_check_rx) {			/* 0x26b38 */
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
					"Rxlinearity max=%d min=%d\n",
					tdata->rx_linearity_result_max,
					tdata->rx_linearity_result_min);/*0x1170/0x1174*/
			SAVE_REC_ROW(tdata->item2_data + tmp_cnt);
			SAVE_FAIL_NODE(2);				/* 0x26bf4 */
			tmp_cnt += tdata->node.node_num;
		}
		if (tdata->uniformity_min_max_value < thr->basic.uniformity_min_max_hole) {
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
				"test fail  min_max out of range  thr=%4d  current_value=%4d\n",
				thr->basic.uniformity_min_max_hole,
				tdata->uniformity_min_max_value);	/* 0x26c58-0x26c78 */
		}
	}
	if (true == test_item->panel_differ_test && tdata->item5_data) {	/* 0x26c80 */
		cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
				"PanelDiffRecord max=%d min=%d\n",
				tdata->panel_differ_max,
				tdata->panel_differ_min);		/* 0x26ca4 */
		SAVE_REC_ROW(tdata->item5_data);
		SAVE_FAIL_NODE(3);					/* 0x26d38 */
	}
	if (true == test_item->noise_test && tdata->item6_data) {		/* 0x26d94 */
		cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
				"NoiseRecord max=%d min=%d\n",
				tdata->noise_result_max,
				tdata->noise_result_min);		/* 0x26db8 */
		SAVE_REC_ROW(tdata->item6_data);
		cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt, "%d,\n",
				tdata->null_noise_value);		/* 0x26e48 [x20+0xe8] */
		SAVE_FAIL_NODE(8);					/* 0x26e68 */
	}
	if (true == test_item->auxiliary_freq_noise_test && tdata->item7_data) {/*0x26ec8*/
		int *af_fre[6] = {
			&thr->basic.auxiliary_fre_noise_test_fre0,
			&thr->basic.auxiliary_fre_noise_test_fre1,
			&thr->basic.auxiliary_fre_noise_test_fre2,
			&thr->basic.auxiliary_fre_noise_test_fre3,
			&thr->basic.auxiliary_fre_noise_test_fre4,
			&thr->basic.auxiliary_fre_noise_test_fre5,
		};

		for (i = 0; i < 6; i++) {
			if (*af_fre[i] == 0)
				continue;
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
				"AuxiliaryFreq[%d]NoiseRecord max=%d min=%d\n",
				i, tdata->aux_noise_max[i],
				tdata->aux_noise_min[i]);	/* 0x26f9c */
			for (j = 0; j < tdata->node.node_num; j++) {
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
					"%d,", tdata->item7_data[i * tdata->node.node_num + j]);
				if (((j + 1) % tdata->node.rx_num) == 0)
					cnt += snprintf(buf + cnt,
							CSV_BUFFER_LEN - cnt, "\n");
			}
			SAVE_FAIL_NODE(11 + i);				/* 0x27034 */
		}
	}
	if (true == test_item->scap_rawdata_test && tdata->item4_data) {/* 0x270a0 */
		tmp_cnt = 0;
		cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
				"ScapRawdataRecord\n");			/* 0x270bc */
		if (tdata->csv_item_sraw & 0x01) {
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
				"ScapRawdataOn max=%d min=%d\n",
				tdata->scap_rawdata_on_result_max,
				tdata->scap_rawdata_on_result_min);/*0x1188/0x118c*/
			for (i = 0; i < tdata->sc_node.rx_num; i++)
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
						"%d,", tdata->item4_data[tmp_cnt + i]);
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt, "\n");
			for (i = tdata->sc_node.rx_num; i < tdata->sc_node.node_num; i++)
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
						"%d,", tdata->item4_data[tmp_cnt + i]);
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt, "\n");
			SAVE_FAIL_CH(6);				/* 0x271b8 */
			tmp_cnt += tdata->sc_node.node_num;
		}
		if (tdata->csv_item_sraw & 0x02) {
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
				"ScapRawdataOff max=%d min=%d\n",
				tdata->scap_rawdata_off_result_max,
				tdata->scap_rawdata_off_result_min);/*0x1190/0x1194*/
			for (i = 0; i < tdata->sc_node.rx_num; i++)
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
						"%d,", tdata->item4_data[tmp_cnt + i]);
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt, "\n");
			for (i = tdata->sc_node.rx_num; i < tdata->sc_node.node_num; i++)
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
						"%d,", tdata->item4_data[tmp_cnt + i]);
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt, "\n");
			SAVE_FAIL_CH(7);				/* 0x27308 */
			tmp_cnt += tdata->sc_node.node_num;
		}
		if (tdata->csv_item_sraw & 0x04) {
			for (i = 0; i < tdata->sc_node.rx_num; i++)
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
						"%d,", tdata->item4_data[tmp_cnt + i]);
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt, "\n");
			for (i = tdata->sc_node.rx_num; i < tdata->sc_node.node_num; i++)
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
						"%d,", tdata->item4_data[tmp_cnt + i]);
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt, "\n");
		}
	}
	if (true == test_item->scap_cb_test && tdata->item3_data) {	/* 0x27428 */
		tmp_cnt = 0;
		cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
				"ScapCBRecord\n");			/* 0x27440 */
		if (tdata->csv_item_scb & 0x01) {
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
				"ScapCBOn max=%d min=%d\n",
				tdata->scap_cb_on_result_max,
				tdata->scap_cb_on_result_min);		/*0x1178/0x117c*/
			for (i = 0; i < tdata->sc_node.rx_num; i++)
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
						"%d,", tdata->item3_data[tmp_cnt + i]);
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt, "\n");
			for (i = tdata->sc_node.rx_num; i < tdata->sc_node.node_num; i++)
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
						"%d,", tdata->item3_data[tmp_cnt + i]);
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt, "\n");
			SAVE_FAIL_CH(4);				/* 0x27538 */
			tmp_cnt += tdata->sc_node.node_num;
		}
		if (tdata->csv_item_scb & 0x02) {
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
				"ScapCBOff max=%d min=%d\n",
				tdata->scap_cb_off_result_max,
				tdata->scap_cb_off_result_min);		/*0x1180/0x1184*/
			for (i = 0; i < tdata->sc_node.rx_num; i++)
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
						"%d,", tdata->item3_data[tmp_cnt + i]);
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt, "\n");
			for (i = tdata->sc_node.rx_num; i < tdata->sc_node.node_num; i++)
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
						"%d,", tdata->item3_data[tmp_cnt + i]);
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt, "\n");
			SAVE_FAIL_CH(5);				/* 0x27694 */
			tmp_cnt += tdata->sc_node.node_num;
		}
		if (tdata->csv_item_scb & 0x04) {
			for (i = 0; i < tdata->sc_node.rx_num; i++)
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
						"%d,", tdata->item3_data[tmp_cnt + i]);
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt, "\n");
			for (i = tdata->sc_node.rx_num; i < tdata->sc_node.node_num; i++)
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
						"%d,", tdata->item3_data[tmp_cnt + i]);
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt, "\n");
		}
	}
	if (true == test_item->jump_freq_noise_test && tdata->item8_data) {/* 0x277b8 */
		for (i = 0; i < 15; i++) {
			if (!(tdata->jump_fre_noise_item_mask & (1 << i)))
				continue;
			switch (i) {
			case 0:
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
					"JumpFreqNoise[0->1]Record max=%d min=%d\n",
					tdata->jump_fre_noise_max[0], tdata->jump_fre_noise_min[0]);
				break;
			case 1:
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
					"JumpFreqNoise[0->2]Record max=%d min=%d\n",
					tdata->jump_fre_noise_max[1], tdata->jump_fre_noise_min[1]);
				break;
			case 2:
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
					"JumpFreqNoise[0->3]Record max=%d min=%d\n",
					tdata->jump_fre_noise_max[2], tdata->jump_fre_noise_min[2]);
				break;
			case 3:
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
					"JumpFreqNoise[0->4]Record max=%d min=%d\n",
					tdata->jump_fre_noise_max[3], tdata->jump_fre_noise_min[3]);
				break;
			case 4:
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
					"JumpFreqNoise[0->5]Record max=%d min=%d\n",
					tdata->jump_fre_noise_max[4], tdata->jump_fre_noise_min[4]);
				break;
			case 5:
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
					"JumpFreqNoise[1->2]Record max=%d min=%d\n",
					tdata->jump_fre_noise_max[5], tdata->jump_fre_noise_min[5]);
				break;
			case 6:
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
					"JumpFreqNoise[1->3]Record max=%d min=%d\n",
					tdata->jump_fre_noise_max[6], tdata->jump_fre_noise_min[6]);
				break;
			case 7:
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
					"JumpFreqNoise[1->4]Record max=%d min=%d\n",
					tdata->jump_fre_noise_max[7], tdata->jump_fre_noise_min[7]);
				break;
			case 8:
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
					"JumpFreqNoise[1->5]Record max=%d min=%d\n",
					tdata->jump_fre_noise_max[8], tdata->jump_fre_noise_min[8]);
				break;
			case 9:
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
					"JumpFreqNoise[2->3]Record max=%d min=%d\n",
					tdata->jump_fre_noise_max[9], tdata->jump_fre_noise_min[9]);
				break;
			case 10:
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
					"JumpFreqNoise[2->4]Record max=%d min=%d\n",
					tdata->jump_fre_noise_max[10], tdata->jump_fre_noise_min[10]);
				break;
			case 11:
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
					"JumpFreqNoise[2->5]Record max=%d min=%d\n",
					tdata->jump_fre_noise_max[11], tdata->jump_fre_noise_min[11]);
				break;
			case 12:
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
					"JumpFreqNoise[3->4]Record max=%d min=%d\n",
					tdata->jump_fre_noise_max[12], tdata->jump_fre_noise_min[12]);
				break;
			case 13:
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
					"JumpFreqNoise[3->5]Record max=%d min=%d\n",
					tdata->jump_fre_noise_max[13], tdata->jump_fre_noise_min[13]);
				break;
			default:	/* case 14 */
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
					"JumpFreqNoise[4->5]Record max=%d min=%d\n",
					tdata->jump_fre_noise_max[14], tdata->jump_fre_noise_min[14]);
				break;
			}
			for (j = 0; j < tdata->node.node_num; j++) {
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
					"%d,", tdata->item8_data[i * tdata->node.node_num + j]);
				if (((j + 1) % tdata->node.rx_num) == 0)
					cnt += snprintf(buf + cnt,
							CSV_BUFFER_LEN - cnt, "\n");
			}
			SAVE_FAIL_NODE(17 + i);				/* 0x279fc */
		}
	}
	if (thr->basic.rawshift_pic == 1) {				/* 0x27a68 [x20+0x290] */
		cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
				"RawshiftPicRecord\n");			/* 0x27a7c */
		if (tdata->rawshift_result_mask & 0x01) {		/* 0x27a88 [x20+0xd0] */
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
				"RawshiftPic white max=%d min=%d\n",
				tdata->rawshift_white_max,
				tdata->rawshift_white_min);	/*0x12ac/0x12b0*/
			SAVE_REC_ROW(tdata->rawshift_pic_white_data);/*0x127a34*/
		}
		if (tdata->rawshift_result_mask & 0x02) {		/* 0x27b30 */
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
				"RawshiftPic black max=%d min=%d\n",
				tdata->rawshift_black_max,
				tdata->rawshift_black_min);	/*0x12a4/0x12a8*/
			SAVE_REC_ROW(tdata->rawshift_pic_black_data);/*0x12d7f4*/
		}
		if (tdata->rawshift_result_mask & 0x04) {		/* 0x27bdc */
			cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
				"RawshiftPic max=%d min=%d\n",
				tdata->rawshift_pic_differ_max,
				tdata->rawshift_pic_differ_min);/*0x12b4/0x12b8*/
			SAVE_REC_ROW(tdata->rawshift_pic_differ_data);/*0x1335b4*/
			SAVE_FAIL_NODE(10);				/* 0x27c80 fail[10] */
		}
	}
	if (true == test_item->short_test) {				/* 0x27ce4 test_item bit4 */
		cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
				"ShortTestRecord\n");			/* 0x27cf8 */
		if (tdata->fail_buf[32].fail_num >= 1) {		/* 0xeb940 */
			struct fts_test_fail_node *nd =
				&tdata->fail_buf[32].node[0];

			for (i = 0; i < tdata->fail_buf[32].fail_num; i++, nd++) {
				BUG_ON(i >= FTS_TEST_FAIL_NODE_MAX);
				cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
					"test fail  ch%4d=%5d < min=(%5d)\n",
					nd->tx, nd->val, nd->min);/* 0x27d24 */
			}
		}
	}
#undef SAVE_REC_ROW
#undef SAVE_FAIL_NODE
#undef SAVE_FAIL_CH

	cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
			(tdata->item_fail_flag == 0) ? "test_result:[PASS]" : "test_result:[Failure]");
	cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
			(tdata->item_fail_flag & 0x1) ? "-0F" : "-0P");
	cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
			(tdata->item_fail_flag & 0x2) ? "-1F" : "-1P");
	cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
			(tdata->item_fail_flag & 0x4) ? "-2F" : "-2P");
	cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
			(tdata->item_fail_flag & 0x8) ? "-3F" : "-3P");
	cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
			(tdata->item_fail_flag & 0x10) ? "-4F" : "-4P");
	cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
			(tdata->item_fail_flag & 0x20) ? "-5F" : "-5P");
	cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
			(tdata->item_fail_flag & 0x40) ? "-6F" : "-6P");
	cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
			(tdata->item_fail_flag & 0x80) ? "-7F" : "-7P");
	cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
			(tdata->item_fail_flag & 0x100) ? "-8F" : "-8P");
	cnt += snprintf(buf + cnt, CSV_BUFFER_LEN - cnt,
			(tdata->item_fail_flag & 0x200) ? "-9F" : "-9P");

	*data_length = cnt;						/* 0x27f48 */
	free_item_data(tdata);						/* 0x27f5c */
}

static int get_rawshift_fre_data(struct fts_test *tdata, int *data, u8 fre,
				 u8 frames, bool *valid)
{
	int ret = 0;
	int i = 0;
	int j = 0;
	int ok = 0;
	int *buf = NULL;

	if (!data) {
		FTS_TEST_SAVE_ERR("data is null\n");
		*valid = 0;
		return -EINVAL;
	}

	buf = fts_malloc(tdata->node.node_num * sizeof(int));
	if (!buf) {
		FTS_TEST_SAVE_ERR("memory temp_rawdata malloc fails");
		*valid = 0;
		return 0;
	}

	ret = fts_test_write_reg(0x0A, fre);
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("set fre%d fail,ret=%d\n", fre, ret);
		goto out_valid;
	}
	sys_delay(18);				/* 0x2abd8: w0=18 */
	ret = wait_state_update(TEST_RETVAL_AA);	/* 0x2abe4: w0=0xAA */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("wait state update fail\n");
		goto out_valid;
	}
	ret = start_scan();			/* 0x2abec */
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("scan fail\n");
		goto out_valid;
	}

	(void)get_rawdata(buf);
	(void)get_rawdata(buf);
	(void)get_rawdata(buf);

	for (i = 0; i < frames; i++) {
		if (get_rawdata(buf) == 0) {
			for (j = 0; j < tdata->node.node_num; j++)
				data[j] += buf[j];
			ok++;
		}
	}

	if (ok) {
		for (j = 0; j < tdata->node.node_num; j++)
			data[j] /= ok;
		*valid = 1;
	} else {
		*valid = 0;
	}

	fts_free_proc(buf);
	return ret;

out_valid:
	fts_free_proc(buf);
	*valid = 1;
	return ret;
}

static int ft5672_rawshift_fre_test(void)
{
	struct fts_test *tdata = fts_ftest;
	int ret = 0;
	int i = 0;
	int idx = 0;
	int data_valid = 0;
	int fail = 0;
	int frames = 0;
	int *rawdata = NULL;
	int *fre_max = NULL;	/* rawshift_fre_data + 6*node_num */
	int *fre_min = NULL;	/* rawshift_fre_data + 7*node_num */
	int *differ = NULL;	/* rawshift_fre_data + 8*node_num */
	bool valid[6] = { false };
	int d = 0;

	frames = tdata->ic.mc_sc.thr.basic.rawshift_fre_frames;
	FTS_TEST_SAVE_INFO("\n============ Test Item: RawShift Fre Test\n");
	tdata->csv_item_cnt++;

	rawdata = tdata->rawshift_fre_data;
	if (!rawdata || !tdata->ic.mc_sc.thr.basic.rawshift_fre || !tdata->ic.mc_sc.thr.basic.rawshift_fre_threshold) {
		FTS_TEST_SAVE_ERR("rawshift_fre_data/rawshift_fre/rawshift_fre_threshold is null\n");
		ret = -EINVAL;
		data_valid = 0;
		goto check;
	}

	enter_factory_mode();				/* 0x28280 */

	fre_min = rawdata + 7 * tdata->node.node_num;
	fre_max = rawdata + 6 * tdata->node.node_num;
	differ = rawdata + 8 * tdata->node.node_num;

	for (i = 0; i < tdata->node.node_num; i++) {
		fre_max[i] = 0;
		fre_min[i] = 0xFFFF;
	}
	tdata->rawshift_raw_max = 0;
	tdata->rawshift_raw_min = 0xFFFF;
	tdata->rawshift_raw_max2 = 0;
	tdata->rawshift_raw_min2 = 0xFFFF;

	for (i = 0; i < 6; i++) {
		valid[i] = 1;
		tdata->rawshift_fre_max[i] = 0;
		tdata->rawshift_fre_min[i] = 0xFFFF;
		switch (i) {
		case 0:
			if (!tdata->ic.mc_sc.thr.basic.rawshift_fre_freq[0])
				continue;
			break;
		case 1:
			if (!tdata->ic.mc_sc.thr.basic.rawshift_fre_freq[1])
				continue;
			break;
		case 2:
			if (!tdata->ic.mc_sc.thr.basic.rawshift_fre_freq[2])
				continue;
			break;
		case 3:
			if (!tdata->ic.mc_sc.thr.basic.rawshift_fre_freq[3])
				continue;
			break;
		case 4:
			if (!tdata->ic.mc_sc.thr.basic.rawshift_fre_freq[4])
				continue;
			break;
		case 5:
			if (!tdata->ic.mc_sc.thr.basic.rawshift_fre_freq[5])
				continue;
			break;
		}
		FTS_TEST_INFO("switch to freq %d to test rawshift", i);
		ret = get_rawshift_fre_data(tdata, rawdata + idx, i, frames, &valid[i]);
		if (ret < 0) {
			valid[i] = 0;
			goto check;
		}
		for (d = 0; d < tdata->node.node_num; d++) {
			int v = (rawdata + idx)[d];

			if (tdata->rawshift_raw_max < v)
				tdata->rawshift_raw_max = v;
			if (tdata->rawshift_raw_min > v)
				tdata->rawshift_raw_min = v;
			if (tdata->rawshift_raw_max2 < v)
				tdata->rawshift_raw_max2 = v;
			if (tdata->rawshift_raw_min2 > v)
				tdata->rawshift_raw_min2 = v;
			if (tdata->rawshift_fre_max[i] < v)
				tdata->rawshift_fre_max[i] = v;
			if (tdata->rawshift_fre_min[i] > v)
				tdata->rawshift_fre_min[i] = v;
			if (fre_min[d] > v)
				fre_min[d] = v;
			if (fre_max[d] < v)
				fre_max[d] = v;
		}
		tdata->data_valid_mask |= (1 << i);
		idx += tdata->node.node_num;
	}

	if (!tdata->data_valid_mask) {
		ret = 0;
		data_valid = 0;
		goto check;
	}
	tdata->data_valid_mask |= 0x1C0;		/* 0x2859c */

	for (d = 0; d < tdata->node.node_num; d++) {
		int v = fre_max[d] - fre_min[d];

		differ[d] = (v < 0) ? -v : v;		/* 0x285b0: subs/cneg → abs */
	}
	show_data(differ, 0);
	data_valid = compare_data_new((struct fts_test_fail_buf *)((char *)tdata + 0x43194),
				      differ, 0, tdata->ic.mc_sc.thr.basic.rawshift_fre_threshold, 0, 0, false);
	for (d = 0; d < tdata->node.node_num; d++) {
		int v = differ[d];

		if (tdata->rawshift_differ_max < v)
			tdata->rawshift_differ_max = v;
		if (tdata->rawshift_differ_min > v)
			tdata->rawshift_differ_min = v;
	}

check:
	fail = (!data_valid || !valid[0] || !valid[1] || !valid[2] ||
		!valid[3] || !valid[4] || !valid[5]) ? 1 : 0;
	if (fail)
		FTS_TEST_SAVE_ERR("rawshift fre test is NG\n");
	else
		FTS_TEST_SAVE_INFO("rawshift fre test is OK\n");
	FTS_TEST_FUNC_EXIT();

	if (ret < 0 || fail)
		return 0;
	return 1;
}

static int fts_rawshift_fre_test(void)
{
	int ret = 0;

	fts_ftest->rawshift_fre_data =
	    fts_malloc(fts_ftest->node.node_num * 9 * sizeof(int));
	if (!fts_ftest->rawshift_fre_data) {
		FTS_TEST_SAVE_ERR("memory malloc fails");
		return -ENOMEM;
	}
	if (!(fts_ftest->ic.mc_sc.u.item.rawshift_test))
		return 0;
	ret = ft5672_rawshift_fre_test();
	return ret;
}

static int fts_rawshift_pic_black_test(void)
{
	struct fts_test *tdata = fts_ftest;
	int ret = 0;
	bool result = false;

	ret = malloc_item_data(fts_ftest);
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("memory malloc fails");
		return -ENOMEM;
	}
	if (tdata->ic.mc_sc.u.item.rawshift_test) {
		ft5672_rawshift_pic_test(tdata, &result, 0);
		ret = result ? 1 : 0;
	}
	return ret;
}

static int fts_rawshift_pic_white_test(void)
{
	struct fts_test *tdata = fts_ftest;
	int ret = 0;
	bool result = false;

	ret = malloc_item_data(fts_ftest);
	if (ret < 0) {
		FTS_TEST_SAVE_ERR("memory malloc fails");
		return -ENOMEM;
	}
	if (tdata->ic.mc_sc.u.item.rawshift_test) {
		ft5672_rawshift_pic_test(tdata, &result, 1);
		ret = result ? 1 : 0;
	}
	return ret;
}

static ssize_t fts_test_rawshift_fre_show(struct device *dev,
					  struct device_attribute *attr,
					  char *buf)
{
	if (!fts_ftest)
		return -EINVAL;
	if (fts_ftest->rawshift_fre_result)
		return snprintf(buf, 5, "PASS");
	else
		return snprintf(buf, 5, "FAIL");
}

static ssize_t fts_test_rawshift_pic_black_show(struct device *dev,
					       struct device_attribute *attr,
					       char *buf)
{
	if (!fts_ftest)
		return -EINVAL;
	if (fts_ftest->rawshift_pic_black_result)
		return snprintf(buf, 5, "PASS");
	else
		return snprintf(buf, 5, "FAIL");
}

static ssize_t fts_test_rawshift_pic_white_show(struct device *dev,
					       struct device_attribute *attr,
					       char *buf)
{
	if (!fts_ftest)
		return -EINVAL;
	if (fts_ftest->rawshift_result_mask == 4) {
		if (fts_ftest->rawshift_pic_code == 2)
			FTS_TEST_SAVE_INFO("\n\n=======Tp rawshift pic test pass.\n");
		else
			FTS_TEST_SAVE_INFO("\n\n=======Tp rawshift pic test failure.\n");
		fts_ftest->rawshift_result_mask = 0;
	}
	if (fts_ftest->rawshift_pic_white_result)
		return snprintf(buf, 5, "PASS");
	else
		return snprintf(buf, 5, "FAIL");
}

static void fts_rawshift_fre_test_entry(char *fwname)
{
	struct fts_test *tdata = fts_ftest;
	int ret = 0;

	ret = fts_test_main_init();
	if (ret < 0) {
		FTS_TEST_ERROR("fts_test_main_init fail");
		ret = 3;
		goto out;
	}
	FTS_TEST_SAVE_INFO("ini_file_name:%s\n", fwname);
	ret = fts_test_get_testparam_from_ini(fwname);
	if (ret < 0) {
		FTS_TEST_ERROR("get testparam fail");
		ret = 3;
		goto out;
	}
	if (tdata && tdata->func && tdata->func->rawshift_fre_test) {
		ret = tdata->func->rawshift_fre_test();
		if (ret == 1) {
			ret = 2;
			FTS_TEST_SAVE_INFO("\n\n=======Tp rawshift fre test pass.\n");
			goto out;
		}
	} else {
		FTS_TEST_ERROR("test func/rawshift_fre_test func is null");
	}
	ret = 3;
	FTS_TEST_SAVE_INFO("\n\n=======Tp rawshift fre test failure.\n");
out:
	fts_ftest->rawshift_fre_result = ret;
}

static void fts_rawshift_pic_black_test_entry(char *fwname)
{
	struct fts_test *tdata = fts_ftest;
	int ret = 0;

	ret = fts_test_main_init();
	if (ret < 0) {
		FTS_TEST_ERROR("fts_test_main_init fail");
		ret = 3;
		goto out;
	}
	FTS_TEST_SAVE_INFO("ini_file_name:%s\n", fwname);
	ret = fts_test_get_testparam_from_ini(fwname);
	if (ret < 0) {
		FTS_TEST_ERROR("get testparam fail");
		ret = 3;
		goto out;
	}
	if (tdata && tdata->func && tdata->func->rawshift_pic_black_test) {
		ret = tdata->func->rawshift_pic_black_test();
		if (ret == 1) {
			ret = 2;
			FTS_TEST_SAVE_INFO("\n\n=======Tp rawshift pic_black test pass.\n");
			goto out;
		}
	} else {
		FTS_TEST_ERROR("test func/rawshift_pic_black_test func is null");
	}
	ret = 3;
	FTS_TEST_SAVE_INFO("\n\n=======Tp rawshift pic_black test failure.\n");
out:
	fts_ftest->rawshift_pic_black_result = ret;
}

static void fts_rawshift_pic_white_test_entry(char *fwname)
{
	struct fts_test *tdata = fts_ftest;
	int ret = 0;

	ret = fts_test_main_init();
	if (ret < 0) {
		FTS_TEST_ERROR("fts_test_main_init fail");
		fts_ftest->rawshift_pic_code = 3;
		return;
	}
	FTS_TEST_SAVE_INFO("ini_file_name:%s\n", fwname);
	ret = fts_test_get_testparam_from_ini(fwname);
	if (ret < 0) {
		FTS_TEST_ERROR("get testparam fail");
		fts_ftest->rawshift_pic_code = 3;
		return;
	}
	if (tdata && tdata->func && tdata->func->rawshift_pic_white_test) {
		ret = tdata->func->rawshift_pic_white_test();
		if (ret == 1) {
			if (tdata->rawshift_result_mask == 4) {
				fts_ftest->rawshift_pic_code = 2;
				FTS_TEST_SAVE_INFO("\n\n=======Tp rawshift pic test pass.\n");
				return;
			}
			FTS_TEST_SAVE_INFO("\n\n=======Tp rawshift pic white test pass.\n");
			ret = 2;
			fts_ftest->rawshift_pic_white_result = ret;
			return;
		}
	} else {
		FTS_TEST_ERROR("test func/rawshift_pic_white_test func is null");
	}
	FTS_TEST_SAVE_INFO("\n\n=======Tp rawshift pic white test failure.\n");
	fts_ftest->rawshift_pic_white_result = 3;
}

static ssize_t fts_test_rawshift_fre_store(struct device *dev,
					   struct device_attribute *attr,
					   const char *buf, size_t count)
{
	int ret = 0;
	char fwname[FILE_NAME_LENGTH] = { 0 };
	struct fts_ts_data *ts_data = dev_get_drvdata(dev);
	struct input_dev *input_dev = ts_data->input_dev;

	if (ts_data->suspended) {
		FTS_INFO("In suspend, no test, return now");
		return -EINVAL;
	}
	if (ts_data->fw_loading) {
		FTS_INFO("fw upgrade in process, no test");
		return 0;
	}
	mutex_lock(&input_dev->mutex);
	memset(fwname, 0, sizeof(fwname));
	snprintf(fwname, FILE_NAME_LENGTH, "%s", buf);
	fwname[count - 1] = '\0';
	FTS_TEST_DBG("fwname:%s.", fwname);
	ret = fts_enter_test_environment(1);
	if (ret < 0) {
		FTS_ERROR("enter test environment fail");
	} else {
		fts_rawshift_fre_test_entry(fwname);
	}
	ret = fts_enter_test_environment(0);
	if (ret < 0) {
		FTS_ERROR("enter normal environment fail");
	}
	fts_esdcheck_switch(ts_data, ENABLE);
	fts_irq_enable();
	mutex_unlock(&input_dev->mutex);
	return count;
}

static ssize_t fts_test_rawshift_pic_black_store(struct device *dev,
						 struct device_attribute *attr,
						 const char *buf, size_t count)
{
	int ret = 0;
	char fwname[FILE_NAME_LENGTH] = { 0 };
	struct fts_ts_data *ts_data = dev_get_drvdata(dev);
	struct input_dev *input_dev = ts_data->input_dev;

	if (ts_data->suspended) {
		FTS_INFO("In suspend, no test, return now");
		return -EINVAL;
	}
	if (ts_data->fw_loading) {
		FTS_INFO("fw upgrade in process, no test");
		return 0;
	}
	mutex_lock(&input_dev->mutex);
	memset(fwname, 0, sizeof(fwname));
	snprintf(fwname, FILE_NAME_LENGTH, "%s", buf);
	fwname[count - 1] = '\0';
	FTS_TEST_DBG("fwname:%s.", fwname);
	ret = fts_enter_test_environment(1);
	if (ret < 0) {
		FTS_ERROR("enter test environment fail");
	} else {
		fts_rawshift_pic_black_test_entry(fwname);
	}
	ret = fts_enter_test_environment(0);
	if (ret < 0) {
		FTS_ERROR("enter normal environment fail");
	}
	fts_esdcheck_switch(ts_data, ENABLE);
	fts_irq_enable();
	mutex_unlock(&input_dev->mutex);
	return count;
}

static ssize_t fts_test_rawshift_pic_white_store(struct device *dev,
						 struct device_attribute *attr,
						 const char *buf, size_t count)
{
	int ret = 0;
	char fwname[FILE_NAME_LENGTH] = { 0 };
	struct fts_ts_data *ts_data = dev_get_drvdata(dev);
	struct input_dev *input_dev = ts_data->input_dev;

	if (ts_data->suspended) {
		FTS_INFO("In suspend, no test, return now");
		return -EINVAL;
	}
	if (ts_data->fw_loading) {
		FTS_INFO("fw upgrade in process, no test");
		return 0;
	}
	mutex_lock(&input_dev->mutex);
	memset(fwname, 0, sizeof(fwname));
	snprintf(fwname, FILE_NAME_LENGTH, "%s", buf);
	fwname[count - 1] = '\0';
	FTS_TEST_DBG("fwname:%s.", fwname);
	ret = fts_enter_test_environment(1);
	if (ret < 0) {
		FTS_ERROR("enter test environment fail");
	} else {
		fts_rawshift_pic_white_test_entry(fwname);
	}
	ret = fts_enter_test_environment(0);
	if (ret < 0) {
		FTS_ERROR("enter normal environment fail");
	}
	fts_esdcheck_switch(ts_data, ENABLE);
	fts_irq_enable();
	mutex_unlock(&input_dev->mutex);
	return count;
}

struct device_attribute dev_attr_fts_test_rawshift_fre = {
	.attr	= { .name = __stringify(fts_test_rawshift_fre), .mode = 0644 },
	.show	= fts_test_rawshift_fre_show,
	.store	= fts_test_rawshift_fre_store,
};
struct device_attribute dev_attr_fts_test_rawshift_pic_black = {
	.attr	= { .name = __stringify(fts_test_rawshift_pic_black), .mode = 0644 },
	.show	= fts_test_rawshift_pic_black_show,
	.store	= fts_test_rawshift_pic_black_store,
};
struct device_attribute dev_attr_fts_test_rawshift_pic_white = {
	.attr	= { .name = __stringify(fts_test_rawshift_pic_white), .mode = 0644 },
	.show	= fts_test_rawshift_pic_white_show,
	.store	= fts_test_rawshift_pic_white_store,
};

struct test_funcs test_func_ft5672 = {
    .ctype = {0x90, 0x92},
    .hwtype = IC_HW_MC_SC,          // .data+0x08 = 2
    .startscan_mode = SCAN_NORMAL,  // .data+0x0c = 0
    .key_num_total = 0,             // .data+0x10 = 0
    .rawdata2_support = false,      // .data+0x14 = 0
    .force_touch = false,           // .data+0x15 = 0
    .mc_sc_short_v2 = true,         // .data+0x16 = 1
    .raw_u16 = false,               // .data+0x17 = 0
    .cb_high_support = true,        // .data+0x18 = 1
    .param_update_support = true,   // .data+0x19 = 1
    .param_init = param_init_ft5672,          // +0x20 -> 0x1d74c
    .init = NULL,
    .start_test = start_test_ft5672,          // +0x30 -> 0x1dc3c   (F2b)
    .open_test = fts_open_test,               // +0x38 -> 0x240fc
    .short_test = fts_short_test,             // +0x40 -> 0x242d4
    .spi_test = fts_spi_test,                 // +0x48 -> 0x244ac
    .data_dump = ft3658_data_dump,            // +0x50 -> 0x246bc
    .save_data_private = save_data_ft5672,    // +0x58 -> 0x24780   (F2b)
    .rawshift_fre_test = fts_rawshift_fre_test,           // +0x60 -> 0x27f8c (F2c)
    .rawshift_pic_black_test = fts_rawshift_pic_black_test, // +0x68 -> 0x28680 (F2c)
    .rawshift_pic_white_test = fts_rawshift_pic_white_test, // +0x70 -> 0x2877c (F2c)
    .free_item_data = free_item_data,         // +0x78 -> 0x28878
};
