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
// FIFO para o ADC
////////////////////////////////////////////////////////////////////////////////////////////////

struct adc_data_t {
    void *fifo_reserved; 
    uint16_t value;
    uint32_t timestamp;
};

K_FIFO_DEFINE(adc_fifo);

////////////////////////////////////////////////////////////////////////////////////////////////
// Definir UART
////////////////////////////////////////////////////////////////////////////////////////////////
const struct device *uart0;
#define UART0_NODE DT_NODELABEL(uart0)

////////////////////////////////////////////////////////////////////////////////////////////////
// Definir threads
////////////////////////////////////////////////////////////////////////////////////////////////

unsigned char raw_data;

void adc_thread(void *arg1, void *arg2, void *arg3) {

    uint64_t tempo_inicio = k_cycle_get_32();
    uint64_t tempo_anterior = 0;

    static struct adc_data_t pool[32];
    uint8_t pool_idx = 0;

    while (1) {
        int err = adc_read(adc_dev, &sequence);
        if (err != 0) {
            printk("Falha na leitura do ADC: %d\n", err);
        } else {
            tempo_inicio = k_cycle_get_32();

            struct adc_data_t *data = &pool[pool_idx];
            data->value = (uint16_t) sample_buffer;
            data->timestamp = tempo_inicio;

            k_fifo_put(&adc_fifo, data);
            
            pool_idx = (pool_idx + 1) % 32;

            tempo_anterior = tempo_inicio;
            
        }
        k_sleep(K_USEC(80));
    }
}

#define STACK_SIZE 2048

K_THREAD_DEFINE(adc_tid, STACK_SIZE, adc_thread,
                NULL, NULL, NULL,
                5, 0, 0);

void comm_thread (void *arg1, void *arg2, void *arg3) {

    uint64_t tempo_inicio = k_cycle_get_32();
    uint64_t tempo_anterior = 0;
    uint64_t tempo_anterior_aq = 0;

    float fir_buffer[6] = {0.0f};
    uint8_t fir_idx = 0;
    
    const float cofs[6] = {-0.102534984577447,	0.135881019674349,	0.463527837691967,	0.463527837691967,	0.135881019674349,	-0.102534984577447};

    while (1) {

        struct adc_data_t *rx_data = k_fifo_get(&adc_fifo, K_FOREVER);
        
        if (rx_data != NULL) {
            tempo_inicio = k_cycle_get_32();

            fir_buffer[fir_idx] = (float)rx_data->value;

            float sinal_filtrado = 0.0f;
            uint8_t j = fir_idx;
            
            for (uint8_t i = 0; i < 6; i++) {
                sinal_filtrado += fir_buffer[j] * cofs[i];
                
                if (j == 0) {
                    j = 6 - 1;
                } else {
                    j--;
                }
            }

            fir_idx = (fir_idx + 1) % 6;

            uint16_t dado_16bits = (uint16_t) sinal_filtrado;

            uint8_t byte_alto = (dado_16bits >> 8) & 0xFF;
            uint8_t byte_baixo = dado_16bits & 0xFF;

            // 3. Transmite os 2 bytes de dados + o marcador de fim de linha '\n'
            uart_poll_out(uart0, byte_alto);
            uart_poll_out(uart0, byte_baixo);
            uart_poll_out(uart0, '\n'); // Caractere marcador de sincronismo

            // LOG_INF("Tempo transmissao: %d Tempo de aquisicao: %d", k_cyc_to_us_near32(tempo_inicio - tempo_anterior), k_cyc_to_us_near32(rx_data->timestamp - tempo_anterior_aq));

            tempo_anterior_aq = rx_data->timestamp;
            tempo_anterior = tempo_inicio;

        }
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