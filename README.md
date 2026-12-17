# Garçonerus — Robô Auto-Estabilizador com Telemetria IoT e Controle PID Remoto

O **Garçonerus** é um sistema embarcado distribuído para controle em tempo real e monitoramento remoto de um robô auto-estabilizador de duas rodas, projetado para o transporte de cargas leves em ambientes internos (como o cenário de um restaurante).

A arquitetura divide o processamento crítico de tempo real — aquisição de sensores, filtragem de ângulo, malha de controle PID e acionamento dos atuadores em *bare metal* — da camada de conectividade e visualização em nuvem/rede local (gateway IoT via MQTT e Dashboard em Node-RED).

---

## 🏗️ Arquitetura do Sistema

```text
[IMU GY-80 / Encoders / Motores / LCD]
                 ▲
                 │ (I2C, PWM, PCINT, GPIO)
                 ▼
      [ATmega328P (Bare Metal)]
                 ▲
                 │ UART (9600 bps, 8N1)
                 ▼
        [ESP32 (Wi-Fi / MQTT)]
                 ▲
                 │ Wi-Fi (AP: Interneterus)
                 ▼
  [Broker Mosquitto + Node-RED Dashboard]
```

* **Camada de Controle em Tempo Real (`firmware_atmega/`):** Desenvolvida em C (*bare metal*, manipulação direta de registradores) para o **ATmega328P** (Arduino Uno). Opera com um escalonador cooperativo (*Time-Triggered Scheduler* — TTS) disparado a cada 1 ms pelo **Timer1** em modo CTC.
* **Camada de Conectividade IoT (`firmware_esp32/`):** Desenvolvida em C++ (PlatformIO/Arduino Framework) para o **ESP32**. Atua como *gateway* bidirecional entre a `Serial2` do ATmega e o broker MQTT, serializando a telemetria em JSON e repassando comandos de ajuste remoto do PID.
* **Interface Gráfica e Telemetria (`node_red/`):** Dashboard desenvolvido em **Node-RED** (`node-red-dashboard`) para visualização em tempo real do ângulo de inclinação (*pitch*), corrente, erro do controlador, parcelas $P$, $I$, $D$ e ajuste remoto das constantes $K_p$, $K_i$ e $K_d$.

---

## ⚙️ Detalhamento do Firmware ATmega328P (Bare Metal)

Todo o controle no ATmega328P foi implementado sem bibliotecas prontas do Arduino, utilizando acesso direto aos registradores AVR e proteção de seções críticas com `ATOMIC_BLOCK(ATOMIC_RESTORESTATE)`. Interfaces e módulos de escopo do projeto são implementadas em `include/` e `src/`, enquanto drivers mais genéricos e reutilizáveis foram implementados nos seus respectivos diretórios em `lib/`.

### 1. Escalonador Time-Triggered (`timer1.c` e `main.c`)
O **Timer1** é configurado em modo **CTC** com prescaler `8` e valor de comparação `OCR1A = (F_CPU / (8UL * 1000UL)) - 1`, gerando uma interrupção (`TIMER1_COMPA_vect`) a **1 kHz (1 ms)** que atualiza o escalonador (`Task_Update()`).

As tarefas periódicas escalonadas no `main.c` são:

| Task | Período | Frequência | Offset | Função |
| :--- | :---: | :---: | :---: | :--- |
| `control_task` | `10 ms` | `100 Hz` | `0 ms` | Lê a IMU (GY-80), atualiza o filtro complementar, calcula a saída PID e aciona os motores. |
| `reader_task` | `20 ms` | `50 Hz` | `0 ms` | Lê comandos `SET:kp,ki,kd\n` vindos do ESP32 pela UART e atualiza os ganhos do PID. |
| `writer_task` | `100 ms` | `10 Hz` | `5 ms` | Empacota e envia os 9 valores de telemetria em CSV via UART para o ESP32. |
| `display_task` | `500 ms` | `2 Hz` | `0 ms` | Atualiza os valores de `Kp`, `Ki` e `Kd` no display LCD 16x2. |

### 2. Estimação de Ângulo e Filtro Complementar (`filter.c`)
* **IMU:** Módulo **GY-80** lido via barramento TWI/I2C (`100 kHz`), utilizando o acelerômetro **ADXL345** ($\pm 2g$) e o giroscópio **L3G4200D** ($\pm 250^\circ/\text{s}$), com calibração inicial de 128 amostras do giroscópio.
* **Cálculo de inclinação sem `<math.h>`:** Para economizar memória e tempo de processamento no ATmega328P, o ângulo pelo acelerômetro é calculado por uma aproximação otimizada de `atan2(y, x)` (`normalized_atan2`), utilizando uma `union` entre `float` e `uint32_t` (erro máximo de $\approx 0{,}162^\circ$).
* **Filtro Complementar (100 Hz, $\Delta t = 0{,}01\text{ s}$, $\alpha = 0{,}96$):**
  $$\theta_k = \alpha \cdot (\theta_{k-1} + \omega_y \cdot \Delta t) + (1 - \alpha) \cdot \theta_{\text{accel}}$$

### 3. Controlador PID (`pid.c`)
* **Execução:** `100 Hz` ($\Delta t = 0{,}01\text{ s}$).
* **Ganhos iniciais configurados:** $K_p = 10{,}0$, $K_i = 0{,}5$, $K_d = 0{,}5$, $\text{setpoint} = 0{,}0^\circ$.
* **Saturação e Anti-Windup:** Saída limitada em $[-255, 255]$ e termo integral limitado em $[-20{,}0, 20{,}0]$ (`integralMax`).
* **Proteção contra queda (`PITCH_MAX_FAIL_DEG`):** Se o ângulo ultrapassar $\pm 30{,}0^\circ$, o controlador executa `pid_reset()` e retorna saída `0` para desarmar os motores.
* **Atualização em tempo real:** Leitura e escrita atômicas de `Kp`, `Ki`, `Kd` e `setpoint`, permitindo sintonia dinâmica via UART sem corromper o cálculo na malha de controle.

### 4. Acionamento dos Motores (`motor.c`)
* **Timer2** configurado para **PWM com correção de fase (8 bits, `TOP = 255`)**, prescaler `8` ($\approx 3{,}92\text{ kHz}$ com clock de `16 MHz`).
* Controle de sentido via pinos digitais conectados à ponte H e magnitude via registradores `OCR2A` (esquerdo) e `OCR2B` (direito).

### 5. Leitura dos Encoders (`encoder.c`)
* Implementado via interrupções de mudança de pino (**PCINT**) nos canais A de ambos os motores, com pull-ups internos habilitados e leitura atômica dos acumuladores `left_ticks` e `right_ticks`.

### 6. Display LCD 16x2 (`lcd.c`)
* Driver *bare metal* em modo **4 bits** (envio por *nibbles* com temporizações conforme o datasheet), exibindo em tempo real os ganhos `P`, `I` e `D` formatados com `dtostrf`.

### 7. Drivers de Periféricos e Sensores (`lib/`)

A camada de abstração de hardware em `lib/` encapsula a comunicação de baixo nível com os periféricos internos do microcontrolador ATmega328P e os circuitos integrados do módulo IMU GY-80.

*   **Barramento I2C/TWI (`lib/twi/`):**
    Implementa o driver mestre para o periférico de hardware TWI (*Two Wire Interface*) do ATmega328P. O módulo configura os registradores `TWSR` e `TWBR` para operar na frequência padrão de 100 kHz. Oferece suporte a operações com sinalizações de `START`, `REPEATED START` e `STOP`, escritas e leituras de registradores individuais, além de leituras sequenciais contínuas (`twi_readBurst`). Inclui a rotina de proteção `twi_recoverBus()`, que desabilita o periférico e comuta a linha de clock (`SCL`) por 9 ciclos para liberar o barramento caso um dispositivo escravo fique travado mantendo a linha `SDA` em nível lógico baixo.

*   **Comunicação Serial (`lib/usart/`):**
    Driver assíncrono para o periférico USART0 do ATmega328P. Configura os registradores `UBRR0H/L`, `UCSR0B` e `UCSR0C` para comunicação serial no formato de 8 bits de dados, 1 stop bit e sem paridade (8N1). A recepção de dados é realizada de forma assíncrona por interrupção através da `ISR(USART_RX_vect)`, alimentando um buffer circular em RAM com capacidade de 64 bytes. A extração não-bloqueante de comandos é feita pela função `usart_getLine()`, que copia linhas delimitadas por `\n` sob proteção de blocos atômicos. O driver fornece também funções utilitárias para conversão e envio de números inteiros com sinal e valores de ponto flutuante.

*   **Acelerômetro ADXL345 (`lib/adxl345/`):**
    Abstração do acelerômetro digital de 3 eixos no endereço I2C `0x53`. Durante a inicialização, a função `adxl345_init()` valida o identificador de dispositivo no registrador `DEVID` (`0xE5`), coloca o componente em modo de medição através do registrador `POWER_CTL` (0x2D) e ajusta a escala dinâmica e o formato de dados em resolução completa no registrador `DATA_FORMAT` (0x31). A leitura das acelerações brutas dos eixos é executada via leitura em *burst* de 6 bytes a partir do registrador `DATAX0` (0x32).

*   **Giroscópio L3G4200D (`lib/l3g4200d/`):**
    Abstração do giroscópio digital de 3 eixos no endereço I2C `0x69`. A inicialização em `l3g4200d_init()` confirma a presença do CI checando o registrador `WHO_AM_I` (`0xD3`), habilita a operação dos 3 eixos e a taxa de saída de dados (ODR) em `CTRL_REG1`, e ativa o modo *Block Data Update* (BDU) e a escala de medição em `CTRL_REG4`. As leituras contínuas dos registradores de saída (`OUT_X_L` a `OUT_Z_H`) utilizam o bit de auto-incremento de endereço (`0x80`) em cada transação I2C.

*   **Módulo IMU GY-80 (`lib/gy80/`):**
    Camada de integração que combina os drivers dos sensores ADXL345 e L3G4200D em uma única interface. Provê funções para inicialização unificada (`gy80_init`), teste de conectividade dos sensores no barramento (`gy80_ping`) e calibração de *offset* estático do giroscópio (`gy80_calibrateGyro`), que calcula a média de amostras em repouso para mitigar desvios de *bias*. A função `gy80_read()` obtém os pacotes brutos dos dois sensores e aplica a subtração do desvio calculado sobre as leituras do giroscópio antes de disponibilizar os dados para o filtro de inclinação.

---

## 🔌 Pinagem Completa (ATmega328P / Arduino Uno)

| Módulo / Função | Pino ATmega328P | Pino Arduino Uno | Observação |
| :--- | :---: | :---: | :--- |
| **Motor Esq. PWM** | `PB3` (`OC2A`) | `D11` | Saída PWM Timer2 |
| **Motor Dir. PWM** | `PD3` (`OC2B`) | `D3` | Saída PWM Timer2 |
| **Motor 1 Direção** | `PD2`, `PD4` | `D2`, `D4` | `IN1`, `IN2` da ponte H |
| **Motor 2 Direção** | `PD5`, `PD6` | `D5`, `D6` | `IN3`, `IN4` da ponte H |
| **Encoder Esq. (A/B)** | `PC0`, `PC1` | `A0`, `A1` | Interrupção `PCINT8` (`PCIE1`) |
| **Encoder Dir. (A/B)** | `PB0`, `PB1` | `D8`, `D9` | Interrupção `PCINT0` (`PCIE0`) |
| **LCD RS / E** | `PB5` / `PD7` | `D13` / `D7` | Controle do display |
| **LCD D4 / D5** | `PC2` / `PC3` | `A2` / `A3` | Barramento de dados (4 bits) |
| **LCD D6 / D7** | `PB2` / `PB4` | `D10` / `D12` | Barramento de dados (4 bits) |
| **UART TX / RX** | `PD1` / `PD0` | `D1` / `D0` | Comunicação com ESP32 (`9600 bps`) |
| **I2C SDA / SCL** | `PC4` / `PC5` | `A4` / `A5` | Comunicação com IMU GY-80 (`100 kHz`) |

---

## 🔗 Integração ATmega328P ↔ ESP32 e Protocolo UART

### Ligação Física (Adaptação de Nível Lógico 5V ↔ 3.3V)
Como o ATmega328P opera em **5V** e o ESP32 em **3.3V**, utiliza-se um divisor de tensão na linha TX do ATmega:
* **ATmega TX (`D1`)** $\rightarrow$ Resistor $1\text{ k}\Omega$ $\rightarrow$ **ESP32 `GPIO 16` (`RX2`)** $\rightarrow$ Resistor $2\text{ k}\Omega$ $\rightarrow$ **GND**
* **ESP32 `GPIO 17` (`TX2`)** $\rightarrow$ **ATmega RX (`D0`)** (direto)
* **GND ATmega** $\leftrightarrow$ **GND ESP32** (referência comum)

### Contrato de Comunicação Serial (`9600 bps`, `8N1`)
* **Telemetria (ATmega $\rightarrow$ ESP32 a cada `100 ms`):**
  String CSV terminada em `\n` com **9 campos** (o campo de corrente é enviado como `0` atualmente para manter compatibilidade com o parser do ESP32 e o dashboard):
  ```text
  angulo,0,erro,P,I,D,kp,ki,kd\n
  ```
* **Ajuste Remoto de PID (ESP32 $\rightarrow$ ATmega):**
  Comando disparado sempre que uma mensagem JSON chega no tópico MQTT de comando:
  ```text
  SET:kp,ki,kd\n
  ```

---

## 📡 Tópicos MQTT e Formato de Dados (`main.cpp`)

* **Rede Wi-Fi dedicada:** `Interneterus` (roteador em modo AP para operação offline em bancada/apresentação).
* **Broker MQTT local (Mosquitto):** `192.168.100.200:1883`

### 1. Telemetria (`Publish` pelo ESP32)
* **Tópico:** `ufes/erus_robo/telemetria`
* **Payload JSON** (o campo `digital` é enviado fixo em `0` para compatibilidade com o Dashboard):
  ```json
  {
    "angulo": -3.95,
    "corrente": 0.0,
    "digital": 0,
    "erro": 3.95,
    "P": 39.50,
    "I": 0.20,
    "D": -1.10,
    "kp": 10.0,
    "ki": 0.5,
    "kd": 0.5
  }
  ```

### 2. Comando de Ajuste PID (`Subscribe` pelo ESP32)
* **Tópico:** `ufes/erus_robo/pid_cmd`
* **Payload JSON:**
  ```json
  {
    "kp": 14.0,
    "ki": 1.5,
    "kd": 2.2
  }
  ```

---

## 📂 Estrutura do Repositório

```text
├── firmware_atmega/      # Firmware bare metal (ATmega328P)
│   ├── main.c            # Inicialização e escalonador TTS (tasks)
│   ├── timer1.c          # Tick global de 1 kHz (Timer1 CTC)
│   ├── filter.c          # Filtro complementar e atan2 otimizado
│   ├── pid.c             # Controlador PID com anti-windup e proteção
│   ├── motor.c           # PWM Timer2 (fase corrigida) e direção
│   ├── encoder.c         # Leitura por interrupção PCINT
│   └── lcd.c             # Driver LCD 16x2 em modo 4 bits
├── firmware_esp32/       # Projeto PlatformIO (ESP32)
│   └── src/main.cpp      # Gateway Serial2 <-> Wi-Fi/MQTT (ArduinoJson)
├── node_red/
│   └── flows.json        # Fluxo do Dashboard Node-RED
└── README.md
```

---

## 🚀 Como Executar o Projeto

### 1. Broker MQTT Local (Ubuntu)
```bash
sudo apt update && sudo apt install -y mosquitto mosquitto-clients
echo -e "listener 1883\nallow_anonymous true" | sudo tee /etc/mosquitto/conf.d/local.conf
sudo systemctl restart mosquitto
```

### 2. Dashboard Node-RED
1. Inicie o serviço:
   ```bash
   node-red
   ```
2. Acesse `http://localhost:1880`, importe `node_red/flows.json` (*Menu $\rightarrow$ Import*) e clique em **Deploy**.
3. Abra a interface gráfica em **`http://localhost:1880/ui`**.

### 3. Gravação dos Firmwares
* **ESP32:** Abra `firmware_esp32/` no VS Code com **PlatformIO**, confira as credenciais Wi-Fi e o IP do broker em `src/main.cpp` e realize o **Upload**.
* **ATmega328P:** Compile e grave os arquivos em `firmware_atmega/` utilizando `avr-gcc` e `avrdude` (ou PlatformIO).

---

## 👥 Autores

* **Enrico Polez**
* **Felipe Bruno** 
* **Vitor Tomé** 
