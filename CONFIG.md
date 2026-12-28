# config.txt

Each line of `config.txt` describes one level: 22 numbers separated by spaces, always in the order
below. The number of lines is the number of levels. "Per frame" means per game frame, about 60 per second.

| # | Name in `LevelConfig` | Meaning |
|---|---|---|
| 1 | `map_height` | Map height in rows, at least 20. Only the value from level 1 sets the window size. |
| 2 | `map_width` | Map width in columns, at least 70. Only the value from level 1 sets the window size. |
| 3 | `time_limit` | Time for the level in seconds, at least 1. |
| 4 | `stars_to_collect` | Stars needed to finish the level, at least 1. |
| 5 | `star_spawn_rate` | A star appears with a chance of 1 in N per frame, at least 1. Lower = more stars. |
| 6 | `hunter_spawn_rate` | Same for hunters, while there are fewer of them than the current limit. |
| 7 | `damage_hit` | HP lost when a hunter hits the bird. The bird starts with 100 HP. |
| 8 | `star_speed_min` | Lowest falling speed of a star, in rows per frame. |
| 9 | `star_speed_max` | Highest falling speed of a star, in rows per frame. |
| 10 | `hunter_speed_min` | Lowest starting speed of a hunter, in cells per frame, before escalation. |
| 11 | `hunter_speed_max` | Highest starting speed of a hunter, before escalation. A dash uses 2x this value. |
| 12 | `hunter_bounces` | How many times a hunter bounces off the walls. It disappears on the next wall hit. |
| 13 | `max_hunters_on_screen` | Hunter limit at the end of the level. It starts 2 lower, but is never below 1. The game has room for 10. |
| 14 | `color_theme` | Color set, 1 to 5. |
| 15 | `hunter_difficulty` | Allowed hunter shapes, 0 to 4: the first N + 2 of 2x2, 3x1, 1x3, 1x2, 2x1, 2x3 (width x height). |
| 16 | `seed` | Seed for `srand`. 0 = use the current time. |
| 17 | `score_star` | Points for a star. |
| 18 | `score_hit` | Points lost when a hunter hits the bird. |
| 19 | `score_lvl_up` | Points for finishing the level. |
| 20 | `esc_time_1` | First escalation, as a part of `time_limit` (0.5 = half of the time): new hunters are 1.2x faster and get 1 more bounce, the hunter limit grows by 1. |
| 21 | `esc_time_2` | Second escalation: new hunters are 1.5x faster and get 2 more bounces, the hunter limit reaches `max_hunters_on_screen`. |
| 22 | `swallow_speed_scale` | Bird speed per speed level (1 to 5), in columns per frame. Vertical speed is half of it. |

The game checks the limits given above for columns 1-6, 14 and 15. If a value is wrong or missing,
it prints the number of the level and does not start.
