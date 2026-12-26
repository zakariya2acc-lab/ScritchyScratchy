#include <nds.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#define GRID 3
#define PRICE 10
static int coins = 100;
static int cards[GRID][GRID];
static int scratched = 0;
static int winnings = 0;
static bool active = false;
static void new_ticket(void)
{
    for (int y = 0; y < GRID; y++)
        for (int x = 0; x < GRID; x++)
            cards[y][x] = 0;
    scratched = 0;
    winnings = 0;
    active = true;
}
static void draw_screen(void)
{
    consoleClear();
    iprintf("\n");
    iprintf(" SCRITCHY SCRATCHY\n");
    iprintf("========================\n\n");
    iprintf(" COINS: %d\n\n", coins);
    iprintf(" YOUR TICKET\n\n");
    for (int y = 0; y < GRID; y++)
    {
        iprintf("   ");
        for (int x = 0; x < GRID; x++)
        {
            if (cards[y][x] == 0)
                iprintf("[ ? ] ");
            else
                iprintf("[ %d ] ", cards[y][x]);
        }
        iprintf("\n\n");
    }
    iprintf(" SCRATCHED: %d / 9\n\n", scratched);
    if (!active)
        iprintf(" TOUCH BUY TO START\n");
    else if (scratched < 9)
        iprintf(" TOUCH CELLS TO SCRATCH\n");
    else
        iprintf(" WINNINGS: %d COINS\n", winnings);
    iprintf("\n------------------------\n");
    iprintf(" TOUCH BOTTOM TO BUY\n");
}
static void buy_ticket(void)
{
    if (coins < PRICE)
        return;
    coins -= PRICE;
    new_ticket();
}
static void scratch(int x, int y)
{
    if (!active || scratched >= 9)
        return;
    if (x < 0 || x >= GRID || y < 0 || y >= GRID)
        return;
    if (cards[y][x] != 0)
        return;
    cards[y][x] = (rand() % 9) + 1;
    scratched++;
    if (scratched == 9)
    {
        int total = 0;
        for (int row = 0; row < GRID; row++)
            for (int col = 0; col < GRID; col++)
                total += cards[row][col];
        if (total >= 45)
            winnings = 100;
        else if (total >= 35)
            winnings = 30;
        else if (total >= 25)
            winnings = 10;
        else
            winnings = 0;
        coins += winnings;
    }
}
int main(void)
{
    touchPosition touch;
    videoSetMode(MODE_0_2D);
    consoleDemoInit();
    srand(12345);
    draw_screen();
    while (1)
    {
        scanKeys();
        if (keysDown() & KEY_TOUCH)
        {
            touchRead(&touch);
            int px = touch.px;
            int py = touch.py;
            if (py >= 155)
            {
                if (!active || scratched == 9)
                    buy_ticket();
            }
            else if (py >= 45 && py < 140 &&
                     px >= 28 && px < 229)
            {
                int x = (px - 28) / 67;
                int y = (py - 45) / 32;
                scratch(x, y);
            }
            draw_screen();
        }
        swiWaitForVBlank();
    }
    return 0;
}