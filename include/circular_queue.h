#ifndef CIRCULAR_QUEUE_H
#define CIRCULAR_QUEUE_H

#include "const.h"

typedef struct {
    int x;
    int y;
} point;

typedef struct {
    point queue[MAX_SIZE];
    int front;
    int rear;
} Queue;

int isFull(const Queue *q);
int isEmpty(const Queue *q);
void push(Queue *q, point val);
void pop(Queue *q);
void show(const Queue *q);
void show_reverse(const Queue *q);
int get_size(const Queue *q);
point get_head(const Queue *q);
point get_tail(const Queue *q);

#endif
