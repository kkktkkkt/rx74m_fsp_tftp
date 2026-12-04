/* PC テスト用: app_fs.c（RAM ブロックデバイス版）、ログ、LED、sys_now、tftp_init_server の差し替え */
#include "app_fs.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lwip/apps/tftp_server.h"
#include "lwip/sys.h"
#include "app_led.h"
#include "app_log.h"

#define BLOCK_SIZE 4096U

static lfs_t     s_lfs;
static uint8_t * s_disk;
static uint8_t   s_read_buf[64], s_prog_buf[64], s_lookahead[16];
static uint8_t   s_file_cache[64];
static const struct lfs_file_config s_file_cfg = {.buffer = s_file_cache};
static bool      s_file_busy;

bool                        g_led[3];
uint32_t                    g_now;
const struct tftp_context * g_ctx;

static int bd_read(const struct lfs_config * c, lfs_block_t b, lfs_off_t off, void * buf, lfs_size_t size)
{ (void) c; memcpy(buf, &s_disk[b * BLOCK_SIZE + off], size); return 0; }
static int bd_prog(const struct lfs_config * c, lfs_block_t b, lfs_off_t off, const void * buf, lfs_size_t size)
{ (void) c; memcpy(&s_disk[b * BLOCK_SIZE + off], buf, size); return 0; }
static int bd_erase(const struct lfs_config * c, lfs_block_t b)
{ (void) c; memset(&s_disk[b * BLOCK_SIZE], 0xff, BLOCK_SIZE); return 0; }
static int bd_sync(const struct lfs_config * c) { (void) c; return 0; }

/* firmware の生成設定（common_data.c）と同じ値 */
static struct lfs_config s_cfg = {
    .read = bd_read, .prog = bd_prog, .erase = bd_erase, .sync = bd_sync,
    .read_size = 1, .prog_size = 64, .block_size = BLOCK_SIZE, .block_cycles = 1024,
    .cache_size = 64, .lookahead_size = 16,
    .read_buffer = s_read_buf, .prog_buffer = s_prog_buf, .lookahead_buffer = s_lookahead,
};

/* RAM ディスクを作り直してフォーマット・マウントする */
void ram_fs_reset(uint32_t block_count)
{
    if (s_disk) { (void) lfs_unmount(&s_lfs); free(s_disk); }
    s_disk = malloc(block_count * BLOCK_SIZE);
    memset(s_disk, 0xff, block_count * BLOCK_SIZE);
    s_cfg.block_count = block_count;
    s_file_busy = false;
    if (lfs_format(&s_lfs, &s_cfg) || lfs_mount(&s_lfs, &s_cfg)) { printf("ram_fs_reset failed\n"); exit(2); }
}

lfs_t * fs_lfs(void) { return &s_lfs; }

/* src/app_fs.c と同じ意味: 静的キャッシュ1つ、二重オープンは LFS_ERR_NOMEM */
int fs_file_open(lfs_file_t * f, const char * path, int flags)
{
    if (s_file_busy) return LFS_ERR_NOMEM;
    int err = lfs_file_opencfg(&s_lfs, f, path, flags, &s_file_cfg);
    if (LFS_ERR_OK == err) s_file_busy = true;
    return err;
}

int fs_file_close(lfs_file_t * f)
{
    s_file_busy = false;
    return lfs_file_close(&s_lfs, f);
}

void log_printf(const char * fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    printf("    log: ");
    vprintf(fmt, ap);
    va_end(ap);
}

void led_set(led_t led, bool on) { g_led[led] = on; }
void led_toggle(led_t led) { g_led[led] = !g_led[led]; }
uint32_t sys_now(void) { return g_now; }
err_t tftp_init_server(const struct tftp_context * ctx) { g_ctx = ctx; return ERR_OK; }
