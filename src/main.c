/* Платформенный слой на SDL3: окно, клавиатура и игровой цикл.
   SDL3 сама вызывает функции SDL_App... (как в примере из курса),
   поэтому один и тот же код работает на Windows, Linux и в браузере. */
#define SDL_MAIN_USE_CALLBACKS 1
#include <stdlib.h>
#include <time.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "core.h"

#define FRAME_MS 50   /* кадр игры раз в 50 мс - 20 кадров в секунду */
#define CELL     8    /* символ встроенного шрифта SDL - 8x8 точек */
#define SCALE    3    /* увеличение: клетка экрана 24x24 точки */

/* Коды клавиш, которые понимает скрипт игры */
#define KEY_LEFT  1
#define KEY_RIGHT 2
#define KEY_UP    3
#define KEY_DOWN  4

static SDL_Window *window;
static SDL_Renderer *renderer;
static int key;           /* последняя нажатая клавиша, 0 - ничего */
static Uint64 next_frame; /* время следующего кадра игры, мс */

/* Цвета COLOR_... из core.h */
static const SDL_Color palette[COLOR_COUNT] = {
    { 136, 136, 136, 255 },  /* серый */
    { 255,  85,  85, 255 },  /* красный */
    {  85, 221,  85, 255 },  /* зелёный */
    { 255, 221,  85, 255 },  /* жёлтый */
    { 102, 136, 255, 255 },  /* синий */
    { 255, 102, 255, 255 },  /* фиолетовый */
    {  85, 238, 238, 255 },  /* голубой */
    { 221, 221, 221, 255 }   /* белый */
};

SDL_AppResult SDL_AppInit(void **appstate, int argc, char **argv)
{
    const char *path = "scripts/game.fs";

    (void)appstate;
    if (argc > 1)
        path = argv[1];
    srand((unsigned)time(NULL));
    if (core_load(path) != 0 || core_init() != 0) {
        SDL_Log("%s", core_error());
        return SDL_APP_FAILURE;
    }
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("SDL_Init: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    if (!SDL_CreateWindowAndRenderer("Detour", SCREEN_W * CELL * SCALE,
                                     SCREEN_H * CELL * SCALE, 0, &window, &renderer)) {
        SDL_Log("SDL_CreateWindowAndRenderer: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    SDL_SetRenderScale(renderer, SCALE, SCALE);
    SDL_SetRenderVSync(renderer, 1);  /* не рисовать чаще, чем обновляется экран */
    next_frame = SDL_GetTicks();
    return SDL_APP_CONTINUE;
}

/* Клавиши берём по скан-коду, поэтому раскладка клавиатуры не важна */
SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event)
{
    (void)appstate;
    if (event->type == SDL_EVENT_QUIT)
        return SDL_APP_SUCCESS;
    if (event->type == SDL_EVENT_KEY_DOWN) {
        switch (event->key.scancode) {
        case SDL_SCANCODE_ESCAPE: return SDL_APP_SUCCESS;
        case SDL_SCANCODE_LEFT:   key = KEY_LEFT; break;
        case SDL_SCANCODE_RIGHT:  key = KEY_RIGHT; break;
        case SDL_SCANCODE_UP:     key = KEY_UP; break;
        case SDL_SCANCODE_DOWN:   key = KEY_DOWN; break;
        case SDL_SCANCODE_SPACE:  key = ' '; break;
        case SDL_SCANCODE_R:      key = 'r'; break;
        default: break;
        }
    }
    return SDL_APP_CONTINUE;
}

/* Нарисовать экран ядра: каждый символ - своим цветом встроенным шрифтом SDL */
static void draw(void)
{
    const char *screen = core_screen();
    const char *colors = core_colors();
    char s[2] = { 0, 0 };
    int x, y;

    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    for (y = 0; y < SCREEN_H; y++) {
        for (x = 0; x < SCREEN_W; x++) {
            int i = y * SCREEN_W + x;
            SDL_Color c = palette[(int)colors[i]];

            if (screen[i] == ' ')
                continue;
            SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, c.a);
            s[0] = screen[i];
            SDL_RenderDebugText(renderer, x * CELL, y * CELL, s);
        }
    }
    SDL_RenderPresent(renderer);
}

/* SDL вызывает эту функцию постоянно; кадр игры делаем раз в FRAME_MS */
SDL_AppResult SDL_AppIterate(void *appstate)
{
    Uint64 now = SDL_GetTicks();

    (void)appstate;
    if (now > next_frame + 1000)  /* окно долго стояло - не догоняем */
        next_frame = now;
    if (now >= next_frame) {
        next_frame += FRAME_MS;
        if (core_tick(key) != 0) {
            SDL_Log("%s", core_error());
            return SDL_APP_FAILURE;
        }
        key = 0;
    }
    draw();
    return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void *appstate, SDL_AppResult result)
{
    (void)appstate;
    (void)result;
}
