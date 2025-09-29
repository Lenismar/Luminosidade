#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "hardware/gpio.h"
#include "servo_pwm.h"
#include <stdlib.h>

// Endereço e comandos do BH1750
#define ENDERECO_BH1750         0x23
#define LIGAR_BH1750            0x01
#define RESETAR_BH1750          0x07
#define MODO_CONTINUO_ALTA_RES  0x10


// I2C compartilhado para sensor
#define PORTA_I2C_COMPARTILHADA i2c1
#define SDA_I2C_COMPARTILHADA 2
#define SCL_I2C_COMPARTILHADA 3

// Alias para compatibilidade
// Alias para compatibilidade
#define PORTA_I2C_SERVO PORTA_I2C_COMPARTILHADA
#define PORTA_I2C_LUZ PORTA_I2C_COMPARTILHADA

// Inicializa o barramento I2C
void inicializar_i2c_compartilhada() {
    i2c_init(PORTA_I2C_COMPARTILHADA, 100 * 1000);
    gpio_set_function(SDA_I2C_COMPARTILHADA, GPIO_FUNC_I2C);
    gpio_set_function(SCL_I2C_COMPARTILHADA, GPIO_FUNC_I2C);
    gpio_pull_up(SDA_I2C_COMPARTILHADA);
    gpio_pull_up(SCL_I2C_COMPARTILHADA);
    printf("I2C1: SDA=GPIO%d, SCL=GPIO%d\n", SDA_I2C_COMPARTILHADA, SCL_I2C_COMPARTILHADA);
    printf("BH1750: 0x%02X\n", ENDERECO_BH1750);
}



// Lê o valor do sensor BH1750
uint16_t ler_sensor_luz() {
    uint8_t buffer[2];
    i2c_read_blocking(PORTA_I2C_LUZ, ENDERECO_BH1750, buffer, 2, false);
    return (buffer[0] << 8) | buffer[1];
}

// Programa principal
int main() {
    stdio_init_all();
    sleep_ms(2000);
    // Inicializa I2C para BH1750
    i2c_init(PORTA_I2C_COMPARTILHADA, 100 * 1000);
    gpio_set_function(SDA_I2C_COMPARTILHADA, GPIO_FUNC_I2C);
    gpio_set_function(SCL_I2C_COMPARTILHADA, GPIO_FUNC_I2C);
    gpio_pull_up(SDA_I2C_COMPARTILHADA);
    gpio_pull_up(SCL_I2C_COMPARTILHADA);
    printf("I2C1: SDA=GPIO%d, SCL=GPIO%d\n", SDA_I2C_COMPARTILHADA, SCL_I2C_COMPARTILHADA);
    printf("BH1750: 0x%02X\n", ENDERECO_BH1750);

    // Inicializa sensor BH1750
    printf("Inicializando BH1750...\n");
    uint8_t comando_reset = RESETAR_BH1750;
    i2c_write_blocking(PORTA_I2C_LUZ, ENDERECO_BH1750, &comando_reset, 1, false);
    sleep_ms(10);
    uint8_t comando_ligar = LIGAR_BH1750;
    i2c_write_blocking(PORTA_I2C_LUZ, ENDERECO_BH1750, &comando_ligar, 1, false);
    sleep_ms(10);
    uint8_t comando_continuo = MODO_CONTINUO_ALTA_RES;
    i2c_write_blocking(PORTA_I2C_LUZ, ENDERECO_BH1750, &comando_continuo, 1, false);
    sleep_ms(180);

    // Inicializa PWM para o servo no GPIO0
    servo_pwm_init(0);

    printf("Sistema pronto. Monitorando luminosidade...\n\n");

    uint8_t ultimo_angulo_servo = 255;
    float ultimo_lux = -1.0f;
    while (true) {
        uint16_t valor_luz = ler_sensor_luz();
        float lux = valor_luz / 1.2;
        // Calcula o ângulo do servo
        uint8_t angulo_servo = 0;
        if (lux <= 1) {
            angulo_servo = 0;
        } else if (lux >= 2000) {
            angulo_servo = 180;
        } else {
            float normalizado = lux / 2000.0;
            float curvado = normalizado;
            if (normalizado > 0.25) {
                curvado = 0.5 + (normalizado - 0.25) * 0.67;
            } else {
                curvado = normalizado * 2.0;
            }
            if (curvado > 1.0) curvado = 1.0;
            angulo_servo = (uint8_t)(curvado * 180);
        }
        const char* status_luz;
        if (lux < 1) {
            status_luz = "NOITE ESCURA";
        } else if (lux < 5) {
            status_luz = "MUITO ESCURO";
        } else if (lux < 20) {
            status_luz = "ESCURO";
        } else if (lux < 50) {
            status_luz = "PENUMBRA";
        } else if (lux < 100) {
            status_luz = "AMBIENTE BAIXO";
        } else if (lux < 200) {
            status_luz = "AMBIENTE";
        } else if (lux < 400) {
            status_luz = "BEM ILUMINADO";
        } else if (lux < 800) {
            status_luz = "CLARO";
        } else if (lux < 1500) {
            status_luz = "MUITO CLARO";
        } else if (lux < 3000) {
            status_luz = "LUZ INTENSA";
        } else {
            status_luz = "SOL DIRETO";
        }
        printf("Raw: %-5d | Lux: %7.1f | %-12s | Servo: %3d° │\n", valor_luz, lux, status_luz, angulo_servo);
        // Atualiza o servo se o ângulo mudou mais que 2 graus
        if (abs(angulo_servo - ultimo_angulo_servo) > 2) {
            servo_pwm_set_angle(0, angulo_servo);
            ultimo_angulo_servo = angulo_servo;
        }
        ultimo_lux = lux;
        sleep_ms(1000);
    }
    return 0;
}
