typedef struct Queue {
    unsigned char *arr;
    unsigned char front;
    unsigned char size;
    unsigned char capacity;

    void (*push)(struct Queue*, int);
    unsigned char (*pop)(struct Queue*);
    unsigned char (*top)(struct Queue*);
} Queue;


// ----------------- Method Implementations -----------------

void Queue_enqueue(Queue *q, int x) {
    if (q->size == q->capacity) return;

    unsigned char rear = (q->front + q->size) % q->capacity;
    q->arr[rear] = (unsigned char)x;
    q->size++;
}

unsigned char Queue_dequeue(Queue *q) {
    if (q->size == 0) return 0;

    unsigned char res = q->arr[q->front];
    q->front = (q->front + 1) % q->capacity;
    q->size--;
    return res;
}

unsigned char Queue_top(Queue *q) {
    if (q->size == 0) return 0;
    return q->arr[q->front];
}


// ----------------- Stack-Based “Constructor” -----------------

void Queue_init(Queue *q, unsigned char *buffer, unsigned char cap) {
    q->arr = buffer;
    q->capacity = cap;
    q->front = 0;
    q->size = 0;

    q->push = Queue_enqueue;
    q->pop = Queue_dequeue;
    q->top     = Queue_top;
}
