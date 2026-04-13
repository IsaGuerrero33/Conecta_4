#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "rom/ets_sys.h"

// --- CONFIGURACIÓN DE PINES ---
const uint8_t FILAS[6] = {1, 22, 23, 26, 25, 33}; 
const uint8_t COL_ROJO[8] = {21, 19, 18, 5, 15, 32, 9, 2};
const uint8_t COL_VERDE[8] = {10, 17, 16, 4, 27, 14, 12, 13};

#define BTN_DER  34
#define BTN_SEL  35

// --- ESTADO DEL JUEGO ---
uint8_t tablero[6][8]; 
int cursor_x = 0;
uint8_t turno = 1;      // 1: Rojo, 2: Verde
uint8_t ganador = 0;    // 0: Jugando, 1: Ganó Rojo, 2: Ganó Verde

void inicializar_sistema() {
    for (int i = 0; i < 6; i++) {
        gpio_reset_pin(FILAS[i]);
        gpio_set_direction(FILAS[i], GPIO_MODE_OUTPUT);
        gpio_set_level(FILAS[i], 0); 
    }
    for (int i = 0; i < 8; i++) {
        gpio_reset_pin(COL_ROJO[i]); gpio_set_direction(COL_ROJO[i], GPIO_MODE_OUTPUT); gpio_set_level(COL_ROJO[i], 1);
        gpio_reset_pin(COL_VERDE[i]); gpio_set_direction(COL_VERDE[i], GPIO_MODE_OUTPUT); gpio_set_level(COL_VERDE[i], 1);
    }
    gpio_set_direction(BTN_DER, GPIO_MODE_INPUT);
    gpio_set_pull_mode(BTN_DER, GPIO_PULLUP_ONLY);
    gpio_set_direction(BTN_SEL, GPIO_MODE_INPUT);
    gpio_set_pull_mode(BTN_SEL, GPIO_PULLUP_ONLY);
    memset(tablero, 0, sizeof(tablero));
}

// Lógica de evaluación (Horizontal y Vertical)
void verificar_ganador() {
    // 1. Horizontal
    for (int f = 1; f < 6; f++) { // De fila 1 a 5
        for (int c = 0; c <= 4; c++) {
            if (tablero[f][c] != 0 && 
                tablero[f][c] == tablero[f][c+1] && 
                tablero[f][c] == tablero[f][c+2] && 
                tablero[f][c] == tablero[f][c+3]) {
                ganador = tablero[f][c];
                return;
            }
        }
    }
    // 2. Vertical
    for (int c = 0; c < 8; c++) {
        for (int f = 1; f <= 2; f++) { // Solo puede haber 4 seguidas si empieza en f1 o f2
            if (tablero[f][c] != 0 && 
                tablero[f][c] == tablero[f+1][c] && 
                tablero[f][c] == tablero[f+2][c] && 
                tablero[f][c] == tablero[f+3][c]) {
                ganador = tablero[f][c];
                return;
            }
        }
    }
}

void refrescar_matriz(int ms) {
    // PANTALLA DE VICTORIA
    if (ganador != 0) {
        for (int f = 0; f < 6; f++) {
            // Apagar todo
            for (int i = 0; i < 6; i++) gpio_set_level(FILAS[i], 0);
            for (int i = 0; i < 8; i++) {
                gpio_set_level(COL_ROJO[i], 1);
                gpio_set_level(COL_VERDE[i], 1);
            }
            // Encender todas las columnas del color ganador
            for (int i = 0; i < 8; i++) {
                if (ganador == 1) gpio_set_level(COL_ROJO[i], 0);
                else gpio_set_level(COL_VERDE[i], 0);
            }
            // Encender la fila actual
            gpio_set_level(FILAS[f], 1);
            ets_delay_us(1500);
        }
        return;
    }

    // DIBUJO NORMAL DEL JUEGO
    int ciclos = ms / 6;
    for (int n = 0; n < ciclos; n++) {
        for (int f = 0; f < 6; f++) {
            for (int i = 0; i < 6; i++) gpio_set_level(FILAS[i], 0);
            for (int i = 0; i < 8; i++) {
                gpio_set_level(COL_ROJO[i], 1);
                gpio_set_level(COL_VERDE[i], 1);
            }

            bool hay_dato = false;
            for (int c = 0; c < 8; c++) {
                uint8_t color = tablero[f][c];
                if (f == 0 && c == cursor_x) color = turno;

                if (color == 1) { gpio_set_level(COL_ROJO[c], 0); hay_dato = true; }
                else if (color == 2) { gpio_set_level(COL_VERDE[c], 0); hay_dato = true; }
            }
            if (hay_dato) {
                gpio_set_level(FILAS[f], 1);
                ets_delay_us(1200);
                gpio_set_level(FILAS[f], 0);
            }
        }
    }
}

void soltar_ficha() {
    for (int f = 5; f >= 1; f--) {
        if (tablero[f][cursor_x] == 0) {
            tablero[f][cursor_x] = turno;
            verificar_ganador(); // Revisar si este movimiento ganó
            if (ganador == 0) turno = (turno == 1) ? 2 : 1; 
            return;
        }
    }
}

void app_main() {
    inicializar_sistema();

    while (1) {
        refrescar_matriz(30);

        // RESET COMBINADO (DER + SEL)
        if (gpio_get_level(BTN_DER) == 0 && gpio_get_level(BTN_SEL) == 0) {
            memset(tablero, 0, sizeof(tablero));
            ganador = 0;
            cursor_x = 0;
            turno = 1; 
            while(gpio_get_level(BTN_DER) == 0 || gpio_get_level(BTN_SEL) == 0) {
                refrescar_matriz(10);
            }
        }
        // ACCIONES SOLO SI NO HAY GANADOR
        else if (ganador == 0) {
            if (gpio_get_level(BTN_DER) == 0) {
                cursor_x = (cursor_x + 1) % 8;
                while(gpio_get_level(BTN_DER) == 0) refrescar_matriz(10);
            }
            if (gpio_get_level(BTN_SEL) == 0) {
                soltar_ficha();
                while(gpio_get_level(BTN_SEL) == 0) refrescar_matriz(10);
            }
        }
    }
}