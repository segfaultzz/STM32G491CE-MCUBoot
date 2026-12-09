#include "boot_app.h"

#include "main.h"
#include "stm32g4xx_hal.h"

#include "bootutil/bootutil.h"
#include "bootutil/image.h"
#include "boot_serial/boot_serial.h"

extern UART_HandleTypeDef huart2; /* created by CubeMX in main.c */

/* ------------------------------------------------------------------------ */
/* Serial recovery transport (USART2, PA2/PA3)                              */
/* ------------------------------------------------------------------------ */

/*
 * Read characters into str until a newline arrives or cnt bytes are stored.
 * Sets *newline to 1 when the line is complete. Returns the byte count.
 * Blocks until data arrives (boot_serial_start() loops on this).
 */
static int uart_read(char *str, int cnt, int *newline)
{
    int n = 0;

    *newline = 0;
    while (n < cnt) {
        uint32_t isr = USART2->ISR;

        if (isr & (USART_ISR_ORE | USART_ISR_FE | USART_ISR_NE)) {
            USART2->ICR = USART_ICR_ORECF | USART_ICR_FECF | USART_ICR_NECF;
        }
        if (isr & USART_ISR_RXNE) {
            char c = (char)(USART2->RDR & 0xFF);
            str[n++] = c;
            if (c == '\n') {
                *newline = 1;
                break;
            }
        } else if (n > 0) {
            break; /* hand over what we have; the caller calls again */
        }
    }
    return n;
}

/* Write cnt bytes to the host. */
static void uart_write(const char *ptr, int cnt)
{
    HAL_UART_Transmit(&huart2, (const uint8_t *)ptr, (uint16_t)cnt, HAL_MAX_DELAY);
}

static const struct boot_uart_funcs g_uart_funcs = {
    .read = uart_read,
    .write = uart_write,
};

/* ------------------------------------------------------------------------ */
/* Jump to the application                                                  */
/* ------------------------------------------------------------------------ */

/*
 * Hand control to the image described by rsp. The vector table sits right
 * after the MCUboot header (ih_hdr_size) of the image in slot 0.
 */
static void do_boot(const struct boot_rsp *rsp)
{
    uint32_t vt = FLASH_BASE + rsp->br_image_off + rsp->br_hdr->ih_hdr_size;
    uint32_t sp = ((const uint32_t *)vt)[0];
    uint32_t pc = ((const uint32_t *)vt)[1];

    __disable_irq();

    /* Stop SysTick and clear every pending/enabled interrupt. */
    SysTick->CTRL = 0;
    SysTick->LOAD = 0;
    SysTick->VAL = 0;
    for (uint32_t i = 0; i < 8; i++) {
        NVIC->ICER[i] = 0xFFFFFFFFu;
        NVIC->ICPR[i] = 0xFFFFFFFFu;
    }

    SCB->VTOR = vt;
    __set_MSP(sp);

    /* PRIMASK would otherwise stay set in the app and freeze SysTick. */
    __enable_irq();

    ((void (*)(void))pc)();

    while (1) { /* never reached */ }
}

/* ------------------------------------------------------------------------ */
/* Entry point                                                              */
/* ------------------------------------------------------------------------ */

void bootloader_run(void)
{
    struct boot_rsp rsp;

    /* Button (PB2, active low, external pull-up) held at reset: recovery. */
    if (HAL_GPIO_ReadPin(BTN_GPIO_Port, BTN_Pin) == GPIO_PIN_RESET) {
        boot_serial_start(&g_uart_funcs); /* does not return */
    }

    /* Validate images, run any pending swap, pick the image to start. */
    if (boot_go(&rsp) == 0) {
        do_boot(&rsp);
    }

    /* No valid image: wait for a new one over serial. */
    boot_serial_start(&g_uart_funcs);
}
