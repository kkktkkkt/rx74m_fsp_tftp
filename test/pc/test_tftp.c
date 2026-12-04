/* app_tftp.c のコールバックを tftp.c と同じ順序で呼び、RAM 上の LittleFS で結果を確かめる */
#include "app_fs.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lwip/apps/tftp_server.h"
#include "app_led.h"
#include "app_tftp.h"

void ram_fs_reset(uint32_t block_count);
extern bool                        g_led[3];
extern uint32_t                    g_now;
extern const struct tftp_context * g_ctx;

#define BLK 512

static int s_fail;
#define CHECK(c) do { if (!(c)) { printf("    CHECK failed %s:%d: %s\n", __FILE__, __LINE__, #c); s_fail++; } } while (0)

enum { R_OK = 0, R_OPEN_NULL, R_WRITE_FAIL, R_READ_FAIL };

static void fill(uint8_t * p, size_t n, uint32_t seed)
{
    for (size_t i = 0; i < n; i++) { seed = seed * 1103515245U + 12345U; p[i] = (uint8_t) (seed >> 16); }
}

/* 1 ブロックを 2 要素の pbuf チェーンにして渡す（チェーン走査の確認） */
static int write_block(void * h, const uint8_t * d, size_t n)
{
    struct pbuf b2 = {NULL, (void *) (d + n / 3), (u16_t) (n - n / 3), (u16_t) (n - n / 3)};
    struct pbuf b1 = {&b2, (void *) d, (u16_t) n, (u16_t) (n / 3)};
    return g_ctx->write(h, &b1);
}

/* tftp.c の WRQ: open → DATA ごとに write（512 未満が最後）→ close。stop_after>=0 なら途中で止める */
static int put_ex(const char * name, const char * mode, const uint8_t * d, size_t size, int stop_after, int client_err)
{
    void * h = g_ctx->open(name, mode, 1);
    if (!h) return R_OPEN_NULL;
    for (size_t off = 0, blk = 0;; off += BLK, blk++)
    {
        if (stop_after >= 0 && (int) blk == stop_after)
        {
            if (client_err) g_ctx->error(h, 0x0100 /* 1 をネットワーク順で */, "abort", 6);
            g_ctx->close(h);
            return R_OK;
        }
        size_t n = (size - off < BLK) ? size - off : BLK;
        if (write_block(h, d + off, n) < 0) { g_ctx->close(h); return R_WRITE_FAIL; }
        if (n < BLK) break;
    }
    g_ctx->close(h);
    return R_OK;
}

static int put(const char * name, const uint8_t * d, size_t size) { return put_ex(name, "octet", d, size, -1, 0); }

/* tftp.c の RRQ: open → 512 ずつ read（512 未満で最後）→ 最後の ACK で close */
static int get(const char * name, uint8_t * out, size_t max, size_t * len)
{
    void * h = g_ctx->open(name, "octet", 0);
    if (!h) return R_OPEN_NULL;
    uint8_t buf[BLK];
    *len = 0;
    for (;;)
    {
        int n = g_ctx->read(h, buf, BLK);
        if (n < 0) { g_ctx->close(h); return R_READ_FAIL; }
        if (*len + (size_t) n <= max) memcpy(out + *len, buf, (size_t) n);
        *len += (size_t) n;
        if (n < BLK) break;
    }
    g_ctx->close(h);
    return R_OK;
}

static bool exists(const char * path)
{
    struct lfs_info info;
    return lfs_stat(fs_lfs(), path, &info) == 0;
}

static bool same(const char * name, const uint8_t * d, size_t size)
{
    uint8_t * out = malloc(size + 1);
    size_t    len = 0;
    bool ok = (get(name, out, size + 1, &len) == R_OK) && len == size && memcmp(out, d, size) == 0;
    free(out);
    return ok;
}

static void fresh(uint32_t blocks)
{
    ram_fs_reset(blocks);
    tftp_fs_cleanup();
    memset(g_led, 0, sizeof(g_led));
}

static void t_roundtrip(void)
{
    static const size_t sizes[] = {0, 1, 511, 512, 513, 1024, 100000};
    uint8_t * d = malloc(100000);
    fresh(256);
    for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++)
    {
        fill(d, sizes[i], (uint32_t) i + 1U);
        CHECK(put("f", d, sizes[i]) == R_OK);
        CHECK(same("f", d, sizes[i]));
        CHECK(!exists(".tftp_tmp"));
    }
    free(d);
}

static void t_overwrite(void)
{
    uint8_t a[3000], b[700];
    fresh(256);
    fill(a, sizeof(a), 10); fill(b, sizeof(b), 11);
    CHECK(put("x", a, sizeof(a)) == R_OK);
    CHECK(put("x", b, sizeof(b)) == R_OK);
    CHECK(same("x", b, sizeof(b)));
}

static void abort_case(int client_err)
{
    uint8_t a[3000], b[5000];
    fresh(256);
    fill(a, sizeof(a), 20); fill(b, sizeof(b), 21);
    CHECK(put("x", a, sizeof(a)) == R_OK);
    CHECK(put_ex("x", "octet", b, sizeof(b), 3, client_err) == R_OK);
    CHECK(same("x", a, sizeof(a)));
    CHECK(!exists(".tftp_tmp"));
    CHECK(g_led[LED_RED] == false); /* 直前の get が成功しているため */
}
static void t_client_error(void) { abort_case(1); }
static void t_timeout(void) { abort_case(0); }

static void t_names(void)
{
    char n64[65], n65[66];
    uint8_t d[100];
    fresh(256);
    memset(n64, 'a', 64); n64[64] = 0;
    memset(n65, 'b', 65); n65[65] = 0;
    fill(d, sizeof(d), 30);
    CHECK(put("a/b", d, sizeof(d)) == R_OPEN_NULL);
    CHECK(put("a\\b", d, sizeof(d)) == R_OPEN_NULL);
    CHECK(put("", d, sizeof(d)) == R_OPEN_NULL);
    CHECK(put(".tftp_tmp", d, sizeof(d)) == R_OPEN_NULL);
    CHECK(put(".x", d, sizeof(d)) == R_OPEN_NULL);
    CHECK(put(n65, d, sizeof(d)) == R_OPEN_NULL);
    CHECK(put(n64, d, sizeof(d)) == R_OK);
    CHECK(same(n64, d, sizeof(d)));
    CHECK(put_ex("m", "netascii", d, sizeof(d), -1, 0) == R_OPEN_NULL);
    CHECK(put_ex("m", "octe", d, sizeof(d), -1, 0) == R_OPEN_NULL);
    CHECK(put_ex("m", "octets", d, sizeof(d), -1, 0) == R_OPEN_NULL);
    CHECK(put_ex("m", "OCTET", d, sizeof(d), -1, 0) == R_OK);
    CHECK(same("m", d, sizeof(d)));
    CHECK(g_ctx->open(".tftp_tmp", "octet", 0) == NULL);
}

static void t_get_missing(void)
{
    size_t len;
    fresh(256);
    CHECK(get("nofile", NULL, 0, &len) == R_OPEN_NULL);
    CHECK(g_led[LED_GREEN] == false);
}

static void t_busy(void)
{
    uint8_t d[10];
    fresh(256);
    fill(d, sizeof(d), 40);
    CHECK(put("y", d, sizeof(d)) == R_OK);
    void * h = g_ctx->open("z", "octet", 1);
    CHECK(h != NULL);
    CHECK(g_ctx->open("y", "octet", 0) == NULL);
    CHECK(g_ctx->open("w", "octet", 1) == NULL);
    g_ctx->close(h);
    CHECK(same("y", d, sizeof(d)));
}

static void t_disk_full(void)
{
    static uint8_t big[200000];
    uint8_t keep[1000], small[5000];
    fresh(16);
    fill(keep, sizeof(keep), 50); fill(big, sizeof(big), 51); fill(small, sizeof(small), 52);
    CHECK(put("keep", keep, sizeof(keep)) == R_OK);
    CHECK(put("big", big, sizeof(big)) == R_WRITE_FAIL);
    CHECK(g_led[LED_RED] == true);
    CHECK(g_led[LED_GREEN] == false);
    CHECK(!exists(".tftp_tmp"));
    CHECK(!exists("big"));
    CHECK(same("keep", keep, sizeof(keep)));
    CHECK(put("small", small, sizeof(small)) == R_OK);
    CHECK(same("small", small, sizeof(small)));
    /* 空きが戻ったことを、失敗したのと同程度の量で確かめる（16 ブロック中の残り） */
    CHECK(put("big2", big, 30000) == R_OK);
}

static void t_leftover(void)
{
    lfs_file_t f;
    fresh(256);
    CHECK(fs_file_open(&f, ".tftp_tmp", LFS_O_WRONLY | LFS_O_CREAT) == 0);
    CHECK(lfs_file_write(fs_lfs(), &f, "junk", 4) == 4);
    CHECK(fs_file_close(&f) == 0);
    CHECK(exists(".tftp_tmp"));
    tftp_fs_cleanup();
    CHECK(!exists(".tftp_tmp"));
    tftp_fs_cleanup(); /* 無いときはログなし・エラーなし */
}

static void t_led(void)
{
    uint8_t d[600];
    fresh(256);
    fill(d, sizeof(d), 60);
    void * h = g_ctx->open("l", "octet", 1);
    CHECK(h && g_led[LED_GREEN]);
    g_now = 1234;
    g_ctx->close(h); /* タイムアウト扱い */
    CHECK(!g_led[LED_GREEN] && g_led[LED_RED]);
    CHECK(put("l", d, sizeof(d)) == R_OK);
    CHECK(!g_led[LED_GREEN] && !g_led[LED_RED]);
    /* get の途中切断（EOF 前の close）も NG */
    h = g_ctx->open("l", "octet", 0);
    uint8_t buf[BLK];
    CHECK(g_ctx->read(h, buf, BLK) == BLK);
    g_ctx->close(h);
    CHECK(g_led[LED_RED]);
    size_t len;
    CHECK(get("l", buf, 0, &len) == R_OK && len == sizeof(d));
    CHECK(!g_led[LED_RED]);
    g_now = 0;
}

int main(void)
{
    static const struct { const char * name; void (*fn)(void); } tests[] = {
        {"a roundtrip", t_roundtrip}, {"b overwrite", t_overwrite}, {"c client error", t_client_error},
        {"d timeout", t_timeout}, {"e names/modes", t_names}, {"f get missing", t_get_missing},
        {"g busy", t_busy}, {"h disk full", t_disk_full}, {"i leftover tmp", t_leftover}, {"j led", t_led},
    };
    int pass = 0, n = (int) (sizeof(tests) / sizeof(tests[0]));

    CHECK(tftp_server_start() && g_ctx && g_ctx->error);
    for (int i = 0; i < n; i++)
    {
        int before = s_fail;
        printf("[%s]\n", tests[i].name);
        tests[i].fn();
        bool ok = (s_fail == before);
        pass += ok;
        printf("%s %s\n", ok ? "PASS" : "FAIL", tests[i].name);
    }
    printf("\n%d/%d passed\n", pass, n);
    return (pass == n && s_fail == 0) ? 0 : 1;
}
