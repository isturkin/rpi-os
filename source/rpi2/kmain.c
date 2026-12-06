#include "fb.h"

void kmain(void)
{
    if (fb_init() != 0) {
        /* GPU не выделил framebuffer — вывести нечего, зависаем.
           (Позже добавить диагностику светодиодом) */
        for (;;) { }
    }

    fb_clear(rgb565(0, 0, 0));

    fb_print("Hello, Raspberry Pi 2! It is Jacinto OS!\n");
    fb_print("Text output from the C kernel.\n");
}
