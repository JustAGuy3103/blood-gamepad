/* Plugs in simulated controllers through /dev/uinput. Reads commands from standard input:
 *   create SLOT xbox|sony|keyboard    destroy SLOT
 *   key SLOT CODE VALUE               abs SLOT CODE VALUE
 *   flood SLOT     presses "East" and then sends more than the kernel keeps for a reader
 *   rumble SLOT    prints everything about vibrations until one is erased
 */
#include <fcntl.h>
#include <linux/uinput.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

static int slots[8];

static void must(int result, const char *what) {
    if (result < 0) {
        perror(what);
        exit(1);
    }
}

static void emit(int fd, int type, int code, int value) {
    struct input_event e = {.type = type, .code = code, .value = value};
    must(write(fd, &e, sizeof e), "write");
}

static void axis(int fd, int code, int min, int max, int value) {
    struct uinput_abs_setup a = {.code = code, .absinfo = {.minimum = min, .maximum = max, .value = value}};
    must(ioctl(fd, UI_ABS_SETUP, &a), "axis");
}

static int create(const char *kind) {
    static const int keys[] = {BTN_SOUTH, BTN_EAST, BTN_NORTH, BTN_WEST, BTN_TL, BTN_TR, BTN_SELECT, BTN_START, BTN_MODE, BTN_THUMBL, BTN_THUMBR};
    struct uinput_setup s = {.id = {.bustype = BUS_USB, .product = 1}};
    int fd = open("/dev/uinput", O_RDWR);
    must(fd, "/dev/uinput");
    ioctl(fd, UI_SET_EVBIT, EV_KEY);
    snprintf(s.name, sizeof s.name, "Fake %s", kind);
    if (!strcmp(kind, "keyboard")) {
        for (int k = KEY_ESC; k <= KEY_SPACE; k++) ioctl(fd, UI_SET_KEYBIT, k);
    } else {
        for (size_t i = 0; i < sizeof keys / sizeof *keys; i++) ioctl(fd, UI_SET_KEYBIT, keys[i]);
        ioctl(fd, UI_SET_EVBIT, EV_ABS);
        if (!strcmp(kind, "xbox")) {
            s.id.vendor = 0x045e;
            for (int c = ABS_X; c <= ABS_RZ; c++) axis(fd, c, c == ABS_Z || c == ABS_RZ ? 0 : -32768, c == ABS_Z || c == ABS_RZ ? 255 : 32767, 0);
            axis(fd, ABS_HAT0X, -1, 1, 0);
            axis(fd, ABS_HAT0Y, -1, 1, 0);
            ioctl(fd, UI_SET_EVBIT, EV_FF);
            ioctl(fd, UI_SET_FFBIT, FF_RUMBLE);
            s.ff_effects_max = 4;
        } else {
            s.id.vendor = 0x054c;
            for (int c = ABS_X; c <= ABS_RZ; c++) axis(fd, c, 0, 255, c == ABS_Z || c == ABS_RZ ? 0 : 128);
        }
    }
    must(ioctl(fd, UI_DEV_SETUP, &s), "setup");
    must(ioctl(fd, UI_DEV_CREATE), "create");
    return fd;
}

static void rumble(int fd) {
    struct input_event e;
    while (read(fd, &e, sizeof e) == sizeof e) {
        if (e.type == EV_UINPUT && e.code == UI_FF_UPLOAD) {
            struct uinput_ff_upload u = {.request_id = e.value};
            must(ioctl(fd, UI_BEGIN_FF_UPLOAD, &u), "begin upload");
            printf("upload type=%x strong=%d weak=%d ms=%d\n", u.effect.type, u.effect.u.rumble.strong_magnitude, u.effect.u.rumble.weak_magnitude, u.effect.replay.length);
            must(ioctl(fd, UI_END_FF_UPLOAD, &u), "end upload");
        } else if (e.type == EV_FF) {
            printf("play value=%d\n", e.value);
        } else if (e.type == EV_UINPUT && e.code == UI_FF_ERASE) {
            /* The kernel does this when the program ends. */
            struct uinput_ff_erase u = {.request_id = e.value};
            must(ioctl(fd, UI_BEGIN_FF_ERASE, &u), "begin erase");
            must(ioctl(fd, UI_END_FF_ERASE, &u), "end erase");
            printf("erased\n");
            return;
        }
    }
}

int main(void) {
    char line[100], word[20], kind[20];
    int slot, code, value;
    setvbuf(stdout, NULL, _IOLBF, 0);
    while (fgets(line, sizeof line, stdin)) {
        if (sscanf(line, "%19s %d", word, &slot) != 2 || slot < 0 || slot > 7) return 1;
        int fd = slots[slot];
        if (!strcmp(word, "create") && sscanf(line, "%*s %*d %19s", kind) == 1) slots[slot] = create(kind);
        else if (!strcmp(word, "destroy")) close(fd);
        else if (!strcmp(word, "rumble")) rumble(fd);
        else if (!strcmp(word, "flood")) {
            emit(fd, EV_KEY, BTN_EAST, 1);
            emit(fd, EV_SYN, SYN_REPORT, 0);
            for (int i = 0; i < 2000; i++) {
                emit(fd, EV_ABS, ABS_RX, 100 + i % 2);
                emit(fd, EV_SYN, SYN_REPORT, 0);
            }
        } else if (sscanf(line, "%*s %*d %d %d", &code, &value) == 2) {
            emit(fd, !strcmp(word, "key") ? EV_KEY : EV_ABS, code, value);
            emit(fd, EV_SYN, SYN_REPORT, 0);
        } else return 1;
    }
    return 0;
}
