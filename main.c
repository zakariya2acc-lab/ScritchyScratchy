/*
 * SCRITCHY SCRATCHY - Nintendo DS/DSi single-file project
 * Milestone 0.1: playable scratch-card foundation.
 * Built with devkitPro / libnds. All game code stays in this one file.
 */
#include <nds.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <time.h>

#define GRID_W 3
#define GRID_H 3
#define CELL_COUNT (GRID_W * GRID_H)
#define START_CASH 20
#define SCRATCH_REQUIRED 18

static PrintConsole topConsole;
static PrintConsole bottomConsole;

typedef struct {
    int symbol;
    int progress;
    bool revealed;
} ScratchCell;

typedef struct {
    const char *name;
    int cost;
    int basePrize;
} TicketType;

static const TicketType tickets[] = {
    {"STARTER", 5, 12},
    {"LUCKY", 10, 28},
    {"GOLD", 20, 65}
};
#define TICKET_TYPES ((int)(sizeof(tickets) / sizeof(tickets[0])))

static ScratchCell cells[CELL_COUNT];
static int cash = START_CASH;
static int totalWon = 0;
static int totalSpent = 0;
static int ticketsPlayed = 0;
static int selectedTicket = 0;
static int scratchProgress = 0;
static int revealedCount = 0;
static int lastPrize = 0;
static int lastResult = 0; /* 0 = none, 1 = win, 2 = no win */
static bool ticketActive = false;
static bool ticketFinished = false;
static bool stylusWasDown = false;
static int scratchCooldown = 0;
static int frameCounter = 0;
static uint32_t rngState = 0xA53C91E7;

static const char *symbolNames[] = {"STAR", "COIN", "GEM", "CROWN", "BELL"};
static const char symbolGlyphs[] = {'*', '$', '@', 'C', 'B'};
static const int symbolCount = 5;

static uint32_t random32(void) {
    /* Small deterministic PRNG; seeded from the DS timer at startup. */
    rngState ^= rngState << 13;
    rngState ^= rngState >> 17;
    rngState ^= rngState << 5;
    return rngState;
}

static int randomRange(int maxExclusive) {
    if (maxExclusive <= 0) return 0;
    return (int)(random32() % (uint32_t)maxExclusive);
}

static void clearTicket(void) {
    int i;
    for (i = 0; i < CELL_COUNT; i++) {
        cells[i].symbol = randomRange(symbolCount);
        cells[i].progress = 0;
        cells[i].revealed = false;
    }
    scratchProgress = 0;
    revealedCount = 0;
    lastPrize = 0;
    lastResult = 0;
    ticketActive = true;
    ticketFinished = false;
}

static int calculatePrize(void) {
    int counts[5] = {0, 0, 0, 0, 0};
    int i, best = 0;
    for (i = 0; i < CELL_COUNT; i++) counts[cells[i].symbol]++;
    for (i = 0; i < symbolCount; i++) if (counts[i] > best) best = counts[i];

    /* Three or more matching symbols award a prize. More matches pay more. */
    if (best >= 5) return tickets[selectedTicket].basePrize * 5;
    if (best == 4) return tickets[selectedTicket].basePrize * 2;
    if (best == 3) return tickets[selectedTicket].basePrize;
    return 0;
}

static void finishTicket(void) {
    int prize = calculatePrize();
    ticketFinished = true;
    ticketActive = false;
    ticketsPlayed++;
    lastPrize = prize;
    if (prize > 0) {
        cash += prize;
        totalWon += prize;
        lastResult = 1;
    } else {
        lastResult = 2;
    }
}

static bool buyTicket(int type) {
    if (type < 0 || type >= TICKET_TYPES) return false;
    if (cash < tickets[type].cost) return false;
    cash -= tickets[type].cost;
    totalSpent += tickets[type].cost;
    selectedTicket = type;
    clearTicket();
    return true;
}

static void revealCell(int index) {
    if (!ticketActive || index < 0 || index >= CELL_COUNT) return;
    if (cells[index].revealed) return;
    cells[index].progress++;
    scratchProgress++;
    if (cells[index].progress >= 6) {
        cells[index].revealed = true;
        revealedCount++;
        if (revealedCount >= CELL_COUNT) finishTicket();
    }
}

static void drawTopScreen(void) {
    consoleSelect(&topConsole);
    consoleClear();
    iprintf(" SCRITCHY SCRATCHY\n");
    iprintf(" ------------------------------\n\n");
    iprintf(" CASH:       $%d\n", cash);
    iprintf(" TOTAL WON:  $%d\n", totalWon);
    iprintf(" TOTAL SPENT:$%d\n", totalSpent);
    iprintf(" TICKETS:    %d\n\n", ticketsPlayed);
    iprintf(" ------------------------------\n");
    iprintf(" CURRENT TICKET\n");
    if (ticketActive || ticketFinished) {
        iprintf(" %s  COST $%d\n", tickets[selectedTicket].name, tickets[selectedTicket].cost);
        iprintf(" REVEALED: %d / 9\n", revealedCount);
        iprintf("\n LAST RESULT: ");
        if (lastResult == 1) iprintf("WIN +$%d\n", lastPrize);
        else if (lastResult == 2) iprintf("NO WIN\n");
        else iprintf("IN PROGRESS\n");
    } else {
        iprintf(" NONE\n");
        iprintf("\n Choose a ticket below.\n");
    }
    iprintf("\n MILESTONE 0.1\n");
    iprintf(" SINGLE-FILE BUILD\n");
}

static void drawBottomScreen(void) {
    int i;
    consoleSelect(&bottomConsole);
    consoleClear();
    iprintf(" SCRATCH CARD\n");
    iprintf(" ------------------------------\n");
    if (!ticketActive && !ticketFinished) {
        iprintf("\n Pick a card to begin:\n\n");
        iprintf(" [A] STARTER  $5\n");
        iprintf(" [B] LUCKY   $10\n");
        iprintf(" [X] GOLD    $20\n\n");
        iprintf(" Touch a button or use\n");
        iprintf(" A / B / X on the DSi.\n");
    } else {
        iprintf(" %s CARD - COST $%d\n\n", tickets[selectedTicket].name, tickets[selectedTicket].cost);
        iprintf("       1       2       3\n");
        for (i = 0; i < GRID_H; i++) {
            int j;
            iprintf("   +-------+-------+-------+\n");
            iprintf(" %d |", i + 1);
            for (j = 0; j < GRID_W; j++) {
                int k = i * GRID_W + j;
                if (cells[k].revealed) iprintf("   %c   |", symbolGlyphs[cells[k].symbol]);
                else {
                    int shade = cells[k].progress / 2;
                    if (shade > 2) shade = 2;
                    if (shade == 0) iprintf("  ###  |");
                    else if (shade == 1) iprintf("  ##   |");
                    else iprintf("  #    |");
                }
            }
            iprintf("\n");
        }
        iprintf("   +-------+-------+-------+\n\n");
        if (ticketActive) {
            iprintf(" Scratch each square with stylus.\n");
            iprintf(" Hold and rub over a square.\n");
            iprintf(" Revealed: %d / 9\n", revealedCount);
        } else {
            if (lastPrize > 0) iprintf(" YOU WON $%d!\n", lastPrize);
            else iprintf(" No matching prize this time.\n");
            iprintf(" Press A to buy another card.\n");
            iprintf(" B = change card type.\n");
        }
    }
    iprintf("\n [START] New game  [SELECT] Help\n");
}

static int touchToCell(int x, int y) {
    /* Approximate hit map for the 3x3 scratch area on the lower screen. */
    const int left = 24, top = 72, cellW = 69, cellH = 25;
    int col, row;
    if (x < left || x >= left + cellW * 3 || y < top || y >= top + cellH * 3) return -1;
    col = (x - left) / cellW;
    row = (y - top) / cellH;
    if (col < 0 || col >= 3 || row < 0 || row >= 3) return -1;
    return row * 3 + col;
}

static void drawHelp(void) {
    consoleSelect(&bottomConsole);
    consoleClear();
    iprintf(" HOW TO PLAY\n");
    iprintf(" ------------------------------\n\n");
    iprintf(" 1. Buy a scratch card.\n");
    iprintf(" 2. Rub each covered square\n");
    iprintf("    with the stylus.\n");
    iprintf(" 3. Reveal all 9 symbols.\n");
    iprintf(" 4. Match 3+ symbols to win.\n\n");
    iprintf(" A: buy / continue\n");
    iprintf(" B: cycle ticket type\n");
    iprintf(" X: buy selected ticket\n");
    iprintf(" Y: return\n");
    iprintf("\n This is the first playable\n");
    iprintf(" foundation. More systems\n");
    iprintf(" will be added in this file.\n");
}

int main(void) {
    touchPosition touch;
    bool showHelp = false;

    videoSetMode(MODE_0_2D);
    videoSetModeSub(MODE_0_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    vramSetBankC(VRAM_C_SUB_BG);
    consoleInit(&topConsole, 0, BgType_Text4bpp, BgSize_T_256x256, 31, 0, false, true);
    consoleInit(&bottomConsole, 0, BgType_Text4bpp, BgSize_T_256x256, 31, 0, true, true);

    rngState ^= (uint32_t)timerElapsed(0) ^ (uint32_t)REG_VCOUNT;
    if (rngState == 0) rngState = 0xA53C91E7;

    drawTopScreen();
    drawBottomScreen();

    while (1) {
        scanKeys();
        u32 down = keysDown();
        u32 held = keysHeld();
        touchRead(&touch);

        if (down & KEY_START) {
            cash = START_CASH;
            totalWon = 0;
            totalSpent = 0;
            ticketsPlayed = 0;
            ticketActive = false;
            ticketFinished = false;
            showHelp = false;
        }

        if (down & KEY_SELECT) showHelp = !showHelp;
        if (down & KEY_Y) showHelp = false;

        if (!showHelp) {
            if (down & KEY_B) selectedTicket = (selectedTicket + 1) % TICKET_TYPES;
            if (down & KEY_X) {
                if (!ticketActive) buyTicket(selectedTicket);
            }
            if (down & KEY_A) {
                if (ticketFinished) buyTicket(selectedTicket);
                else if (!ticketActive) buyTicket(selectedTicket);
            }

            if (ticketActive && (held & KEY_TOUCH)) {
                int idx = touchToCell(touch.px, touch.py);
                if (scratchCooldown > 0) scratchCooldown--;
                else if (idx >= 0) {
                    revealCell(idx);
                    scratchCooldown = 2;
                }
            } else {
                scratchCooldown = 0;
            }
        }

        if (showHelp) drawHelp();
        else {
            /* Keep the text UI readable; refresh at a modest rate. */
            if ((frameCounter & 3) == 0) {
                drawTopScreen();
                drawBottomScreen();
            }
        }

        frameCounter++;
        swiWaitForVBlank();
    }
    return 0;
}
