#include <cstdint>
#include <ostream>
#include <stdio.h>
#include <cmath>
#include <vector>
#include <iostream>
#include <SDL3/SDL.h>

#define HEIGHT 900
#define WIDTH 1600
#define GRID_STEP 20
#define GRID_START (GRID_STEP / 2)
#define GRID_SCALE 1e-16

#define WHITE 0xffffff69
#define BLACK 0xff       // Will be zero extended
#define RED   0xff0000ff
#define BLUE  0xffff

#define RADIUS 15

#define VACUUM_PERMITIVITY 8.8541878188e-12
#define k (1.0 / (4 * VACUUM_PERMITIVITY * M_PI))
#define e 1.6e-19

static bool is_running;
std::vector<float> field(2 * WIDTH / GRID_STEP * HEIGHT / GRID_STEP);

static inline float sigmoid(float value) {
    return 1 / (1 + std::exp(-value));
}

static inline void set_color(SDL_Renderer *renderer, uint32_t color) {
    SDL_SetRenderDrawColor(renderer, (color >> 24) & 0xff,
                           (color >> 16) & 0xff, (color >> 8) & 0xff, color & 0xff);
}

static inline void render_rect(SDL_Renderer *renderer, float x, float y,
                        float w, float h)
{
    SDL_FRect rect = {
        .x = x,
        .y = y,
        .w = w,
        .h = h,
    };
    SDL_RenderFillRect(renderer, &rect);
}

static float calculate_field(const std::vector<double> &charges, const std::vector<int8_t> &polarity) {
    float mx = 0;
    for (int i = 0; i < HEIGHT / GRID_STEP; i++) {
        for (int j = 0; j < WIDTH / GRID_STEP; j++) {
            float E_x = 0.0, E_y = 0.0, E_mag;
            for(size_t c = 0; c < polarity.size(); c++) {
                // Calculate magnitude of electric field
                float dy = (i - charges[2 * c + 1]) * GRID_SCALE;
                float dx = (j - charges[2 * c]) * GRID_SCALE;
                float d = std::sqrt(std::pow(dx, 2) + std::pow(dy, 2));
                E_mag = k * e * e / (d * d);

                // Calculate direction of electric field
                E_x += E_mag * (dx / d) * polarity[c];
                E_y += E_mag * (dy / d) * polarity[c];
            }
            field[2 * (i * WIDTH / GRID_STEP + j)] = E_x;
            field[2 * (i * WIDTH / GRID_STEP + j) + 1] = E_y;
            mx = std::max(mx, E_mag);
        }
    }
    return mx;
}

static void render_grid(SDL_Renderer *renderer) {
    for(int i = GRID_START; i < HEIGHT; i += GRID_STEP) {
        for(int j = GRID_START; j < WIDTH; j += GRID_STEP) {
            render_rect(renderer, j, i, 3, 3);
        }
    }
}

static void render_circle(SDL_Renderer *renderer, float x, float y, uint32_t color) {
    set_color(renderer, color);
    x += GRID_START;
    y += GRID_START;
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

static void render_field(SDL_Renderer *renderer, float mx) {
    uint8_t opacity = 0xff;
    for (int i = 0; i < HEIGHT / GRID_STEP; i++) {
        float E_mag;
        for (int j = 0; j < WIDTH / GRID_STEP; j++) {
            float E_x = field[2 * (i * WIDTH / GRID_STEP + j)];
            float E_y = field[2 * (i * WIDTH / GRID_STEP + j) + 1];
            E_mag = std::sqrt(
                std::pow(E_x, 2) + std::pow(E_y, 2)
            );
            if (E_mag == 0) {
                continue;
            }
            float x = GRID_START + j * GRID_STEP;
            float y = GRID_START + i * GRID_STEP;

            unsigned long red = 0xff * std::pow(E_mag / mx, 0.15);
            unsigned long blue = 0xff * (1 - std::pow(E_mag / mx, 0.15));
            unsigned long color = (red << 24) | (blue << 8) | opacity;
            set_color(renderer, color);
            SDL_RenderLine(renderer,
                           x, y,
                           x + E_x / E_mag * GRID_STEP,
                           y + E_y / E_mag * GRID_STEP);
        }
    }
}

void render(SDL_Renderer *renderer, const std::vector<double> &charges,
            const std::vector<int8_t> &polarity, float mx)
{
    if (polarity.size() == 0) {
        set_color(renderer, WHITE);
        render_grid(renderer);
        return;
    }

    for (size_t c = 0; c < polarity.size(); c++) {
        render_circle(renderer, charges[2 * c] * GRID_STEP,
                      charges[2 * c + 1] * GRID_STEP,
                      polarity[c] == 1 ? BLUE : RED);
    }
    render_field(renderer, mx);
    render_grid(renderer);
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
    std::vector<int8_t> polarity;

    while(is_running) {
        while(SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT
                || (event.type == SDL_EVENT_KEY_DOWN
                    && event.key.scancode == SDL_SCANCODE_Q))
            {
                is_running = false;
            }

            if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                charges.emplace_back((event.button.x - GRID_START) / GRID_STEP);
                charges.emplace_back((event.button.y - GRID_START) / GRID_STEP);
                if (event.button.button == SDL_BUTTON_LEFT) {
                    // Positive charge
                    polarity.emplace_back(1);
                } else if (event.button.button == SDL_BUTTON_RIGHT) {
                    // Positive charge
                    polarity.emplace_back(-1);
                }
            }
        }

        set_color(renderer, BLACK);
        SDL_RenderClear(renderer);

        float mx = calculate_field(charges, polarity);
        render(renderer, charges, polarity, mx);

        SDL_RenderPresent(renderer);
    }
}
