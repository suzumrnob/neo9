// run: cc sdltext.c -lSDL2_ttf -lSDL2_image; sdltext
// SDL2_ttf の文字と SDL2_image の画像の保存。窓の大きさは右下をつまんで変えられる。S で画面を shot.png に保存、Esc で終わり
#include <SDL.h>
#include <SDL_image.h>
#include <SDL_ttf.h>
#include <math.h>

int main(int argc, char **argv)
{
    SDL_Init(SDL_INIT_EVERYTHING);
    TTF_Init();
    SDL_Window *w = SDL_CreateWindow("SDL の文字", 0, 0, 600, 300, SDL_WINDOW_RESIZABLE);
    SDL_Renderer *r = SDL_CreateRenderer(w, -1, SDL_RENDERER_PRESENTVSYNC);
    TTF_Font *f = TTF_OpenFont(argc > 1 ? argv[1] : "/h0/SYS/DejaVuSans.ttf", 48);
    if (!f) { SDL_Log("%s", TTF_GetError()); return 1; }
    const char *s = argc > 2 ? argv[2] : "Hello, SDL2 on neo9!";
    SDL_Surface *t = TTF_RenderUTF8_Blended(f, s, (SDL_Color){255, 255, 255, 255});
    SDL_Texture *x = SDL_CreateTextureFromSurface(r, t);
    for (int run = 1; run;) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT || e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE) run = 0;
            if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_s) {
                int W, H;
                SDL_GetRendererOutputSize(r, &W, &H);
                SDL_Surface *p = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_ARGB8888);
                SDL_RenderReadPixels(r, NULL, p->format->format, p->pixels, p->pitch);
                SDL_Log("shot.png %s", IMG_SavePNG(p, "shot.png") ? IMG_GetError() : "saved");
                SDL_FreeSurface(p);
            }
        }
        int W, H;
        double k = SDL_GetTicks() / 1000.0;
        SDL_GetRendererOutputSize(r, &W, &H);
        SDL_SetRenderDrawColor(r, 27, 42, 73, 255);
        SDL_RenderClear(r);
        for (int i = 0; i < t->w; i += 4) {                 // 縦に細く切って、波のようにずらす
            SDL_Rect a = {i, 0, 4, t->h}, b = {(W - t->w) / 2 + i, H / 2 - t->h / 2 + 18 * sin(i * 0.02 + k * 3), 4, t->h};
            SDL_SetTextureColorMod(x, 180 + 70 * sin(i * 0.01 + k), 180 + 70 * sin(i * 0.013 + k * 1.3 + 2), 255);
            SDL_RenderCopy(r, x, &a, &b);
        }
        SDL_RenderPresent(r);
    }
    SDL_Quit();
    return 0;
}
