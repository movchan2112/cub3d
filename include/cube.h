#ifndef CUBE_H
#define CUBE_H

#include <stdlib.h>
#include <stdbool.h>
#include <math.h>
#include <string.h>
#include <stdio.h>
#include "/Users/mykolamovchan/Desktop/Core/cube3d/minilibx_macos/mlx.h"

/* ---------- Размеры окна и карты ---------- */
#define WIDTH   1280
#define HEIGHT  720
#define BLOCK   100

/* ---------- Клавиши (macOS keycodes для MLX) ---------- */
#define W     13
#define A      0
#define S      1
#define D      2
#define LEFT  123
#define RIGHT 124

/* ---------- Математические константы ---------- */
#ifndef M_PI
# define M_PI 3.14159265358979323846
#endif

/* ---------- Параметры рендера ---------- */
/* Поле зрения (рад) */
#define FOV_RAD   (60.0f * (float)M_PI / 180.0f)

/* Для 3D: один луч на каждый пиксель по X */
#define NUM_RAYS  (WIDTH)

/* Для 2D-отладочного веера (если используешь): шаг трассировки и лимит */
#define RAY_STEP  1.0f
#define RAY_MAX   5000
#define MINIMAP_TILE     8     // размер клетки миникарты в пикселях
#define MINIMAP_PADDING  12    // отступ от края окна
#define MINIMAP_RAYS     120    // сколько лучей рисовать на миникарте (опционально)


/* ---------- Типы ---------- */
typedef struct s_player {
    float x, y;
    float angle;
    bool key_up, key_down, key_left, key_right;
    bool left_rotate, right_rotate;
} t_player;

typedef struct s_game {
    void *mlx;
    void *win;
    void *img;
    char *data;
    int bpp, size_line, endian;

    const char **map;
    int map_w;  // в тайлах
    int map_h;  // в тайлах

    t_player player;
} t_game;

/* ---------- Прототипы ---------- */
void init_player(t_player *player, int start_tx, int start_ty);
int  key_press(int keycode, t_player *player);
int  key_release(int keycode, t_player *player);
void move_player(t_game *game);

void put_pixel(t_game *game, int x, int y, int color);
void put_square(t_game *game, int px, int py, int color);
void draw_map(t_game *game);
bool touch_point(float px, float py, t_game *game, float radius);

#endif /* CUBE_H */
