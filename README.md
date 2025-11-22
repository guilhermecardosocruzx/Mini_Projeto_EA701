Projeto de Monitoramento de Temperatura e Controle de Servo com AHT10 e SG90

Nomes: Guilherme Cardoso Cruz 250959
       Gabriel Barreira Cuba  206407

Objetivo

Este projeto tem como objetivo demonstrar o uso de sensores e atuadores em um sistema embarcado utilizando a plataforma Raspberry Pi Pico. O sistema utiliza um sensor de temperatura e umidade AHT10 para monitorar as condições ambientais e, dependendo da temperatura medida, aciona um servo motor SG90 para realizar uma ação mecânica. Além disso, um LED conectado ao pino GPIO 13 é usado para indicar quando a temperatura excede um limite pré-definido (29°C).

Componentes

Sensor AHT10: Utilizado para medir a temperatura e umidade do ambiente. O AHT10 se comunica com o Raspberry Pi Pico via I2C.

Servo Motor SG90: Atuador responsável por realizar movimentos baseados na temperatura. O servo motor é controlado por um sinal de PWM (Pulse Width Modulation), gerado pelo Raspberry Pi Pico.

LED RGB: Indicador visual de temperatura. O LED acende quando a temperatura ultrapassa 29°C.

Funcionamento
1. Leitura de Dados de Temperatura e Umidade

O sensor AHT10 é responsável pela medição da temperatura e umidade. O Raspberry Pi Pico se comunica com o AHT10 usando o barramento I2C (conectado aos pinos SDA e SCL do Pico), solicitando leituras periódicas. A cada leitura, a temperatura e umidade são armazenadas e usadas para acionar o LED e o servo motor.

2. Controle do LED

O LED (conectado ao GPIO 13) será aceso quando a temperatura medida pelo AHT10 ultrapassar 29°C.

Se a temperatura cair abaixo deste limite, o LED será apagado.

3. Controle do Servo Motor SG90

O servo motor SG90 está conectado ao pino GPIO 14 do Raspberry Pi Pico, sendo controlado por PWM. O servo motor realiza o movimento de acordo com a temperatura:

Se a temperatura estiver abaixo de 29°C, o servo ficará na posição 0°.

Se a temperatura ultrapassar 29°C, o servo será movido para a posição 180°.

4. Comunicação e Sincronização

O sistema é baseado em FreeRTOS, permitindo a execução de múltiplas tarefas de forma concorrente:

Uma task responsável pela leitura periódica do sensor AHT10.

Uma task que controla o servo motor com base na temperatura lida.

O LED é controlado pela leitura da temperatura, alterando seu estado de aceso/desligado conforme o limite de 29°C.

Diagrama de Conexões
Raspberry Pi Pico:

GPIO 0 (SDA) -> SDA do AHT10

GPIO 1 (SCL) -> SCL do AHT10

GPIO 13 -> LED (Indicação de temperatura)

GPIO 14 -> PWM do Servo SG90

VCC -> VCC do AHT10 e Servo

GND -> GND do AHT10 e Servo

Comportamento Esperado

Monitoramento da Temperatura: O sistema irá monitorar constantemente a temperatura medida pelo sensor AHT10.

Acionamento do LED: Quando a temperatura atingir ou ultrapassar 29°C, o LED no GPIO 13 será aceso.

Movimento do Servo Motor: Quando a temperatura ultrapassar 29°C, o servo será movido para a posição 180°. Caso contrário, o servo ficará na posição 0°.

Testes

Para testar o sistema:

Alimente o Raspberry Pi Pico com o código carregado e conectado aos componentes.

Observe o comportamento do LED. Ele deve acender quando a temperatura exceder 29°C e apagar quando estiver abaixo deste valor.

Observe o movimento do servo. Ele deve se mover para 0° quando a temperatura estiver abaixo de 29°C e para 180° quando a temperatura estiver acima de 29°C.

Dependências

Este projeto utiliza o framework FreeRTOS para multitarefa e controle assíncrono. Além disso, é necessário o Pico SDK para interação com o Raspberry Pi Pico e a biblioteca para o controle de PWM e I2C.

Certifique-se de ter o Pico SDK instalado corretamente e configure seu ambiente de desenvolvimento para compilar o código para o Raspberry Pi Pico.

Como Compilar e Carregar o Código

Instale o SDK do Raspberry Pi Pico: Siga as instruções da documentação oficial do Raspberry Pi Pico
 para instalar o SDK.

Compilar o Projeto:

Clone o repositório ou baixe o código fonte.

Use CMake para gerar os arquivos de construção. No terminal, dentro da pasta do projeto, execute:

mkdir build
cd build
cmake ..
make


Carregar o Código para o Raspberry Pi Pico:

Conecte o Raspberry Pi Pico ao computador enquanto ele estiver no modo bootloader.

O Raspberry Pi Pico será montado como um dispositivo de armazenamento USB.

Copie o arquivo .uf2 gerado para o Pico.

Monitoramento Serial:

Use o terminal serial para visualizar as leituras de temperatura e os estados do sistema.

Licença

Este projeto está licenciado sob a MIT License
.