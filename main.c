#include <nds.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <time.h>

#define STARTING_CASH 100
#define TICKET_PRICE 10
#define CELL_COUNT 9
#define SYMBOL_COUNT 5

static PrintConsole topScreen;
static PrintConsole bottomScreen;

static int cash = STARTING_CASH;
static int ticketsBought = 0;
static int ticketsScratched = 0;
static int revealed = 0;
static int symbols[CELL_COUNT];
static bool scratched[CELL_COUNT];

static bool ticketActive = false;
static bool ticketFinished = false;

static int lastReward = 0;

static const char *symbolNames[SYMBOL_COUNT] = {
    "STAR",
    "COIN",
    "GEM",
    "BELL",
    "CROWN"
};

void drawTop(void);
void drawBottom(void);
void startTicket(void);
void revealCell(int index);
void finishTicket(void);

void resetBoard(void) {
    revealed = 0;
    ticketFinished = false;
    lastReward = 0;

    for (int i = 0; i < CELL_COUNT; i++) {
        scratched[i] = false;
        symbols[i] = rand() % SYMBOL_COUNT;
    }
}

void drawTop(void) {
    consoleSelect(&topScreen);
    consoleClear();

    iprintf("\x1b[1;1H SCRITCHY SCRATCHY");
    iprintf("\x1b[3;1H DSi Prototype");

    iprintf("\x1b[5;1H------------------------------");

    iprintf("\x1b[7;1H Cash: $%d", cash);
    iprintf("\x1b[9;1H Tickets: %d", ticketsBought);
    iprintf("\x1b[11;1H Scratched: %d", ticketsScratched);
    iprintf("\x1b[13;1H Last reward: $%d", lastReward);

    iprintf("\x1b[17;1H Touch the lower screen");
    iprintf("\x1b[19;1H to play.");

    iprintf("\x1b[22;1H Version 0.1");
}

void drawBottom(void) {
    consoleSelect(&bottomScreen);
    consoleClear();

    iprintf("\x1b[1;1H [ SCRATCH TICKET ]");
    iprintf("\x1b[3;1H------------------------------");

    if (!ticketActive) {
        iprintf("\x1b[6;1H First Ticket: Two Wins");
        iprintf("\x1b[8;1H Cost: $%d", TICKET_PRICE);

        iprintf("\x1b[12;1H");
        iprintf("       [ BUY ]");

        iprintf("\x1b[19;1H Touch BUY to begin.");
        return;
    }

    iprintf("\x1b[5;1H Scratch the 9 spots:");

    for (int i = 0; i < CELL_COUNT; i++) {
        int row = 7 + (i / 3) * 3;
        int col = 4 + (i % 3) * 9;

        iprintf("\x1b[%d;%dH", row, col);

        if (scratched[i]) {
            iprintf("[%s]", symbolNames[symbols[i]]);
        } else {
            iprintf("[####]");
        }
    }

    iprintf("\x1b[18;1H Revealed: %d / 9", revealed);

    if (ticketFinished) {
        iprintf("\x1b[20;1H Reward: $%d", lastReward);
        iprintf("\x1b[22;1H Touch for NEW TICKET");
    } else {
        iprintf("\x1b[22;1H Scratch with stylus!");
    }
}

void startTicket(void) {
    if (cash < TICKET_PRICE) {
        consoleSelect(&bottomScreen);
        iprintf("\x1b[14;1H Not enough cash!");
        return;
    }

    cash -= TICKET_PRICE;
    ticketsBought++;

    ticketActive = true;

    resetBoard();

    drawTop();
    drawBottom();
}

void finishTicket(void) {
    int best = 0;

    for (int i = 0; i < SYMBOL_COUNT; i++) {
        int count = 0;

        for (int j = 0; j < CELL_COUNT; j++) {
            if (symbols[j] == i) {
                count++;
            }
        }

        if (count > best) {
            best = count;
        }
    }

    /*
       Temporary test payout.
       Original ticket rules will replace this.
    */

    if (best >= 3) {
        lastReward = 30;
    } else if (best == 2) {
        lastReward = 15;
    } else {
        lastReward = 0;
    }

    cash += lastReward;
    ticketsScratched++;

    ticketFinished = true;

    drawTop();
    drawBottom();
}

void revealCell(int index) {
    if (!ticketActive) return;
    if (ticketFinished) return;
    if (index < 0 || index >= CELL_COUNT) return;

    if (!scratched[index]) {
        scratched[index] = true;
        revealed++;

        if (revealed >= CELL_COUNT) {
            finishTicket();
        } else {
            drawBottom();
        }
    }
}

int main(void) {
    touchPosition touch;

    bool wasTouching = false;
    bool touching;

    videoSetMode(MODE_0_2D);
    videoSetModeSub(MODE_0_2D);

    vramSetBankA(VRAM_A_MAIN_BG);
    vramSetBankC(VRAM_C_SUB_BG);

    consoleInit(
        &topScreen,
        0,
        BgType_Text4bpp,
        BgSize_T_256x256,
        31,
        0,
        true,
        true
    );

    consoleInit(
        &bottomScreen,
        0,
        BgType_Text4bpp,
        BgSize_T_256x256,
        31,
        0,
        false,
        true
    );

    srand((unsigned int)time(NULL));

    drawTop();
    drawBottom();

    while (1) {
        scanKeys();
        touchRead(&touch);

        touching = (keysHeld() & KEY_TOUCH) != 0;

        if (touching && !wasTouching) {

            if (!ticketActive) {

                if (touch.px >= 65 &&
                    touch.px <= 195 &&
                    touch.py >= 125 &&
                    touch.py <= 165) {

                    startTicket();
                }

            } else if (ticketFinished) {

                if (touch.py >= 155) {
                    ticketActive = false;
                    drawBottom();
                }

            } else {

                if (touch.px >= 20 &&
                    touch.px < 236 &&
                    touch.py >= 48 &&
                    touch.py < 145) {

                    int col = (touch.px - 20) / 72;
                    int row = (touch.py - 48) / 32;

                    if (col > 2) col = 2;
                    if (row > 2) row = 2;

                    revealCell(row * 3 + col);
                }
            }
        }

        wasTouching = touching;

        if (keysDown() & KEY_START) {
            ticketActive = false;
            drawBottom();
        }

        swiWaitForVBlank();
    }

    return 0;
}