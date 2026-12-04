#ifndef APP_NET_H
#define APP_NET_H

#include <stdbool.h>

/* lwIP・Ethernet を初期化する。sys_now() はこの呼び出し以降に使える */
bool net_init(void);

/* メインループから呼ぶ。受信処理・lwIP タイマ・リンク状態の監視を行う */
void net_poll(void);

#endif /* APP_NET_H */
