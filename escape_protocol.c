/*
 * ============================================================================
 *  THE ESCAPE PROTOCOL - A Logic Puzzle Adventure Game in C
 * ============================================================================
 *  Standard: C99 (Pure Standard C - No External Libraries)
 *  Compatible with: Windows (GCC / MinGW / Code::Blocks), Linux, macOS
 *
 *  Compile with GCC:
 *      gcc -std=c99 -Wall -Wextra escape_protocol.c -o escape_protocol.exe
 *
 *  Description:
 *      Trapped inside the Sector-7 Underground Research Facility, the player
 *      must clear five sequential security rooms (Security Code, The Cipher,
 *      Memory Lock, The Laser Grid, and Master Password) before the facility
 *      lockdown timer expires or lives run out.
 * ============================================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

/* ============================================================================
 *  CONFIGURATION & CONSTANTS
 * ============================================================================ */

/* Set to 0 if running on an older console that does not support ANSI colors */
#define USE_COLORS 1

#if USE_COLORS
    #define CLR_RESET   "\033[0m"
    #define CLR_BOLD    "\033[1m"
    #define CLR_GREEN   "\033[32m"
    #define CLR_CYAN    "\033[36m"
    #define CLR_RED     "\033[31m"
    #define CLR_YELLOW  "\033[33m"
    #define CLR_WHITE   "\033[37m"
    #define CLR_BGREEN  "\033[1;32m"
    #define CLR_BCYAN   "\033[1;36m"
    #define CLR_BRED    "\033[1;31m"
    #define CLR_BYELLOW "\033[1;33m"
#else
    #define CLR_RESET   ""
    #define CLR_BOLD    ""
    #define CLR_GREEN   ""
    #define CLR_CYAN    ""
    #define CLR_RED     ""
    #define CLR_YELLOW  ""
    #define CLR_WHITE   ""
    #define CLR_BGREEN  ""
    #define CLR_BCYAN   ""
    #define CLR_BRED    ""
    #define CLR_BYELLOW ""
#endif

#define MAX_NAME_LEN      32
#define MAX_INPUT_LEN     128
#define MAX_GRID          8
#define MAX_SEQ_LEN       10
#define MAX_HIGHSCORES    10
#define TOTAL_ROOMS       5
#define HIGHSCORE_FILE    "highscores.txt"

/* ============================================================================
 *  DATA STRUCTURES (struct)
 * ============================================================================ */

/* Holds difficulty-dependent game parameters */
typedef struct {
    int level;              /* 1 = Easy, 2 = Medium, 3 = Hard */
    char name[16];          /* Display label */
    int starting_lives;     /* Initial player lives */
    int max_hints;          /* Hints available for the full mission */
    int hint_penalty;       /* Points deducted per hint */
    int time_limit_sec;     /* Facility lockdown countdown in seconds */
    int code_max;           /* Room 1 upper bound for secret code */
    int code_attempts;      /* Room 1 attempts per round */
    int cipher_attempts;    /* Room 2 attempts */
    int cipher_min_shift;   /* Room 2 minimum Caesar shift */
    int cipher_max_shift;   /* Room 2 maximum Caesar shift */
    int memory_rounds;      /* Room 3 total rounds */
    int memory_start_len;   /* Room 3 initial sequence length */
    int memory_view_sec;    /* Room 3 display duration in seconds */
    int grid_size;          /* Room 4 grid dimension (N x N) */
    int laser_percent;      /* Room 4 laser density percentage */
    int wall_percent;       /* Room 4 wall density percentage */
    int master_attempts;    /* Room 5 password attempts */
} DifficultyConfig;

/* Stores clue fragments collected across Rooms 1-4 for Room 5 */
typedef struct {
    char frag1_code[8];     /* Last 2 digits of Room 1 security code */
    char frag2_cipher[8];   /* First 3 letters of Room 2 decoded message */
    char frag3_memory[4];   /* Last digit of Room 3 final sequence */
    char frag4_sector[8];   /* 2-char exit token from Room 4 */
    char master_pass[32];   /* Assembled master password */
} Clues;

/* Stores the active player's state and mission progress */
typedef struct {
    char name[MAX_NAME_LEN];
    int score;
    int lives;
    int hints_left;
    int completed_levels;
    int total_attempts;
    time_t start_time;
} Player;

/* Represents one entry on the persistent leaderboard */
typedef struct {
    char name[MAX_NAME_LEN];
    int score;
    char difficulty[16];
    int levels_cleared;
} HighScore;

/* ============================================================================
 *  FUNCTION PROTOTYPES
 * ============================================================================ */

/* UI & Utility Helpers */
void clear_screen(void);
void pause_for_enter(void);
void wait_seconds(int seconds);
void print_divider(char ch, int width, const char *color);
void print_banner(void);
void print_status_hud(const Player *player, const DifficultyConfig *cfg, int room_num, const char *room_name);
void print_progress_bar(int completed, int total);

/* Safe Input Validation Helpers */
void read_line(char *buffer, int size);
int read_int_in_range(const char *prompt, int min_val, int max_val);
char read_single_char(const char *prompt);
void to_uppercase_str(char *str);
void sanitize_name(char *name);

/* Difficulty & Timer Management */
DifficultyConfig get_difficulty_config(int level);
int select_difficulty_menu(int current_level);
int get_remaining_time(const Player *player, const DifficultyConfig *cfg);
int check_mission_failed(const Player *player, const DifficultyConfig *cfg);

/* Menu & Info Screens */
void show_how_to_play(void);
void show_victory_screen(const Player *player, const DifficultyConfig *cfg, int time_bonus, int life_bonus);
void show_game_over_screen(const Player *player, const DifficultyConfig *cfg, const char *reason);

/* High Score File Handling */
int load_high_scores(HighScore list[], int max_count);
void save_high_score(const Player *player, const DifficultyConfig *cfg);
void view_high_scores(void);

/* Puzzle Helper Functions */
void caesar_encrypt(const char *plain, char *cipher, int shift);
void generate_laser_grid(char grid[MAX_GRID][MAX_GRID], int size, int wall_pct, int laser_pct);
char find_safe_hint_move(char grid[MAX_GRID][MAX_GRID], int size, int start_r, int start_c);
void print_laser_grid(char grid[MAX_GRID][MAX_GRID], int size, int pr, int pc);

/* The Five Game Rooms */
int play_room1_security_code(Player *player, const DifficultyConfig *cfg, Clues *clues);
int play_room2_cipher(Player *player, const DifficultyConfig *cfg, Clues *clues);
int play_room3_memory_lock(Player *player, const DifficultyConfig *cfg, Clues *clues);
int play_room4_laser_grid(Player *player, const DifficultyConfig *cfg, Clues *clues);
int play_room5_master_password(Player *player, const DifficultyConfig *cfg, const Clues *clues);

/* Main Game Loop */
void start_new_game(int difficulty_level);

/* ============================================================================
 *  MAIN ENTRY POINT
 * ============================================================================ */

int main(void) {
    int difficulty_level = 2; /* Default: Medium */
    int choice = 0;

    /* Seed random number generator once at program start */
    srand((unsigned int)time(NULL));

    do {
        DifficultyConfig cfg = get_difficulty_config(difficulty_level);

        clear_screen();
        print_banner();

        printf(CLR_BCYAN "  +--------------------------------------------------------------+\n" CLR_RESET);
        printf(CLR_BCYAN "  |" CLR_RESET "  " CLR_BGREEN "[ SYSTEM INITIALIZED ]" CLR_RESET "      " CLR_BYELLOW "[ MISSION: ESCAPE FACILITY ]" CLR_RESET "  " CLR_BCYAN "|\n" CLR_RESET);
        printf(CLR_BCYAN "  |" CLR_RESET "  Current Clearance Mode: " CLR_BYELLOW "%-10s" CLR_RESET "                          " CLR_BCYAN "|\n" CLR_RESET, cfg.name);
        printf(CLR_BCYAN "  +--------------------------------------------------------------+\n" CLR_RESET);
        printf(CLR_BCYAN "  |" CLR_RESET "                                                              " CLR_BCYAN "|\n" CLR_RESET);
        printf(CLR_BCYAN "  |" CLR_RESET "    " CLR_BGREEN "[1]" CLR_RESET " Start New Game                                       " CLR_BCYAN "|\n" CLR_RESET);
        printf(CLR_BCYAN "  |" CLR_RESET "    " CLR_BGREEN "[2]" CLR_RESET " How to Play                                          " CLR_BCYAN "|\n" CLR_RESET);
        printf(CLR_BCYAN "  |" CLR_RESET "    " CLR_BGREEN "[3]" CLR_RESET " Difficulty Selection                                 " CLR_BCYAN "|\n" CLR_RESET);
        printf(CLR_BCYAN "  |" CLR_RESET "    " CLR_BGREEN "[4]" CLR_RESET " View High Scores                                     " CLR_BCYAN "|\n" CLR_RESET);
        printf(CLR_BCYAN "  |" CLR_RESET "    " CLR_BRED   "[5]" CLR_RESET " Exit Game                                            " CLR_BCYAN "|\n" CLR_RESET);
        printf(CLR_BCYAN "  |" CLR_RESET "                                                              " CLR_BCYAN "|\n" CLR_RESET);
        printf(CLR_BCYAN "  +--------------------------------------------------------------+\n\n" CLR_RESET);

        choice = read_int_in_range("  Select terminal command (1-5): ", 1, 5);

        switch (choice) {
            case 1:
                start_new_game(difficulty_level);
                break;
            case 2:
                show_how_to_play();
                break;
            case 3:
                difficulty_level = select_difficulty_menu(difficulty_level);
                break;
            case 4:
                view_high_scores();
                break;
            case 5:
                clear_screen();
                printf("\n");
                print_divider('=', 66, CLR_CYAN);
                printf(CLR_BGREEN "  [ TERMINAL SESSION CLOSED ] Stay sharp, Operative. Goodbye!\n" CLR_RESET);
                print_divider('=', 66, CLR_CYAN);
                printf("\n");
                break;
            default:
                break;
        }
    } while (choice != 5);

    return 0;
}

/* ============================================================================
 *  UI & UTILITY HELPERS
 * ============================================================================ */

/* Clears the terminal screen portably using ANSI escape codes */
void clear_screen(void) {
#if USE_COLORS
    printf("\033[2J\033[H");
    fflush(stdout);
#else
    for (int i = 0; i < 30; i++) {
        printf("\n");
    }
#endif
}

/* Pauses execution until the user presses Enter */
void pause_for_enter(void) {
    char dummy[MAX_INPUT_LEN];
    printf(CLR_YELLOW "\n  Press [ENTER] to continue..." CLR_RESET);
    fflush(stdout);
    read_line(dummy, sizeof(dummy));
}

/* Portable delay using standard C <time.h> (no OS-specific sleep needed) */
void wait_seconds(int seconds) {
    time_t start = time(NULL);
    while (difftime(time(NULL), start) < (double)seconds) {
        /* Wait until target duration elapses */
    }
}

void print_divider(char ch, int width, const char *color) {
    printf("%s  ", color);
    for (int i = 0; i < width; i++) {
        putchar(ch);
    }
    printf(CLR_RESET "\n");
}

void print_banner(void) {
    printf(CLR_BGREEN);
    printf("  ================================================================\n");
    printf("   _____ _   _ _____   _____ ____   ____    _    ____  _____      \n");
    printf("  |_   _| | | | ____| | ____/ ___| / ___|  / \\  |  _ \\| ____|     \n");
    printf("    | | | |_| |  _|   |  _| \\___ \\| |     / _ \\ | |_) |  _|       \n");
    printf("    | | |  _  | |___  | |___ ___) | |___ / ___ \\|  __/| |___      \n");
    printf("    |_| |_| |_|_____| |_____|____/ \\____/_/   \\_\\_|   |_____|     \n");
    printf("               P R O T O C O L  ::  SECTOR-7 TERMINAL             \n");
    printf("  ================================================================\n");
    printf(CLR_RESET "\n");
}

void print_progress_bar(int completed, int total) {
    printf("  Progress: [");
    for (int i = 0; i < total; i++) {
        if (i < completed) {
            printf(CLR_BGREEN "####" CLR_RESET);
        } else {
            printf(CLR_WHITE "----" CLR_RESET);
        }
        if (i < total - 1) {
            printf("|");
        }
    }
    printf("] (%d/%d Rooms)\n", completed, total);
}

/* Displays consistent facility HUD at the top of every room */
void print_status_hud(const Player *player, const DifficultyConfig *cfg, int room_num, const char *room_name) {
    int rem_sec = get_remaining_time(player, cfg);
    int mins = rem_sec / 60;
    int secs = rem_sec % 60;
    const char *time_clr = (rem_sec <= 60) ? CLR_BRED : CLR_BYELLOW;
    const char *life_clr = (player->lives <= 1) ? CLR_BRED : CLR_BGREEN;

    print_divider('=', 66, CLR_CYAN);
    printf(CLR_BCYAN "  SECTOR-7 SECURITY TERMINAL" CLR_RESET " | "
           CLR_BYELLOW "ROOM %d/%d: %s\n" CLR_RESET,
           room_num, TOTAL_ROOMS, room_name);
    print_divider('-', 66, CLR_CYAN);

    printf("  Agent: " CLR_BGREEN "%-14s" CLR_RESET
           " | Mode: " CLR_CYAN "%-6s" CLR_RESET
           " | Score: " CLR_BYELLOW "%-5d" CLR_RESET "\n",
           player->name, cfg->name, player->score);

    printf("  Lives: %s%d" CLR_RESET
           "              | Hints: " CLR_CYAN "%-5d" CLR_RESET
           " | Lockdown: %s%02d:%02d" CLR_RESET "\n",
           life_clr, player->lives, player->hints_left, time_clr, mins, secs);

    print_progress_bar(player->completed_levels, TOTAL_ROOMS);
    print_divider('=', 66, CLR_CYAN);
}

/* ============================================================================
 *  SAFE INPUT VALIDATION HELPERS
 * ============================================================================ */

/* Reads a line safely using fgets and trims trailing newline */
void read_line(char *buffer, int size) {
    if (fgets(buffer, size, stdin) == NULL) {
        buffer[0] = '\0';
        return;
    }

    size_t len = strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\n') {
        buffer[len - 1] = '\0';
    } else {
        /* Clear excess characters left in stdin buffer */
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
            /* discard */
        }
    }

    /* Also trim trailing carriage return if present (Windows CRLF) */
    len = strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\r') {
        buffer[len - 1] = '\0';
    }
}

/* Prompts until a valid integer within [min_val, max_val] is entered */
int read_int_in_range(const char *prompt, int min_val, int max_val) {
    char line[MAX_INPUT_LEN];
    char *endptr = NULL;
    long val = 0;

    while (1) {
        printf("%s", prompt);
        fflush(stdout);
        read_line(line, sizeof(line));

        if (line[0] == '\0') {
            printf(CLR_RED "  [ INPUT ERROR ] Empty input. Enter a number (%d-%d).\n" CLR_RESET,
                   min_val, max_val);
            continue;
        }

        val = strtol(line, &endptr, 10);
        while (*endptr != '\0' && isspace((unsigned char)*endptr)) {
            endptr++;
        }

        if (*endptr != '\0' || val < min_val || val > max_val) {
            printf(CLR_RED "  [ INPUT ERROR ] Invalid entry. Enter an integer from %d to %d.\n" CLR_RESET,
                   min_val, max_val);
            continue;
        }

        return (int)val;
    }
}

/* Reads the first non-whitespace character in uppercase */
char read_single_char(const char *prompt) {
    char line[MAX_INPUT_LEN];
    printf("%s", prompt);
    fflush(stdout);
    read_line(line, sizeof(line));

    for (int i = 0; line[i] != '\0'; i++) {
        if (!isspace((unsigned char)line[i])) {
            return (char)toupper((unsigned char)line[i]);
        }
    }
    return '\0';
}

/* Converts an entire C string to uppercase in place */
void to_uppercase_str(char *str) {
    for (int i = 0; str[i] != '\0'; i++) {
        str[i] = (char)toupper((unsigned char)str[i]);
    }
}

/* Keeps agent names safe for file saving (replaces spaces with underscores) */
void sanitize_name(char *name) {
    int j = 0;
    for (int i = 0; name[i] != '\0' && j < MAX_NAME_LEN - 1; i++) {
        unsigned char c = (unsigned char)name[i];
        if (isalnum(c) || c == '_' || c == '-') {
            name[j++] = (char)c;
        } else if (c == ' ') {
            name[j++] = '_';
        }
    }
    name[j] = '\0';
    if (j == 0) {
        strcpy(name, "Agent_007");
    }
}

/* ============================================================================
 *  DIFFICULTY & TIMER MANAGEMENT
 * ============================================================================ */

DifficultyConfig get_difficulty_config(int level) {
    DifficultyConfig cfg;
    memset(&cfg, 0, sizeof(cfg));

    switch (level) {
        case 1: /* EASY */
            cfg.level = 1;
            strcpy(cfg.name, "EASY");
            cfg.starting_lives = 5;
            cfg.max_hints = 5;
            cfg.hint_penalty = 25;
            cfg.time_limit_sec = 600;
            cfg.code_max = 50;
            cfg.code_attempts = 8;
            cfg.cipher_attempts = 5;
            cfg.cipher_min_shift = 1;
            cfg.cipher_max_shift = 4;
            cfg.memory_rounds = 2;
            cfg.memory_start_len = 4;
            cfg.memory_view_sec = 3;
            cfg.grid_size = 6;
            cfg.laser_percent = 22;
            cfg.wall_percent = 18;
            cfg.master_attempts = 5;
            break;

        case 3: /* HARD */
            cfg.level = 3;
            strcpy(cfg.name, "HARD");
            cfg.starting_lives = 3;
            cfg.max_hints = 2;
            cfg.hint_penalty = 60;
            cfg.time_limit_sec = 360;
            cfg.code_max = 200;
            cfg.code_attempts = 6;
            cfg.cipher_attempts = 3;
            cfg.cipher_min_shift = 5;
            cfg.cipher_max_shift = 13;
            cfg.memory_rounds = 3;
            cfg.memory_start_len = 5;
            cfg.memory_view_sec = 2;
            cfg.grid_size = 8;
            cfg.laser_percent = 36;
            cfg.wall_percent = 22;
            cfg.master_attempts = 3;
            break;

        case 2: /* MEDIUM (default) */
        default:
            cfg.level = 2;
            strcpy(cfg.name, "MEDIUM");
            cfg.starting_lives = 4;
            cfg.max_hints = 3;
            cfg.hint_penalty = 40;
            cfg.time_limit_sec = 480;
            cfg.code_max = 100;
            cfg.code_attempts = 7;
            cfg.cipher_attempts = 4;
            cfg.cipher_min_shift = 3;
            cfg.cipher_max_shift = 9;
            cfg.memory_rounds = 3;
            cfg.memory_start_len = 4;
            cfg.memory_view_sec = 3;
            cfg.grid_size = 7;
            cfg.laser_percent = 28;
            cfg.wall_percent = 20;
            cfg.master_attempts = 4;
            break;
    }

    return cfg;
}

int select_difficulty_menu(int current_level) {
    clear_screen();
    print_divider('=', 66, CLR_CYAN);
    printf(CLR_BCYAN "  DIFFICULTY SELECTION  ::  FACILITY SECURITY LEVEL\n" CLR_RESET);
    print_divider('=', 66, CLR_CYAN);
    printf("\n");
    printf(CLR_BGREEN "  [1] EASY   " CLR_RESET "- 5 Lives | 5 Hints (-25 pts) | 10:00 Timer | 6x6 Grid\n");
    printf("               Code 1-50, gentle Caesar shifts, 2 memory rounds.\n\n");
    printf(CLR_BYELLOW "  [2] MEDIUM " CLR_RESET "- 4 Lives | 3 Hints (-40 pts) | 08:00 Timer | 7x7 Grid\n");
    printf("               Code 1-100, mid Caesar shifts, 3 memory rounds.\n\n");
    printf(CLR_BRED "  [3] HARD   " CLR_RESET "- 3 Lives | 2 Hints (-60 pts) | 06:00 Timer | 8x8 Grid\n");
    printf("               Code 1-200, hidden Caesar shifts, fast memory rounds.\n\n");
    printf("  Current selection: %d\n\n", current_level);

    int chosen = read_int_in_range("  Choose difficulty (1-3): ", 1, 3);
    DifficultyConfig cfg = get_difficulty_config(chosen);
    printf(CLR_BGREEN "\n  [ UPDATED ] Security clearance set to %s.\n" CLR_RESET, cfg.name);
    pause_for_enter();
    return chosen;
}

int get_remaining_time(const Player *player, const DifficultyConfig *cfg) {
    int elapsed = (int)difftime(time(NULL), player->start_time);
    int remaining = cfg->time_limit_sec - elapsed;
    return (remaining > 0) ? remaining : 0;
}

int check_mission_failed(const Player *player, const DifficultyConfig *cfg) {
    if (player->lives <= 0) {
        return 1; /* Out of lives */
    }
    if (get_remaining_time(player, cfg) <= 0) {
        return 2; /* Lockdown timer expired */
    }
    return 0;
}

/* ============================================================================
 *  MENU & INFO SCREENS
 * ============================================================================ */

void show_how_to_play(void) {
    clear_screen();
    print_divider('=', 66, CLR_CYAN);
    printf(CLR_BCYAN "  MISSION BRIEFING  ::  HOW TO PLAY THE ESCAPE PROTOCOL\n" CLR_RESET);
    print_divider('=', 66, CLR_CYAN);
    printf("\n");
    printf(CLR_BYELLOW "  STORYLINE:\n" CLR_RESET);
    printf("  You are trapped inside Sector-7, an automated underground\n");
    printf("  research facility. A containment lockdown has been triggered.\n");
    printf("  Clear all 5 security rooms in sequence before time runs out!\n\n");

    printf(CLR_BYELLOW "  THE FIVE SECURITY ROOMS:\n" CLR_RESET);
    printf(CLR_BGREEN "  1. Security Code   " CLR_RESET ": Deduce the secret number using HIGHER/LOWER hints.\n");
    printf(CLR_BGREEN "  2. The Cipher      " CLR_RESET ": Decode a Caesar-shifted secret word.\n");
    printf(CLR_BGREEN "  3. Memory Lock     " CLR_RESET ": Memorize and reproduce growing number sequences.\n");
    printf(CLR_BGREEN "  4. The Laser Grid  " CLR_RESET ": Navigate P -> E using W/A/S/D; avoid lasers (X).\n");
    printf(CLR_BGREEN "  5. Master Password " CLR_RESET ": Combine the 4 clue fragments from Rooms 1-4.\n\n");

    printf(CLR_BYELLOW "  SCORING & SURVIVAL:\n" CLR_RESET);
    printf("  - Clearing each room awards base points + efficiency bonuses.\n");
    printf("  - Remaining lives and remaining lockdown seconds add final bonus.\n");
    printf("  - Hints are available in every room but reduce your score.\n");
    printf("  - Record each Clue Fragment shown after Rooms 1-4 for Room 5!\n");
    pause_for_enter();
}

void show_victory_screen(const Player *player, const DifficultyConfig *cfg, int time_bonus, int life_bonus) {
    clear_screen();
    printf(CLR_BGREEN);
    printf("  ================================================================\n");
    printf("    __     _____ ____ _____ ___  ______   __\n");
    printf("    \\ \\   / /_ _/ ___|_   _/ _ \\|  _ \\ \\ / /\n");
    printf("     \\ \\ / / | | |     | || | | | |_) \\ V / \n");
    printf("      \\ V /  | | |___  | || |_| |  _ < | |  \n");
    printf("       \\_/  |___\\____| |_| \\___/|_| \\_\\|_|  \n");
    printf("        [ ACCESS GRANTED :: FACILITY ESCAPE COMPLETE ]\n");
    printf("  ================================================================\n" CLR_RESET);
    printf("\n");
    printf("  The blast doors slide open and fresh night air rushes in.\n");
    printf("  You have outsmarted every layer of Sector-7 security!\n\n");
    print_divider('-', 66, CLR_CYAN);
    printf("  Operative Name     : " CLR_BGREEN "%s\n" CLR_RESET, player->name);
    printf("  Difficulty Mode    : " CLR_CYAN   "%s\n" CLR_RESET, cfg->name);
    printf("  Rooms Cleared      : " CLR_BGREEN "%d / %d\n" CLR_RESET, player->completed_levels, TOTAL_ROOMS);
    printf("  Lives Remaining    : " CLR_BGREEN "%d (+%d pts)\n" CLR_RESET, player->lives, life_bonus);
    printf("  Time Bonus         : " CLR_BYELLOW "+%d pts\n" CLR_RESET, time_bonus);
    printf("  Total Attempts     : %d\n", player->total_attempts);
    printf("  FINAL SCORE        : " CLR_BYELLOW "%d\n" CLR_RESET, player->score);
    print_divider('-', 66, CLR_CYAN);
    printf(CLR_BGREEN "  [ LEADERBOARD UPDATED ] Score saved to %s\n" CLR_RESET, HIGHSCORE_FILE);
}

void show_game_over_screen(const Player *player, const DifficultyConfig *cfg, const char *reason) {
    clear_screen();
    printf(CLR_BRED);
    printf("  ================================================================\n");
    printf("    ____    _    __  __ _____    _____     _______ ____  \n");
    printf("   / ___|  / \\  |  \\/  | ____|  / _ \\ \\   / / ____|  _ \\ \n");
    printf("  | |  _  / _ \\ | |\\/| |  _|   | | | \\ \\ / /|  _| | |_) |\n");
    printf("  | |_| |/ ___ \\| |  | | |___  | |_| |\\ V / | |___|  _ < \n");
    printf("   \\____/_/   \\_\\_|  |_|_____|  \\___/  \\_/  |_____|_| \\_\\\n");
    printf("            [ SECURITY BREACH CONTAINED :: ACCESS DENIED ]\n");
    printf("  ================================================================\n" CLR_RESET);
    printf("\n");
    printf(CLR_BRED "  Failure Cause      : %s\n\n" CLR_RESET, reason);
    print_divider('-', 66, CLR_RED);
    printf("  Operative Name     : %s\n", player->name);
    printf("  Difficulty Mode    : %s\n", cfg->name);
    printf("  Rooms Cleared      : %d / %d\n", player->completed_levels, TOTAL_ROOMS);
    printf("  Final Score        : %d\n", player->score);
    print_divider('-', 66, CLR_RED);
}

/* ============================================================================
 *  HIGH SCORE FILE HANDLING (fopen, fprintf, fscanf, fclose)
 * ============================================================================ */

int load_high_scores(HighScore list[], int max_count) {
    FILE *fp = fopen(HIGHSCORE_FILE, "r");
    int count = 0;

    if (fp == NULL) {
        return 0; /* File does not exist yet */
    }

    while (count < max_count &&
           fscanf(fp, "%31s %d %15s %d",
                  list[count].name,
                  &list[count].score,
                  list[count].difficulty,
                  &list[count].levels_cleared) == 4) {
        count++;
    }

    fclose(fp);
    return count;
}

void save_high_score(const Player *player, const DifficultyConfig *cfg) {
    HighScore list[MAX_HIGHSCORES + 1];
    int count = load_high_scores(list, MAX_HIGHSCORES);

    /* Append new entry */
    strncpy(list[count].name, player->name, MAX_NAME_LEN - 1);
    list[count].name[MAX_NAME_LEN - 1] = '\0';
    list[count].score = player->score;
    strncpy(list[count].difficulty, cfg->name, 15);
    list[count].difficulty[15] = '\0';
    list[count].levels_cleared = player->completed_levels;
    count++;

    /* Sort descending by score using nested loops (Bubble Sort) */
    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < count - i - 1; j++) {
            if (list[j].score < list[j + 1].score) {
                HighScore temp = list[j];
                list[j] = list[j + 1];
                list[j + 1] = temp;
            }
        }
    }

    if (count > MAX_HIGHSCORES) {
        count = MAX_HIGHSCORES;
    }

    FILE *fp = fopen(HIGHSCORE_FILE, "w");
    if (fp == NULL) {
        printf(CLR_RED "  [ WARNING ] Unable to write to %s.\n" CLR_RESET, HIGHSCORE_FILE);
        return;
    }

    for (int i = 0; i < count; i++) {
        fprintf(fp, "%s %d %s %d\n",
                list[i].name,
                list[i].score,
                list[i].difficulty,
                list[i].levels_cleared);
    }

    fclose(fp);
}

void view_high_scores(void) {
    HighScore list[MAX_HIGHSCORES];
    int count = load_high_scores(list, MAX_HIGHSCORES);

    clear_screen();
    print_divider('=', 66, CLR_CYAN);
    printf(CLR_BCYAN "  SECTOR-7 HALL OF OPERATIVES  ::  HIGH SCORES\n" CLR_RESET);
    print_divider('=', 66, CLR_CYAN);
    printf("\n");

    if (count == 0) {
        printf(CLR_YELLOW "  No mission records found yet. Complete a game to set a record!\n" CLR_RESET);
    } else {
        printf(CLR_BYELLOW "  %-4s  %-18s  %-8s  %-10s  %-8s\n" CLR_RESET,
               "RANK", "OPERATIVE", "SCORE", "DIFFICULTY", "ROOMS");
        print_divider('-', 66, CLR_CYAN);

        for (int i = 0; i < count; i++) {
            printf("  #%-3d  %-18s  %-8d  %-10s  %d/%d\n",
                   i + 1,
                   list[i].name,
                   list[i].score,
                   list[i].difficulty,
                   list[i].levels_cleared,
                   TOTAL_ROOMS);
        }
    }

    pause_for_enter();
}

/* ============================================================================
 *  PUZZLE HELPER FUNCTIONS
 * ============================================================================ */

/* Encrypts an uppercase word/phrase using a Caesar shift */
void caesar_encrypt(const char *plain, char *cipher, int shift) {
    int i = 0;
    for (i = 0; plain[i] != '\0'; i++) {
        char c = plain[i];
        if (c >= 'A' && c <= 'Z') {
            cipher[i] = (char)('A' + ((c - 'A' + shift) % 26));
        } else {
            cipher[i] = c;
        }
    }
    cipher[i] = '\0';
}

/*
 * Generates a randomized 2D laser grid guaranteed to have a valid route
 * from (0, 0) to (size-1, size-1).
 */
void generate_laser_grid(char grid[MAX_GRID][MAX_GRID], int size, int wall_pct, int laser_pct) {
    int safe_path[MAX_GRID][MAX_GRID];

    /* Initialize grid to empty floor and clear safe_path marker */
    for (int r = 0; r < size; r++) {
        for (int c = 0; c < size; c++) {
            grid[r][c] = '.';
            safe_path[r][c] = 0;
        }
    }

    /* Step 1: Carve a random monotone path from (0,0) to (size-1, size-1) */
    int r = 0, c = 0;
    safe_path[r][c] = 1;
    while (r < size - 1 || c < size - 1) {
        if (r == size - 1) {
            c++;
        } else if (c == size - 1) {
            r++;
        } else {
            if (rand() % 2 == 0) {
                r++;
            } else {
                c++;
            }
        }
        safe_path[r][c] = 1;
    }

    /* Step 2: Populate non-path cells with walls (#) and lasers (X) */
    for (int i = 0; i < size; i++) {
        for (int j = 0; j < size; j++) {
            if (!safe_path[i][j]) {
                int roll = rand() % 100;
                if (roll < wall_pct) {
                    grid[i][j] = '#';
                } else if (roll < wall_pct + laser_pct) {
                    grid[i][j] = 'X';
                } else {
                    grid[i][j] = '.';
                }
            }
        }
    }

    grid[0][0] = 'S';
    grid[size - 1][size - 1] = 'E';
}

/*
 * Uses Breadth-First Search (BFS) from the exit back to the player's position
 * to find a guaranteed next safe direction ('W', 'A', 'S', or 'D').
 */
char find_safe_hint_move(char grid[MAX_GRID][MAX_GRID], int size, int start_r, int start_c) {
    int dist[MAX_GRID][MAX_GRID];
    int q_r[MAX_GRID * MAX_GRID];
    int q_c[MAX_GRID * MAX_GRID];
    int head = 0, tail = 0;

    for (int r = 0; r < size; r++) {
        for (int c = 0; c < size; c++) {
            dist[r][c] = -1;
        }
    }

    /* Start BFS from the Exit (size-1, size-1) */
    dist[size - 1][size - 1] = 0;
    q_r[tail] = size - 1;
    q_c[tail] = size - 1;
    tail++;

    int dr[4] = {-1, 1, 0, 0};
    int dc[4] = {0, 0, -1, 1};

    while (head < tail) {
        int cr = q_r[head];
        int cc = q_c[head];
        head++;

        for (int d = 0; d < 4; d++) {
            int nr = cr + dr[d];
            int nc = cc + dc[d];
            if (nr >= 0 && nr < size && nc >= 0 && nc < size &&
                dist[nr][nc] == -1 && grid[nr][nc] != '#' && grid[nr][nc] != 'X') {
                dist[nr][nc] = dist[cr][cc] + 1;
                q_r[tail] = nr;
                q_c[tail] = nc;
                tail++;
            }
        }
    }

    /* Pick neighbor of player with smallest distance to Exit */
    char dirs[4] = {'W', 'S', 'A', 'D'};
    int best_dist = 9999;
    char best_move = '?';

    for (int d = 0; d < 4; d++) {
        int nr = start_r + dr[d];
        int nc = start_c + dc[d];
        if (nr >= 0 && nr < size && nc >= 0 && nc < size &&
            dist[nr][nc] != -1 && dist[nr][nc] < best_dist) {
            best_dist = dist[nr][nc];
            best_move = dirs[d];
        }
    }

    return best_move;
}

void print_laser_grid(char grid[MAX_GRID][MAX_GRID], int size, int pr, int pc) {
    printf("\n    ");
    for (int c = 0; c < size; c++) {
        printf(" %d ", c + 1);
    }
    printf("\n    +");
    for (int c = 0; c < size; c++) {
        printf("---");
    }
    printf("+\n");

    for (int r = 0; r < size; r++) {
        printf("  %d |", r + 1);
        for (int c = 0; c < size; c++) {
            if (r == pr && c == pc) {
                printf(CLR_BGREEN " P " CLR_RESET);
            } else if (grid[r][c] == 'E') {
                printf(CLR_BYELLOW " E " CLR_RESET);
            } else if (grid[r][c] == 'X') {
                printf(CLR_BRED " X " CLR_RESET);
            } else if (grid[r][c] == '#') {
                printf(CLR_CYAN " # " CLR_RESET);
            } else {
                printf(" . ");
            }
        }
        printf("|\n");
    }

    printf("    +");
    for (int c = 0; c < size; c++) {
        printf("---");
    }
    printf("+\n");
    printf("  Legend: " CLR_BGREEN "P" CLR_RESET "=You  "
           CLR_BYELLOW "E" CLR_RESET "=Exit  "
           CLR_BRED "X" CLR_RESET "=Laser  "
           CLR_CYAN "#" CLR_RESET "=Wall  .=Safe\n");
}

/* ============================================================================
 *  ROOM 1: SECURITY CODE
 * ============================================================================ */

int play_room1_security_code(Player *player, const DifficultyConfig *cfg, Clues *clues) {
    while (check_mission_failed(player, cfg) == 0) {
        int secret = (rand() % cfg->code_max) + 1;
        int attempts_left = cfg->code_attempts;
        int hint_used_here = 0;

        clear_screen();
        print_status_hud(player, cfg, 1, "SECURITY CODE");
        printf("\n  " CLR_BYELLOW "[ STORY ]" CLR_RESET " The vault bulkhead is sealed by a digital keypad.\n");
        printf("  Crack the secret security code between 1 and %d.\n", cfg->code_max);
        printf("  Initial Scanner Clue: The code is an " CLR_BCYAN "%s" CLR_RESET " number.\n",
               (secret % 2 == 0) ? "EVEN" : "ODD");
        printf("  Enter " CLR_YELLOW "0" CLR_RESET " at any prompt to use a HINT (-%d pts).\n\n",
               cfg->hint_penalty);

        while (attempts_left > 0 && check_mission_failed(player, cfg) == 0) {
            printf("  Attempts remaining: " CLR_BYELLOW "%d" CLR_RESET "\n", attempts_left);
            int guess = read_int_in_range("  Enter security code (or 0 for Hint): ", 0, cfg->code_max);

            if (guess == 0) {
                if (player->hints_left <= 0) {
                    printf(CLR_RED "  [ SYSTEM ] No hints remaining!\n\n" CLR_RESET);
                } else if (hint_used_here) {
                    printf(CLR_YELLOW "  [ SYSTEM ] You already used a scanner hint for this lock.\n\n" CLR_RESET);
                } else {
                    player->hints_left--;
                    player->score = (player->score > cfg->hint_penalty) ? (player->score - cfg->hint_penalty) : 0;
                    hint_used_here = 1;

                    int low_bound = (secret - 10 > 1) ? (secret - 10) : 1;
                    int high_bound = (secret + 10 < cfg->code_max) ? (secret + 10) : cfg->code_max;
                    printf(CLR_BCYAN "  [ HINT ] Code is between %d and %d (last digit: %d).\n\n" CLR_RESET,
                           low_bound, high_bound, secret % 10);
                }
                continue;
            }

            player->total_attempts++;
            attempts_left--;

            if (guess == secret) {
                int gained = 150 + (attempts_left * 20);
                player->score += gained;
                player->completed_levels = 1;
                snprintf(clues->frag1_code, sizeof(clues->frag1_code), "%02d", secret % 100);

                printf(CLR_BGREEN "\n  [ ACCESS GRANTED ] Security code %d verified! (+%d pts)\n" CLR_RESET,
                       secret, gained);
                printf(CLR_BYELLOW "  [ CLUE FRAGMENT #1 ] Recorded for Room 5: %s\n" CLR_RESET,
                       clues->frag1_code);
                pause_for_enter();
                return 1;
            } else if (guess < secret) {
                printf(CLR_YELLOW "  [ FEEDBACK ] Too LOW! Try a HIGHER number.\n\n" CLR_RESET);
            } else {
                printf(CLR_YELLOW "  [ FEEDBACK ] Too HIGH! Try a LOWER number.\n\n" CLR_RESET);
            }
        }

        if (check_mission_failed(player, cfg) != 0) {
            return 0;
        }

        /* Out of attempts: lose 1 life and regenerate code */
        player->lives--;
        printf(CLR_BRED "\n  [ SECURITY ALARM ] Keypad locked! Secret code was %d.\n" CLR_RESET, secret);
        printf(CLR_BRED "  You lost 1 life. Lives left: %d\n" CLR_RESET, player->lives);
        pause_for_enter();
    }

    return 0;
}

/* ============================================================================
 *  ROOM 2: THE CIPHER (CAESAR CIPHER)
 * ============================================================================ */

int play_room2_cipher(Player *player, const DifficultyConfig *cfg, Clues *clues) {
    const char *easy_words[]   = {"VAULT", "LASER", "ALPHA", "CYBER", "NEXUS"};
    const char *medium_words[] = {"PROTOCOL", "REACTOR", "SECURITY", "QUANTUM", "TERMINAL"};
    const char *hard_words[]   = {"LOCKDOWN", "MAINFRAME", "BLACKSITE", "OVERRIDER", "LABYRINTH"};
    const int pool_size = 5;

    while (check_mission_failed(player, cfg) == 0) {
        const char *target = NULL;
        int idx = rand() % pool_size;
        if (cfg->level == 1) {
            target = easy_words[idx];
        } else if (cfg->level == 2) {
            target = medium_words[idx];
        } else {
            target = hard_words[idx];
        }

        int shift_range = cfg->cipher_max_shift - cfg->cipher_min_shift + 1;
        int shift = cfg->cipher_min_shift + (rand() % shift_range);

        char encrypted[64];
        caesar_encrypt(target, encrypted, shift);

        int attempts_left = cfg->cipher_attempts;
        int hint_stage = 0;

        clear_screen();
        print_status_hud(player, cfg, 2, "THE CIPHER");
        printf("\n  " CLR_BYELLOW "[ STORY ]" CLR_RESET " An encrypted terminal blocks the data corridor.\n");
        printf("  Decode the Caesar Cipher by shifting each letter BACKWARD.\n");
        printf("  Example: With shift +2, 'C' decodes to 'A', 'D' decodes to 'B'.\n\n");

        printf(CLR_BCYAN "  ENCRYPTED MESSAGE : %s\n" CLR_RESET, encrypted);
        if (cfg->level == 1) {
            printf(CLR_BGREEN "  INTERCEPTED SHIFT : +%d (shift each letter back by %d)\n" CLR_RESET,
                   shift, shift);
        } else if (cfg->level == 2) {
            printf(CLR_BYELLOW "  INTERCEPTED SHIFT : +%d\n" CLR_RESET, shift);
        } else {
            printf(CLR_BRED "  INTERCEPTED SHIFT : [REDACTED - between +%d and +%d]\n" CLR_RESET,
                   cfg->cipher_min_shift, cfg->cipher_max_shift);
        }
        printf("  Type " CLR_YELLOW "HINT" CLR_RESET " to request decryption assistance (-%d pts).\n\n",
               cfg->hint_penalty);

        while (attempts_left > 0 && check_mission_failed(player, cfg) == 0) {
            char answer[MAX_INPUT_LEN];
            printf("  Attempts remaining: " CLR_BYELLOW "%d" CLR_RESET "\n", attempts_left);
            printf("  Enter decoded word (or HINT): ");
            fflush(stdout);
            read_line(answer, sizeof(answer));
            to_uppercase_str(answer);

            if (answer[0] == '\0') {
                printf(CLR_RED "  [ INPUT ERROR ] Please type a word.\n\n" CLR_RESET);
                continue;
            }

            if (strcmp(answer, "HINT") == 0) {
                if (player->hints_left <= 0) {
                    printf(CLR_RED "  [ SYSTEM ] No hints remaining!\n\n" CLR_RESET);
                } else {
                    player->hints_left--;
                    player->score = (player->score > cfg->hint_penalty) ? (player->score - cfg->hint_penalty) : 0;
                    hint_stage++;
                    if (cfg->level == 3 && hint_stage == 1) {
                        printf(CLR_BCYAN "  [ HINT ] Exact Caesar shift is +%d.\n\n" CLR_RESET, shift);
                    } else {
                        size_t len = strlen(target);
                        printf(CLR_BCYAN "  [ HINT ] Starts with '%c', ends with '%c', length %lu.\n\n" CLR_RESET,
                               target[0], target[len - 1], (unsigned long)len);
                    }
                }
                continue;
            }

            player->total_attempts++;
            attempts_left--;

            if (strcmp(answer, target) == 0) {
                int gained = 200 + (attempts_left * 25);
                player->score += gained;
                player->completed_levels = 2;

                strncpy(clues->frag2_cipher, target, 3);
                clues->frag2_cipher[3] = '\0';

                printf(CLR_BGREEN "\n  [ DECRYPTION SUCCESS ] Message verified: %s (+%d pts)\n" CLR_RESET,
                       target, gained);
                printf(CLR_BYELLOW "  [ CLUE FRAGMENT #2 ] Recorded for Room 5: %s\n" CLR_RESET,
                       clues->frag2_cipher);
                pause_for_enter();
                return 1;
            } else {
                printf(CLR_RED "  [ ACCESS DENIED ] Incorrect decryption. Try again.\n\n" CLR_RESET);
            }
        }

        if (check_mission_failed(player, cfg) != 0) {
            return 0;
        }

        player->lives--;
        printf(CLR_BRED "\n  [ CIPHER LOCKOUT ] Correct word was: %s\n" CLR_RESET, target);
        printf(CLR_BRED "  You lost 1 life. Lives left: %d\n" CLR_RESET, player->lives);
        pause_for_enter();
    }

    return 0;
}

/* ============================================================================
 *  ROOM 3: MEMORY LOCK
 * ============================================================================ */

int play_room3_memory_lock(Player *player, const DifficultyConfig *cfg, Clues *clues) {
    int current_round = 1;
    int last_digit = 0;

    while (current_round <= cfg->memory_rounds && check_mission_failed(player, cfg) == 0) {
        int seq_len = cfg->memory_start_len + (current_round - 1);
        if (seq_len > MAX_SEQ_LEN) {
            seq_len = MAX_SEQ_LEN;
        }

        int seq[MAX_SEQ_LEN];
        char expected[MAX_SEQ_LEN + 1];

        for (int i = 0; i < seq_len; i++) {
            seq[i] = rand() % 10;
            expected[i] = (char)('0' + seq[i]);
        }
        expected[seq_len] = '\0';

        int round_cleared = 0;
        while (!round_cleared && check_mission_failed(player, cfg) == 0) {
            clear_screen();
            print_status_hud(player, cfg, 3, "MEMORY LOCK");
            printf("\n  " CLR_BYELLOW "[ STORY ]" CLR_RESET " Biometric memory lock active (Round %d of %d).\n",
                   current_round, cfg->memory_rounds);
            printf("  Memorize the %d-digit sequence below. It will vanish in %d seconds!\n\n",
                   seq_len, cfg->memory_view_sec);

            printf("  +--------------------------------------+\n");
            printf("  |   SEQUENCE:  " CLR_BGREEN);
            for (int i = 0; i < seq_len; i++) {
                printf("%d ", seq[i]);
            }
            printf(CLR_RESET "\n");
            printf("  +--------------------------------------+\n");
            fflush(stdout);

            wait_seconds(cfg->memory_view_sec);

            clear_screen();
            print_status_hud(player, cfg, 3, "MEMORY LOCK");
            printf("\n  [ SEQUENCE HIDDEN ] Round %d of %d (%d digits)\n",
                   current_round, cfg->memory_rounds, seq_len);
            printf("  Enter the digits together (e.g., 4829) or type " CLR_YELLOW "H" CLR_RESET " to peek again (-%d pts).\n\n",
                   cfg->hint_penalty);

            char input[MAX_INPUT_LEN];
            printf("  Enter sequence: ");
            fflush(stdout);
            read_line(input, sizeof(input));
            to_uppercase_str(input);

            if (strcmp(input, "H") == 0 || strcmp(input, "HINT") == 0) {
                if (player->hints_left <= 0) {
                    printf(CLR_RED "  [ SYSTEM ] No hints remaining!\n" CLR_RESET);
                    pause_for_enter();
                } else {
                    player->hints_left--;
                    player->score = (player->score > cfg->hint_penalty) ? (player->score - cfg->hint_penalty) : 0;
                    printf(CLR_BCYAN "  [ HINT ] Re-displaying sequence...\n" CLR_RESET);
                    wait_seconds(1);
                }
                continue;
            }

            /* Strip spaces if the user typed spaces between digits */
            char cleaned[MAX_INPUT_LEN];
            int k = 0;
            for (int i = 0; input[i] != '\0' && k < MAX_INPUT_LEN - 1; i++) {
                if (!isspace((unsigned char)input[i])) {
                    cleaned[k++] = input[i];
                }
            }
            cleaned[k] = '\0';

            player->total_attempts++;

            if (strcmp(cleaned, expected) == 0) {
                int gained = 80 + (seq_len * 15);
                player->score += gained;
                last_digit = seq[seq_len - 1];
                round_cleared = 1;
                printf(CLR_BGREEN "\n  [ ROUND %d CLEARED ] Sequence matched! (+%d pts)\n" CLR_RESET,
                       current_round, gained);
                pause_for_enter();
                current_round++;
            } else {
                player->lives--;
                printf(CLR_BRED "\n  [ MEMORY MISMATCH ] Expected %s, entered %s.\n" CLR_RESET,
                       expected, (cleaned[0] != '\0') ? cleaned : "(empty)");
                printf(CLR_BRED "  Neural shock! Lost 1 life. Lives left: %d\n" CLR_RESET,
                       player->lives);
                pause_for_enter();
                /* Break inner loop to generate a fresh sequence for the same round */
                break;
            }
        }
    }

    if (current_round > cfg->memory_rounds) {
        player->completed_levels = 3;
        snprintf(clues->frag3_memory, sizeof(clues->frag3_memory), "%d", last_digit);
        printf(CLR_BGREEN "\n  [ ROOM 3 UNLOCKED ] Memory Lock bypassed!\n" CLR_RESET);
        printf(CLR_BYELLOW "  [ CLUE FRAGMENT #3 ] Recorded for Room 5: %s\n" CLR_RESET,
               clues->frag3_memory);
        pause_for_enter();
        return 1;
    }

    return 0;
}

/* ============================================================================
 *  ROOM 4: THE LASER GRID (2D ARRAY NAVIGATION)
 * ============================================================================ */

int play_room4_laser_grid(Player *player, const DifficultyConfig *cfg, Clues *clues) {
    char grid[MAX_GRID][MAX_GRID];
    const char *exit_tokens[] = {"VX", "K9", "Z4", "M7", "Q2"};
    const char *chosen_token = exit_tokens[rand() % 5];

    generate_laser_grid(grid, cfg->grid_size, cfg->wall_percent, cfg->laser_percent);

    int pr = 0, pc = 0; /* Player position */
    int moves = 0;
    char status_msg[128] = "Navigate from P to E. Avoid red lasers (X) and walls (#).";

    while (check_mission_failed(player, cfg) == 0) {
        clear_screen();
        print_status_hud(player, cfg, 4, "THE LASER GRID");
        print_laser_grid(grid, cfg->grid_size, pr, pc);
        printf("\n  " CLR_CYAN "[ SCANNER ]" CLR_RESET " %s\n", status_msg);
        printf("  Controls: " CLR_BGREEN "W" CLR_RESET "=Up  "
               CLR_BGREEN "A" CLR_RESET "=Left  "
               CLR_BGREEN "S" CLR_RESET "=Down  "
               CLR_BGREEN "D" CLR_RESET "=Right  "
               CLR_BYELLOW "H" CLR_RESET "=Hint (-%d pts)\n\n",
               cfg->hint_penalty);

        char cmd = read_single_char("  Enter move (W/A/S/D/H): ");

        if (cmd == 'H') {
            if (player->hints_left <= 0) {
                strcpy(status_msg, "No hints remaining!");
            } else {
                player->hints_left--;
                player->score = (player->score > cfg->hint_penalty) ? (player->score - cfg->hint_penalty) : 0;
                char best = find_safe_hint_move(grid, cfg->grid_size, pr, pc);
                snprintf(status_msg, sizeof(status_msg),
                         "HINT: Safe optimal move from here is '%c'.", best);
            }
            continue;
        }

        int nr = pr;
        int nc = pc;
        if (cmd == 'W') {
            nr--;
        } else if (cmd == 'S') {
            nr++;
        } else if (cmd == 'A') {
            nc--;
        } else if (cmd == 'D') {
            nc++;
        } else {
            strcpy(status_msg, "Invalid command! Use W, A, S, D, or H.");
            continue;
        }

        player->total_attempts++;

        /* Check boundaries */
        if (nr < 0 || nr >= cfg->grid_size || nc < 0 || nc >= cfg->grid_size) {
            strcpy(status_msg, "[ BLOCKED ] Facility perimeter wall. Stay inside the grid.");
            continue;
        }

        /* Check solid wall collision */
        if (grid[nr][nc] == '#') {
            strcpy(status_msg, "[ BLOCKED ] Reinforced steel wall ahead. Choose another route.");
            continue;
        }

        /* Check laser tripwire collision */
        if (grid[nr][nc] == 'X') {
            player->lives--;
            snprintf(status_msg, sizeof(status_msg),
                     "[ LASER HIT! ] Beam triggered at (%d,%d)! Lost 1 life.",
                     nr + 1, nc + 1);
            continue;
        }

        /* Valid move */
        pr = nr;
        pc = nc;
        moves++;
        snprintf(status_msg, sizeof(status_msg),
                 "Moved safely to (%d,%d). Total steps: %d", pr + 1, pc + 1, moves);

        /* Check if Exit reached */
        if (grid[pr][pc] == 'E') {
            int efficiency = (cfg->grid_size * 3 - moves);
            int gained = 220 + ((efficiency > 0) ? (efficiency * 10) : 0);
            player->score += gained;
            player->completed_levels = 4;
            strcpy(clues->frag4_sector, chosen_token);

            clear_screen();
            print_status_hud(player, cfg, 4, "THE LASER GRID");
            print_laser_grid(grid, cfg->grid_size, pr, pc);
            printf(CLR_BGREEN "\n  [ GRID CLEARED ] Laser corridor crossed in %d moves! (+%d pts)\n" CLR_RESET,
                   moves, gained);
            printf(CLR_BYELLOW "  [ CLUE FRAGMENT #4 ] Exit Terminal Token: %s\n" CLR_RESET,
                   clues->frag4_sector);
            pause_for_enter();
            return 1;
        }
    }

    return 0;
}

/* ============================================================================
 *  ROOM 5: MASTER PASSWORD (FINAL ESCAPE)
 * ============================================================================ */

int play_room5_master_password(Player *player, const DifficultyConfig *cfg, const Clues *clues) {
    int attempts_left = cfg->master_attempts;
    int revealed_clues = 0;

    clear_screen();
    print_status_hud(player, cfg, 5, "MASTER PASSWORD");
    printf("\n  " CLR_BYELLOW "[ FINAL MISSION ]" CLR_RESET " You have reached the Main Blast Door!\n");
    printf("  Assemble the MASTER PASSWORD using the 4 clue fragments collected:\n\n");
    printf(CLR_BCYAN "  FORMAT:  [ROOM2_3LETTERS]-[ROOM1_2DIGITS][ROOM3_1DIGIT]-[ROOM4_TOKEN]\n" CLR_RESET);
    printf("  Example: If R2=CYB, R1=42, R3=7, R4=VX  -->  " CLR_BGREEN "CYB-427-VX\n\n" CLR_RESET);
    printf("  Type " CLR_YELLOW "HINT" CLR_RESET " to display your intercepted Clue Log (-%d pts).\n\n",
           cfg->hint_penalty);

    while (attempts_left > 0 && check_mission_failed(player, cfg) == 0) {
        char entry[MAX_INPUT_LEN];
        printf("  Override attempts remaining: " CLR_BYELLOW "%d" CLR_RESET "\n", attempts_left);
        printf("  Enter Master Password (or HINT): ");
        fflush(stdout);
        read_line(entry, sizeof(entry));
        to_uppercase_str(entry);

        if (entry[0] == '\0') {
            printf(CLR_RED "  [ INPUT ERROR ] Empty password.\n\n" CLR_RESET);
            continue;
        }

        if (strcmp(entry, "HINT") == 0) {
            if (player->hints_left <= 0 && !revealed_clues) {
                printf(CLR_RED "  [ SYSTEM ] No hints remaining! Rely on your mission notes.\n\n" CLR_RESET);
            } else {
                if (!revealed_clues) {
                    player->hints_left--;
                    player->score = (player->score > cfg->hint_penalty) ? (player->score - cfg->hint_penalty) : 0;
                    revealed_clues = 1;
                }
                printf(CLR_BCYAN "  [ CLUE LOG ] R1=%s | R2=%s | R3=%s | R4=%s\n\n" CLR_RESET,
                       clues->frag1_code, clues->frag2_cipher,
                       clues->frag3_memory, clues->frag4_sector);
            }
            continue;
        }

        player->total_attempts++;
        attempts_left--;

        if (strcmp(entry, clues->master_pass) == 0) {
            int gained = 300 + (attempts_left * 40);
            player->score += gained;
            player->completed_levels = 5;
            printf(CLR_BGREEN "\n  [ OVERRIDE ACCEPTED ] Master Password verified! (+%d pts)\n" CLR_RESET,
                   gained);
            pause_for_enter();
            return 1;
        } else {
            player->lives--;
            printf(CLR_BRED "  [ ACCESS DENIED ] Invalid Master Password! Lost 1 life (Lives: %d).\n\n" CLR_RESET,
                   player->lives);
        }
    }

    return 0;
}

/* ============================================================================
 *  MAIN GAME LOOP (SEQUENTIAL LEVEL PROGRESSION)
 * ============================================================================ */

void start_new_game(int difficulty_level) {
    int play_again = 0;

    do {
        DifficultyConfig cfg = get_difficulty_config(difficulty_level);
        Player player;
        Clues clues;

        memset(&player, 0, sizeof(player));
        memset(&clues, 0, sizeof(clues));

        clear_screen();
        print_divider('=', 66, CLR_CYAN);
        printf(CLR_BCYAN "  NEW MISSION  ::  OPERATIVE REGISTRATION\n" CLR_RESET);
        print_divider('=', 66, CLR_CYAN);
        printf("\n  Enter your Operative Codename: ");
        fflush(stdout);
        read_line(player.name, sizeof(player.name));
        sanitize_name(player.name);

        player.score = 0;
        player.lives = cfg.starting_lives;
        player.hints_left = cfg.max_hints;
        player.completed_levels = 0;
        player.total_attempts = 0;
        player.start_time = time(NULL);

        printf(CLR_BGREEN "\n  [ SECURITY BREACH DETECTED ] Welcome, Agent %s.\n" CLR_RESET, player.name);
        printf("  Lockdown timer (%d seconds) starts NOW. Clear all 5 rooms to escape!\n",
               cfg.time_limit_sec);
        pause_for_enter();

        /* Sequential execution: player CANNOT skip any room */
        int ok = 1;
        if (ok) ok = play_room1_security_code(&player, &cfg, &clues);
        if (ok) ok = play_room2_cipher(&player, &cfg, &clues);
        if (ok) ok = play_room3_memory_lock(&player, &cfg, &clues);
        if (ok) ok = play_room4_laser_grid(&player, &cfg, &clues);

        if (ok) {
            /* Assemble master password from collected Room 1-4 clues */
            snprintf(clues.master_pass, sizeof(clues.master_pass), "%s-%s%s-%s",
                     clues.frag2_cipher, clues.frag1_code,
                     clues.frag3_memory, clues.frag4_sector);
            ok = play_room5_master_password(&player, &cfg, &clues);
        }

        if (ok && player.completed_levels == TOTAL_ROOMS) {
            int rem_sec = get_remaining_time(&player, &cfg);
            int time_bonus = rem_sec / 2;
            int life_bonus = player.lives * 75;
            player.score += time_bonus + life_bonus;

            save_high_score(&player, &cfg);
            show_victory_screen(&player, &cfg, time_bonus, life_bonus);
        } else {
            const char *reason = "Lockdown security countermeasures eliminated all lives.";
            if (get_remaining_time(&player, &cfg) <= 0) {
                reason = "Facility lockdown countdown reached 00:00.";
            } else if (player.completed_levels == 4 && player.lives > 0) {
                reason = "Master Password override attempts exhausted.";
            }
            save_high_score(&player, &cfg);
            show_game_over_screen(&player, &cfg, reason);
        }

        printf("\n  " CLR_BGREEN "[1]" CLR_RESET " Restart Mission\n");
        printf("  " CLR_BCYAN  "[2]" CLR_RESET " Return to Main Menu\n\n");
        play_again = (read_int_in_range("  Select option (1-2): ", 1, 2) == 1);

    } while (play_again);
}