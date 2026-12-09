/*
 * BlinkApp - example application for the MCUboot bootloader.
 * Toggles the LED on PC13 every 500 ms. It must be started by the bootloader,
 * which has already configured the 170 MHz clock.
 */
#include "stm32g4xx_hal.h"

#define LED_PIN  GPIO_PIN_13
#define LED_PORT GPIOC

/* Slot 0 (0x08010000) + 0x200 MCUboot header = start of this app's vectors. */
#define APP_VECTOR_TABLE 0x08010200UL

void SysTick_Handler(void)
{
    HAL_IncTick();
}

int main(void)
{
    /* The vector table lives after the MCUboot header, not at 0x08000000. */
    SCB->VTOR = APP_VECTOR_TABLE;

    /* The bootloader left the PLL running; refresh SystemCoreClock so the
     * HAL tick (SysTick) uses the real frequency. */
    SystemCoreClockUpdate();
    HAL_Init();

    __HAL_RCC_GPIOC_CLK_ENABLE();
    GPIO_InitTypeDef gpio = {0};
    gpio.Pin = LED_PIN;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(LED_PORT, &gpio);

    while (1) {
        HAL_GPIO_TogglePin(LED_PORT, LED_PIN);
        HAL_Delay(500);
    }
}
