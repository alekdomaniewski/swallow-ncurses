#include <math.h>
#include <ncurses.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_STARS 50
#define MAX_HUNTERS 10
#define MAX_SCORES 100
#define NICK_SIZE 20
#define START_LIFE 100
#define MAX_SPEED_LEVEL 5
#define SCORE_LOSS_PER_SECOND 2

#define BIRD_HEIGHT 2
#define BIRD_WIDTH 4
#define STATS_HEIGHT 5

// smallest map that still fits the menus, the stats and the hunter spawn area
#define MIN_MAP_HEIGHT 20
#define MIN_MAP_WIDTH 70

// timers counted in frames, one frame lasts FRAME_MS (about 60 FPS)
#define FRAME_MS 16
#define POPUP_FRAMES 120
#define HIT_FLASH_FRAMES 30
#define HUNTER_AIM_FRAMES 20
#define HUNTER_DASH_COOLDOWN 120
#define TAXI_COOLDOWN 300

// color pairs shared by all levels, level themes use theme*10 + 0..3
#define COLOR_LOSE 60
#define COLOR_WIN 61
#define COLOR_TAXI_EMPTY 62
#define COLOR_TAXI_FULL 63

typedef struct {
    float swallowY, swallowX; // top left corner of the bird
    int life;
    float birdspeedY, birdspeedX;
    int wingposition;
    int animation_ticks;
    int speed_level;
    int swallowscore;
    int scorebird;
    int visible_bird;
    char nick[NICK_SIZE];
    int hit_timer;
} Swallow;

typedef struct {
    float starY, starX;
    float starspeed;
    int active;
    int blink_timer_star;
    int visible_star;
} Star;

typedef struct {
    float HposY, HposX;
    float hunterspeedY, hunterspeedX;
    int bounces_left;
    int active;
    int type;
    int hunterstate; // 0 = flying, 1 = aiming, 2 = dashing
    int hunter_dash_timer;
} Hunter;

typedef struct {
    float taxiY, taxiX;
    float SpeedX;
    int active;
    int player_inside;
    int cooldown_timer;
} Albatross;

typedef struct {
    int map_height;
    int map_width;
    int time_limit;
    int stars_to_collect;
    int star_spawn_rate;
    int hunter_spawn_rate;
    int damage_hit;
    float star_speed_min;
    float star_speed_max;
    float hunter_speed_min;
    float hunter_speed_max;
    int hunter_bounces;
    int max_hunters_on_screen;
    int color_theme;
    int hunter_difficulty;
    int seed;
    int score_star;
    int score_hit;
    int score_lvl_up;
    float esc_time_1;
    float esc_time_2;
    float swallow_speed_scale;
} LevelConfig;

LevelConfig *LEVELS = NULL; // one entry per line of config.txt
int TOTAL_LEVELS = 0;
void init_colors() {
    if (has_colors()) {
        start_color();
        // shared by all levels
        init_pair(COLOR_LOSE, COLOR_RED, COLOR_BLACK); // game over or hit
        init_pair(COLOR_WIN, COLOR_GREEN, COLOR_BLACK);
        init_pair(COLOR_TAXI_EMPTY, COLOR_WHITE, COLOR_BLACK);
        init_pair(COLOR_TAXI_FULL, COLOR_BLUE, COLOR_BLACK);
        // Level 1
        init_pair(10, COLOR_WHITE, COLOR_BLACK);  // frame
        init_pair(11, COLOR_BLUE, COLOR_BLACK);   // bird
        init_pair(12, COLOR_YELLOW, COLOR_BLACK); // stars
        init_pair(13, COLOR_RED, COLOR_BLACK);    // hunters
        // Level 2
        init_pair(20, COLOR_WHITE, COLOR_BLACK);  // frame
        init_pair(21, COLOR_YELLOW, COLOR_BLACK); // bird
        init_pair(22, COLOR_BLUE, COLOR_BLACK);   // stars
        init_pair(23, COLOR_WHITE, COLOR_BLACK);  // hunters
        // Level 3
        init_pair(30, COLOR_WHITE, COLOR_BLACK);  // frame
        init_pair(31, COLOR_CYAN, COLOR_BLACK);   // bird
        init_pair(32, COLOR_YELLOW, COLOR_BLACK); // stars
        init_pair(33, COLOR_BLUE, COLOR_BLACK);   // hunters
        // Level 4
        init_pair(40, COLOR_WHITE, COLOR_BLACK);   // frame
        init_pair(41, COLOR_RED, COLOR_BLACK);     // bird
        init_pair(42, COLOR_MAGENTA, COLOR_BLACK); // stars
        init_pair(43, COLOR_CYAN, COLOR_BLACK);    // hunters
        // Level 5
        init_pair(50, COLOR_WHITE, COLOR_BLACK);   // frame
        init_pair(51, COLOR_MAGENTA, COLOR_BLACK); // bird
        init_pair(52, COLOR_YELLOW, COLOR_BLACK);  // stars
        init_pair(53, COLOR_RED, COLOR_BLACK);     // hunters
        // the sky stays black on purpose, the objects are hard to see on other backgrounds
    }
}

void bird_render(WINDOW *window, const Swallow *s, int theme) {
    int y = (int)s->swallowY; // screen coordinates are whole numbers
    int x = (int)s->swallowX;
    if (s->visible_bird == 0) {
        return;
    }
    wattrset(window, COLOR_PAIR(theme + 1));
    if (s->wingposition == 0) {
        mvwprintw(window, y, x, "\\  /");
        mvwprintw(window, y + 1, x, " \\/ ");
    } else {
        mvwprintw(window, y, x, "_  _");
        mvwprintw(window, y + 1, x, " \\/ ");
    }
    wattrset(window, COLOR_PAIR(theme));
}

void swallow_physics(WINDOW *window, Swallow *player) {
    player->swallowY += player->birdspeedY;
    player->swallowX += player->birdspeedX;
    int MaxY, MaxX;
    getmaxyx(window, MaxY, MaxX);
    if (player->swallowY < 1) {
        player->swallowY = 1;
        player->birdspeedY = -player->birdspeedY; // bounce back down
    }
    if (player->swallowY > MaxY - 3) { // the bird is 2 rows high and the border takes 1
        player->swallowY = MaxY - 3;
        player->birdspeedY = -player->birdspeedY; // bounce back up
    }
    if (player->swallowX < 1) {
        player->swallowX = 1;
        player->birdspeedX = -player->birdspeedX;
    }
    if (player->swallowX > MaxX - 5) {
        player->swallowX = MaxX - 5; // 4 columns of bird and 1 of border
        player->birdspeedX = -player->birdspeedX;
    }
}

void swallow_animation(Swallow *player) {
    player->animation_ticks++;
    if (player->animation_ticks > 10) { // flap the wings every 11 frames
        if (player->wingposition == 0) {
            player->wingposition = 1;
        } else {
            player->wingposition = 0;
        }
        player->animation_ticks = 0;
    }
}

void take_keys(int key, Swallow *player, float speed_scalar) {
    if (key == 'p') {
        if (player->speed_level < MAX_SPEED_LEVEL) {
            player->speed_level++;
        }
    }
    if (key == 'o') {
        if (player->speed_level > 1) {
            player->speed_level--;
        }
    }
    float current_speedY = (speed_scalar / 2.0) * player->speed_level;
    float current_speedX = speed_scalar * player->speed_level;

    if (key == 'w') {
        player->birdspeedY = -current_speedY;
        player->birdspeedX = 0;
    }
    if (key == 's') {
        player->birdspeedY = current_speedY;
        player->birdspeedX = 0;
    }
    if (key == 'a') {
        player->birdspeedY = 0;
        player->birdspeedX = -current_speedX;
    }
    if (key == 'd') {
        player->birdspeedY = 0;
        player->birdspeedX = current_speedX;
    }
    // the new speed applies at once, without pressing w, a, s or d again
    if (key == 'p' || key == 'o') {
        if (player->birdspeedY < 0)
            player->birdspeedY = -current_speedY;
        if (player->birdspeedY > 0)
            player->birdspeedY = current_speedY;

        if (player->birdspeedX < 0)
            player->birdspeedX = -current_speedX;
        if (player->birdspeedX > 0)
            player->birdspeedX = current_speedX;
    }
}

void spawn_a_star(Star *s, int MaxX, LevelConfig *config) {
    s->active = 1;
    s->starY = 1;
    s->starX = rand() % (MaxX - 2) + 1; // skip the border columns

    float range = config->star_speed_max - config->star_speed_min;
    float random = ((float)rand() / (float)RAND_MAX) * range;
    s->starspeed = config->star_speed_min + random;
    s->visible_star = 1;
    s->blink_timer_star = 0;
}

void update_stars(WINDOW *window, Star *stars, int star_count, Swallow *player,
                  LevelConfig *config) {
    int MY, MX;
    getmaxyx(window, MY, MX);

    const int slow_blink_line = MY / 2;
    const int fast_blink_line = (int)(MY * 0.75);
    if (rand() % config->star_spawn_rate == 0) { // 1 in star_spawn_rate chance per frame
        for (int i = 0; i < star_count; i++) {
            if (stars[i].active == 0) { // first free slot
                spawn_a_star(&stars[i], MX, config);
                break; // one star at a time
            }
        }
    }
    for (int i = 0; i < star_count; i++) {
        if (stars[i].active == 1) {
            stars[i].starY += stars[i].starspeed;
            stars[i].blink_timer_star++;
            int blink_rate = 0;
            if (stars[i].starY >= fast_blink_line) {
                blink_rate = 2; // blinks every 2 frames
            } else if (stars[i].starY >= slow_blink_line) {
                blink_rate = 5;
            } else {
                stars[i].visible_star = 1;
                stars[i].blink_timer_star = 0;
            }

            if (blink_rate > 0) {
                if (stars[i].blink_timer_star >= blink_rate) {
                    stars[i].visible_star = !stars[i].visible_star;
                    stars[i].blink_timer_star = 0;
                }
            }
            if (stars[i].starY >= MY - 1) {
                stars[i].active = 0; // the star reached the bottom border
            }
            // the star is collected when it is on one of the bird's cells
            int row = (int)stars[i].starY - (int)player->swallowY;
            int col = (int)stars[i].starX - (int)player->swallowX;
            if (row >= 0 && row < BIRD_HEIGHT && col >= 0 && col < BIRD_WIDTH) {
                stars[i].active = 0;
                player->swallowscore += 1;
                player->scorebird += config->score_star;
            }
        }
    }
}

void render_stars(WINDOW *window, Star *stars, int star_count, int theme) {
    wattrset(window, COLOR_PAIR(theme + 2));
    for (int i = 0; i < star_count; i++) {
        if (stars[i].active == 1 && stars[i].visible_star == 1) {
            mvwaddch(window, (int)stars[i].starY, (int)stars[i].starX, '*');
        }
    }
    wattrset(window, COLOR_PAIR(theme));
}

// checks the values that could crash the game or make it impossible to play
int is_level_valid(const LevelConfig *c) {
    if (c->map_height < MIN_MAP_HEIGHT || c->map_width < MIN_MAP_WIDTH)
        return 0;
    if (c->time_limit < 1 || c->stars_to_collect < 1)
        return 0;
    if (c->star_spawn_rate < 1 || c->hunter_spawn_rate < 1) // used as rand() % rate
        return 0;
    if (c->color_theme < 1 || c->color_theme > 5)
        return 0;
    if (c->hunter_difficulty < 0 || c->hunter_difficulty > 4) // there are 6 hunter types
        return 0;
    return 1;
}

int load_levels(const char *filename) {
    FILE *file = fopen(filename, "r");
    if (file == NULL) {
        fprintf(stderr, "Cannot open %s. Run the game from the folder with this file.\n", filename);
        return 0;
    }
    int count = 1; // the last line may have no newline at the end
    int ch;
    while ((ch = fgetc(file)) != EOF) {
        if (ch == '\n') {
            count++;
        }
    }
    rewind(file); // back to the start of the file
    LEVELS = (LevelConfig *)malloc(count * sizeof(LevelConfig));
    if (LEVELS == NULL) {
        fprintf(stderr, "Out of memory while loading %s.\n", filename);
        fclose(file);
        return 0;
    }
    int i = 0;
    int fields = 0; // how many numbers the last fscanf has read
    while (
        i < count &&
        (fields = fscanf(
             file, "%d %d %d %d %d %d %d %f %f %f %f %d %d %d %d %d %d %d %d %f %f %f",
             &LEVELS[i].map_height, &LEVELS[i].map_width, &LEVELS[i].time_limit,
             &LEVELS[i].stars_to_collect, &LEVELS[i].star_spawn_rate, &LEVELS[i].hunter_spawn_rate,
             &LEVELS[i].damage_hit, &LEVELS[i].star_speed_min, &LEVELS[i].star_speed_max,
             &LEVELS[i].hunter_speed_min, &LEVELS[i].hunter_speed_max, &LEVELS[i].hunter_bounces,
             &LEVELS[i].max_hunters_on_screen, &LEVELS[i].color_theme, &LEVELS[i].hunter_difficulty,
             &LEVELS[i].seed, &LEVELS[i].score_star, &LEVELS[i].score_hit, &LEVELS[i].score_lvl_up,
             &LEVELS[i].esc_time_1, &LEVELS[i].esc_time_2, &LEVELS[i].swallow_speed_scale)) == 22) {
        if (!is_level_valid(&LEVELS[i]))
            break;
        i++;
    }
    fclose(file);
    // a correct file ends with EOF, or with a full array when there is no newline at the end
    if (i == 0 || (i < count && fields != EOF)) {
        fprintf(stderr, "Level %d in %s is missing or has wrong values, see CONFIG.md.\n", i + 1,
                filename);
        free(LEVELS);
        LEVELS = NULL;
        return 0;
    }
    TOTAL_LEVELS = i;
    return 1;
}

void save_score(char *nick, int score) {
    FILE *f = fopen("playerlog.txt", "a");
    if (f != NULL) {
        fprintf(f, "%s %d\n", nick, score);
        fclose(f);
    }
}

void stats_print(WINDOW *statswin, Swallow *player, int level, int time_left, int stars_needed,
                 int stars_in_level, int color_pair) {
    if (color_pair > 0) {
        wattron(statswin, COLOR_PAIR(color_pair));
    }
    werase(statswin);
    box(statswin, 0, 0);
    mvwprintw(statswin, 1, 1, "STARS COLLECTED: %d/%d", stars_in_level, stars_needed);
    mvwprintw(statswin, 2, 1, "BIRD HP: %d", player->life);
    mvwprintw(statswin, 3, 1, "SPEED: %d", player->speed_level);
    mvwprintw(statswin, 1, 30, "PLAYER: %s", player->nick);
    mvwprintw(statswin, 2, 30, "SCORE: %d", player->scorebird);
    mvwprintw(statswin, 3, 30, "LEVEL: %d", level);
    if (time_left < 0)
        time_left = 0;
    mvwprintw(statswin, 1, 58, "TIME: %d", time_left);
    if (color_pair > 0) {
        wattroff(statswin, COLOR_PAIR(color_pair));
    }
    wrefresh(statswin);
}

void print_center(WINDOW *window, int y, const char *text) {
    int MaxX = getmaxx(window);
    int length = 0;
    while (text[length] != '\0')
        length++;
    int x = (MaxX - length) / 2; // center the text
    mvwprintw(window, y, x, "%s", text);
}

void show_popup(WINDOW *window, const char *text1, const char *text2, int mode, int color_pair) {
    // mode 0 waits for q, mode 1 closes by itself
    int counter = 0;
    int input = 0;
    nodelay(window, 1);
    int timer = 0;
    while (1) {
        input = wgetch(window);
        if (mode == 0 && input == 'q')
            return;
        if (mode == 1) {
            timer++;
            if (timer > POPUP_FRAMES)
                return;
        }
        werase(window);
        if (color_pair > 0) {
            wattron(window, COLOR_PAIR(color_pair));
        }
        box(window, 0, 0);
        if (counter % 40 < 25) { // blinking: visible for 25 frames out of 40
            print_center(window, getmaxy(window) / 2, text1);
            print_center(window, getmaxy(window) / 2 + 2, text2);
        }
        if (color_pair > 0) {
            wattroff(window, COLOR_PAIR(color_pair));
        }
        wrefresh(window);
        napms(FRAME_MS);
        counter++;
    }
}

// straight line distance (Pythagoras)
float get_hunter_distance(float y1, float x1, float y2, float x2) {
    return sqrt(pow(y2 - y1, 2) + pow(x2 - x1, 2));
}

void spawn_logic_hunters(Hunter *h, Swallow *player, LevelConfig *config, int maxY, int maxX,
                         float speed_mult, float t_ratio) {
    h->active = 1;
    h->hunterstate = 0;
    h->hunter_dash_timer = 0;

    int ext_bounces = 0;
    if (t_ratio > config->esc_time_1)
        ext_bounces = 1;
    if (t_ratio > config->esc_time_2)
        ext_bounces = 2;
    h->bounces_left = config->hunter_bounces + ext_bounces;

    h->type = rand() % (config->hunter_difficulty + 2);

    int sp_edge = rand() % 4;
    if (sp_edge == 0) { // top
        h->HposY = 1;
        h->HposX = rand() % (maxX - 4) + 1;
    }
    if (sp_edge == 1) { // bottom
        h->HposY = maxY - 4;
        h->HposX = rand() % (maxX - 4) + 1;
    }
    if (sp_edge == 2) { // left
        h->HposY = rand() % (maxY - 4) + 1;
        h->HposX = 1;
    }
    if (sp_edge == 3) { // right
        h->HposY = rand() % (maxY - 4) + 1;
        h->HposX = maxX - 4;
    }

    // fly towards the current position of the player
    float dy = player->swallowY - h->HposY;
    float dx = player->swallowX - h->HposX;
    float distance = get_hunter_distance(h->HposY, h->HposX, player->swallowY, player->swallowX);
    float range = config->hunter_speed_max - config->hunter_speed_min;
    float base_speed = config->hunter_speed_min + (((float)rand() / (float)RAND_MAX) * range);
    float final_speed = base_speed * speed_mult;
    h->hunterspeedY = 0;
    h->hunterspeedX = 0;
    if (distance != 0) {
        h->hunterspeedY = (dy / distance) * final_speed;
        h->hunterspeedX = (dx / distance) * final_speed;
    }
}

void hunter_ai(Hunter *h, Swallow *player, LevelConfig *config) {

    if (h->hunterstate == 0) {
        if (h->hunter_dash_timer > 0) {
            h->hunter_dash_timer--;
        }
        float diffY = fabs(h->HposY - player->swallowY);
        float diffX = fabs(h->HposX - player->swallowX);
        if ((diffY < 2.5 || diffX < 4.5) && h->hunter_dash_timer == 0) {
            h->hunterstate = 1; // stop and aim
            h->hunter_dash_timer = HUNTER_AIM_FRAMES;
        }
    } else if (h->hunterstate == 1) {
        h->hunter_dash_timer--;
        if (h->hunter_dash_timer <= 0) {
            h->hunterstate = 2;
            float dy = player->swallowY - h->HposY;
            float dx = player->swallowX - h->HposX;
            float dist = sqrt(dy * dy + dx * dx);
            float dash_speed = config->hunter_speed_max * 2;

            if (dist != 0) {
                h->hunterspeedY = (dy / dist) * dash_speed;
                h->hunterspeedX = (dx / dist) * dash_speed;
            }
        }
    }
}

// sizes in the comments are width x height
void get_hunter_dimensions(int type, int *w, int *h) {
    *w = 1;
    *h = 1;
    if (type == 0) { // 2x2
        *w = 2;
        *h = 2;
    }
    if (type == 1) { // 3x1
        *w = 3;
        *h = 1;
    }
    if (type == 2) { // 1x3
        *w = 1;
        *h = 3;
    }
    if (type == 3) { // 1x2
        *w = 1;
        *h = 2;
    }
    if (type == 4) { // 2x1
        *w = 2;
        *h = 1;
    }
    if (type == 5) { // 2x3
        *w = 2;
        *h = 3;
    }
}

void hunter_collisions_physics(Hunter *h, Swallow *player, LevelConfig *config, int maxY, int maxX,
                               int is_taxi_safe, int **map) {
    if (h->hunterstate != 1) {
        h->HposY += h->hunterspeedY;
        h->HposX += h->hunterspeedX;
    }
    int Hw, Hh; // hunter width and height
    get_hunter_dimensions(h->type, &Hw, &Hh);
    // bounce off the walls, the hunter is moved back inside so it does not get stuck
    int wall_hit = 0;
    if (h->HposY <= 1) {
        h->hunterspeedY = -h->hunterspeedY;
        h->HposY = 1.1;
        wall_hit = 1;
    }
    if (h->HposY >= maxY - 1 - Hh) {
        h->hunterspeedY = -h->hunterspeedY;
        h->HposY = maxY - 1 - Hh;
        wall_hit = 1;
    }
    if (h->HposX <= 1) {
        h->hunterspeedX = -h->hunterspeedX;
        h->HposX = 1.1;
        wall_hit = 1;
    }
    if (h->HposX >= maxX - 1 - Hw) {
        h->hunterspeedX = -h->hunterspeedX;
        h->HposX = maxX - 1.1 - Hw;
        wall_hit = 1;
    }
    if (wall_hit) {
        h->bounces_left--;
        if (h->hunterstate == 2) {
            h->hunterstate = 0;
            h->hunterspeedY /= 2;
            h->hunterspeedX /= 2;
            h->hunter_dash_timer = HUNTER_DASH_COOLDOWN;
        }
        if (h->bounces_left < 0) {
            h->active = 0;
        }
    }
    // check the hunter's cells against the map, a player inside the taxi cannot be hit
    if (is_taxi_safe == 0 && h->active == 1) {
        int Hd = 0; // hit detected
        int hy = (int)h->HposY;
        int hx = (int)h->HposX;
        for (int i = 0; i < Hh; i++) {
            for (int j = 0; j < Hw; j++) {
                int cy = hy + i;
                int cx = hx + j;

                if (cy >= 0 && cy < maxY && cx >= 0 && cx < maxX) {
                    if (map[cy][cx] == 1) {
                        Hd = 1;
                        break; // one hit is enough
                    }
                }
            }
            if (Hd)
                break;
        }
        if (Hd) {
            player->life -= config->damage_hit;
            player->scorebird -= config->score_hit;
            h->active = 0;
            player->hit_timer = HIT_FLASH_FRAMES;
        }
    }
}

void update_hunters(WINDOW *window, Hunter *hunters, int hunter_count, Swallow *player,
                    LevelConfig *config, int active_limit, int time_limit, int seconds_passed,
                    int is_taxi_safe, int **map) {
    int maxY, maxX;

    getmaxyx(window, maxY, maxX);

    float time_ratio = (float)seconds_passed / (float)time_limit;
    float speed_multiplier = 1.0;
    if (time_ratio >= config->esc_time_1)
        speed_multiplier = 1.2;
    if (time_ratio >= config->esc_time_2)
        speed_multiplier = 1.5;

    int current_active = 0;
    for (int i = 0; i < hunter_count; i++)
        if (hunters[i].active)
            current_active++;

    if (current_active < active_limit && rand() % config->hunter_spawn_rate == 0) {
        for (int i = 0; i < hunter_count; i++) {
            if (hunters[i].active == 0) {
                spawn_logic_hunters(&hunters[i], player, config, maxY, maxX, speed_multiplier,
                                    time_ratio);
                break; // one hunter at a time
            }
        }
    }
    for (int i = 0; i < hunter_count; i++) {
        if (hunters[i].active) {
            hunter_ai(&hunters[i], player, config);

            hunter_collisions_physics(&hunters[i], player, config, maxY, maxX, is_taxi_safe, map);
        }
    }
}

void hunter_render(WINDOW *window, Hunter *hunters, int hunter_count, int theme) {

    wattrset(window, COLOR_PAIR(theme + 3));
    for (int i = 0; i < hunter_count; i++) {
        if (hunters[i].active) {
            int y = (int)hunters[i].HposY;
            int x = (int)hunters[i].HposX;
            char bounce_char =
                (hunters[i].bounces_left > 9) ? '+' : (hunters[i].bounces_left + '0');
            if (hunters[i].type == 0) {
                mvwprintw(window, y, x, "H%c", bounce_char);
                mvwprintw(window, y + 1, x, "XX");
            } else if (hunters[i].type == 1) {
                mvwprintw(window, y, x, "H%cX", bounce_char);
            } else if (hunters[i].type == 2) {
                mvwprintw(window, y, x, "H");
                mvwprintw(window, y + 1, x, "%c", bounce_char);
                mvwprintw(window, y + 2, x, "X");
            } else if (hunters[i].type == 3) {
                mvwprintw(window, y, x, "H");
                mvwprintw(window, y + 1, x, "%c", bounce_char);
            } else if (hunters[i].type == 4) {
                mvwprintw(window, y, x, "H%c", bounce_char);
            } else if (hunters[i].type == 5) {
                mvwprintw(window, y, x, "H%c", bounce_char);
                mvwprintw(window, y + 1, x, "XX");
                mvwprintw(window, y + 2, x, "XX");
            }
        }
    }
    wattrset(window, COLOR_PAIR(theme));
}

void spawn_albatross(Albatross *t, int maxY, int maxX, Swallow *p, int input) {
    if (t->active == 0 && t->cooldown_timer == 0 && input == 't') {
        t->active = 1;
        t->player_inside = 0;
        t->taxiY = maxY / 2;
        if (p->swallowX < maxX / 2) {
            t->taxiX = 1;
            t->SpeedX = 0.2;
        } else {
            t->taxiX = maxX - 7; // the taxi is 5 columns wide
            t->SpeedX = -0.2;
        }
    }
}

void update_albatross(WINDOW *window, Albatross *taxi, Swallow *player, int input) {
    int maxY, maxX;
    getmaxyx(window, maxY, maxX);
    if ((taxi->active == 0) && (taxi->cooldown_timer > 0)) {
        taxi->cooldown_timer--;
    }
    spawn_albatross(taxi, maxY, maxX, player, input);
    if (taxi->active == 1) {
        taxi->taxiX += taxi->SpeedX;
        if (input == 'e') {
            if (taxi->player_inside == 1) {
                taxi->player_inside = 0;
                player->swallowY = taxi->taxiY - 2;
            } else {
                if (player->swallowY >= taxi->taxiY - 2 && player->swallowY <= taxi->taxiY + 3) {
                    if (player->swallowX >= taxi->taxiX - 2 &&
                        player->swallowX <= taxi->taxiX + 6) {
                        taxi->player_inside = 1;
                    }
                }
            }
        }
        if (taxi->player_inside == 1) {
            player->swallowY = taxi->taxiY;
            player->swallowX = taxi->taxiX + 1; // middle of the taxi
            player->birdspeedX = -taxi->SpeedX;
            player->birdspeedX *= 1.5;
            player->birdspeedY = 0;
        }
        if (taxi->taxiX > maxX - 6 || taxi->taxiX < 1) {
            if (taxi->player_inside == 1) {
                taxi->player_inside = 0;
                if (player->swallowX < 2)
                    player->swallowX = 2;
                if (player->swallowX > maxX - 6)
                    player->swallowX = maxX - 6;
            }

            taxi->active = 0;
            taxi->cooldown_timer = TAXI_COOLDOWN;
        }
    }
}

void render_taxi(WINDOW *window, Albatross *taxi) {
    if (taxi->active == 0)
        return;
    int y = (int)taxi->taxiY;
    int x = (int)taxi->taxiX;

    int color_taxi_id = (taxi->player_inside == 1) ? COLOR_TAXI_FULL : COLOR_TAXI_EMPTY;

    wattrset(window, COLOR_PAIR(color_taxi_id));
    mvwprintw(window, y, x, "[888]");
    mvwprintw(window, y + 1, x, "O   O");
}

int check_game_over(WINDOW *w, WINDOW *sw, Swallow *p, LevelConfig *c, int lvl, int time_left) {
    if (time_left <= 0) {
        save_score(p->nick, p->scorebird);
        stats_print(sw, p, lvl + 1, time_left, c->stars_to_collect, p->swallowscore, COLOR_LOSE);
        wbkgd(w, COLOR_PAIR(0));
        show_popup(w, "GAME OVER! TIME IS UP", "PRESS Q TO QUIT", 0, COLOR_LOSE);
        return 1;
    }
    if (p->life <= 0) {
        p->life = 0;
        save_score(p->nick, p->scorebird);
        stats_print(sw, p, lvl + 1, time_left, c->stars_to_collect, p->swallowscore, COLOR_LOSE);
        wbkgd(w, COLOR_PAIR(0));
        show_popup(w, "GAME OVER, YOU DIED", "PRESS Q TO QUIT", 0, COLOR_LOSE);
        return 1;
    }
    return 0;
}

int handle_level_up(WINDOW *w, WINDOW *sw, Swallow *p, LevelConfig *c, int *current_lvl,
                    Star *stars, int s_count, Hunter *hunters, int h_count) {
    // a dead player cannot finish the level, check_game_over ends the game in the next frame
    if (p->life > 0 && p->swallowscore >= c->stars_to_collect) {
        (*current_lvl)++;
        p->scorebird += c->score_lvl_up;

        if (*current_lvl >= TOTAL_LEVELS) {
            save_score(p->nick, p->scorebird);
            wbkgd(w, COLOR_PAIR(0));
            stats_print(sw, p, *current_lvl, 0, c->stars_to_collect, p->swallowscore, COLOR_WIN);
            show_popup(w, "YOU WIN", "PRESS Q TO QUIT", 0, COLOR_WIN);
            return 1; // the whole game is finished
        }
        // remove all stars and hunters before the next level
        for (int i = 0; i < s_count; i++)
            stars[i].active = 0;
        for (int i = 0; i < h_count; i++)
            hunters[i].active = 0;

        char level_msg[30];
        stats_print(sw, p, *current_lvl, 0, c->stars_to_collect, p->swallowscore, 0);
        snprintf(level_msg, 30, "LEVEL %d START!", *current_lvl + 1);
        show_popup(w, level_msg, "YOU READY?", 1, 0);
        return 2; // next level
    }
    return 0;
}

void render_frames(WINDOW *w, WINDOW *sw, Swallow *p, Star *stars, int s_count, Hunter *hunters,
                   int h_count, Albatross *t, int theme, int *hit_effect, int time_left,
                   LevelConfig *c, int lvl) {
    if (p->hit_timer > 0) {
        *hit_effect = 1;
        if (p->hit_timer % 4 < 2) { // blinks red after a hit
            wbkgd(w, COLOR_PAIR(COLOR_LOSE));
            wbkgd(sw, COLOR_PAIR(COLOR_LOSE));
        }
        p->hit_timer--;
    } else if (*hit_effect) {
        wbkgd(w, COLOR_PAIR(theme));
        *hit_effect = 0;
    }
    werase(w);
    wattrset(w, COLOR_PAIR(theme));
    box(w, 0, 0);

    render_stars(w, stars, s_count, theme);
    bird_render(w, p, theme);
    render_taxi(w, t);

    hunter_render(w, hunters, h_count, theme);

    stats_print(sw, p, lvl + 1, time_left, c->stars_to_collect, p->swallowscore, 0);

    wrefresh(w);
}

int update_game(LevelConfig *config, int *current_level_id, int *last_level_id, time_t *start_time,
                time_t *last_checked, Swallow *player, WINDOW *win, WINDOW *sw) {
    if (*current_level_id >= TOTAL_LEVELS)
        *current_level_id = TOTAL_LEVELS - 1; // never read outside of LEVELS
    if (*current_level_id != *last_level_id) {
        // seed 0 gives a different game every time, any other seed repeats the same numbers
        if (config->seed == 0) {
            srand(time(NULL));
        } else {
            srand(config->seed);
        }

        wbkgd(win, COLOR_PAIR(config->color_theme * 10));
        wclear(win); // forces a full redraw
        *last_level_id = *current_level_id;
    }
    time_t now = time(NULL);
    double seconds_passed_double = difftime(now, *start_time);
    int seconds_passed = (int)seconds_passed_double;
    int time_left = config->time_limit - seconds_passed;

    if (difftime(now, *last_checked) >= 1.0) {
        player->scorebird -= SCORE_LOSS_PER_SECOND;
        *last_checked = now;
    }
    return check_game_over(win, sw, player, config, *current_level_id, time_left);
}

// limit of hunters on the screen, it grows as the time runs out
int act_h_lim(LevelConfig *config, int seconds_passed) {
    float time_ratio = (float)seconds_passed / (float)config->time_limit;
    int active_hunter_limit = config->max_hunters_on_screen - 2;

    if (time_ratio >= config->esc_time_1)
        active_hunter_limit = config->max_hunters_on_screen - 1;
    if (time_ratio >= config->esc_time_2)
        active_hunter_limit = config->max_hunters_on_screen;
    return (active_hunter_limit < 1) ? 1 : active_hunter_limit;
}

void process_input(WINDOW *win, Albatross *taxi, Swallow *p, int key, LevelConfig *c) {
    update_albatross(win, taxi, p, key);
    if (taxi->player_inside == 0) {
        take_keys(key, p, c->swallow_speed_scale);
        swallow_physics(win, p);
    } else {
        p->wingposition = 1;
    }
    swallow_animation(p);
}

void res_lvl_up(WINDOW *sw, Swallow *p, int lvl, int stars_needed, time_t *start, time_t *check,
                int *last_lvl_id, Albatross *taxi) {
    stats_print(sw, p, lvl, 0, stars_needed, p->swallowscore, 0);
    p->swallowscore = 0;
    *start = time(NULL); // the next level gets its full time
    *check = time(NULL);
    *last_lvl_id = -1;
    taxi->active = 0;
    taxi->player_inside = 0;
}

void free_map(int **map, int h) {
    for (int i = 0; i < h; i++) {
        free(map[i]);
    }
    free(map);
}

int **alloc_map(int h, int w) {
    int **map = (int **)malloc(h * sizeof(int *));
    if (map == NULL)
        return NULL;
    for (int i = 0; i < h; i++) {
        map[i] = (int *)malloc(w * sizeof(int));
        if (map[i] == NULL) {
            free_map(map, i); // free the rows allocated so far
            return NULL;
        }
    }
    return map;
}

// marks the cells covered by the bird with 1
void refresh_occupancy_map(int **map, int h, int w, Swallow *p) {
    for (int i = 0; i < h; i++) {
        for (int j = 0; j < w; j++) {
            map[i][j] = 0;
        }
    }
    int py = (int)p->swallowY;
    int px = (int)p->swallowX;
    for (int i = 0; i < BIRD_HEIGHT; i++) {
        for (int j = 0; j < BIRD_WIDTH; j++) {
            int cy = py + i;
            int cx = px + j;
            if (cy >= 0 && cy < h && cx >= 0 && cx < w) {
                map[cy][cx] = 1;
            }
        }
    }
}

void game_loop(WINDOW *win, WINDOW *sw, Swallow *ply, Star *s, int s_cnt, Hunter *hun, int h_cnt,
               int start_lvl, int **collision_map) {
    int input = 0;
    nodelay(win, 1);                          // wgetch does not wait for a key
    int cl = start_lvl, last_lvl = -1;        // current level, level from the previous frame
    int hit = 0;                              // 1 while the hit effect is shown
    time_t st = time(NULL), ltc = time(NULL); // level start time, time of the last score loss
    // every level is played in the window created for the first level
    int mapH = LEVELS[0].map_height;
    int mapW = LEVELS[0].map_width;

    Albatross taxi = {0, 0, 0, 0, 0, 0};
    while ((input = wgetch(win)) != 'q') {
        LevelConfig *c = &LEVELS[cl];

        if (update_game(c, &cl, &last_lvl, &st, &ltc, ply, win, sw))
            return;

        wbkgd(sw, COLOR_PAIR(0));

        process_input(win, &taxi, ply, input, c);
        refresh_occupancy_map(collision_map, mapH, mapW, ply);
        update_stars(win, s, s_cnt, ply, c);

        int sec_pas = (int)difftime(time(NULL), st);
        int Hlimit = act_h_lim(c, sec_pas);

        update_hunters(win, hun, h_cnt, ply, c, Hlimit, c->time_limit, sec_pas, taxi.player_inside,
                       collision_map);

        int res = handle_level_up(win, sw, ply, c, &cl, s, s_cnt, hun, h_cnt);
        if (res == 1)
            return;
        if (res == 2) {
            res_lvl_up(sw, ply, cl, c->stars_to_collect, &st, &ltc, &last_lvl, &taxi);
            continue; // c still points to the finished level, do not draw it again
        }

        render_frames(win, sw, ply, s, s_cnt, hun, h_cnt, &taxi, c->color_theme * 10, &hit,
                      c->time_limit - sec_pas, c, cl);
        napms(FRAME_MS);
    }
}

typedef struct {
    char name[NICK_SIZE];
    int score;
} Highscore;

void show_leaderboard(WINDOW *window) {
    FILE *f = fopen("playerlog.txt", "r");
    Highscore scores[MAX_SCORES];
    int count = 0;

    if (f == NULL) {
        return;
    }

    char line[64];
    while (fgets(line, sizeof(line), f) != NULL) {
        Highscore entry;
        if (sscanf(line, "%19s %d", entry.name, &entry.score) != 2)
            continue; // skip a damaged line
        if (count < MAX_SCORES) {
            scores[count] = entry;
            count++;
        } else { // the array is full, replace the lowest score
            int lowest = 0;
            for (int i = 1; i < count; i++) {
                if (scores[i].score < scores[lowest].score)
                    lowest = i;
            }
            if (entry.score > scores[lowest].score)
                scores[lowest] = entry;
        }
    }
    fclose(f);
    // bubble sort, highest score first
    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < count - i - 1; j++) {
            if (scores[j].score < scores[j + 1].score) {
                Highscore temp = scores[j];
                scores[j] = scores[j + 1];
                scores[j + 1] = temp;
            }
        }
    }
    werase(window);
    box(window, 0, 0);
    int maxY, maxX;
    getmaxyx(window, maxY, maxX);
    mvwprintw(window, 1, (maxX - 18) / 2, "---LEADER BOARD---");
    int limit = (count < 10) ? count : 10; // top 10
    if (count == 0)
        mvwprintw(window, 3, (maxX - 20) / 2, "nothing here yet");
    for (int i = 0; i < limit; i++) {
        mvwprintw(window, 3 + i, (maxX - 30) / 2, "%2d. %-15s : %d", i + 1, scores[i].name,
                  scores[i].score); // %-15s aligns the name to the left
    }
    mvwprintw(window, maxY - 2, (maxX - 24) / 2, "PRESS ANY KEY TO START");
    wrefresh(window);
    nodelay(window, 0); // wait for a key
    wgetch(window);
    nodelay(window, 1); // stop waiting for keys
}

int create_windows(WINDOW **main_w, WINDOW **stats_w, int h, int w) {
    int maxSY, maxSX;
    getmaxyx(stdscr, maxSY, maxSX);
    int total_h = h + STATS_HEIGHT - 1; // the stats window shares one border with the map
    if (maxSY < total_h || maxSX < w)
        return 0;
    int startY = (maxSY - total_h) / 2;
    int startX = (maxSX - w) / 2;
    *main_w = newwin(h, w, startY, startX);
    *stats_w = newwin(STATS_HEIGHT, w, h + startY - 1, startX);
    if (*main_w == NULL || *stats_w == NULL) {
        if (*main_w != NULL)
            delwin(*main_w);
        if (*stats_w != NULL)
            delwin(*stats_w);
        return 0;
    }
    box(*main_w, 0, 0);
    box(*stats_w, 0, 0);

    return 1;
}

int memory_allocation(Star **s, int s_count, Hunter **h, int h_count) {
    *s = (Star *)malloc(s_count * sizeof(Star));
    *h = (Hunter *)malloc(h_count * sizeof(Hunter));
    if (*s == NULL || *h == NULL)
        return 0;
    for (int i = 0; i < s_count; i++) {
        (*s)[i].active = 0;
    }
    for (int i = 0; i < h_count; i++) {
        (*h)[i].active = 0;
    }
    return 1;
}

void player_setup(WINDOW *w, Swallow *p, int map_h, int map_w) {
    int winY, winX;
    getmaxyx(w, winY, winX);
    echo();
    curs_set(1);
    nodelay(w, 0);
    mvwprintw(w, winY / 2, (winX - 16) / 2, "ENTER NICKNAME: ");
    wrefresh(w);
    p->nick[0] = '\0';
    mvwgetnstr(w, winY / 2, ((winX - 16) / 2) + 16, p->nick, NICK_SIZE - 1);
    // the score file is "nick score", so the nick must be one non-empty word
    if (p->nick[0] == '\0')
        strcpy(p->nick, "PLAYER");
    for (int i = 0; p->nick[i] != '\0'; i++) {
        if (p->nick[i] == ' ' || p->nick[i] == '\t')
            p->nick[i] = '_';
    }
    noecho();
    curs_set(0);
    werase(w);
    box(w, 0, 0);
    wrefresh(w);

    p->swallowY = map_h / 2.0;
    p->swallowX = map_w / 2.0;
    p->wingposition = 0;
    p->life = START_LIFE;
    p->birdspeedY = 0;
    p->birdspeedX = 0;
    p->animation_ticks = 0;
    p->speed_level = 1;
    p->swallowscore = 0;
    p->visible_bird = 1;
    p->scorebird = 0;
    p->hit_timer = 0;
}

int select_level(WINDOW *w) {
    int selected = 0;
    nodelay(w, 0);
    while (1) {
        werase(w);
        box(w, 0, 0);
        int Y, X;
        getmaxyx(w, Y, X);
        mvwprintw(w, Y / 2 - 2, (X - 21) / 2, "SELECT STARTING LEVEL");
        for (int i = 0; i < TOTAL_LEVELS; i++) {
            if (i == selected)
                wattron(w, A_REVERSE);
            mvwprintw(w, Y / 2 + i, (X - 10) / 2, "LEVEL %d", i + 1);
            if (i == selected)
                wattroff(w, A_REVERSE);
        }
        wrefresh(w);
        int ch = wgetch(w);
        if (ch == 'w' && selected > 0)
            selected--;
        if (ch == 's' && selected < TOTAL_LEVELS - 1)
            selected++;
        if (ch == '\n')
            break;
    }
    nodelay(w, 1);
    werase(w);
    box(w, 0, 0);
    return selected;
}

int start_game() {
    int map_h = LEVELS[0].map_height;
    int map_w = LEVELS[0].map_width;
    WINDOW *window = NULL;
    WINDOW *statswin = NULL;
    if (!create_windows(&window, &statswin, map_h, map_w)) {
        int rows, cols;
        getmaxyx(stdscr, rows, cols);
        endwin(); // leave ncurses first, so the message stays on the screen
        fprintf(stderr, "Terminal too small: need %d rows x %d columns, got %d x %d.\n",
                map_h + STATS_HEIGHT - 1, map_w, rows, cols);
        return 1;
    }

    show_leaderboard(window);

    int start_lvl = select_level(window);

    Star *stars = NULL;
    Hunter *hunters = NULL;
    int allocated = memory_allocation(&stars, MAX_STARS, &hunters, MAX_HUNTERS);
    int **collision_map = alloc_map(map_h, map_w);
    int ready = allocated && collision_map != NULL;
    if (ready) {
        Swallow player;
        player_setup(window, &player, map_h, map_w);
        wrefresh(window);
        wrefresh(statswin);
        refresh();
        game_loop(window, statswin, &player, stars, MAX_STARS, hunters, MAX_HUNTERS, start_lvl,
                  collision_map);
    }

    free(stars);
    free(hunters);
    if (collision_map != NULL)
        free_map(collision_map, map_h);
    delwin(window);
    delwin(statswin);
    endwin(); // exits ncurses
    if (!ready) {
        fprintf(stderr, "Out of memory.\n");
        return 1;
    }
    return 0;
}

int main() {
    if (!load_levels("config.txt"))
        return 1;

    initscr(); // enables ncurses
    // stop ncurses from resizing the windows with the terminal, the map has a fixed size
    signal(SIGWINCH, SIG_IGN);
    init_colors();
    cbreak();    // keys are read at once, without waiting for enter
    noecho();    // pressed keys are not shown on the screen
    curs_set(0); // hides the cursor
    refresh();

    int result = start_game();

    free(LEVELS);
    return result;
}
