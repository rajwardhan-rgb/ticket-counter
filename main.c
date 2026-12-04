#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <conio.h>
#include <windows.h>
#include "queue_bank.h"

// Lightweight 16-color ANSI codes (renders ~50x faster in VS Code terminal)
#define RESET   "\033[0m"
#define BOLD    "\033[1m"
#define RED     "\033[91m"
#define GREEN   "\033[92m"
#define YELLOW  "\033[93m"
#define BLUE    "\033[94m"
#define MAGENTA "\033[95m"
#define CYAN    "\033[96m"
#define WHITE   "\033[97m"
#define GRAY    "\033[90m"

#define BG_BLUE "\033[44m"
#define BG_RED  "\033[41m"
#define BG_GRN  "\033[42m"

void flushInputBuffer() {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF);
}

void setupConsole() {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD dwMode = 0;
    GetConsoleMode(hOut, &dwMode);
    dwMode |= 0x0004; // ENABLE_VIRTUAL_TERMINAL_PROCESSING
    SetConsoleMode(hOut, dwMode);
}

void enterGameView() {
    printf("\033[?1049h\033[?25l\033[H");
    fflush(stdout);
}

void exitGameView() {
    printf("\033[?25h\033[?1049l");
    fflush(stdout);
}

void clearScreen() {
    system("cls");
}

// Render compact, zero-lag ASCII Theatre Ticket Counter screen
void renderFastGUI(
    CustomerQueue *q,
    Question *activeQ,
    int lives,
    int score,
    int ticketsSold,
    int feedbackOpt,
    int feedbackCorrect,
    const char *statusMsg
) {
    printf("\033[H"); // Jump to top-left without clearing screen

    // 1. Top HUD Header
    printf(BOLD BG_BLUE WHITE "  TICKET COUNTER (ANSWER TO SELL) - FIFO QUEUE  " RESET "   ");
    printf(BOLD "LIVES: " RESET);
    for (int i = 0; i < 3; i++) {
        if (i < lives) printf(BOLD RED "<3 " RESET);
        else           printf(GRAY "-- " RESET);
    }
    printf(" | " BOLD YELLOW "SOLD: %d" RESET " | " BOLD GREEN "SCORE: %d" RESET "\033[K\n", ticketsSold, score);
    printf(CYAN "================================================================================\n" RESET);

    // 2. Speech Bubble with DSA Question & 4 Option Cards
    if (activeQ != NULL && !isQueueEmpty(q)) {
        Customer *front = peekFrontCustomer(q);
        printf("   " BOLD YELLOW "[#%d %s asks]:" RESET "\n", front->id, front->name);
        printf("   +------------------------------------------------------------------------+\n");
        printf("   | " BOLD WHITE "%-70.70s" RESET " |\n", activeQ->question);
        printf("   +-----------------------------------+------------------------------------+\n");

        // Option 1 & Option 2
        const char *c1 = (feedbackOpt == 1) ? (feedbackCorrect ? BG_GRN WHITE : BG_RED WHITE) : CYAN;
        const char *c2 = (feedbackOpt == 2) ? (feedbackCorrect ? BG_GRN WHITE : BG_RED WHITE) : CYAN;
        printf("   | %s [1] %-29.29s " RESET "| %s [2] %-30.30s " RESET "|\n",
               c1, activeQ->options[0], c2, activeQ->options[1]);

        // Option 3 & Option 4
        const char *c3 = (feedbackOpt == 3) ? (feedbackCorrect ? BG_GRN WHITE : BG_RED WHITE) : CYAN;
        const char *c4 = (feedbackOpt == 4) ? (feedbackCorrect ? BG_GRN WHITE : BG_RED WHITE) : CYAN;
        printf("   | %s [3] %-29.29s " RESET "| %s [4] %-30.30s " RESET "|\n",
               c3, activeQ->options[2], c4, activeQ->options[3]);

        printf("   +-----------------------------------+------------------------------------+\n");
        printf("       \\/\n");
    } else {
        printf("\n\n\n\n\n\n\n\n");
    }

    // 3. Visual Ticket Booth + FIFO Customer Queue Line + Anger Meters
    int showCount = (q->count > 5) ? 5 : q->count;

    // Row A: Anger Meters above each customer
    printf("   +-------------+   ");
    for (int i = 0; i < showCount; i++) {
        Customer *c = getCustomerAtOffset(q, i);
        int bars = c->anger / 20; // 0 to 5 blocks
        if (bars > 5) bars = 5;
        const char *col = (c->anger < 45) ? GREEN : ((c->anger < 75) ? YELLOW : RED);
        printf("%s[", col);
        for (int b = 0; b < 5; b++) printf("%c", (b < bars) ? '#' : '-');
        printf("]" RESET "   ");
    }
    printf("\033[K\n");

    // Row B: Booth Roof & Customer Heads
    printf("   | " BOLD YELLOW "TICKETS [H]" RESET " |   ");
    for (int i = 0; i < showCount; i++) {
        printf("  (o_o)     ");
    }
    if (q->count > 5) printf(GRAY "+%d more" RESET, q->count - 5);
    printf("\033[K\n");

    // Row C: Booth Window & Customer Bodies
    printf("   |   [Cashier] |   ");
    for (int i = 0; i < showCount; i++) {
        Customer *c = getCustomerAtOffset(q, i);
        if (i == 0) printf(BOLD MAGENTA "  /[#%-2d]\\   " RESET, c->id);
        else        printf(BLUE         "  /[#%-2d]\\   " RESET, c->id);
    }
    printf("\033[K\n");

    // Row D: Booth Counter & Customer Legs + Names
    printf("   +-------------+   ");
    for (int i = 0; i < showCount; i++) {
        Customer *c = getCustomerAtOffset(q, i);
        printf("  %-7.7s   ", c->name);
    }
    printf("\033[K\n");

    // Red Queue Carpet Line
    printf(RED "================================================================================\n" RESET);
    printf("  " BOLD "FRONT (Serve Next)" RESET "  <---  FIFO QUEUE LINE  <---  " BOLD "REAR (New Arrivals)" RESET "\n");
    printf("  Controls: Press " BOLD CYAN "[1]" RESET ", " BOLD CYAN "[2]" RESET ", " BOLD CYAN "[3]" RESET ", or " BOLD CYAN "[4]" RESET " to answer | " GRAY "[ESC] Quit Round" RESET "\n");
    printf("  " BOLD CYAN "STATUS:" RESET " %s\033[K\n", statusMsg);
    fflush(stdout);
}

void populateCustomerLine(CustomerQueue *q, int n) {
    initQueue(q);
    const char *names[] = {"Aarav", "Riya", "Kabir", "Sneha", "Dev", "Ananya", "Rohan", "Meera", "Yash", "Tara"};
    for (int i = 0; i < n; i++) {
        Customer c;
        c.id = i + 1;
        strncpy(c.name, names[i % 10], sizeof(c.name) - 1);
        c.name[sizeof(c.name) - 1] = '\0';
        c.anger = 0;
        c.skinTone = i % 5;
        c.shirtColor = i % 5;
        enqueueCustomer(q, c);
    }
}

void playTicketGame(CustomerQueue setupQueue, Question bank[], int qCount) {
    if (isQueueEmpty(&setupQueue)) {
        printf("\n[ERROR] No customers in line! Enqueue customers first.\n");
        return;
    }
    if (qCount == 0) {
        printf("\n[ERROR] Question bank is empty! Add questions first.\n");
        return;
    }

    CustomerQueue q = setupQueue;
    int lives = 3;
    int score = 0;
    int ticketsSold = 0;
    int totalCustomers = q.count;

    enterGameView();
    while (_kbhit()) _getch();

    char statusMsg[120] = "Answer the front customer's question before their anger bar fills!";

    while (!isQueueEmpty(&q) && lives > 0) {
        Customer *frontCust = peekFrontCustomer(&q);
        Question activeQ = bank[rand() % qCount];

        int roundDone = 0;
        int needsRedraw = 1;
        DWORD lastTick = GetTickCount();

        while (!roundDone) {
            // Only redraw when state actually changes (eliminates terminal lag completely)
            if (needsRedraw) {
                renderFastGUI(&q, &activeQ, lives, score, ticketsSold, 0, 0, statusMsg);
                needsRedraw = 0;
            }

            Sleep(40); // Light 40ms poll for instant keypress responsiveness

            DWORD now = GetTickCount();
            if (now - lastTick >= 600) {
                frontCust->anger += 5;
                for (int i = 1; i < q.count; i++) {
                    Customer *waiting = getCustomerAtOffset(&q, i);
                    if (waiting->anger < 40) waiting->anger += 1;
                }
                lastTick = now;
                needsRedraw = 1;
            }

            if (frontCust->anger >= 100) {
                frontCust->anger = 100;
                renderFastGUI(&q, &activeQ, lives, score, ticketsSold, 0, 0,
                              RED "ANGER FULL! Customer stormed off without buying (-1 Life)!" RESET);
                Sleep(850);

                Customer angryLeft;
                dequeueCustomer(&q, &angryLeft);
                lives--;
                snprintf(statusMsg, sizeof(statusMsg),
                         RED "Customer #%d (%s) left angry! Lives left: %d" RESET,
                         angryLeft.id, angryLeft.name, lives);
                roundDone = 1;
                continue;
            }

            if (_kbhit()) {
                int ch = _getch();
                if (ch >= '1' && ch <= '4') {
                    int picked = ch - '0';
                    if (picked == activeQ.correctOption) {
                        int earned = 100 + (100 - frontCust->anger);
                        score += earned;
                        ticketsSold++;

                        renderFastGUI(&q, &activeQ, lives, score, ticketsSold, picked, 1,
                                      GREEN "CORRECT! Ticket sold & customer dequeued!" RESET);
                        Sleep(600);

                        Customer served;
                        dequeueCustomer(&q, &served);
                        snprintf(statusMsg, sizeof(statusMsg),
                                 GREEN "Sold ticket to #%d (%s)! +%d pts (%d/%d served)" RESET,
                                 served.id, served.name, earned, ticketsSold, totalCustomers);
                        roundDone = 1;
                    } else {
                        frontCust->anger += 25;
                        if (frontCust->anger > 100) frontCust->anger = 100;
                        renderFastGUI(&q, &activeQ, lives, score, ticketsSold, picked, 0,
                                      RED "WRONG ANSWER! Anger jumped +25%! Try again!" RESET);
                        Sleep(400);
                        snprintf(statusMsg, sizeof(statusMsg),
                                 RED "Wrong option [%d]! Customer #%d anger is now %d%%!" RESET,
                                 picked, frontCust->id, frontCust->anger);
                        needsRedraw = 1;
                    }
                } else if (ch == 27) { // ESC
                    exitGameView();
                    return;
                }
            }
        }
    }

    if (lives <= 0) {
        renderFastGUI(&q, NULL, 0, score, ticketsSold, 0, 0,
                      RED "GAME OVER! All 3 lives lost! Press any key to return..." RESET);
    } else {
        renderFastGUI(&q, NULL, lives, score, ticketsSold, 0, 0,
                      GREEN "YOU WIN! All customers served! Press any key to return..." RESET);
    }

    while (_kbhit()) _getch();
    _getch();
    exitGameView();

    clearScreen();
    if (lives <= 0) {
        printf("\n" BOLD RED "==================== GAME OVER ====================\n" RESET);
    } else {
        printf("\n" BOLD GREEN "===================== YOU WIN! ====================\n" RESET);
    }
    printf("  Tickets Sold : %d / %d\n", ticketsSold, totalCustomers);
    printf("  Lives Left   : %d / 3\n", lives);
    printf("  Total Score  : %d\n", score);
    printf("===================================================\n");
}

int main() {
    srand((unsigned int)time(NULL));
    setupConsole();

    CustomerQueue customerLine;
    Question questionBank[MAX_QUESTIONS];
    int qCount = 0;

    loadDefaultQuestions(questionBank, &qCount);
    populateCustomerLine(&customerLine, 5);

    clearScreen();
    printf(BOLD CYAN "===========================================================\n");
    printf("       TICKET COUNTER (ANSWER TO SELL) - DSA PROJECT       \n");
    printf("===========================================================\n" RESET);
    int initCust = 5;
    printf("How many customers in the ticket queue? (1 - %d): ", MAX_CUSTOMERS);
    if (scanf("%d", &initCust) != 1 || initCust < 1 || initCust > MAX_CUSTOMERS) {
        flushInputBuffer();
        initCust = 5;
    }
    populateCustomerLine(&customerLine, initCust);
    printf(GREEN "[SUCCESS] %d customers enqueued & %d DSA questions loaded!\n" RESET, initCust, qCount);

    int choice;
    while (1) {
        printf("\n" BOLD "============ TICKET COUNTER & QUEUE/BANK MENU ============\n" RESET);
        printf("1. Start / Play Ticket Counter Game\n");
        printf("2. [QUEUE]  Enqueue a New Customer at Rear\n");
        printf("3. [QUEUE]  View Current Customer Line (Front -> Rear)\n");
        printf("4. [CREATE] Add a New Question to Question Bank\n");
        printf("5. [READ]   Display All Questions in Array Bank\n");
        printf("6. [UPDATE] Edit an Existing Question by ID\n");
        printf("7. [DELETE] Delete a Question by ID\n");
        printf("8. Reset Customer Line (Generate N Customers)\n");
        printf("9. Exit\n");
        printf("Enter your choice: ");
        if (scanf("%d", &choice) != 1) {
            flushInputBuffer();
            printf(RED "Invalid input. Enter 1-9.\n" RESET);
            continue;
        }

        if (choice == 1) {
            playTicketGame(customerLine, questionBank, qCount);
        } else if (choice == 2) {
            if (isQueueFull(&customerLine)) {
                printf(RED "[ERROR] Queue is full (Max %d).\n" RESET, MAX_CUSTOMERS);
            } else {
                Customer c;
                c.id = customerLine.count + 1;
                printf("Enter customer name: ");
                scanf("%19s", c.name);
                c.anger = 0;
                c.skinTone = rand() % 5;
                c.shirtColor = rand() % 5;
                enqueueCustomer(&customerLine, c);
                printf(GREEN "[ENQUEUED] %s added to Rear of queue!\n" RESET, c.name);
            }
        } else if (choice == 3) {
            displayCustomerQueue(&customerLine);
        } else if (choice == 4) {
            char qText[120];
            char opts[4][45];
            int corr;
            flushInputBuffer();
            printf("Enter question text: ");
            fgets(qText, sizeof(qText), stdin);
            qText[strcspn(qText, "\n")] = '\0';
            for (int i = 0; i < 4; i++) {
                printf("Enter Option %d: ", i + 1);
                fgets(opts[i], 45, stdin);
                opts[i][strcspn(opts[i], "\n")] = '\0';
            }
            printf("Enter correct option number (1-4): ");
            scanf("%d", &corr);
            if (corr >= 1 && corr <= 4 && addQuestion(questionBank, &qCount, qText, opts, corr)) {
                printf(GREEN "[SUCCESS] Question added to Array Bank!\n" RESET);
            } else {
                printf(RED "[ERROR] Could not add question.\n" RESET);
            }
        } else if (choice == 5) {
            displayQuestionBank(questionBank, qCount);
        } else if (choice == 6) {
            int id, corr;
            char qText[120];
            char opts[4][45];
            displayQuestionBank(questionBank, qCount);
            printf("Enter Question ID to update: ");
            scanf("%d", &id);
            flushInputBuffer();
            printf("Enter new question text: ");
            fgets(qText, sizeof(qText), stdin);
            qText[strcspn(qText, "\n")] = '\0';
            for (int i = 0; i < 4; i++) {
                printf("Enter new Option %d: ", i + 1);
                fgets(opts[i], 45, stdin);
                opts[i][strcspn(opts[i], "\n")] = '\0';
            }
            printf("Enter new correct option (1-4): ");
            scanf("%d", &corr);
            if (corr >= 1 && corr <= 4 && updateQuestion(questionBank, qCount, id, qText, opts, corr)) {
                printf(GREEN "[SUCCESS] Question #%d updated!\n" RESET);
            } else {
                printf(RED "[ERROR] Question ID not found or invalid option.\n" RESET);
            }
        } else if (choice == 7) {
            int id;
            displayQuestionBank(questionBank, qCount);
            printf("Enter Question ID to delete: ");
            scanf("%d", &id);
            if (deleteQuestion(questionBank, &qCount, id)) {
                printf(GREEN "[SUCCESS] Question #%d deleted from array!\n" RESET);
            } else {
                printf(RED "[ERROR] Question ID not found.\n" RESET);
            }
        } else if (choice == 8) {
            int n;
            printf("How many customers to enqueue? (1 - %d): ", MAX_CUSTOMERS);
            if (scanf("%d", &n) == 1 && n >= 1 && n <= MAX_CUSTOMERS) {
                populateCustomerLine(&customerLine, n);
                printf(GREEN "[SUCCESS] Queue reset with %d customers.\n" RESET, n);
            } else {
                flushInputBuffer();
                printf(RED "[ERROR] Invalid count.\n" RESET);
            }
        } else if (choice == 9) {
            printf("Exiting Ticket Counter. Goodbye!\n");
            break;
        } else {
            printf(RED "Invalid option. Try again.\n" RESET);
        }
    }

    return 0;
}