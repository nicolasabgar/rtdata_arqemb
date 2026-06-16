#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>       // API para controle de GPIO


// Variavel global
volatile int saldo_vitrine;

#define STACK_SIZE 4096

// definir funcoes das threads
void padeiro_thread(void *arg1, void *arg2, void *arg3) {
    while (1) {
        k_sleep(K_MSEC(1000));
        saldo_vitrine++;
        printk("Padeiro produziu: %d\n", saldo_vitrine);
    }
}
void cliente_thread(void *arg1, void *arg2, void *arg3) {
    while (1) {
        k_sleep(K_MSEC(1500));
        saldo_vitrine--;
        printk("Cliente consumiu: %d\n", saldo_vitrine);
    }
}

// Definir os threads para processador
K_THREAD_DEFINE(padeiro_tid, STACK_SIZE, padeiro_thread,
                NULL, NULL, NULL,
                2, 0, 0);

K_THREAD_DEFINE(cliente_tid, STACK_SIZE, cliente_thread,
                NULL, NULL, NULL,
                2, 0, 0);  



void main(void)
{

    while (1)
    {
        k_sleep(K_FOREVER);
    }
}