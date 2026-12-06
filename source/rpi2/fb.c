#include <stdint.h>

#include "fb.h"
#include "font.h"

/* ------------------------------------------------------------------ */
/* Mailbox — почтовый ящик для общения ARM-ядра с GPU                  */
/* ------------------------------------------------------------------ */

/* Базовый адрес Mailbox на BCM2836 (Raspberry Pi 2).
   Для сравнения: на RPi 1 это 0x2000B880. */
#define MBOX_BASE   0x3F00B880u
#define MBOX_READ   (MBOX_BASE + 0x00) /* регистр чтения   */
#define MBOX_STATUS (MBOX_BASE + 0x18) /* регистр статуса  */
#define MBOX_WRITE  (MBOX_BASE + 0x20) /* регистр записи   */

#define MBOX_FULL   0x80000000u /* бит статуса: Mailbox полон */
#define MBOX_EMPTY  0x40000000u /* бит статуса: Mailbox пуст  */

#define MBOX_CHANNEL_FB 1 /* канал 1 — framebuffer (legacy-интерфейс) */

static uint32_t reg_read(uint32_t addr) {
    return *(volatile uint32_t *)addr;
}

static void reg_write(uint32_t addr, uint32_t value) {
    *(volatile uint32_t *)addr = value;
}

/* ------------------------------------------------------------------ */
/* Framebuffer                                                         */
/* ------------------------------------------------------------------ */

/* Запрос framebuffer — это структура из 10 слов
   Поля pitch, адрес и размер заполняет GPU, поэтому массив volatile.
   Адрес обязан быть выровнен по 16 байт: младшие 4 бита сообщения
   занимает номер канала. */
static volatile uint32_t fb_info[10] __attribute__((aligned(16))) = {
    1024, /*  0: ширина                          */
    768,  /*  4: высота                          */
    1024, /*  8: виртуальная ширина              */
    768,  /* 12: виртуальная высота              */
    0,    /* 16: pitch (байт на строку) — GPU    */
    16,   /* 20: глубина цвета, бит на пиксель   */
    0,    /* 24: смещение по X                   */
    0,    /* 28: смещение по Y                   */
    0,    /* 32: адрес экрана — заполнит GPU     */
    0,    /* 36: размер экрана — заполнит GPU    */
};

static volatile uint16_t *fb; /* память экрана: 16 бит на пиксель */
static uint32_t fb_width_, fb_height_, fb_pitch;

/* Позиция курсора для fb_print, в пикселях */
static uint32_t cursor_x, cursor_y;

/* Отправляет GPU запрос на framebuffer и ждёт ответа. 1 — успех. */
static int fb_request(void)
{
    /* Ждём, пока mailbox освободится для записи (бит Full) */
    while (reg_read(MBOX_STATUS) & MBOX_FULL) { }

    /* Адрес запроса в "шинных" координатах GPU (алиас 0xC0000000 —
       тот же orr, что был в gradient.s) + номер канала в младших битах */
    reg_write(MBOX_WRITE, (uint32_t)(uintptr_t)fb_info | 0xC0000000u | MBOX_CHANNEL_FB);

    /* Ждём ответ и проверяем, что он пришёл по нашему каналу */
    for (;;) {
        while (reg_read(MBOX_STATUS) & MBOX_EMPTY) { }
        uint32_t resp = reg_read(MBOX_READ);
        if ((resp & 0xFu) == MBOX_CHANNEL_FB)
            return fb_info[8] != 0; /* 0 — GPU не выделил память */
    }
}

/* Инициализация frame buffer'а */
int fb_init(void)
{
    if (!fb_request())
        return -1;

    /* GPU возвращает адрес в своих координатах — срезаем верхние биты */
    fb = (volatile uint16_t *)(uintptr_t)(fb_info[8] & 0x3FFFFFFFu);

    fb_width_  = fb_info[0];
    fb_height_ = fb_info[1];
    fb_pitch   = fb_info[4]; /* смещение строки считаем всегда по pitch */
    return 0;
}

uint32_t fb_width(void)  { return fb_width_; }
uint32_t fb_height(void) { return fb_height_; }

uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b)
{
    return (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}

void fb_draw_pixel(uint32_t x, uint32_t y, uint16_t color)
{
    if (x >= fb_width_ || y >= fb_height_)
        return; /* за пределами экрана не рисуем */

    volatile uint16_t *pixel =
        (volatile uint16_t *)((uintptr_t)fb + y * fb_pitch + x * 2);
    *pixel = color;
}

void fb_clear(uint16_t color)
{
    for (uint32_t y = 0; y < fb_height_; y++)
        for (uint32_t x = 0; x < fb_width_; x++)
            fb_draw_pixel(x, y, color);

    cursor_x = cursor_y = 0;
}

void fb_draw_char(char c, uint32_t x, uint32_t y, uint16_t color)
{
    const uint8_t *glyph = font8x8[(uint8_t)c];

    for (uint32_t row = 0; row < 8; row++) {
        uint8_t bits = glyph[row];

        /* Байт глифа — строка пикселей; бит 0 — самый левый */
        for (uint32_t bit = 0; bit < 8; bit++) {
            if (bits & (1u << bit))
                fb_draw_pixel(x + bit, y + row, color);
        }
    }
}

void fb_print(const char *s)
{
    while (*s != '\0') {
        if (*s == '\n') {
            cursor_x = 0;
            cursor_y += 8;
        } else {
            fb_draw_char(*s, cursor_x, cursor_y, rgb565(255, 255, 255));
            cursor_x += 8;
        }

        /* Правый край символа не влезает — переносим строку */
        if (cursor_x + 8 > fb_width_) {
            cursor_x = 0;
            cursor_y += 8;
        }
        /* Скроллинга пока нет: дошли до низа — начинаем сверху */
        if (cursor_y + 8 > fb_height_) {
            cursor_x = 0;
            cursor_y = 0;
        }

        s++;
    }
}
