#pragma once
#include <stdint.h>

/* Настройка framebuffer через mailbox. 0 — успех, -1 — GPU отказал. */
int fb_init(void);

/* Габариты экрана, которые вернул GPU */
uint32_t fb_width(void);
uint32_t fb_height(void);

/* Собрать цвет в формате RGB565 (RRRRR GGGGGG BBBBB) */
uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b);

/* Заливка экрана; также сбрасывает курсор fb_print в (0, 0) */
void fb_clear(uint16_t color);

/* Примитивы: пиксель и символ 8x8 в указанных координатах */
void fb_draw_pixel(uint32_t x, uint32_t y, uint16_t color);
void fb_draw_char(char c, uint32_t x, uint32_t y, uint16_t color);

/* Вывод строки с позиции курсора; помнит позицию между вызовами,
   понимает '\n'. Перемещение курсора — в пикселях (символ 8x8). */
void fb_print(const char *s);
