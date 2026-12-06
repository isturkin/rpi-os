.section .text
.globl _start
_start:
    // Вершина стека определена в линкер-скрипте (kernel.ld),
    // стек растёт вниз — от вершины к концу ядра
    ldr sp, =_stack_top

    // Обнуляем .bss. Прошивка грузит только образ ядра и не обязана
    // очищать память за ним, а C-код рассчитывает на нулевые глобальные
    // переменные (без этого cursor_x/cursor_y будут мусором)
    ldr r0, =__bss_start
    ldr r1, =__bss_end
    mov r2, #0
1:  cmp r0, r1
    strlo r2, [r0], #4
    blo 1b

    // Передаём управление C-коду
    bl kmain

hang:
    wfe
    b hang
