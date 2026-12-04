#include "app_fs.h"
#include "hal_data.h"
#include "app_config.h"
#include "app_log.h"

/* common_data.c で定義されているがヘッダに宣言がないため */
extern const rm_littlefs_spi_flash_cfg_t g_rm_littlefs0_ext_cfg;

/* 生成の cache_size(64) と一致させる。fs_init で照合する */
#define FS_FILE_CACHE_SIZE    (64U)

/* ポート層は p_cfg を、lfs は lfs_config を保持し続けるので static 寿命が必要 */
static struct lfs_config           s_lfs_cfg;
static rm_littlefs_spi_flash_cfg_t s_ext_cfg;
static rm_littlefs_cfg_t           s_cfg;

static uint8_t                      s_file_cache[FS_FILE_CACHE_SIZE];
static const struct lfs_file_config s_file_cfg = {.buffer = s_file_cache};
static bool s_file_busy;

bool fs_init (void)
{
    s_lfs_cfg             = g_rm_littlefs0_lfs_cfg;
    s_lfs_cfg.block_count = APP_FS_SIZE / s_lfs_cfg.block_size;

    s_ext_cfg                = g_rm_littlefs0_ext_cfg;
    s_ext_cfg.address_offset = APP_FS_OFFSET;
    s_ext_cfg.size           = APP_FS_SIZE;

    s_cfg.p_lfs_cfg = &s_lfs_cfg;
    s_cfg.p_extend  = &s_ext_cfg;

    /* FSP 側の設定変更で範囲や静的キャッシュの大きさがずれたまま動かないため */
    if ((0U != (APP_FS_SIZE % s_lfs_cfg.block_size)) || (sizeof(s_file_cache) != s_lfs_cfg.cache_size))
    {
        log_printf("fs config mismatch: block_size=%lu cache_size=%lu\n",
                   (unsigned long) s_lfs_cfg.block_size, (unsigned long) s_lfs_cfg.cache_size);

        return false;
    }

    fsp_err_t err = RM_LITTLEFS_SPI_FLASH_Open(&g_rm_littlefs0_ctrl, &s_cfg);
    if (FSP_SUCCESS != err)
    {
        log_printf("RM_LITTLEFS_SPI_FLASH_Open failed err=%d\n", (int) err);

        return false;
    }

    uint32_t addr_top  = s_ext_cfg.base_address + s_ext_cfg.address_offset;
    uint32_t addr_last = addr_top + s_ext_cfg.size - 1U;
    bool     formatted = false;

    int lerr = lfs_mount(&g_rm_littlefs0_lfs, &s_lfs_cfg);
    if (LFS_ERR_OK != lerr)
    {
        log_printf("mount failed err=%d, formatting 0x%08lx-0x%08lx\n", lerr, (unsigned long) addr_top,
                   (unsigned long) addr_last);

        lerr = lfs_format(&g_rm_littlefs0_lfs, &s_lfs_cfg);
        if (LFS_ERR_OK != lerr)
        {
            log_printf("lfs_format failed err=%d\n", lerr);

            return false;
        }

        formatted = true;
        lerr      = lfs_mount(&g_rm_littlefs0_lfs, &s_lfs_cfg);
        if (LFS_ERR_OK != lerr)
        {
            log_printf("lfs_mount after format failed err=%d\n", lerr);

            return false;
        }
    }

    log_printf("fs 0x%08lx-0x%08lx block_size=%lu block_count=%lu used=%ld formatted=%s\n",
               (unsigned long) addr_top, (unsigned long) addr_last,
               (unsigned long) s_lfs_cfg.block_size, (unsigned long) s_lfs_cfg.block_count,
               (long) lfs_fs_size(&g_rm_littlefs0_lfs), formatted ? "yes" : "no");

    return true;
}

lfs_t * fs_lfs (void)
{
    return &g_rm_littlefs0_lfs;
}

int fs_file_open (lfs_file_t * f, const char * path, int flags)
{
    if (s_file_busy)
    {
        return LFS_ERR_NOMEM;
    }

    int err = lfs_file_opencfg(&g_rm_littlefs0_lfs, f, path, flags, &s_file_cfg);
    if (LFS_ERR_OK == err)
    {
        s_file_busy = true;
    }

    return err;
}

int fs_file_close (lfs_file_t * f)
{
    /* lfs_file_close は失敗時もファイルをリストから外すので、結果によらず下ろす */
    s_file_busy = false;

    return lfs_file_close(&g_rm_littlefs0_lfs, f);
}
