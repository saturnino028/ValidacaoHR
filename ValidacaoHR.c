#include <stdio.h>
#include <math.h>
#include "pico/stdlib.h"
#include "tflm_wrapper.h"
#include "fall_test_data.h"
#include "pico/bootrom.h"

#define bot_joy     22 //Botão Joystick - Bot
volatile uint32_t passado = 0; //Usada para implementar o debouncing

//Gerenciamento de interrupções - Botões
void botoes_callback(uint gpio, uint32_t events);

int main() {
    stdio_init_all();
    
    //Configuração do botao Joystick
    gpio_init(bot_joy);
    gpio_pull_up(bot_joy);
    gpio_set_dir(bot_joy, GPIO_IN);
    gpio_set_irq_enabled_with_callback(bot_joy, GPIO_IRQ_EDGE_FALL, true, &botoes_callback);

    // Aguarda o usuário abrir o monitor serial
    sleep_ms(4000); 

    printf("\n==========================================\n");
    printf("   VALIDACAO TINYML - RESIDENCIA CEPEDI   \n");
    printf("==========================================\n");

    if (tflm_init_model() != 0) {
        printf("Erro na inicializacao do interpretador TFLM!\n");
        return -1;
    }

    int total_acertos = 0;
    float soma_log_loss = 0;

    for (int i = 0; i < NUM_TEST_SAMPLES; i++) {
        float probabilidades[2];
        tflm_infer(test_features[i], probabilidades);

        // A classe predita é a de maior probabilidade
        int predicao = (probabilidades[1] > probabilidades[0]) ? 1 : 0;
        int label_real = test_labels[i];

        if (predicao == label_real) {
            total_acertos++;
        }

        // Cálculo do Log Loss individual para a métrica de erro 
        float p_correta = (label_real == 1) ? probabilidades[1] : probabilidades[0];
        soma_log_loss += -logf(p_correta + 1e-7f);
    }

    // Cálculos finais de métricas para o relatório
    float acuracia = ((float)total_acertos / NUM_TEST_SAMPLES) * 100.0f;
    float loss_medio = soma_log_loss / NUM_TEST_SAMPLES;

    printf("Amostras processadas: %d\n", NUM_TEST_SAMPLES);
    printf("Acuracia Local: %.2f%%\n", acuracia);
    printf("Loss Medio (Cross-Entropy): %.4f\n", loss_medio);
    printf("==========================================\n");

    while (true) {
        tight_loop_contents();
    }
}


/**
 * Coloca o Pico no modo gravação
 */
void modo_gravacao()
{    
    printf("Entrando no modo de gravacao...\n");
    reset_usb_boot(0, 0); 
}

/**
 * @brief trata a interrupção gerada pelos botões A e B da BitDog
 * @param gpio recebe o pino que gerou a interrupção
 * @param events recebe o evento que causou a interrupção
 */
void botoes_callback(uint gpio, uint32_t events)
{
    printf("Interrupcao");
    // Obtém o tempo atual em microssegundos
    uint32_t agora = to_us_since_boot(get_absolute_time());
    // Verifica se passou tempo suficiente desde o último evento
    if (agora - passado > 500000) // 500 ms de debouncing
    {
        passado  = agora;
            modo_gravacao();
    }
}