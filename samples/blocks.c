// run: cc blocks.c -lSDL2; blocks
// ブロックくずし。本物の SDL2 で書いた、よくある形のゲーム。マウスか ← → で動かし、クリックか Space で打つ。Esc で終わり
#include <SDL.h>
#include <math.h>
#include <stdlib.h>
#define W 640
#define H 480

static SDL_AudioDeviceID dev;
static int rate = 48000;

static void beep(double hz, double ms)                      // 短い音を作って、音の列に足す
{
    static float s[24000];
    int n = rate * ms / 1000;
    if (n > 24000) n = 24000;
    for (int i = 0; i < n; i++) s[i] = 0.12f * (sin(i * hz * 6.28318 / rate) > 0 ? 1 : -1) * (n - i) / n;
    SDL_ClearQueuedAudio(dev);
    SDL_QueueAudio(dev, s, n * sizeof *s);
}

static void disc(SDL_Renderer *r, float x, float y, float rad, SDL_Color c)
{
    SDL_Vertex v[34];
    int ix[96], k = 0;
    v[0] = (SDL_Vertex){{x, y}, {255, 255, 255, 255}, {0, 0}};
    for (int i = 0; i <= 32; i++) v[i + 1] = (SDL_Vertex){{x + rad * cos(i * 0.19635), y + rad * sin(i * 0.19635)}, c, {0, 0}};
    for (int i = 1; i <= 32; i++) { ix[k++] = 0; ix[k++] = i; ix[k++] = i + 1; }
    SDL_RenderGeometry(r, NULL, v, 34, ix, 96);
}

int main(int argc, char **argv)
{
    int block[8][12], left = 0, life = 3, score = 0, run = 1, stuck = 1;
    float x = 320, y = 440, vx = 0, vy = 0, pad = 320;
    char title[100];
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) { SDL_Log("%s", SDL_GetError()); return 1; }
    SDL_Window *w = SDL_CreateWindow("ブロックくずし", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, W, H, 0);
    SDL_Renderer *r = SDL_CreateRenderer(w, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    SDL_AudioSpec want = {.freq = 48000, .format = AUDIO_F32SYS, .channels = 1, .samples = 512}, have;
    dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, SDL_AUDIO_ALLOW_FREQUENCY_CHANGE);
    rate = have.freq;
    SDL_PauseAudioDevice(dev, 0);
    SDL_ShowCursor(SDL_DISABLE);
    while (run) {
        if (!left) {                                        // 新しい面
            for (int j = 0; j < 8; j++) for (int i = 0; i < 12; i++) block[j][i] = 1, left++;
            stuck = 1;
        }
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) run = 0;
            if (e.type == SDL_MOUSEMOTION) pad = e.motion.x;
            if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE) run = 0;
            if (stuck && (e.type == SDL_MOUSEBUTTONDOWN || e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_SPACE)) {
                stuck = 0; vx = 2.5f; vy = -5.5f;
            }
        }
        const Uint8 *k = SDL_GetKeyboardState(NULL);
        pad += (k[SDL_SCANCODE_RIGHT] - k[SDL_SCANCODE_LEFT]) * 8;
        pad = pad < 45 ? 45 : pad > W - 45 ? W - 45 : pad;
        if (stuck) { x = pad; y = 440; }
        else {
            x += vx; y += vy;
            if (x < 7 || x > W - 7) { vx = -vx; x += vx; beep(330, 30); }
            if (y < 7) { vy = -vy; y += vy; beep(330, 30); }
            if (vy > 0 && y > 443 && y < 458 && fabsf(x - pad) < 50) { vy = -vy; vx = (x - pad) * 0.13f; beep(440, 40); }
            int i = (x - 20) / 50, j = (y - 50) / 20;
            if (x >= 20 && y >= 50 && i < 12 && j < 8 && block[j][i]) {
                block[j][i] = 0; left--; score += 10; vy = -vy; beep(600 + j * 80, 60);
            }
            if (y > H) { stuck = 1; beep(110, 300); if (--life < 0) { life = 3; score = 0; left = 0; } }
        }
        SDL_snprintf(title, sizeof title, "ブロックくずし   得点 %d   残り %d", score, life);
        static char last[100];
        if (SDL_strcmp(last, title)) { SDL_SetWindowTitle(w, title); SDL_strlcpy(last, title, sizeof last); }
        SDL_SetRenderDrawColor(r, 18, 23, 42, 255);
        SDL_RenderClear(r);
        for (int j = 0; j < 8; j++) for (int i = 0; i < 12; i++) if (block[j][i]) {
            SDL_FRect b = {21 + i * 50, 51 + j * 20, 48, 18};
            SDL_SetRenderDrawColor(r, 255 - j * 24, 90 + j * 18, 70 + j * 22, 255);
            SDL_RenderFillRectF(r, &b);
        }
        SDL_FRect p = {pad - 45, 450, 90, 10};
        SDL_SetRenderDrawColor(r, 255, 122, 69, 255);
        SDL_RenderFillRectF(r, &p);
        disc(r, x, y, 7, (SDL_Color){255, 200, 120, 255});
        SDL_RenderPresent(r);
    }
    SDL_Quit();
    return 0;
}
