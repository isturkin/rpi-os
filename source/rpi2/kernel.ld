ENTRY(_start)
SECTIONS
{
    /* Прошивка Raspberry Pi 2 грузит kernel7.img по адресу 0x8000 */
    . = 0x8000;

    .text : {
        KEEP(*(.text))    /* boot.o идёт первым в команде линковки — _start остаётся в начале */
        *(.text.*)
    }

    .rodata : {
        *(.rodata*)       /* сюда попадает шрифт (font.c объявлен const) */
    }

    .data : {
        *(.data*)         /* инициализированные переменные, например fb_info */
    }

    .bss : {
        __bss_start = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        __bss_end = .;
    }

    /* 32 КБ под стек сразу за ядром.
       Стек в образ не входит — это просто адрес вершины. */
    . = ALIGN(16);
    . += 0x8000;
    _stack_top = .;
}
