```markdown
# Robô Auto-Estabilizador com Telemetria IoT e Controle PID Remoto

Sistema embarcado distribuído para controle e monitoramento em tempo real de um robô auto-estabilizador. A arquitetura divide o processamento crítico de tempo real (leitura de sensores e malha de controle PID em *bare metal*) da camada de conectividade e visualização remota (telemetria via MQTT e Dashboard em Node-RED).

---

## 🏗️ Arquitetura do Sistema

```text
[Sensores & Motores] ◀──▶ [ATmega328P (Bare Metal)] ◀──(UART)──▶ [ESP32 (Wi-Fi/MQTT)] ◀──(Wi-Fi)──▶ [Broker MQTT + Node-RED Dashboard]

```

* **Camada de Controle em Tempo Real (`firmware_atmega/`):** Programada em C (*bare metal*, manipulação direta de registradores) no microcontrolador ATmega328P. Responsável pela aquisição dos sensores, cálculo do erro, execução da malha PID e acionamento dos atuadores.
* **Camada de Conectividade IoT (`firmware_esp32/`):** Programada em C++ (PlatformIO/Arduino Framework) no ESP32. Atua como *gateway* bidirecional, recebendo os pacotes de telemetria via UART2, serializando em JSON e publicando no broker MQTT, além de escutar comandos de ajuste das constantes PID.
* **Interface Gráfica e Telemetria (`node_red/`):** Dashboard desenvolvido em Node-RED (`node-red-dashboard`) para visualização em tempo real da inclinação, corrente dos motores, estado do sensor digital, erro do controlador, parcelas $P$, $I$, $D$ e ajuste remoto dos ganhos $K_p$, $K_i$ e $K_d$.

---

## 📂 Estrutura do Repositório

```text
├── firmware_atmega/      # Código-fonte bare metal do controlador PID (ATmega328P)
├── firmware_esp32/       # Projeto PlatformIO do gateway IoT (ESP32 + MQTT + ArduinoJson)
│   └── src/
│       └── main.cpp      # Firmware principal (comunicação Serial2 <-> MQTT)
├── node_red/             # Fluxo exportado do Node-RED (flows.json)
└── README.md

```

---

## 🔌 Conexão de Hardware e Protocolo UART

### Ligação Física (ATmega 5V ↔ ESP32 3.3V)

Como o ATmega opera em nível lógico de **5V** e o ESP32 opera em **3.3V**, é obrigatório o uso de um divisor de tensão na linha TX do ATmega:

* **ATmega TX** $\rightarrow$ Resistor $1\text{ k}\Omega$ $\rightarrow$ **ESP32 GPIO 16 (RX2)** $\rightarrow$ Resistor $2\text{ k}\Omega$ $\rightarrow$ **GND**
* **ESP32 GPIO 17 (TX2)** $\rightarrow$ **ATmega RX** (direto)
* **GND ATmega** $\leftrightarrow$ **GND ESP32** (referência comum)

### Contrato de Comunicação Serial (`115200 bps`, `8N1`)

* **Telemetria (ATmega $\rightarrow$ ESP32 a cada 100 ms):**
String CSV terminada em `\n`:
```text
angulo,corrente,sensor_digital,erro,P,I,D,kp,ki,kd\n

```


* **Ajuste Remoto (ESP32 $\rightarrow$ ATmega):**
Comando disparado ao atualizar as constantes no Dashboard:
```text
SET:kp,ki,kd\n

```



---

## 📡 Tópicos MQTT e Formato de Dados

* **Broker Local:** Mosquitto (`porta 1883`)
* **Tópico de Telemetria (`Publish` pelo ESP32):** `ufes/erus_robo/telemetria`
```json
{
  "angulo": -3.95,
  "corrente": 0.38,
  "digital": 1,
  "erro": 3.95,
  "P": 55.30,
  "I": 5.92,
  "D": -1.10,
  "kp": 14.0,
  "ki": 1.5,
  "kd": 2.2
}

```


* **Tópico de Comando (`Subscribe` pelo ESP32):** `ufes/erus_robo/pid_cmd`
```json
{
  "kp": 14.0,
  "ki": 1.5,
  "kd": 2.2
}

```



---

## 🚀 Como Executar o Projeto

### 1. Infraestrutura de Rede e Broker MQTT (Ubuntu)

Para garantir portabilidade em bancada e apresentações sem depender de redes externas, o sistema utiliza um roteador dedicado em modo AP (`Interneterus`) com IP estático no servidor (`192.168.100.200`):

```bash
# Instalar e configurar o broker Mosquitto na rede local
sudo apt update && sudo apt install -y mosquitto mosquitto-clients
echo -e "listener 1883\nallow_anonymous true" | sudo tee /etc/mosquitto/conf.d/local.conf
sudo systemctl restart mosquitto

```

### 2. Iniciar o Dashboard no Node-RED

1. Inicie o Node-RED no terminal:
```bash
node-red

```


2. Acesse o editor em `http://localhost:1880`, importe o arquivo `node_red/flows.json` (Menu $\rightarrow$ *Import*) e clique em **Deploy**.
3. Acesse a interface gráfica em **`http://localhost:1880/ui`**.

### 3. Compilar e Gravar os Firmwares

* **ESP32:** Abra a pasta `firmware_esp32/` no VS Code com a extensão **PlatformIO**, ajuste as credenciais de rede em `src/main.cpp` se necessário e execute o **Upload**.
* **ATmega328P:** Compile e grave o firmware contido em `firmware_atmega/` utilizando `avr-gcc` e `avrdude` (ou PlatformIO).

---

## 👥 Autores

* **Felipe Bruno** — Arquitetura IoT, Firmware ESP32 (MQTT/UART), Rede Portátil e Dashboard Node-RED
* **Enrico Polez** — Controle PID, Drivers de Sensores/Atuadores e Firmware *Bare Metal* (ATmega328P)
* **Vitor Tomé**  — Controle PID, Drivers de Sensores/Atuadores e Firmware *Bare Metal* (ATmega328P)
