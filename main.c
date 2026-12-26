
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <time.h>

#define WIDTH 640
#define HEIGHT 650

#define GRID_W 20
#define GRID_H 20
#define CELL 24

#define BOARD_X 80
#define BOARD_Y 110

#define MAX_SNAKE (GRID_W * GRID_H)
#define MAX_PARTICLES 256

#define BASE_MOVE_TIME 0.120
#define MIN_MOVE_TIME 0.065

#define PI 3.14159265358979323846f
#define SAVE_FILE "matopeli_highscore.txt"

typedef struct {
    int x, y;
} Point;

typedef struct {
    float x, y;
    float vx, vy;
    float life;
    float max_life;
} Particle;

typedef enum {
    UP, DOWN, LEFT, RIGHT
} Direction;

typedef enum {
    MENU,
    PLAYING,
    PAUSED,
    GAME_OVER,
    VICTORY
} GameState;

typedef struct {
    Point body[MAX_SNAKE];
    int length;

    Direction direction;
    Direction next_direction;

    Point food;

    int score;
    int best_score;
} Game;

static Game game;
static GameState state = MENU;

static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;

static Point previous_body[MAX_SNAKE];
static int previous_length = 0;

static Particle particles[MAX_PARTICLES];
static int particle_count = 0;

static float accumulator = 0.0f;
static float elapsed_time = 0.0f;

// --------------------------------------------------
// SOFTWARE RENDERER
// --------------------------------------------------

bool init_renderer(void)
{
    SDL_SetHint(SDL_HINT_RENDER_DRIVER, "software");
    SDL_SetHint(SDL_HINT_FRAMEBUFFER_ACCELERATION, "0");

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("SDL initialization failed: %s", SDL_GetError());
        return false;
    }

    window = SDL_CreateWindow(
        "Matopeli",
        WIDTH,
        HEIGHT,
        0
    );

    if (!window) {
        SDL_Log("Window creation failed: %s", SDL_GetError());
        return false;
    }

    renderer = SDL_CreateRenderer(window, "software");

    if (!renderer) {
        SDL_Log("Software renderer creation failed: %s",
                SDL_GetError());
        return false;
    }

    const char *name = SDL_GetRendererName(renderer);

    SDL_Log("Active renderer: %s", name ? name : "unknown");

    if (!name || strcmp(name, "software") != 0) {
        SDL_Log("ERROR: Software renderer was not selected!");
        return false;
    }

    SDL_SetRenderDrawBlendMode(
        renderer,
        SDL_BLENDMODE_BLEND
    );

    return true;
}

// --------------------------------------------------
// DRAWING UTILITIES
// --------------------------------------------------

void set_color(
    Uint8 r, Uint8 g, Uint8 b, Uint8 a
) {
    SDL_SetRenderDrawColor(renderer, r, g, b, a);
}

void fill_rect(
    float x, float y,
    float w, float h,
    Uint8 r, Uint8 g, Uint8 b, Uint8 a
) {
    SDL_FRect rect = {x, y, w, h};

    set_color(r, g, b, a);
    SDL_RenderFillRect(renderer, &rect);
}

static Uint32 make_pixel(Uint8 r, Uint8 g, Uint8 b, Uint8 a)
{
    return ((Uint32)r << 24) | ((Uint32)g << 16) |
           ((Uint32)b << 8)  | (Uint32)a;
}

// One font pixel = a 2x2 block on screen
static void fb_pixel(int x, int y, Uint32 color)
{
    fill_rect(x * 2, y * 2, 2, 2,
              color >> 24, color >> 16, color >> 8, color);
}

static void fb_clear(Uint8 r, Uint8 g, Uint8 b)
{
    set_color(r, g, b, 255);
    SDL_RenderClear(renderer);
}

static const unsigned char FONT_3X5[][5] = {
    {0x7, 0x5, 0x7, 0x5, 0x5}, // A
    {0x6, 0x5, 0x6, 0x5, 0x6}, // B
    {0x7, 0x4, 0x4, 0x4, 0x7}, // C
    {0x6, 0x5, 0x5, 0x5, 0x6}, // D
    {0x7, 0x4, 0x7, 0x4, 0x7}, // E
    {0x7, 0x4, 0x7, 0x4, 0x4}, // F
    {0x7, 0x4, 0x5, 0x5, 0x7}, // G
    {0x5, 0x5, 0x7, 0x5, 0x5}, // H
    {0x7, 0x2, 0x2, 0x2, 0x7}, // I
    {0x7, 0x1, 0x1, 0x5, 0x7}, // J
    {0x5, 0x5, 0x6, 0x5, 0x5}, // K
    {0x4, 0x4, 0x4, 0x4, 0x7}, // L
    {0x5, 0x7, 0x7, 0x5, 0x5}, // M
    {0x5, 0x7, 0x7, 0x7, 0x5}, // N
    {0x7, 0x5, 0x5, 0x5, 0x7}, // O
    {0x6, 0x5, 0x6, 0x4, 0x4}, // P
    {0x7, 0x5, 0x5, 0x7, 0x3}, // Q
    {0x6, 0x5, 0x6, 0x5, 0x5}, // R
    {0x7, 0x4, 0x7, 0x1, 0x7}, // S
    {0x7, 0x2, 0x2, 0x2, 0x2}, // T
    {0x5, 0x5, 0x5, 0x5, 0x7}, // U
    {0x5, 0x5, 0x5, 0x5, 0x2}, // V
    {0x5, 0x5, 0x7, 0x7, 0x5}, // W
    {0x5, 0x5, 0x2, 0x5, 0x5}, // X
    {0x5, 0x5, 0x2, 0x2, 0x2}, // Y
    {0x7, 0x1, 0x2, 0x4, 0x7}, // Z
    {0x7, 0x5, 0x5, 0x5, 0x7}, // 0
    {0x2, 0x6, 0x2, 0x2, 0x7}, // 1
    {0x7, 0x1, 0x7, 0x4, 0x7}, // 2
    {0x7, 0x1, 0x7, 0x1, 0x7}, // 3
    {0x5, 0x5, 0x7, 0x1, 0x1}, // 4
    {0x7, 0x4, 0x7, 0x1, 0x7}, // 5
    {0x7, 0x4, 0x7, 0x5, 0x7}, // 6
    {0x7, 0x1, 0x2, 0x2, 0x2}, // 7
    {0x7, 0x5, 0x7, 0x5, 0x7}, // 8
    {0x7, 0x5, 0x7, 0x1, 0x7}  // 9
};

static int font_index(char c)
{
    if (c >= 'a' && c <= 'z')
        c = (char)(c - 'a' + 'A');

    if (c >= 'A' && c <= 'Z')
        return c - 'A';

    if (c >= '0' && c <= '9')
        return 26 + c - '0';

    return -1;
}

// Nothing to copy: we draw straight to the renderer
static void present_framebuffer(void)
{
}

void draw_text(int x, int y, const char *text,
               Uint8 r, Uint8 g, Uint8 b)
{
    if (!text)
        return;

    int px = x / 2;
    int py = y / 2;

    Uint32 color = make_pixel(r, g, b, 255);

    for (int i = 0; text[i] != '\0'; i++) {
        char c = text[i];

        if (c == ' ') {
            px += 4;
            continue;
        }

        if (c == ':') {
            fb_pixel(px + 1, py + 1, color);
            fb_pixel(px + 1, py + 3, color);
            px += 4;
            continue;
        }

        if (c == '-') {
            for (int col = 0; col < 3; col++)
                fb_pixel(px + col, py + 2, color);

            px += 4;
            continue;
        }

        if (c == '.') {
            fb_pixel(px + 1, py + 4, color);
            px += 4;
            continue;
        }

        if (c == '/') {
            fb_pixel(px + 2, py, color);
            fb_pixel(px + 1, py + 1, color);
            fb_pixel(px + 1, py + 2, color);
            fb_pixel(px, py + 3, color);
            fb_pixel(px, py + 4, color);
            px += 4;
            continue;
        }

        int index = font_index(c);

        if (index < 0) {
            px += 4;
            continue;
        }

        for (int row = 0; row < 5; row++) {
            for (int col = 0; col < 3; col++) {
                if (FONT_3X5[index][row] & (1 << (2 - col)))
                    fb_pixel(px + col, py + row, color);
            }
        }

        px += 4;
    }
}

// --------------------------------------------------
// HIGH SCORE STORAGE
// --------------------------------------------------

void load_highscore(void)
{
    FILE *file = fopen(SAVE_FILE, "r");

    if (!file)
        return;

    int value;

    if (fscanf(file, "%d", &value) == 1 && value >= 0)
        game.best_score = value;

    fclose(file);
}

void save_highscore(void)
{
    FILE *file = fopen(SAVE_FILE, "w");

    if (!file) {
        SDL_Log("Could not save high score.");
        return;
    }

    fprintf(file, "%d\n", game.best_score);

    fclose(file);
}

// --------------------------------------------------
// PARTICLE SYSTEM
// --------------------------------------------------

void spawn_particles(float x, float y)
{
    for (int i = 0; i < 18; i++) {

        if (particle_count >= MAX_PARTICLES)
            break;

        float angle =
            ((float)rand() / RAND_MAX) * 2.0f * PI;

        float speed =
            35.0f + ((float)rand() / RAND_MAX) * 100.0f;

        Particle *p = &particles[particle_count++];

        p->x = x;
        p->y = y;

        p->vx = cosf(angle) * speed;
        p->vy = sinf(angle) * speed;

        p->life = 0.35f +
            ((float)rand() / RAND_MAX) * 0.3f;

        p->max_life = p->life;
    }
}

void update_particles(float dt)
{
    for (int i = 0; i < particle_count; ) {

        Particle *p = &particles[i];

        p->x += p->vx * dt;
        p->y += p->vy * dt;

        p->vy += 100.0f * dt;

        p->life -= dt;

        if (p->life <= 0.0f) {
            particles[i] = particles[particle_count - 1];
            particle_count--;
        } else {
            i++;
        }
    }
}

void draw_particles(void)
{
    for (int i = 0; i < particle_count; i++) {

        Particle *p = &particles[i];

        float fade = p->life / p->max_life;

        Uint8 alpha = (Uint8)(fade * 255.0f);

        float size = 2.0f + fade * 3.0f;

        fill_rect(
            p->x - size / 2,
            p->y - size / 2,
            size, size,
            255, 160, 80, alpha
        );
    }
}

// --------------------------------------------------
// GAME LOGIC
// --------------------------------------------------

bool spawn_food(void)
{
    if (game.length >= MAX_SNAKE)
        return false;

    bool occupied;

    do {
        occupied = false;

        game.food.x = rand() % GRID_W;
        game.food.y = rand() % GRID_H;

        for (int i = 0; i < game.length; i++) {

            if (game.body[i].x == game.food.x &&
                game.body[i].y == game.food.y) {

                occupied = true;
                break;
            }
        }

    } while (occupied);

    return true;
}

void reset_game(void)
{
    game.length = 3;

    game.body[0] = (Point){10, 10};
    game.body[1] = (Point){9, 10};
    game.body[2] = (Point){8, 10};

    game.direction = RIGHT;
    game.next_direction = RIGHT;

    game.score = 0;

    particle_count = 0;
    accumulator = 0.0f;

    spawn_food();

    memcpy(
        previous_body,
        game.body,
        sizeof(Point) * game.length
    );

    previous_length = game.length;

    state = PLAYING;
}

float get_move_interval(void)
{
    float interval =
        BASE_MOVE_TIME - (game.score / 1000.0f) * 0.006f;

    if (interval < MIN_MOVE_TIME)
        interval = MIN_MOVE_TIME;

    return interval;
}

void update_game(void)
{
    game.direction = game.next_direction;

    Point head = game.body[0];

    switch (game.direction) {
        case UP:    head.y--; break;
        case DOWN:  head.y++; break;
        case LEFT:  head.x--; break;
        case RIGHT: head.x++; break;
    }

    // Wall collision

    if (head.x < 0 || head.x >= GRID_W ||
        head.y < 0 || head.y >= GRID_H) {

        state = GAME_OVER;
        return;
    }

    bool eating =
        head.x == game.food.x &&
        head.y == game.food.y;

    // Self collision

    int check_length = game.length - (eating ? 0 : 1);

    for (int i = 0; i < check_length; i++) {

        if (head.x == game.body[i].x &&
            head.y == game.body[i].y) {

            state = GAME_OVER;
            return;
        }
    }

    // Snapshot old positions for interpolation

    previous_length = game.length;

    memcpy(
        previous_body,
        game.body,
        sizeof(Point) * game.length
    );

    if (eating) {

        float fx = BOARD_X + game.food.x * CELL + CELL / 2.0f;
        float fy = BOARD_Y + game.food.y * CELL + CELL / 2.0f;

        spawn_particles(fx, fy);

        game.length++;
        game.score += 10;

        if (game.score > game.best_score) {
            game.best_score = game.score;
            save_highscore();
        }
    }

    // Move body

    for (int i = game.length - 1; i > 0; i--) {
        game.body[i] = game.body[i - 1];
    }

    game.body[0] = head;

    if (eating && !spawn_food()) {
        state = VICTORY;
        return;
    }
}

// --------------------------------------------------
// INPUT
// --------------------------------------------------

void handle_direction(Direction direction)
{
    if (state != PLAYING)
        return;

    if (direction == UP && game.direction != DOWN)
        game.next_direction = UP;

    if (direction == DOWN && game.direction != UP)
        game.next_direction = DOWN;

    if (direction == LEFT && game.direction != RIGHT)
        game.next_direction = LEFT;

    if (direction == RIGHT && game.direction != LEFT)
        game.next_direction = RIGHT;
}

void handle_input(SDL_Event *event, bool *running)
{
    if (event->type == SDL_EVENT_QUIT) {
        *running = false;
        return;
    }

    if (event->type != SDL_EVENT_KEY_DOWN ||
        event->key.repeat)
        return;

    SDL_Keycode key = event->key.key;

    if (key == SDLK_Q) {
        *running = false;
        return;
    }

    switch (state) {

        case MENU:

            if (key == SDLK_RETURN || key == SDLK_SPACE)
                reset_game();

            break;

        case PLAYING:

            if (key == SDLK_ESCAPE) {
                state = MENU;
                accumulator = 0.0f;
                break;
            }

            if (key == SDLK_SPACE || key == SDLK_P) {
                state = PAUSED;
                accumulator = 0.0f;
                break;
            }

            switch (key) {
                case SDLK_UP:
                case SDLK_W:
                    handle_direction(UP);
                    break;

                case SDLK_DOWN:
                case SDLK_S:
                    handle_direction(DOWN);
                    break;

                case SDLK_LEFT:
                case SDLK_A:
                    handle_direction(LEFT);
                    break;

                case SDLK_RIGHT:
                case SDLK_D:
                    handle_direction(RIGHT);
                    break;

                default:
                    break;
            }

            break;

        case PAUSED:

            if (key == SDLK_SPACE || key == SDLK_P) {
                state = PLAYING;
                accumulator = 0.0f;
            }

            if (key == SDLK_ESCAPE) {
                state = MENU;
                accumulator = 0.0f;
            }

            break;

        case GAME_OVER:
        case VICTORY:

            if (key == SDLK_RETURN || key == SDLK_R)
                reset_game();

            if (key == SDLK_ESCAPE)
                state = MENU;

            break;
    }
}

// --------------------------------------------------
// SOFTWARE GLOW
// --------------------------------------------------

void draw_glow(
    float x, float y,
    float size,
    Uint8 r, Uint8 g, Uint8 b
) {
    fill_rect(
        x - 5, y - 5,
        size + 10, size + 10,
        r, g, b, 18
    );

    fill_rect(
        x - 3, y - 3,
        size + 6, size + 6,
        r, g, b, 35
    );

    fill_rect(
        x - 1, y - 1,
        size + 2, size + 2,
        r, g, b, 65
    );
}

// --------------------------------------------------
// BOARD
// --------------------------------------------------

void draw_board(void)
{
    fill_rect(
        BOARD_X, BOARD_Y,
        GRID_W * CELL,
        GRID_H * CELL,
        15, 27, 30, 255
    );

    set_color(32, 49, 49, 255);

    for (int i = 0; i <= GRID_W; i++) {

        float x = BOARD_X + i * CELL;

        SDL_RenderLine(
            renderer,
            x, BOARD_Y,
            x, BOARD_Y + GRID_H * CELL
        );
    }

    for (int i = 0; i <= GRID_H; i++) {

        float y = BOARD_Y + i * CELL;

        SDL_RenderLine(
            renderer,
            BOARD_X, y,
            BOARD_X + GRID_W * CELL, y
        );
    }
}

// --------------------------------------------------
// SMOOTH SNAKE
// --------------------------------------------------

void draw_snake(float alpha)
{
    if (alpha < 0.0f) alpha = 0.0f;
    if (alpha > 1.0f) alpha = 1.0f;

    for (int i = game.length - 1; i >= 0; i--) {

        Point old;

        if (i < previous_length) {
            old = previous_body[i];
        } else {
            old = previous_body[previous_length - 1];
        }

        Point current = game.body[i];

        float gx = old.x + (current.x - old.x) * alpha;
        float gy = old.y + (current.y - old.y) * alpha;

        float x = BOARD_X + gx * CELL;
        float y = BOARD_Y + gy * CELL;

        float size = CELL - 5;

        if (i == 0) {

            draw_glow(
                x + 2, y + 2,
                size,
                150, 255, 90
            );

            fill_rect(
                x + 2, y + 2,
                size, size,
                195, 255, 115, 255
            );

            // Eyes

            if (game.direction == RIGHT ||
                game.direction == LEFT) {

                float eye_x =
                    game.direction == RIGHT ? x + 16 : x + 5;

                fill_rect(
                    eye_x, y + 6,
                    3, 3,
                    20, 30, 20, 255
                );

                fill_rect(
                    eye_x, y + 15,
                    3, 3,
                    20, 30, 20, 255
                );

            } else {

                float eye_y =
                    game.direction == DOWN ? y + 16 : y + 5;

                fill_rect(
                    x + 6, eye_y,
                    3, 3,
                    20, 30, 20, 255
                );

                fill_rect(
                    x + 15, eye_y,
                    3, 3,
                    20, 30, 20, 255
                );
            }

        } else {

            draw_glow(
                x + 3, y + 3,
                size - 2,
                90, 230, 100
            );

            fill_rect(
                x + 3, y + 3,
                size - 2, size - 2,
                105, 215, 95, 255
            );
        }
    }
}

// --------------------------------------------------
// FOOD
// --------------------------------------------------

void draw_food(void)
{
    float x = BOARD_X + game.food.x * CELL;
    float y = BOARD_Y + game.food.y * CELL;

    float pulse = (sinf(elapsed_time * 5.0f) + 1.0f) / 2.0f;

    float size = 13.0f + pulse * 2.0f;

    float offset = (CELL - size) / 2.0f;

    draw_glow(
        x + offset, y + offset,
        size,
        255, 100, 65
    );

    fill_rect(
        x + offset, y + offset,
        size, size,
        255, 110, 75, 255
    );

    fill_rect(
        x + offset + 3,
        y + offset + 3,
        4, 4,
        255, 205, 155, 255
    );
}

// --------------------------------------------------
// HUD
// --------------------------------------------------

void draw_hud(void)
{
    char buffer[64];

    draw_text(
        80, 35,
        "M A T O P E L I",
        190, 255, 110
    );

    draw_text(
        80, 65,
        "SNAKE ARCADE",
        130, 170, 155
    );

    snprintf(buffer, sizeof(buffer),
             "SCORE: %d", game.score);

    draw_text(
        380, 40,
        buffer,
        255, 255, 255
    );

    snprintf(buffer, sizeof(buffer),
             "BEST: %d", game.best_score);

    draw_text(
        380, 60,
        buffer,
        255, 190, 100
    );
}

// --------------------------------------------------
// OVERLAYS
// --------------------------------------------------

void draw_overlay(void)
{
    fill_rect(
        BOARD_X, BOARD_Y,
        GRID_W * CELL,
        GRID_H * CELL,
        5, 12, 15, 215
    );
}

void draw_menu(void)
{
    draw_text(
        205, 150,
        "M A T O P E L I",
        190, 255, 110
    );

    draw_text(
        230, 195,
        "SNAKE ARCADE",
        150, 180, 170
    );

    draw_text(
        245, 300,
        "PRESS ENTER TO PLAY",
        255, 255, 255
    );

    draw_text(
        230, 350,
        "ARROWS / WASD TO MOVE",
        130, 210, 150
    );

    draw_text(
        235, 380,
        "SPACE / P TO PAUSE",
        130, 210, 150
    );

    draw_text(
        275, 450,
        "Q TO QUIT",
        255, 150, 110
    );

    char buffer[64];

    snprintf(buffer, sizeof(buffer),
             "BEST SCORE: %d", game.best_score);

    draw_text(
        250, 500,
        buffer,
        255, 190, 100
    );
}

void draw_pause(void)
{
    draw_overlay();

    draw_text(
        255, 270,
        "PAUSED",
        190, 255, 110
    );

    draw_text(
        195, 315,
        "PRESS SPACE TO RESUME",
        255, 255, 255
    );

    draw_text(
        230, 345,
        "ESC TO MAIN MENU",
        150, 180, 170
    );
}

void draw_game_over(void)
{
    draw_overlay();

    draw_text(
        235, 260,
        "GAME OVER",
        255, 105, 75
    );

    char buffer[64];

    snprintf(buffer, sizeof(buffer),
             "FINAL SCORE: %d", game.score);

    draw_text(
        235, 305,
        buffer,
        255, 255, 255
    );

    draw_text(
        190, 350,
        "ENTER / R TO RESTART",
        190, 255, 110
    );

    draw_text(
        225, 380,
        "ESC TO MAIN MENU",
        150, 180, 170
    );
}

void draw_victory(void)
{
    draw_overlay();

    draw_text(
        245, 260,
        "YOU WIN!",
        190, 255, 110
    );

    char buffer[64];

    snprintf(buffer, sizeof(buffer),
             "FINAL SCORE: %d", game.score);

    draw_text(
        235, 305,
        buffer,
        255, 255, 255
    );

    draw_text(
        190, 350,
        "ENTER TO PLAY AGAIN",
        190, 255, 110
    );
}

// --------------------------------------------------
// RENDER
// --------------------------------------------------


void render(float alpha)
{
    fb_clear(12, 20, 24);

    if (state == MENU) {
        draw_menu();
        present_framebuffer();
        SDL_RenderPresent(renderer);
        return;
    }

    draw_board();
    draw_food();
    draw_snake(alpha);
    draw_particles();

    if (state == PAUSED ||
        state == GAME_OVER ||
        state == VICTORY) {
        draw_overlay();
    }

    draw_hud();

    draw_text(80, 600, "SPACE: PAUSE", 120, 160, 150);
    draw_text(390, 600, "ESC: MENU", 120, 160, 150);

    if (state == PAUSED) {
        draw_text(255, 270, "PAUSED", 190, 255, 110);
        draw_text(195, 315, "PRESS SPACE TO RESUME",
                  255, 255, 255);
        draw_text(230, 345, "ESC TO MAIN MENU",
                  150, 180, 170);
    }

    if (state == GAME_OVER)
        draw_game_over();

    if (state == VICTORY)
        draw_victory();

    /* Apply CRT effects and present everything together. */
    present_framebuffer();
    SDL_RenderPresent(renderer);
}


// --------------------------------------------------
// MAIN
// --------------------------------------------------

int main(void)
{
    srand((unsigned int)time(NULL));

    if (!init_renderer()) {
        if (renderer)
            SDL_DestroyRenderer(renderer);

        if (window)
            SDL_DestroyWindow(window);

        SDL_Quit();
        return 1;
    }

    load_highscore();

    bool running = true;

    Uint64 previous_counter = SDL_GetPerformanceCounter();

    Uint64 frequency = SDL_GetPerformanceFrequency();

    while (running) {

        SDL_Event event;

        while (SDL_PollEvent(&event)) {
            handle_input(&event, &running);
        }

        Uint64 current_counter = SDL_GetPerformanceCounter();

        float dt = (float)(
            (double)(current_counter - previous_counter) /
            (double)frequency
        );

        previous_counter = current_counter;

        // Avoid huge simulation jumps after window stalls.

        if (dt > 0.05f)
            dt = 0.05f;

        elapsed_time += dt;

        // Particles use real frame time.

        if (state != MENU)
            update_particles(dt);

        // Fixed-step simulation.

        if (state == PLAYING) {

            accumulator += dt;

            float step = get_move_interval();

            while (accumulator >= step &&
                   state == PLAYING) {

                update_game();

                accumulator -= step;

                step = get_move_interval();
            }

        } else {
            accumulator = 0.0f;
        }

        float alpha = state == PLAYING
            ? accumulator / get_move_interval()
            : 1.0f;

        render(alpha);

        SDL_Delay(1);
    }

    save_highscore();

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);

    SDL_Quit();

    return 0;
}
