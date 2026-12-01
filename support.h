#ifndef SUPPORT_H
#define SUPPORT_H
#include <stdint.h>
#include <stdbool.h>
/* C-compatible fixed-capacity byte FIFO; reject newest on overflow. */
typedef struct { uint8_t data[16], head, tail, count; } ByteQueue;
static inline bool queue_push(ByteQueue *q, uint8_t x) {
 if(q->count==16) return false;
 q->data[q->head]=x; q->head=(q->head+1)%16; ++q->count; return true;
}
static inline bool queue_pop(ByteQueue *q, uint8_t *x) {
 if(!q->count) return false;
 *x=q->data[q->tail]; q->tail=(q->tail+1)%16; --q->count; return true;
}
static inline uint8_t crc8(const uint8_t *p, uint8_t n) {
 uint8_t c=0; while(n--) { c^=*p++; for(uint8_t i=0;i<8;++i) c=(c&128)?(uint8_t)((c<<1)^7):(uint8_t)(c<<1); } return c;
}
#endif
