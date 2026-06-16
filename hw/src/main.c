#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/adc.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/logging/log.h>
#include <zephyr/drivers/gpio.h>       

LOG_MODULE_REGISTER(amostragem, LOG_LEVEL_INF);

////////////////////////////////////////////////////////////////////////////////////////////////
// Definir ADC
////////////////////////////////////////////////////////////////////////////////////////////////
#define ADC_RESOLUTION      12
#define ADC_GAIN            ADC_GAIN_1
#define ADC_REFERENCE       ADC_REF_INTERNAL
#define ADC_ACQUISITION_TIME ADC_ACQ_TIME_DEFAULT
#define ADC_CHANNEL_ID      0  //Canal do ADC, veja a pinagem
#define ADC_VREF_MV         3300

static int16_t sample_buffer;
const struct device *adc_dev = DEVICE_DT_GET(DT_NODELABEL(adc0));
struct adc_sequence sequence = {
    .channels    = BIT(ADC_CHANNEL_ID),
    .buffer      = &sample_buffer,
    .buffer_size = sizeof(sample_buffer),
    .resolution  = ADC_RESOLUTION,
};


////////////////////////////////////////////////////////////////////////////////////////////////
// Definir UART
////////////////////////////////////////////////////////////////////////////////////////////////
const struct device *uart0;
#define UART0_NODE DT_NODELABEL(uart0)

////////////////////////////////////////////////////////////////////////////////////////////////
// Definir threads
////////////////////////////////////////////////////////////////////////////////////////////////

unsigned char raw_data;
bool captured = false;

void adc_thread(void *arg1, void *arg2, void *arg3) {
    while (1) {
        int err = adc_read(adc_dev, &sequence);
        if (err != 0) {
            printk("Falha na leitura do ADC: %d\n", err);
        } else {
            raw_data = sample_buffer;
            captured = true;
            //adc_raw_to_millivolts(ADC_VREF_MV, ADC_GAIN, ADC_RESOLUTION, &mv);
            k_sleep(K_USEC(80));
        }
    }
}

#define STACK_SIZE 2048

K_THREAD_DEFINE(adc_tid, STACK_SIZE, adc_thread,
                NULL, NULL, NULL,
                5, 0, 0);

void comm_thread (void *arg1, void *arg2, void *arg3) {

    uint64_t tempo_inicio = k_cycle_get_32();
    uint64_t tempo_anterior = 0;

    while (1) {
        // uart_poll_out(uart0, raw_data);
        if (captured) {
            tempo_inicio = k_cycle_get_32();
            LOG_INF("Tempo: %d", k_cyc_to_us_near32(tempo_inicio - tempo_anterior));
            tempo_anterior = tempo_inicio;
            
            captured = false;
        }
        k_sleep(K_USEC(80));
    }
}

K_THREAD_DEFINE(comm_tid, STACK_SIZE, comm_thread,
                NULL, NULL, NULL,
                5, 0, 0);


int main(void)
{

    // inicializar adc
    if (!device_is_ready(adc_dev)) {
        printk("ADC não está pronto\n");
        return -1;
    }

    struct adc_channel_cfg channel_cfg = {
        .gain = ADC_GAIN,
        .reference = ADC_REFERENCE,
        .acquisition_time = ADC_ACQUISITION_TIME,
        .channel_id = ADC_CHANNEL_ID,
        .differential = 0,
    };

    if (adc_channel_setup(adc_dev, &channel_cfg) != 0) {
        printk("Erro ao configurar canal ADC\n");
        return -1;
    }

    // Inicializar UART
    uart0 = DEVICE_DT_GET(UART0_NODE);
    if (!device_is_ready(uart0)) {
        printk("UART0 não está pronta!\n");
        return 0;
    }

    while (1)
    {
        k_sleep(K_FOREVER);
    }

    return 0;
}