#include "../include/cube.h"

static const char *g_map[] = {
    "111111111111111",
    "100000000000001",
    "101111011111101",
    "101000010000101",
    "101011111110101",
    "101010000010101",
    "101010111010101",
    "100010101010001",
    "111010101011111",
    "100010000010001",
    "101111111111101",
    "101000000000101",
    "101011111110101",
    "100000000000001",
    "111111111111111",
    NULL
};


static void init_game(t_game *game) {
    memset(game, 0, sizeof(*game));
    game->mlx = mlx_init();
    game->win = mlx_new_window(game->mlx, WIDTH, HEIGHT, "Cub3d");
    game->img = mlx_new_image(game->mlx, WIDTH, HEIGHT);
    game->data = mlx_get_data_addr(game->img, &game->bpp, &game->size_line, &game->endian);

    // Map
    game->map = g_map;
    int h=0, w=0;
    while (game->map[h]) { int len = (int)strlen(game->map[h]); if (len > w) w = len; h++; }
    game->map_w = w;
    game->map_h = h;

    // Place player in open tile (2,2) center
    init_player(&game->player, 3, 3);
}

void put_pixel(t_game *game, int x, int y, int color) {
    if (x < 0 || y < 0 || x >= WIDTH || y >= HEIGHT) return;
    *(unsigned int *)(game->data + y * game->size_line + x * (game->bpp/8)) = (unsigned int)color;
}

void put_square(t_game *game, int px, int py, int color) {
    for (int y = py; y < py + BLOCK; y++)
        for (int x = px; x < px + BLOCK; x++)
            put_pixel(game, x, y, color);
}

void draw_map(t_game *game) {
    for (int ty = 0; ty < game->map_h; ty++) {
        for (int tx = 0; tx < game->map_w; tx++) {
            if (game->map[ty][tx] == '1') {
                put_square(game, tx * BLOCK, ty * BLOCK, 0x004040); // walls
            }
        }
    }
}


// circle collision against grid (positive radius in pixels)
bool touch_point(float px, float py, t_game *game, float radius) {
    // sample 4 offsets to approximate a circle
    const float ox[4] = { radius, -radius, 0.0f, 0.0f };
    const float oy[4] = { 0.0f, 0.0f, radius, -radius };

    for (int i = 0; i < 4; i++) {
        int mx = (int)((px + ox[i]) / BLOCK);
        int my = (int)((py + oy[i]) / BLOCK);
        if (my < 0 || my >= game->map_h || mx < 0 || mx >= game->map_w) return true;
        if (game->map[my][mx] == '1') return true;
    }
    return false;
}

int key_press(int keycode, t_player *p) {
    if (keycode == W) p->key_up = true;
    if (keycode == S) p->key_down = true;
    if (keycode == A) p->key_left = true;
    if (keycode == D) p->key_right = true;
    if (keycode == LEFT)  p->left_rotate = true;
    if (keycode == RIGHT) p->right_rotate = true;
    return 0;
}

int key_release(int keycode, t_player *p) {
    if (keycode == W) p->key_up = false;
    if (keycode == S) p->key_down = false;
    if (keycode == A) p->key_left = false;
    if (keycode == D) p->key_right = false;
    if (keycode == LEFT)  p->left_rotate = false;
    if (keycode == RIGHT) p->right_rotate = false;
    return 0;
}

void init_player(t_player *p, int start_tx, int start_ty) {
    p->x = start_tx * BLOCK + BLOCK * 0.5f;
    p->y = start_ty * BLOCK + BLOCK * 0.5f;
    p->angle = (float)M_PI * 0.5f; // facing down
}

static float wrap_angle(float a) {
    a = fmodf(a, (float)(2.0*M_PI));
    if (a < 0) a += (float)(2.0*M_PI);
    return a;
}

void move_player(t_game *game)
{
    t_player *p = &game->player;

    const float rot   = 0.03f;
    const float speed = 3.0f;
    const float rad   = 8.0f;   // «радиус» игрока для коллизий

    // поворот
    if (p->left_rotate)  p->angle -= rot;
    if (p->right_rotate) p->angle += rot;
    // нормализация угла
    p->angle = fmodf(p->angle, 2.0f * (float)M_PI);
    if (p->angle < 0) p->angle += 2.0f * (float)M_PI;

    // намерение по осям управления
    int forward = (p->key_up ? 1 : 0) - (p->key_down ? 1 : 0);
    int strafe  = (p->key_right ? 1 : 0) - (p->key_left ? 1 : 0);

    // базис направления
    float ca = cosf(p->angle), sa = sinf(p->angle);

    // единый вектор движения в мировых координатах
    // forward * (ca, sa)  +  strafe * (-sa, +ca)
    float dx = forward * ca + (-strafe) * sa;
    float dy = forward * sa + ( strafe) * ca;

    // нормализация, чтобы диагональ не ускоряла
    float len = sqrtf(dx*dx + dy*dy);
    if (len > 0.0f) { dx /= len; dy /= len; } // теперь длина = 1

    // желаемая позиция
    float nx = p->x + dx * speed;
    float ny = p->y + dy * speed;

    // покомпонентные коллизии — «скольжение» по стенам
    if (!touch_point(nx, p->y, game, rad)) p->x = nx;
    if (!touch_point(p->x, ny, game, rad)) p->y = ny;
}


static void clear_frame(t_game *g) {
    // quick clear: set all pixels to 0
    memset(g->data, 0, (size_t)g->size_line * HEIGHT);
}

static void draw_player(t_game *g) {
    // small 6×6 square
    for (int y = -3; y <= 3; y++)
        for (int x = -3; x <= 3; x++)
            put_pixel(g, (int)g->player.x + x, (int)g->player.y + y, 0x00FF00);
}
static float cast_single_ray(t_game *g, float angle, int draw)
{
    float rx = g->player.x;
    float ry = g->player.y;
    float ca = cosf(angle), sa = sinf(angle);

    for (int i = 0; i < RAY_MAX; i++) {
        if (rx < 0 || ry < 0 || rx >= WIDTH || ry >= HEIGHT) break;
        if (touch_point(rx, ry, g, 0.0f)) break;
        if (draw) put_pixel(g, (int)rx, (int)ry, 0xFF0000); // рисуем путь луча
        rx += ca * RAY_STEP;
        ry += sa * RAY_STEP;
    }
    // эвклидова дистанция от игрока до точки выхода из цикла
    float dx = rx - g->player.x;
    float dy = ry - g->player.y;
    return sqrtf(dx*dx + dy*dy);
}
static float cast_ray_dda(t_game *g, float angle, int *out_side)
{
    // позиция игрока в тайловых координатах
    float posX = g->player.x / BLOCK;
    float posY = g->player.y / BLOCK;

    // направление луча
    float rayDirX = cosf(angle);
    float rayDirY = sinf(angle);

    // текущая клетка
    int mapX = (int)posX;
    int mapY = (int)posY;

    // длина луча от одной x/y-границы до следующей
    float deltaDistX = (rayDirX == 0) ? 1e30f : fabsf(1.0f / rayDirX);
    float deltaDistY = (rayDirY == 0) ? 1e30f : fabsf(1.0f / rayDirY);

    int stepX, stepY;
    float sideDistX, sideDistY;

    // инициализация начальных расстояний до первой границы
    if (rayDirX < 0) { stepX = -1; sideDistX = (posX - mapX) * deltaDistX; }
    else             { stepX =  1; sideDistX = (mapX + 1.0f - posX) * deltaDistX; }

    if (rayDirY < 0) { stepY = -1; sideDistY = (posY - mapY) * deltaDistY; }
    else             { stepY =  1; sideDistY = (mapY + 1.0f - posY) * deltaDistY; }

    int side = 0; // 0 — удар по вертикали (X-сторона), 1 — по горизонтали (Y-сторона)
    // шаг по сетке, пока не упрёмся в '1'
    for (int i = 0; i < 4096; i++) {
        if (sideDistX < sideDistY) {
            sideDistX += deltaDistX;
            mapX += stepX;
            side = 0;
        } else {
            sideDistY += deltaDistY;
            mapY += stepY;
            side = 1;
        }
        if (mapY < 0 || mapY >= g->map_h || mapX < 0 || mapX >= g->map_w) break;
        if (g->map[mapY][mapX] == '1') break;
    }

    // «перпендикулярная» дистанция (без рыбьего глаза), в ТАЙЛАХ:
    float perpDistTiles;
    if (side == 0)
        perpDistTiles = (sideDistX - deltaDistX); // уже содержит расстояние вдоль луча в тайлах
    else
        perpDistTiles = (sideDistY - deltaDistY);

    // переведём в ПИКСЕЛИ
    float perpDistPixels = perpDistTiles * BLOCK;

    if (out_side) *out_side = side;
    return perpDistPixels;
}


static inline void draw_vline(t_game *g, int x, int y0, int y1, int color)
{
    if (x < 0 || x >= WIDTH) return;
    if (y0 < 0) y0 = 0;
    if (y1 >= HEIGHT) y1 = HEIGHT - 1;
    if (y0 > y1) return;
    for (int y = y0; y <= y1; y++)
        put_pixel(g, x, y, color);
}
static int shade_color(int color, float factor)
{
    int r = (color >> 16) & 0xFF;
    int g = (color >> 8)  & 0xFF;
    int b =  color        & 0xFF;

    r = (int)(r * factor);
    g = (int)(g * factor);
    b = (int)(b * factor);

    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    if (r < 0) r = 0;
    if (g < 0) g = 0;
    if (b < 0) b = 0;

    return (r << 16) | (g << 8) | b;
}

static void draw_3d_walls(t_game *g)
{
    const int ceil_color  = 0x202030;
    const int floor_color = 0x303020;
    const int wall_color  = 0x88CCEE;

    // расстояние до плоскости проекции
    float proj_plane = (float)WIDTH / (2.0f * tanf(FOV_RAD * 0.5f));

    for (int x = 0; x < WIDTH; x++) {
        // -1 слева, +1 справа — равномерно по всей ширине окна
        float camera_x  = 2.0f * (float)x / (float)WIDTH - 1.0f;
        float ray_angle = g->player.angle + atanf(camera_x * tanf(FOV_RAD * 0.5f));

        int side = 0;
        float dist = cast_ray_dda(g, ray_angle, &side);
        if (dist < 1e-3f) dist = 1e-3f; // защита от деления

        // высота стенки в пикселях (перпендикулярная дистанция уже без "рыбьего глаза")
        int line_h = (int)((BLOCK * proj_plane*0.6) / dist);

        int y0 = (HEIGHT / 2) - line_h / 2;
        int y1 = y0 + line_h - 1;

        // потолок
        draw_vline(g, x, 0, y0 - 1, ceil_color);

        // затемнение по дистанции + по стороне удара
        float attn = 1.0f / (1.0f + dist * 0.0025f); // 0..1
        if (attn < 0.25f) attn = 0.25f;
        if (side == 1) attn *= 0.75f;
        int shaded = shade_color(wall_color, attn);

        // стена
        draw_vline(g, x, y0, y1, shaded);

        // пол
        draw_vline(g, x, y1 + 1, HEIGHT - 1, floor_color);
    }
}

// Прямоугольник заполненный
static inline void draw_rect(t_game *g, int x, int y, int w, int h, int color)
{
    if (w <= 0 || h <= 0) return;
    int x1 = x + w - 1, y1 = y + h - 1;
    if (x > WIDTH-1 || y > HEIGHT-1 || x1 < 0 || y1 < 0) return;

    if (x < 0) { w -= (0 - x); x = 0; }
    if (y < 0) { h -= (0 - y); y = 0; }
    if (x + w > WIDTH)  w = WIDTH  - x;
    if (y + h > HEIGHT) h = HEIGHT - y;

    for (int yy = 0; yy < h; yy++)
        for (int xx = 0; xx < w; xx++)
            put_pixel(g, x + xx, y + yy, color);
}

// Окружность (диск)
static inline void draw_disc(t_game *g, int cx, int cy, int r, int color)
{
    for (int y = -r; y <= r; y++)
        for (int x = -r; x <= r; x++)
            if (x*x + y*y <= r*r)
                put_pixel(g, cx + x, cy + y, color);
}

// Линия Брезенхэма
static inline void draw_line(t_game *g, int x0, int y0, int x1, int y1, int color)
{
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy, e2;

    for (;;) {
        put_pixel(g, x0, y0, color);
        if (x0 == x1 && y0 == y1) break;
        e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

// Опционально: бросить луч и вернуть расстояние (в пикселях).
// Использует твою DDA-функцию, если она есть.
extern float cast_ray_dda(t_game *g, float angle, int *out_side);

// Собственно миникарта
void draw_minimap(t_game *g)
{
    const int t   = MINIMAP_TILE;
    const int pad = MINIMAP_PADDING;
    const int bg  = 0x101015; // фон миникарты
    const int wall= 0x505060; // стены
    const int freec=0x1A1A22; // пол
    const int pcol= 0x00FF00; // игрок
    const int dcol= 0x00AA00; // направление
    const int rcol= 0xAA3333; // лучи (опция)

    // Габариты миникарты в пикселях
    const int mm_w = g->map_w * t;
    const int mm_h = g->map_h * t;
    const int ox = pad;            // левый верхний угол миникарты
    const int oy = pad;

    // Подложка
    draw_rect(g, ox - 2, oy - 2, mm_w + 4, mm_h + 4, 0x000000);
    draw_rect(g, ox, oy, mm_w, mm_h, bg);

    // Клетки
    for (int ty = 0; ty < g->map_h; ty++) {
        for (int tx = 0; tx < g->map_w; tx++) {
            int color = (g->map[ty][tx] == '1') ? wall : freec;
            draw_rect(g, ox + tx * t, oy + ty * t, t, t, color);
        }
    }

    // Позиция игрока в координатах миникарты
    float ptx = (g->player.x / (float)BLOCK) * t;
    float pty = (g->player.y / (float)BLOCK) * t;
    int   px  = ox + (int)ptx;
    int   py  = oy + (int)pty;

    // Игрок (точка)
    draw_disc(g, px, py, (t >= 6 ? 3 : 2), pcol);

    // Направление (стрелка на 3-4 тайла)
    float dir_len = t * 3.0f;
    int dx = (int)(cosf(g->player.angle) * dir_len);
    int dy = (int)(sinf(g->player.angle) * dir_len);
    draw_line(g, px, py, px + dx, py + dy, dcol);

    // (Опционально) Несколько лучей внутри FOV — красиво и не слишком дорого
    #if MINIMAP_RAYS > 0
    float half_fov = FOV_RAD * 0.5f;
    for (int i = 0; i < MINIMAP_RAYS; i++) {
        float a = g->player.angle + (-half_fov + (2.0f * half_fov) * (float)i / (float)(MINIMAP_RAYS - 1));
        int side = 0;
        float dist = cast_ray_dda ? cast_ray_dda(g, a, &side) : (float)(t * 4); // если нет DDA, просто короткая линия
        int ex = px + (int)(cosf(a) * (dist / (float)BLOCK) * t);
        int ey = py + (int)(sinf(a) * (dist / (float)BLOCK) * t);
        draw_line(g, px, py, ex, ey, rcol);
    }
    #endif
}

static void draw_rays_topdown(t_game *g)
{
    float start = g->player.angle - FOV_RAD * 0.5f;
    float step  = FOV_RAD / (float)(NUM_RAYS - 1);

    for (int i = 0; i < NUM_RAYS; i++) {
        float angle = start + step * i;
        cast_single_ray(g, angle, /*draw=*/1);
    }
}


static int draw_loop(void *param) {
    t_game *g = (t_game *)param;

    clear_frame(g);
    move_player(g);
	draw_3d_walls(g);
    // draw_map(g);
    // draw_player(g);
    // draw_rays_topdown(g);
	draw_minimap(g);
    mlx_put_image_to_window(g->mlx, g->win, g->img, 0, 0);
    return 0;
}

int main(void) {
    t_game game;
    init_game(&game);

    mlx_hook(game.win, 2, 1L<<0, (int (*)(void))key_press, &game.player);
    mlx_hook(game.win, 3, 1L<<1, (int (*)(void))key_release, &game.player);
    mlx_loop_hook(game.mlx, draw_loop, &game);
    mlx_loop(game.mlx);
    return 0;
}
