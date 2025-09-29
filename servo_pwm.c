
#include "servo_pwm.h"
#include "pico/stdlib.h"
#include "hardware/pwm.h"
#include <stdint.h>

// Inicializa PWM no pino especificado
void servo_pwm_init(uint32_t gpio) {
    gpio_set_function(gpio, GPIO_FUNC_PWM);
    uint slice_num = pwm_gpio_to_slice_num(gpio);
    pwm_config config = pwm_get_default_config();
    pwm_config_set_clkdiv(&config, 125.0f);
    pwm_config_set_wrap(&config, 20000);
    pwm_init(slice_num, &config, true);
}

// Converte ângulo para duty cycle PWM (0-180 graus)
uint32_t servo_angle_to_duty(float angle) {
    float pulse_ms = 0.5f + (angle / 180.0f) * 2.0f;
    return (uint32_t)((pulse_ms / 20.0f) * 20000.0f);
}

// Move o servo para o ângulo desejado
void servo_pwm_set_angle(uint32_t gpio, float angle) {
    pwm_set_gpio_level(gpio, servo_angle_to_duty(angle));
}
