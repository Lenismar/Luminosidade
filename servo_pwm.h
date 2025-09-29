#pragma once
#include <stdint.h>

// Inicializa PWM no pino especificado
void servo_pwm_init(uint32_t gpio);
// Converte ângulo para duty cycle PWM (0-180 graus)
uint32_t servo_angle_to_duty(float angle);
// Move o servo para o ângulo desejado
void servo_pwm_set_angle(uint32_t gpio, float angle);
