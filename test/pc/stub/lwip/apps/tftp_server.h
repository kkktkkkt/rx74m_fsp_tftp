/* PC テスト用: app_tftp.c が使う lwIP の型だけ（本物は tftp_common.h / pbuf.h / err.h） */
#ifndef LWIP_HDR_APPS_TFTP_SERVER_H
#define LWIP_HDR_APPS_TFTP_SERVER_H
#include <stdint.h>
typedef uint8_t  u8_t;
typedef uint16_t u16_t;
typedef int8_t   err_t;
#define ERR_OK 0

struct pbuf {
    struct pbuf * next;
    void *        payload;
    u16_t         tot_len;
    u16_t         len;
};

struct tftp_context {
    void * (*open)(const char * fname, const char * mode, u8_t write);
    void   (*close)(void * handle);
    int    (*read)(void * handle, void * buf, int bytes);
    int    (*write)(void * handle, struct pbuf * p);
    void   (*error)(void * handle, int err, const char * msg, int size);
};

err_t tftp_init_server(const struct tftp_context * ctx);
#endif
