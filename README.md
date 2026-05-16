# Clyvo Loop -  Um ciclo contínuo de cuidado

Projeto desenvolvido para a disciplina **Disruptive Architectures: IoT, IoB & Generative IA**, como parte do Challenge FIAP 2026 da **Clyvo Vet**.

A **Clyvo Station** é um protótipo IoT simulado com ESP32 para apoiar o cuidado contínuo de pets, monitorando hidratação, ambiente e confirmação de medicação.

---

## Objetivo

Implementar um protótipo IoT funcional, usando simulação no Wokwi, com dashboard para exibir as informações coletadas por sensores e envio de dados para o ThingSpeak via HTTP.


---

## Funcionalidades

- Monitoramento do nível de água do pote do pet.
- Monitoramento da temperatura ambiente.
- Monitoramento da umidade ambiente.
- Alerta visual com LED.
- Alerta sonoro com buzzer para dose de medicamento pendente.
- Confirmação de medicação por botão físico.
- Dashboard HTTP local hospedado no ESP32.
- Envio dos dados para gráficos no ThingSpeak.

---

## Tecnologias Utilizadas

- ESP32
- PlatformIO
- Wokwi Simulator
- Arduino Framework
- DHT22
- Potenciômetro
- Botão
- LED
- Buzzer
- WebServer do ESP32
- ThingSpeak
- HTTP

---

## Componentes

| Componente | Função |
|---|---|
| ESP32 | Controlador principal |
| DHT22 | Mede temperatura e umidade |
| Potenciômetro | Simula o nível de água |
| Botão | Confirma a dose do medicamento |
| LED | Indica alerta ativo |
| Buzzer | Emite alerta sonoro |
| ThingSpeak | Exibe gráficos dos dados enviados |

---

## Regras do Protótipo

- Se o nível de água ficar abaixo de **30%**, o sistema gera alerta de água baixa.
- Se a temperatura passar de **30°C**, o sistema gera alerta de ambiente quente.
- Quando chega o horário simulado do medicamento, o LED liga e o buzzer toca.
- Quando o botão é pressionado, a dose é confirmada e o buzzer desliga.
- Se a dose não for confirmada dentro do tempo, o sistema registra dose não confirmada.

---

## Dashboard HTTP

O ESP32 hospeda uma página web local com os principais dados do protótipo:

- nível de água;
- temperatura;
- umidade;
- status da medicação;
- alerta atual.

No Wokwi for VS Code, o dashboard pode ser acessado por:

```txt
http://localhost:8181
```

Caso a porta esteja ocupada, altere ela no arquivo:

```txt
clyvo-loop/wokwi.toml
```

Exemplo:

```toml
[[net.forward]]
from = "localhost:8182"
to = "target:80"
```

Nesse caso, o dashboard será acessado por:

```txt
http://localhost:8182
```

---

## ThingSpeak

O projeto envia os dados para um canal do ThingSpeak com **4 campos**:

| Field | Informação |
|---|---|
| Field 1 | Nível de água |
| Field 2 | Temperatura |
| Field 3 | Umidade |
| Field 4 | Status do medicamento |

Valores do campo de medicação:

| Valor | Status |
|---|---|
| 0 | Sem dose pendente |
| 1 | Dose pendente |
| 2 | Dose confirmada |
| 3 | Dose não confirmada |

---

## Como Executar

### 1. Instalar extensões no VS Code

Instale as extensões:

- PlatformIO IDE
- Wokwi Simulator

### 2. Abrir o projeto

Abra no VS Code a pasta raiz do projeto, onde está o arquivo:

```txt
platformio.ini
```

### 3. Compilar

No PlatformIO, execute:

```txt
Project Tasks > clyvo-loop > General > Build
```

A compilação deve finalizar com:

```txt
SUCCESS
```

### 4. Rodar no Wokwi

Abra o arquivo:

```txt
clyvo-loop/diagram.json
```

Clique em **Play** no Wokwi Simulator.

### 5. Acessar o dashboard

Com a simulação rodando, acesse:

```txt
http://localhost:8181
```

---

## Configuração de Wi-Fi

Para rodar no Wokwi, mantenha:

```cpp
const char* SECRET_SSID = "Wokwi-GUEST";
const char* SECRET_PW = "";
```

Para rodar em uma placa ESP32 física, troque pelo nome e senha da sua rede:

```cpp
const char* SECRET_SSID = "NOME_DA_REDE";
const char* SECRET_PW = "SENHA_DA_REDE";
```

---

## Como Testar

### Nível de água

Mova o potenciômetro no Wokwi.

Se o nível ficar abaixo de **30%**, o LED liga e o dashboard mostra alerta de água baixa.

### Temperatura

Altere a temperatura do DHT22 para acima de **30°C**.

O LED liga e o dashboard mostra alerta de ambiente quente.

### Umidade

Altere a umidade do DHT22.

O valor será atualizado no dashboard HTTP e enviado ao ThingSpeak.

### Medicação

Aguarde o lembrete de medicamento.

Quando a dose ficar pendente:

- o LED liga;
- o buzzer toca;
- o dashboard mostra **Dose pendente**.

Ao pressionar o botão:

- a dose é confirmada;
- o buzzer desliga;
- o dashboard mostra **Dose confirmada**.

---

## Resultados Parciais

O protótipo entrega uma simulação funcional de IoT com:

- circuito no Wokwi;
- leitura de sensores;
- dashboard HTTP local;
- envio para ThingSpeak;
- alerta visual;
- alerta sonoro;
- confirmação física de medicação;
- console organizado para demonstração.

Esses resultados demonstram a viabilidade inicial da **Clyvo Station** como módulo IoT da solução **Clyvo Loop**.

---

## Observações

- O projeto é uma simulação acadêmica.
- A temperatura e a umidade representam o ambiente, não o corpo do pet.
- O potenciômetro simula o nível de água.
- O botão simula a confirmação da dose pelo tutor.
- O projeto não realiza diagnóstico veterinário.
- O projeto não utiliza inteligência artificial.

---

## Integrantes do Grupo

- **Enzo Monteiro Maciel - RM563734**
- **Gabriel Cabral Mendes - RM563230**
- **Matheus de Almeida Sousa - RM563557**