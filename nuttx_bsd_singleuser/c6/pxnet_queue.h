/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Layer812 and contributors
 */
#ifndef PXNET_QUEUE_H
#define PXNET_QUEUE_H
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <string.h>
#define PXNET_FRAME_MAX 1514u
#define PXNET_Q_CAP 4u
struct pxnet_frame { size_t len; uint8_t data[PXNET_FRAME_MAX]; };
struct pxnet_queue { unsigned head, count; struct pxnet_frame f[PXNET_Q_CAP]; };
/* Caller serializes access; no dynamic allocations or DMA. */
static inline bool pxnet_push(struct pxnet_queue *q,const uint8_t *p,size_t n){
 if(!p||n<14||n>PXNET_FRAME_MAX||q->count>=PXNET_Q_CAP)return false;
 struct pxnet_frame *f=&q->f[(q->head+q->count)%PXNET_Q_CAP];
 memcpy(f->data,p,n); f->len=n; q->count++; return true;
}
static inline bool pxnet_pop(struct pxnet_queue *q,struct pxnet_frame *f){
 if(!q->count)return false;
 *f=q->f[q->head];q->head=(q->head+1)%PXNET_Q_CAP;q->count--;return true;
}
static inline void pxnet_clear(struct pxnet_queue *q){q->head=q->count=0;}
#endif
