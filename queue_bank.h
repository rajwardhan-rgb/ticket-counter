#ifndef QUEUE_BANK_H
#define QUEUE_BANK_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_CUSTOMERS 15
#define MAX_QUESTIONS 30

// Structure representing each Customer in the FIFO Queue
typedef struct {
    int id;             // Customer ID (1, 2, 3...)
    char name[20];      // Customer display name
    int anger;          // Anger meter: 0 to 100
    int skinTone;       // Visual color variant (0..4)
    int shirtColor;     // Visual shirt color variant (0..4)
} Customer;

// Array-based FIFO Circular Queue for Ticket Line
typedef struct {
    Customer items[MAX_CUSTOMERS];
    int front;
    int rear;
    int count;
} CustomerQueue;

// Structure representing each Question in the Array Question Bank
typedef struct {
    int id;
    char question[120];
    char options[4][45];
    int correctOption;  // 1 to 4
} Question;

// --- FIFO QUEUE OPERATIONS ---

void initQueue(CustomerQueue *q) {
    q->front = 0;
    q->rear = -1;
    q->count = 0;
}

int isQueueEmpty(CustomerQueue *q) {
    return q->count == 0;
}

int isQueueFull(CustomerQueue *q) {
    return q->count == MAX_CUSTOMERS;
}

// ENQUEUE at Rear
int enqueueCustomer(CustomerQueue *q, Customer c) {
    if (isQueueFull(q)) return 0;
    q->rear = (q->rear + 1) % MAX_CUSTOMERS;
    q->items[q->rear] = c;
    q->count++;
    return 1;
}

// DEQUEUE from Front
int dequeueCustomer(CustomerQueue *q, Customer *removed) {
    if (isQueueEmpty(q)) return 0;
    if (removed != NULL) {
        *removed = q->items[q->front];
    }
    q->front = (q->front + 1) % MAX_CUSTOMERS;
    q->count--;
    return 1;
}

// PEEK Front Customer
Customer* peekFrontCustomer(CustomerQueue *q) {
    if (isQueueEmpty(q)) return NULL;
    return &q->items[q->front];
}

// Get i-th customer from front (0 = front, 1 = second in line, etc.)
Customer* getCustomerAtOffset(CustomerQueue *q, int offset) {
    if (offset < 0 || offset >= q->count) return NULL;
    int idx = (q->front + offset) % MAX_CUSTOMERS;
    return &q->items[idx];
}

// --- QUESTION BANK ARRAY CRUD OPERATIONS ---

void loadDefaultQuestions(Question bank[], int *qCount) {
    Question defaults[] = {
        {1, "Which principle does a Queue follow?", {"LIFO", "FIFO", "Random Access", "Priority Only"}, 2},
        {2, "Time complexity to insert at Rear of array Queue?", {"O(1)", "O(n)", "O(log n)", "O(n^2)"}, 1},
        {3, "Which data structure uses PUSH and POP?", {"Queue", "Tree", "Stack", "Graph"}, 3},
        {4, "Removing an element from a Queue is called?", {"Pop", "Enqueue", "Dequeue", "Peek"}, 3},
        {5, "Array indexing in C always starts at?", {"1", "-1", "0", "Any number"}, 3},
        {6, "Best-case time complexity of Binary Search?", {"O(n)", "O(1)", "O(log n)", "O(n log n)"}, 2},
        {7, "Which sorting algorithm swaps adjacent elements?", {"Merge Sort", "Quick Sort", "Bubble Sort", "Heap Sort"}, 3},
        {8, "Condition for empty Circular Queue?", {"count == 0", "front == rear", "rear == MAX", "front == -1"}, 1},
        {9, "Which structure is used for function call recursion?", {"Queue", "Stack", "Array", "Hash Table"}, 2},
        {10, "Worst-case time complexity of Linear Search?", {"O(1)", "O(log n)", "O(n)", "O(n^2)"}, 3}
    };

    *qCount = 10;
    for (int i = 0; i < *qCount; i++) {
        bank[i] = defaults[i];
    }
}

// CREATE Question
int addQuestion(Question bank[], int *qCount, const char *qText, char opts[4][45], int correctOpt) {
    if (*qCount >= MAX_QUESTIONS) return 0;
    Question q;
    q.id = (*qCount == 0) ? 1 : (bank[*qCount - 1].id + 1);
    strncpy(q.question, qText, sizeof(q.question) - 1);
    q.question[sizeof(q.question) - 1] = '\0';
    for (int i = 0; i < 4; i++) {
        strncpy(q.options[i], opts[i], 44);
        q.options[i][44] = '\0';
    }
    q.correctOption = correctOpt;
    bank[*qCount] = q;
    (*qCount)++;
    return 1;
}

// READ Question Bank
void displayQuestionBank(Question bank[], int qCount) {
    if (qCount == 0) {
        printf("\n[INFO] Question Bank is empty.\n");
        return;
    }
    printf("\n+-----+----------------------------------------------------+------------------+\n");
    printf("| ID  | Question                                           | Correct Answer   |\n");
    printf("+-----+----------------------------------------------------+------------------+\n");
    for (int i = 0; i < qCount; i++) {
        printf("| %-3d | %-50.50s | [%d] %-12.12s |\n",
               bank[i].id,
               bank[i].question,
               bank[i].correctOption,
               bank[i].options[bank[i].correctOption - 1]);
    }
    printf("+-----+----------------------------------------------------+------------------+\n");
}

// UPDATE Question
int updateQuestion(Question bank[], int qCount, int id, const char *newText, char newOpts[4][45], int newCorrect) {
    for (int i = 0; i < qCount; i++) {
        if (bank[i].id == id) {
            strncpy(bank[i].question, newText, sizeof(bank[i].question) - 1);
            bank[i].question[sizeof(bank[i].question) - 1] = '\0';
            for (int j = 0; j < 4; j++) {
                strncpy(bank[i].options[j], newOpts[j], 44);
                bank[i].options[j][44] = '\0';
            }
            bank[i].correctOption = newCorrect;
            return 1;
        }
    }
    return 0;
}

// DELETE Question
int deleteQuestion(Question bank[], int *qCount, int id) {
    int found = -1;
    for (int i = 0; i < *qCount; i++) {
        if (bank[i].id == id) {
            found = i;
            break;
        }
    }
    if (found == -1) return 0;

    for (int i = found; i < *qCount - 1; i++) {
        bank[i] = bank[i + 1];
    }
    (*qCount)--;
    return 1;
}

// READ Customer Queue
void displayCustomerQueue(CustomerQueue *q) {
    if (isQueueEmpty(q)) {
        printf("\n[INFO] Customer Queue is empty.\n");
        return;
    }
    printf("\nFIFO Queue (FRONT -> REAR): ");
    for (int i = 0; i < q->count; i++) {
        Customer *c = getCustomerAtOffset(q, i);
        printf("[#%d %s (Anger:%d%%)]%s", c->id, c->name, c->anger, (i < q->count - 1) ? " -> " : "\n");
    }
}

#endif