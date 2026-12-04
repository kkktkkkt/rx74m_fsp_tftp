#include "app_fs.h"
#include <string.h>
#include "hal_data.h"
#include "lwip/sys.h"
#include "app_led.h"
#include "app_log.h"
#include "app_fs_test.h"

#define P3_COUNT_PATH    "p3_count"
#define P3_DATA_PATH     "p3_data.bin"
#define P3_TMP_PATH      "p3_data.tmp"
#define P3_DATA_SIZE     (100U * 1024U)
#define P3_CHUNK_SIZE    (512U)

static lfs_file_t s_file;
static uint8_t    s_buf[P3_CHUNK_SIZE];
static uint8_t    s_expect[P3_CHUNK_SIZE];

static int report (const char * p_func, int err)
{
    log_printf("fs_selftest: %s err=%d\n", p_func, err);
    led_set(LED_RED, true);

    return err;
}

/* count ごとに異なり、再起動後も同じ列を再生成できるパターン（xorshift32）。1チャンク分を埋めて状態を返す */
static uint32_t pattern_fill (uint32_t s, uint8_t * p_buf)
{
    for (uint32_t i = 0U; i < P3_CHUNK_SIZE; i += 4U)
    {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        p_buf[i]      = (uint8_t) s;
        p_buf[i + 1U] = (uint8_t) (s >> 8);
        p_buf[i + 2U] = (uint8_t) (s >> 16);
        p_buf[i + 3U] = (uint8_t) (s >> 24);
    }

    return s;
}

/* xorshift32 は状態 0 で止まるので、0 にならない種を作る（count=0x9E3779B9 だけは全 0 列になるが検証には支障ない） */
static uint32_t pattern_seed (uint32_t count)
{
    return count ^ 0x9E3779B9U;
}

/* 戻り値: 0=一致, 1=不一致, 負=lfs エラー（ログ済み）。RAM に全体を載せないようチャンク単位で比較する */
static int verify_data (const char * p_path, uint32_t count, uint32_t * p_bytes)
{
    *p_bytes = 0U;

    int err = fs_file_open(&s_file, p_path, LFS_O_RDONLY);
    if (LFS_ERR_OK != err)
    {
        return report("fs_file_open", err);
    }

    uint32_t    s    = pattern_seed(count);
    bool        same = true;
    lfs_ssize_t n;
    while ((n = lfs_file_read(fs_lfs(), &s_file, s_buf, P3_CHUNK_SIZE)) > 0)
    {
        s = pattern_fill(s, s_expect);
        if (0 != memcmp(s_buf, s_expect, (size_t) n))
        {
            same = false;
        }

        *p_bytes += (uint32_t) n;
    }

    err = fs_file_close(&s_file);
    if (n < 0)
    {
        return report("lfs_file_read", (int) n);
    }

    if (LFS_ERR_OK != err)
    {
        return report("lfs_file_close", err);
    }

    return (same && (P3_DATA_SIZE == *p_bytes)) ? 0 : 1;
}

static int write_data (const char * p_path, uint32_t count)
{
    int err = fs_file_open(&s_file, p_path, LFS_O_WRONLY | LFS_O_CREAT | LFS_O_TRUNC);
    if (LFS_ERR_OK != err)
    {
        return report("fs_file_open", err);
    }

    uint32_t s = pattern_seed(count);
    for (uint32_t done = 0U; done < P3_DATA_SIZE; done += P3_CHUNK_SIZE)
    {
        s = pattern_fill(s, s_buf);
        lfs_ssize_t n = lfs_file_write(fs_lfs(), &s_file, s_buf, P3_CHUNK_SIZE);
        if ((lfs_ssize_t) P3_CHUNK_SIZE != n)
        {
            (void) fs_file_close(&s_file);

            return report("lfs_file_write", (n < 0) ? (int) n : LFS_ERR_NOSPC);
        }
    }

    /* close で最後のキャッシュが書かれるので、失敗もここで拾う */
    err = fs_file_close(&s_file);
    if (LFS_ERR_OK != err)
    {
        return report("lfs_file_close", err);
    }

    return LFS_ERR_OK;
}

static int write_count (uint32_t count)
{
    int err = fs_file_open(&s_file, P3_COUNT_PATH, LFS_O_WRONLY | LFS_O_CREAT | LFS_O_TRUNC);
    if (LFS_ERR_OK != err)
    {
        return report("fs_file_open", err);
    }

    lfs_ssize_t n = lfs_file_write(fs_lfs(), &s_file, &count, sizeof(count));
    err = fs_file_close(&s_file);
    if ((lfs_ssize_t) sizeof(count) != n)
    {
        return report("lfs_file_write", (n < 0) ? (int) n : LFS_ERR_NOSPC);
    }

    if (LFS_ERR_OK != err)
    {
        return report("lfs_file_close", err);
    }

    return LFS_ERR_OK;
}

/* 戻り値: 1=読めた, 0=ファイルなし（初回起動）, 負=lfs エラー（ログ済み） */
static int read_count (uint32_t * p_count)
{
    int err = fs_file_open(&s_file, P3_COUNT_PATH, LFS_O_RDONLY);
    if (LFS_ERR_NOENT == err)
    {
        return 0;
    }

    if (LFS_ERR_OK != err)
    {
        return report("fs_file_open", err);
    }

    lfs_ssize_t n = lfs_file_read(fs_lfs(), &s_file, p_count, sizeof(*p_count));
    err = fs_file_close(&s_file);
    if ((lfs_ssize_t) sizeof(*p_count) != n)
    {
        return report("lfs_file_read", (n < 0) ? (int) n : LFS_ERR_CORRUPT);
    }

    if (LFS_ERR_OK != err)
    {
        return report("lfs_file_close", err);
    }

    return 1;
}

void fs_selftest (void)
{
    uint32_t count = 0U;
    uint32_t bytes = 0U;

    int r = read_count(&count);
    if (r < 0)
    {
        return;
    }

    if (0 == r)
    {
        log_printf("retain: first boot\n");
    }
    else
    {
        r = verify_data(P3_DATA_PATH, count, &bytes);
        log_printf("retain: count=%lu verify %s (bytes=%lu)\n", (unsigned long) count, (0 == r) ? "OK" : "NG",
                   (unsigned long) bytes);
        if (0 != r)
        {
            led_set(LED_RED, true);
        }
    }

    /* shortcut: rename と count 更新の間で電源断すると次回 retain が NG になる。2ファイル構成のままでは避けられない */
    uint32_t next = count + 1U;
    uint32_t t0   = sys_now();
    if (LFS_ERR_OK != write_data(P3_TMP_PATH, next))
    {
        return;
    }

    log_printf("write %lu bytes %lu ms\n", (unsigned long) P3_DATA_SIZE, (unsigned long) (sys_now() - t0));

    int err = lfs_rename(fs_lfs(), P3_TMP_PATH, P3_DATA_PATH);
    if (LFS_ERR_OK != err)
    {
        (void) report("lfs_rename", err);

        return;
    }

    if (LFS_ERR_OK != write_count(next))
    {
        return;
    }

    t0 = sys_now();
    r  = verify_data(P3_DATA_PATH, next, &bytes);
    log_printf("read+verify %lu bytes %lu ms\n", (unsigned long) bytes, (unsigned long) (sys_now() - t0));
    log_printf("result %s (count=%lu)\n", (0 == r) ? "OK" : "NG", (unsigned long) next);
    if (0 != r)
    {
        led_set(LED_RED, true);
    }

    log_printf("used blocks %ld\n", (long) lfs_fs_size(fs_lfs()));
}
