#include <math.h>
#include <ncurses.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct {
    float swallowY, swallowX; // position of my bird
    int life;
    float birdspeedY, birdspeedX;
    int wingposition;
    int animation_ticks;
    int speed_level;
    int swallowscore;
    int scorebird;
    int visible_bird;
    char nick[20];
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
    int hunterstate;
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

LevelConfig *LEVELS = NULL; // gonna make it point to nothing for now (just in case)
int TOTAL_LEVELS = 0;
void init_colors() {
    if (has_colors()) {
        start_color();
        // global
        init_pair(60, COLOR_RED, COLOR_BLACK);   // loose/get hit
        init_pair(61, COLOR_GREEN, COLOR_BLACK); // win
        // taxi color
        init_pair(70, COLOR_WHITE, COLOR_BLACK); // taxi is empty
        init_pair(71, COLOR_BLUE, COLOR_BLACK);  // bird in taxi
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
        init_pair(53, COLOR_BLACK, COLOR_BLACK);   // hunters
        // leaving the sky black is a consious desistion the colors for objects look bad on
        // different colors
    }
}

void bird_render(WINDOW *window, const Swallow *s, int theme) {
    int y = (int)s->swallowY; // gonna cast the floats to ints cause they're cords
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
        player->birdspeedY = -player->birdspeedY; // change the speed so its positive
    }
    if (player->swallowY > MaxY - 3) { // MaxY-3 cause our swallow is 2x4
        player->swallowY = MaxY - 3;
        player->birdspeedY = -player->birdspeedY; // changing from + to -
    }
    if (player->swallowX < 1) {
        player->swallowX = 1;
        player->birdspeedX = -player->birdspeedX;
    }
    if (player->swallowX > MaxX - 5) {
        player->swallowX = MaxX - 5; // have to take 5 away cause the chunky birs is 2x4
        player->birdspeedX = -player->birdspeedX;
    }
}
void swallow_animation(Swallow *player) {
    player->animation_ticks++;
    if (player->animation_ticks > 10) { // made game in 60 fps, so 10 frames is fine, sooks smooth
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
        if (player->speed_level < 5) {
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
    if (key == 'p' ||
        key == 'o') { // we want it so you dont need to press a w,a,s,d key again to change speed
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
    s->starX = (rand() % (MaxX - 2) + 1); // getiing rid  of border cords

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
    if (rand() % config->star_spawn_rate == 0) { // 1 in x for star in each frame
        for (int i = 0; i < star_count; i++) {
            if (stars[i].active == 0) { // looking for the first inactive star
                spawn_a_star(&stars[i], MX, config);
                break; // one at a time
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
                    stars[i].visible_star = !stars[i].visible_star; // turning it off
                    stars[i].blink_timer_star = 0;
                }
            }
            if (stars[i].starY >= MY - 1) {
                stars[i].active = 0; // killing the star when it hits my border
            }
            if (stars[i].starY - 1 >= player->swallowY && stars[i].starY <= player->swallowY + 2) {
                if (stars[i].starX - 1 >= player->swallowX &&
                    stars[i].starX <= player->swallowX + 4) {
                    stars[i].active = 0;
                    player->swallowscore += 1;
                    player->scorebird += config->score_star;
                }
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
int load_levels(const char *filename) {
    FILE *file = fopen(filename, "r");
    if (file == NULL) {
        return 0; // if there is no file, zabezpieczam se wrazie co
    }
    int count = 0;
    char ch;
    while (!feof(file)) {
        ch = fgetc(file);
        if (ch == '\n') {
            count++;
        }
    }
    rewind(file); // going back to the start of my file
    if (count == 0)
        count = 1; // in case there aint no enter at the end of last line
    LEVELS = (LevelConfig *)malloc((count + 1) * sizeof(LevelConfig));
    if (LEVELS == NULL) {
        fclose(file);
        return 0; // no ram left
    }
    int i = 0;

    while (fscanf(file, "%d %d %d %d %d %d %d %f %f %f %f %d %d %d %d %d %d %d %d %f %f %f",
                  &LEVELS[i].map_height, &LEVELS[i].map_width, &LEVELS[i].time_limit,
                  &LEVELS[i].stars_to_collect, &LEVELS[i].star_spawn_rate,
                  &LEVELS[i].hunter_spawn_rate, &LEVELS[i].damage_hit, &LEVELS[i].star_speed_min,
                  &LEVELS[i].star_speed_max, &LEVELS[i].hunter_speed_min,
                  &LEVELS[i].hunter_speed_max, &LEVELS[i].hunter_bounces,
                  &LEVELS[i].max_hunters_on_screen, &LEVELS[i].color_theme,
                  &LEVELS[i].hunter_difficulty, &LEVELS[i].seed, &LEVELS[i].score_star,
                  &LEVELS[i].score_hit, &LEVELS[i].score_lvl_up, &LEVELS[i].esc_time_1,
                  &LEVELS[i].esc_time_2, &LEVELS[i].swallow_speed_scale) == 22) {

        i++;
    }
    TOTAL_LEVELS = i;
    fclose(file);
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
    mvwprintw(statswin, 1, 50, "TIME: %d", time_left);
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
    int x = (MaxX - length) / 2; // its gonna center
    mvwprintw(window, y, x, "%s", text);
}
void show_popup(WINDOW *window, const char *text1, const char *text2, int mode, int color_pair) {
    int counter = 0;
    int input = 0;
    nodelay(window, 1);
    int timer = 0;
    int maxtime = 120; // around 2 sekonds
    while (1) {
        input = wgetch(window);
        if (mode == 0 && input == 'q')
            return;
        if (mode == 1) {
            timer++;
            if (timer > maxtime)
                return;
        }
        werase(window);
        if (color_pair > 0) {
            wattron(window, COLOR_PAIR(color_pair));
        }
        box(window, 0, 0);
        if (counter % 40 < 25) { // every 25 frames is visible
            print_center(window, getmaxy(window) / 2, text1);
            print_center(window, getmaxy(window) / 2 + 2, text2);
        }
        if (color_pair > 0) {
            wattroff(window, COLOR_PAIR(color_pair));
        }
        wrefresh(window);
        napms(16);
        counter++;
    }
}
float get_hunter_distance(float y1, float x1, float y2,
                          float x2) { // pitagorasem policze se odległość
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
    if (sp_edge == 0) {
        h->HposY = 1;
        h->HposX = rand() % (maxX - 4) + 1;
    } // top
    if (sp_edge == 1) {
        h->HposY = maxY - 4;
        h->HposX = rand() % (maxX - 4) + 1;
    } // bottom
    if (sp_edge == 2) {
        h->HposY = rand() % (maxY - 4) + 1;
        h->HposX = 1;
    } // left
    if (sp_edge == 3) {
        h->HposY = rand() % (maxY - 4) + 1;
        h->HposX = maxX - 4;
    } // right

    // trajectory
    float dy = player->swallowY - h->HposY;
    float dx = player->swallowX - h->HposX;
    // distance now
    float distance = get_hunter_distance(h->HposY, h->HposX, player->swallowY, player->swallowX);
    float range = config->hunter_speed_max - config->hunter_speed_min;
    float base_speed = config->hunter_speed_min + (((float)rand() / RAND_MAX) * range);
    float final_speed = base_speed * speed_mult;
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
            h->hunterstate = 1;        // lock on
            h->hunter_dash_timer = 20; // around 0.3s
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
void get_hunter_dimentions(int type, int *w, int *h) {
    *w = 1;
    *h = 1;
    if (type == 0) {
        *w = 2;
        *h = 2;
    } // 2x2
    if (type == 1) {
        *w = 3;
        *h = 1;
    } // 3x1
    if (type == 2) {
        *w = 1;
        *h = 3;
    } // 1x3
    if (type == 3) {
        *w = 1;
        *h = 2;
    } // 1x2
    if (type == 4) {
        *w = 2;
        *h = 1;
    } // 2x1
    if (type == 5) {
        *w = 2;
        *h = 3;
    } // 2x3
}
void hunter_collisions_physics(Hunter *h, Swallow *player, LevelConfig *config, int maxY, int maxX,
                               int is_taxi_safe, int **map) {
    if (h->hunterstate != 1) {
        h->HposY += h->hunterspeedY;
        h->HposX += h->hunterspeedX;
    }
    // height width for collision
    // gonna make sure the hunter doesnt get stuck

    int Hw, Hh; // hunter width and height
    get_hunter_dimentions(h->type, &Hw, &Hh);
    int wl = 0; // renaimed wallhit
    if (h->HposY <= 1) {
        h->hunterspeedY = -h->hunterspeedY;
        h->HposY = 1.1;
        wl = 1;
    }
    if (h->HposY >= maxY - 1 - Hh) {
        h->hunterspeedY = -h->hunterspeedY;
        h->HposY = maxY - 1 - Hh;
        wl = 1;
    }
    if (h->HposX <= 1) {
        h->hunterspeedX = -h->hunterspeedX;
        h->HposX = 1.1;
        wl = 1;
    }
    if (h->HposX >= maxX - 1 - Hw) {
        h->hunterspeedX = -h->hunterspeedX;
        h->HposX = maxX - 1.1 - Hw;
        wl = 1;
    }
    if (wl) {
        h->bounces_left--;
        if (h->hunterstate == 2) {
            h->hunterstate = 0;
            h->hunterspeedY /= 2;
            h->hunterspeedX /= 2;
            h->hunter_dash_timer = 120; // giving him a cooldown 2s
        }
        if (h->bounces_left < 0) {
            h->active = 0;
        }
    }
    // map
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
                        break; // stop check after hit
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
            player->hit_timer = 30; // around 0.5s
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
                break; // only want 1 every frame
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
                mvwprintw(window, y, x, "H%c", bounce_char); // 2x2
                mvwprintw(window, y + 1, x, "XX");
            } else if (hunters[i].type == 1) { // 1x3
                mvwprintw(window, y, x, "H%cX", bounce_char);
            } else if (hunters[i].type == 2) { // 3x1
                mvwprintw(window, y, x, "H");
                mvwprintw(window, y + 1, x, "%c", bounce_char);
                mvwprintw(window, y + 2, x, "X");
            } else if (hunters[i].type == 3) { // 1x2
                mvwprintw(window, y, x, "H");
                mvwprintw(window, y + 1, x, "%c", bounce_char);
            } else if (hunters[i].type == 4) { // 2x1
                mvwprintw(window, y, x, "H%c", bounce_char);
            } else if (hunters[i].type == 5) { // 3x2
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
            t->taxiX = maxX - 7; // cause width is 5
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
            player->swallowX = taxi->taxiX + 1; // around center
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
            taxi->cooldown_timer = 300; // around 5 seconds
        }
    }
}
void render_taxi(WINDOW *window, Albatross *taxi) {
    if (taxi->active == 0)
        return;
    int y = (int)taxi->taxiY;
    int x = (int)taxi->taxiX;

    int color_taxi_id = (taxi->player_inside == 1) ? 71 : 70;

    wattrset(window, COLOR_PAIR(color_taxi_id));
    mvwprintw(window, y, x, "[888]");
    mvwprintw(window, y + 1, x, "O   O");
}

int check_game_over(WINDOW *w, WINDOW *sw, Swallow *p, LevelConfig *c, int lvl, int time_left) {
    if (time_left <= 0) {
        save_score(p->nick, p->scorebird);
        stats_print(sw, p, lvl + 1, time_left, c->stars_to_collect, p->swallowscore, 60);
        wbkgd(w, COLOR_PAIR(0));
        show_popup(w, "GAME OVER! TIME IS UP", "PRESS Q TO QUIT", 0, 60);
        return 1;
    }
    if (p->life <= 0) {
        p->life = 0;
        save_score(p->nick, p->scorebird);
        stats_print(sw, p, lvl + 1, time_left, c->stars_to_collect, p->swallowscore, 60);
        wbkgd(w, COLOR_PAIR(0));
        show_popup(w, "GAME OVER, YOU DIED", "PRESS Q TO QUIT", 0, 60);
        return 1;
    }
    return 0;
}
int handle_level_up(WINDOW *w, WINDOW *sw, Swallow *p, LevelConfig *c, int *current_lvl,
                    Star *stars, int s_count, Hunter *hunters, int h_count) {
    if (p->swallowscore >= c->stars_to_collect) {

        (*current_lvl)++;
        p->scorebird += c->score_lvl_up;

        if (*current_lvl >= TOTAL_LEVELS) {
            save_score(p->nick, p->scorebird);
            wbkgd(w, COLOR_PAIR(0));
            stats_print(sw, p, *current_lvl, 0, c->stars_to_collect, p->swallowscore, 61);
            show_popup(w, "YOU WIN", "PRESS Q TO QUIT", 0, 61);
            return 1; // game is finished
        }
        // killing active hunters and stars after level
        for (int i = 0; i < s_count; i++)
            stars[i].active = 0;
        for (int i = 0; i < h_count; i++)
            hunters[i].active = 0;

        char level_msg[30];
        stats_print(sw, p, *current_lvl, 0, c->stars_to_collect, p->swallowscore, 0);
        snprintf(level_msg, 30, "LEVEL %d START!", *current_lvl + 1);
        show_popup(w, level_msg, "YOU READY?", 1, 0);
        return 2; // level change
    }
    return 0;
}
void render_frames(WINDOW *w, WINDOW *sw, Swallow *p, Star *stars, int s_count, Hunter *hunters,
                   int h_count, Albatross *t, int theme, int *hitt_effect, int time_left,
                   LevelConfig *c, int lvl) {
    werase(w); // we wanna erase the window before writing on it

    if (p->hit_timer > 0) {
        *hitt_effect = 1;
        if (p->hit_timer % 4 < 2) { // for 1 and 0 it will be red

            wbkgd(w, COLOR_PAIR(60));
            wbkgd(sw, COLOR_PAIR(60));
        }
        p->hit_timer--;
    } else if (*hitt_effect) {
        wbkgd(w, COLOR_PAIR(theme));
        *hitt_effect = 0;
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
        *current_level_id =
            TOTAL_LEVELS - 1; // we are making sure we arent reading outside of the array
    if (*current_level_id != *last_level_id) {
        if (config->seed == 0) {
            srand(time(NULL));
        } else {
            srand(config->seed);
        }

        wbkgd(win, COLOR_PAIR(config->color_theme * 10));
        wclear(win); // better than wrefresh here
        *last_level_id = *current_level_id;
    }
    time_t now = time(NULL);
    double seconds_passed_double = difftime(now, *start_time);
    int seconds_passed = (int)seconds_passed_double;
    int time_left = config->time_limit - seconds_passed;

    if (difftime(now, *last_checked) >= 1.0) {
        player->scorebird -= 2;
        *last_checked = now;
    }
    return check_game_over(win, sw, player, config, *current_level_id, time_left);
}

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
    *start = time(NULL); // reseting the time
    *check = time(NULL);
    *last_lvl_id = -1;
    taxi->active = 0;
    taxi->player_inside = 0;
}
int **alloc_map(int h, int w) {
    int **map = (int **)malloc(h * sizeof(int *));
    if (map == NULL)
        return NULL;
    for (int i = 0; i < h; i++) {
        map[i] = (int *)malloc(w * sizeof(int));
    }
    return map;
}
void free_map(int **map, int h) {
    for (int i = 0; i < h; i++) {
        free(map[i]);
    }
    free(map);
}
void refresh_occupancy_map(int **map, int h, int w, Swallow *p) {
    for (int i = 0; i < h; i++) {
        for (int j = 0; j < w; j++) {
            map[i][j] = 0;
        }
    }
    int py = (int)p->swallowY;
    int px = (int)p->swallowX;
    for (int i = 0; i < 2; i++) {     // bird height 2
        for (int j = 0; j < 4; j++) { // width 4
            int cy = py + i;
            int cx = px + j;
            if (cy >= 0 && cy < h && cx >= 0 && cx < w) {
                map[cy][cx] = 1; // player is there
            }
        }
    }
}

void game_loop(WINDOW *win, WINDOW *sw, Swallow *ply, Star *s, int s_cnt, Hunter *hun, int h_cnt,
               int start_lvl, int **colision_map) {
    int input = 0;
    nodelay(win, 1);                            // we dont want the game to wait for user input
    int cl = start_lvl, hit = 0, last_lvl = -1; // current_lvl /../was_hit
    time_t st = time(NULL), ltc = time(NULL);   // start_time last_time_checked

    Albatross taxi = {0, 0, 0, 0, 0, 0};
    while ((input = wgetch(win)) != 'q') {

        LevelConfig *c = &LEVELS[cl];

        if (update_game(c, &cl, &last_lvl, &st, &ltc, ply, win, sw))
            return;

        wbkgd(sw, COLOR_PAIR(0));

        process_input(win, &taxi, ply, input, c);
        int mapH = c->map_height;
        int mapW = c->map_width;
        refresh_occupancy_map(colision_map, mapH, mapW, ply);
        update_stars(win, s, s_cnt, ply, c);

        int sec_pas = (int)difftime(time(NULL), st);
        int Hlimit = act_h_lim(c, sec_pas);

        update_hunters(win, hun, h_cnt, ply, c, Hlimit, c->time_limit, sec_pas, taxi.player_inside,
                       colision_map);

        int res = handle_level_up(win, sw, ply, c, &cl, s, s_cnt, hun, h_cnt);
        if (res == 1)
            return;
        if (res == 2)
            res_lvl_up(sw, ply, cl, c->stars_to_collect, &st, &ltc, &last_lvl, &taxi);

        render_frames(win, sw, ply, s, s_cnt, hun, h_cnt, &taxi, c->color_theme * 10, &hit,
                      c->time_limit - sec_pas, c, cl);
        napms(16); // 1000ms/16ms gives 62,5 FPS
    }
}
typedef struct {
    char name[20];
    int score;
} Highscore;

void show_leaderboard(WINDOW *window) {
    FILE *f = fopen("playerlog.txt", "r");
    Highscore scores[100];
    int count = 0;

    if (f == NULL) {
        return;
    }

    if (f != NULL) {
        while (fscanf(f, "%19s %d", scores[count].name, &scores[count].score) == 2) {
            count++;
            if (count >= 100)
                break;
        }
        fclose(f);
    }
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
    mvwprintw(window, 1, (maxX - 16) / 2, "---LEADER BOARD---");
    int limit = (count < 10) ? count : 10; // top 10
    if (count == 0)
        mvwprintw(window, 3, (maxX - 20) / 2, "nothing here yet");
    for (int i = 0; i < limit; i++) {
        mvwprintw(window, 3 + i, (maxX - 30) / 2, "%2d. %-15s : %d", i + 1, scores[i].name,
                  scores[i].score); // - wyrowna do lewej
    }
    mvwprintw(window, maxY - 2, (maxX - 24) / 2, "PRESS ANY KEY TO START");
    wrefresh(window);
    nodelay(window, 0); // waiting for key
    wgetch(window);
    nodelay(window, 1); // turning of wait for key
}
int create_windows(WINDOW **main_w, WINDOW **stats_w, int h, int w) {
    int maxSY, maxSX;
    getmaxyx(stdscr, maxSY, maxSX);
    int startY = (maxSY - h) / 2;
    int startX = (maxSX - w) / 2;
    *main_w = newwin(h, w, startY, startX);
    *stats_w = newwin(5, w, h + startY - 1, startX);
    if (*main_w == NULL || *stats_w == NULL) {
        return 0;
    }
    box(*main_w, 0, 0);
    box(*stats_w, 0, 0);

    return 1;
}
void memory_allocation(Star **s, int s_count, Hunter **h, int h_count) {
    *s = (Star *)malloc(s_count * sizeof(Star));
    for (int i = 0; i < s_count; i++) {
        (*s)[i].active = 0;
    }
    *h = (Hunter *)malloc(h_count * sizeof(Hunter));
    for (int i = 0; i < h_count; i++) {
        (*h)[i].active = 0;
    }
}
void player_setup(WINDOW *w, Swallow *p, int map_h, int map_w) {
    int winY, winX;
    getmaxyx(w, winY, winX);
    echo();
    curs_set(1);
    nodelay(w, 0);
    mvwprintw(w, winY / 2, (winX - 16) / 2, "ENTER NICKNAME: ");
    wrefresh(w);
    mvwgetnstr(w, winY / 2, ((winX - 16) / 2) + 16, p->nick, 19);
    noecho();
    curs_set(0);
    werase(w);
    box(w, 0, 0);
    wrefresh(w);

    p->swallowY = map_h / 2.0;
    p->swallowX = map_w / 2.0;
    p->wingposition = 0;
    p->life = 100;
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
        mvwprintw(w, Y / 2 - 2, (X - 20) / 2, "SELECT STARTING LEVEL");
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
        if (ch == '\n' || ch == 10)
            break;
    }
    nodelay(w, 1);
    werase(w);
    box(w, 0, 0);
    return selected;
}
void start_game() {

    if (!load_levels("config.txt")) {
        endwin();
        return;
    }
    WINDOW *window = NULL;
    WINDOW *statswin = NULL;
    if (!create_windows(&window, &statswin, LEVELS[0].map_height, LEVELS[0].map_width)) {
        endwin();
        return;
    }

    show_leaderboard(window);

    int start_lvl = select_level(window);

    int s_count = 50; // have to put a limit of like 50 maybe gonna change later
    int h_count = 10;
    Star *stars = NULL;
    Hunter *hunters = NULL;
    memory_allocation(&stars, s_count, &hunters, h_count);
    Swallow player;
    player_setup(window, &player, LEVELS[0].map_height, LEVELS[0].map_width);
    int **colision_map = alloc_map(LEVELS[0].map_height, LEVELS[0].map_width);
    wrefresh(window);
    wrefresh(statswin);
    refresh();
    game_loop(window, statswin, &player, stars, s_count, hunters, h_count, start_lvl, colision_map);

    free(stars);
    free(LEVELS);
    free(hunters);
    free_map(colision_map, LEVELS[0].map_height);
    delwin(window); // i called newwin so now i need to delete so there is no memory leak
    delwin(statswin);
}
int main() {
    initscr(); // enables ncurses
    init_colors();
    cbreak();    // disables line buffering(you dont need enter after every key)
    noecho();    // when user enters a key it doesnt show up on screen
    curs_set(0); // hides the cursor
    refresh();

    start_game();

    endwin(); // exits ncurses

    return 0;
}
