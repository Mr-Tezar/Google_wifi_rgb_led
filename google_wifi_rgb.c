#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <time.h>
#include <stdbool.h>
#include <sys/inotify.h>

#define INTERVAL_MS 50
#define COLOR_STEPS 50
#define MODE_FILE "/tmp/led_mode"
#define RED_PATH   "/sys/class/leds/LED0_Red/brightness"
#define GREEN_PATH "/sys/class/leds/LED0_Green/brightness"
#define BLUE_PATH  "/sys/class/leds/LED0_Blue/brightness"

volatile sig_atomic_t running = 1;
char* last_breath_color = NULL;

void handle_sigint(int sig) {
    running = 0;
}

void sleep_interval() {
    struct timespec ts = {0, INTERVAL_MS * 1000000};
    nanosleep(&ts, NULL);
}

int get_hour() {
    time_t t = time(NULL);
    struct tm* tm_info = localtime(&t);
    return tm_info->tm_hour;
}

float get_night_dimming() {
    int hour = get_hour();
    return (hour >= 23 || hour < 6) ? 0.3f : 1.0f;
}

int hex_to_int(char c) {
    return (c >= '0' && c <= '9') ? c - '0' : 10 + (c - 'a');
}

int hex_to_byte(const char *hex) {
    return (hex_to_int(hex[0]) << 4) + hex_to_int(hex[1]);
}

void int_to_brightness(int value, const char *path) {
    FILE *f = fopen(path, "w");
    if (f) {
        fprintf(f, "%d", value);
        fclose(f);
    }
}

void set_color_rgb(int r, int g, int b) {
    int_to_brightness(r, RED_PATH);
    int_to_brightness(g, GREEN_PATH);
    int_to_brightness(b, BLUE_PATH);
}

void set_color_hex(const char *hex, float brightness) {
    int r = (int)(hex_to_byte(hex) * brightness);
    int g = (int)(hex_to_byte(hex + 2) * brightness);
    int b = (int)(hex_to_byte(hex + 4) * brightness);
    set_color_rgb(r, g, b);
}

const char* get_random_color(const char* prev) {
    static const char *colors[] = {
        "0000ff", "ff00ff", "ff0000", "ff9900", "ffff00",
        "00ff00", "9900ff", "ff0099", "ff6600", "ffa500",
        "99ff00", "009999"
    };
    int len = sizeof(colors) / sizeof(colors[0]);
    int index, tries = 0;

    do {
        index = rand() % len;
        tries++;
    } while (prev && strcmp(colors[index], prev) == 0 && tries < 5);

    return colors[index];
}

void breathing_mode() {
    const char *color = get_random_color(last_breath_color);
    last_breath_color = (char *)color;
    float night = get_night_dimming();

    for (int i = 0; i <= COLOR_STEPS && running; i++) {
        float b = (float)i / COLOR_STEPS;
        set_color_hex(color, b * night);
        sleep_interval();
    }

    for (int i = COLOR_STEPS; i >= 0 && running; i--) {
        float b = (float)i / COLOR_STEPS;
        set_color_hex(color, b * night);
        sleep_interval();
    }
}

void smooth_transition() {
    static const char *colors[] = {
        "0000ff", "ff00ff", "ff0000", "ff9900", "ffff00",
        "00ff00", "9900ff", "ff0099", "ff6600", "ffa500",
        "99ff00", "009999"
    };
    int count = sizeof(colors) / sizeof(colors[0]);
    float night = get_night_dimming();

    for (int i = 0; i < count && running; i++) {
        const char *start = colors[i];
        const char *end = colors[(i + 1) % count];

        for (int s = 0; s <= COLOR_STEPS && running; s++) {
            float factor = (float)s / COLOR_STEPS;

            int r1 = hex_to_byte(start);
            int g1 = hex_to_byte(start + 2);
            int b1 = hex_to_byte(start + 4);
            int r2 = hex_to_byte(end);
            int g2 = hex_to_byte(end + 2);
            int b2 = hex_to_byte(end + 4);

            int r = (int)((r1 + (r2 - r1) * factor) * night);
            int g = (int)((g1 + (g2 - g1) * factor) * night);
            int b = (int)((b1 + (b2 - b1) * factor) * night);

            set_color_rgb(r, g, b);
            sleep_interval();
        }
    }
}

char* read_mode() {
    static char mode[32];
    FILE *f = fopen(MODE_FILE, "r");
    if (!f) return "off";
    fgets(mode, sizeof(mode), f);
    fclose(f);
    mode[strcspn(mode, "\n")] = 0;
    return mode;
}

void ensure_mode_file_exists() {
    if (access(MODE_FILE, F_OK) != 0) {
        FILE *f = fopen(MODE_FILE, "w");
        if (f) {
            fprintf(f, "smooth\n");
            fclose(f);
        }
    }
}

int main() {
    signal(SIGINT, handle_sigint);
    srand(time(NULL));

    ensure_mode_file_exists();

    int inotify_fd = inotify_init1(IN_NONBLOCK);
    if (inotify_fd < 0) {
        perror("inotify_init");
        return 1;
    }

    int wd = inotify_add_watch(inotify_fd, MODE_FILE, IN_MODIFY);
    struct pollfd pfd = { inotify_fd, POLLIN, 0 };
    char buffer[4096];

    while (running) {
        char *mode = read_mode();

        if (strcmp(mode, "off") == 0) {
            set_color_rgb(0, 0, 0);
            sleep(1);
        } else if (strcmp(mode, "breathing") == 0) {
            breathing_mode();
        } else if (strcmp(mode, "smooth") == 0) {
            smooth_transition();
        }

        poll(&pfd, 1, 0);
        read(inotify_fd, buffer, sizeof(buffer));
    }

    set_color_rgb(0, 0, 0);
    return 0;
}