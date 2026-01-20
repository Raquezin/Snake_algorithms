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

int isFull(Queue *q);
int isEmpty(Queue *q);
void push(Queue *q, point val);
void pop(Queue *q);
void show(Queue *q);
void show_reverse(Queue *q);
int get_size(Queue *q);
point get_head(Queue *q);
point get_tail(Queue *q);

#endif
