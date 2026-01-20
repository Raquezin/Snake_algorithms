#include <stdio.h>
#include "circular_queue.h"

int isFull(Queue *q){
    return ((q->rear + 1) % MAX_SIZE == q->front);
}

int isEmpty(Queue *q){
    return (q->front == -1 && q->rear == -1);
}

// add an element at the end
void push(Queue *q, point val) {
    if (isFull(q)) {
        printf("The Queue is full\n");
        return;
    }

    if (isEmpty(q)) {
        q->front = q->rear = 0;  
    } else if (q->rear == MAX_SIZE-1 && q->front != 0) {
        q->rear = 0;
    } else {
        q->rear = (q->rear + 1) % MAX_SIZE;
    }

    q->queue[q->rear] = val;
}

// delete the first element
void pop(Queue *q) {
    if (isEmpty(q)) return;

    if (q->front == q->rear) {
        q->front = q->rear = -1;
    } else if(q->front == MAX_SIZE-1) {
        q->front = 0;
    } else {
        q->front++;
    }
}

void show(Queue *q) {
    if (isEmpty(q)) {
        printf("Esta vacia\n");
        return;
    }

    int i = q->front;
    while (i != q->rear) {
        printf("(%d, %d) ", q->queue[i].x, q->queue[i].y);
        i = (i + 1) % MAX_SIZE;
    }
    printf("(%d, %d)\n", q->queue[i].x, q->queue[i].y);
}

void show_reverse(Queue *q) {
    if (isEmpty(q)) {
        printf("Esta vacia\n");
        return;
    }

    int i = q->rear;
    while (i != q->front) {
        printf("(%d, %d) ", q->queue[i].x, q->queue[i].y);
        i--;
        if (-1 == i) i = MAX_SIZE - 1;
    }
    printf("(%d, %d)\n", q->queue[i].x, q->queue[i].y);

}

int get_size(Queue *q) {
    return (q->rear - q->front + MAX_SIZE) % MAX_SIZE;
}

point get_head(Queue *q) {
    if (isEmpty(q)) return (point){-1, -1};
    return q->queue[q->front];
}

point get_tail(Queue *q) {
    if (isEmpty(q)) return (point){-1, -1};
    return q->queue[q->rear];
}
