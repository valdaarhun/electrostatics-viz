#include <algorithm>
#include <stdio.h>
#include <cmath>
#include <iostream>
#include <vector>
#include <SDL3/SDL.h>

#define HEIGHT 900
#define WIDTH 1600
#define GRID_START 4
#define GRID_STEP 10
#define GRID_SCALE 1e-16

#define WHITE 0xffffffff
#define BLACK 0xff       // Will be zero extended
#define RED   0xff0000ff
#define BLUE  0xffff

#define RADIUS 15

#define VACUUM_PERMITIVITY 8.8541878188e-12
#define k (1.0 / (4 * VACUUM_PERMITIVITY * M_PI))
#define e 1.6e-19

static bool is_running;

static inline void set_color(SDL_Renderer *renderer, uint32_t color) {
    SDL_SetRenderDrawColor(renderer, (color >> 24) & 0xff,
                           (color >> 16) & 0xff, (color >> 8) & 0xff, color & 0xff);
}

static void render_rect(SDL_Renderer *renderer, float x, float y,
                        float w, float h)
{
    SDL_FRect rect = {
        .x = x,
        .y = y,
        .w = w,
        .h = h,
    };
    // std::cout << i << ' ' << j << std::endl;
    SDL_RenderFillRect(renderer, &rect);
}

static void render_grid(SDL_Renderer *renderer) {
    set_color(renderer, WHITE);
    for(int i = GRID_START; i < HEIGHT; i += GRID_STEP) {
        for(int j = GRID_START; j < WIDTH; j += GRID_STEP) {
            render_rect(renderer, j, i, 1, 1);
        }
    }
}

static void render_circle(SDL_Renderer *renderer, float x, float y, uint32_t color) {
    set_color(renderer, color);
    // std::cout << x << ' ' << y << std::endl;
    for(float i = -RADIUS; i < RADIUS; i += 0.5) {
        if (y + i < 0 || y + i > HEIGHT) continue;
        for(float j = -RADIUS; j < RADIUS; j += 0.5) {
            if (x + j < 0 || x + j > WIDTH) continue;
            if (std::pow(j, 2) + std::pow(i, 2) > RADIUS * RADIUS) continue;
            // std::cout << x + j << ' ' << y + i << std::endl;
            render_rect(renderer, x + j, y + i, 1, 1);
        }
    }
}

int main() {
    is_running = true;

    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window *window = SDL_CreateWindow("Electric Field Visualizer",
                                        WIDTH, HEIGHT, SDL_WINDOW_RESIZABLE);
    SDL_Renderer *renderer = SDL_CreateRenderer(window, NULL);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
    SDL_Event event;

    std::vector<double> charges;
    std::vector<bool> polarity;

    while(is_running) {
        while(SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT
                || (event.type == SDL_EVENT_KEY_DOWN
                    && event.key.scancode == SDL_SCANCODE_Q))
            {
                is_running = false;
            }

            if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                charges.emplace_back(event.button.x);
                charges.emplace_back(event.button.y);
                
                if (event.button.button == SDL_BUTTON_LEFT) {
                    polarity.emplace_back(true);
                } else if (event.button.button == SDL_BUTTON_RIGHT) {
                    polarity.emplace_back(false);
                }
            }
        }

        set_color(renderer, BLACK);
        SDL_RenderClear(renderer);

        render_grid(renderer);

        SDL_RenderPresent(renderer);
    }
}
