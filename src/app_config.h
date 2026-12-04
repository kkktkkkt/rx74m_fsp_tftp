/* ユーザごとに変更する設定はこのファイルに集約する */
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* IPv4 アドレスはオクテットをカンマ区切りで書く（lwIP の IP4_ADDR に渡すため） */
#define APP_IP_ADDR    192, 168, 11, 100
#define APP_NETMASK    255, 255, 255, 0
#define APP_GATEWAY    192, 168, 11, 1

#endif /* APP_CONFIG_H */
