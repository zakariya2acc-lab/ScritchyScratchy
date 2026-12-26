#include <nds.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#define GRID_SIZE 3
#define TICKET_PRICE 10
static int coins = 100;
static int revealed[GRID_SIZE][GRID_SIZE];
static bool ticket_active = false;
static int scratched = 0;
static int last_win = 0;
static void reset_ticket(void)
{
    for (int y = 0; y < GRID_SIZE; y++)
    {
        for (int x = 0; x < GRID_SIZE; x++)
        {
            revealed[y][x] = 0;
        }
    }
    scratched = 0;
    last_win = 0;
    ticket_active = true;
}
static void draw_game(void)
{
    consoleClear();
    iprintf("\n");
    iprintf("  SCRITCHY SCRATCHY\n");
    iprintf("  ==============================\n\n");
    iprintf("  COINS: %d\n\n", coins);
    iprintf("  YOUR SCRATCH TICKET\n\n");
    for (int y = 0; y < GRID_SIZE; y++)
    {
        iprintf("       ");
        for (int x = 0; x < GRID_SIZE; x++)
        {
            if (revealed[y][x])
                iprintf("[ %d ] ", revealed[y][x]);
            else
                iprintf("[ ? ] ");
        }
        iprintf("\n\n");
    }
    iprintf("  SCRATCHED: %d / 9\n\n", scratched);
    if (!ticket_active)
    {
        iprintf("  NO ACTIVE TICKET\n");
        iprintf("  TOUCH BUY TICKET\n\n");
    }
    else if (scratched < 9)
    {
        iprintf("  TOUCH CELLS TO SCRATCH\n\n");
    }
    else
    {
        iprintf("  TICKET COMPLETED!\n");
        iprintf("  WIN: %d COINS\n\n", last_win);
    }
    iprintf("  ------------------------------\n");
    iprintf("  [ BUY TICKET - 10 COINS ]\n");
}
static void buy_ticket(void)
{
    if (coins < TICKET_PRICE)
        return;
    coins -= TICKET_PRICE;
    reset_ticket();
}
static void scratch_cell(int x, int y)
{
    if (!ticket_active || scratched >= 9)
        return;
    if (x < 0 || x >= GRID_SIZE || y < 0 || y >= GRID_SIZE)
        return;
    if (revealed[y][x])
        return;
    int value = (rand() % 9) + 1;
    revealed[y][x] = value;
    scratched++;
    if (scratched == 9)
    {
        int total = 0;
        for (int row = 0; row < GRID_SIZE; row++)
        {
            for (int col = 0; col < GRID_SIZE; col++)
            {
                total += revealed[row][col];
            }
        }
        if (total >= 45)
            last_win = 100;
        else if (total >= 35)
            last_win = 30;
        else if (total >= 25)
            last_win = 10;
        else
            last_win = 0;
        coins += last_win;
    }
}
int main(void)
{
    touchPosition touch;
    videoSetMode(MODE_0_2D);
    videoSetModeSub(MODE_0_2D);
    consoleDemoInit();
    srand(12345);
    draw_game();
    while (1)
    {
        scanKeys();
        if (keysDown() & KEY_TOUCH)
        {
            touchRead(&touch);
            int px = touch.px;
            int py = touch.py;
            // Buy ticket area
            if (py >= 155)
            {
                if (!ticket_active || scratched == 9)
                    buy_ticket();
            }
            // Scratch grid area
            else if (py >= 45 && py < 140)
            {
                int col = (px - 28) / 67;
                int row = (py - 45) / 32;
                if (px >= 28 && px < 229)
                    scratch_cell(col, row);
            }
            draw_game();
        }
        swiWaitForVBlank();
    }
    return 0;
}