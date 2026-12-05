#ifndef LWIP_HDR_DEF_H
#define LWIP_HDR_DEF_H
#define lwip_ntohs(x) ((u16_t) ((((x) & 0xffU) << 8) | (((x) >> 8) & 0xffU)))
#endif
