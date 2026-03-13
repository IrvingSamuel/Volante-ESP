/**
 * Volante de Corrida ESP32
 * 
 * Projeto: Volante para jogos de corrida usando ESP32 + Encoder Rotativo + Sensor Hall
 * 
 * Conexões:
 * - Encoder Rotativo:
 *   - GND  -> GND
 *   - VCC  -> 3.3V
 *   - CLK  -> GPIO 25
 *   - DT   -> GPIO 26
 *   - SW   -> GPIO 27
 * 
 * - Sensor Hall (Acelerador):
 *   - VCC  -> 3.3V
 *   - GND  -> GND
 *   - OUT  -> GPIO 32
 * 
 * O ESP32 funciona como um gamepad Bluetooth!
 */

#include <Arduino.h>
#include <BleGamepad.h>

// ============== CONFIGURAÇÕES ==============

// Pinos do encoder rotativo
#define ENCODER_CLK 25
#define ENCODER_DT  26
#define ENCODER_SW  27

// Pino do sensor Hall (acelerador)
#define PINO_HALL 32

// Calibração do sensor Hall
// Estes valores serão ajustados automaticamente
#define HALL_SUAVIZACAO 0.2f  // Filtro para leitura suave

// Configurações do volante
#define VOLANTE_MIN 0
#define VOLANTE_MAX 32767
#define VOLANTE_CENTRO 16383

// Sensibilidade: quanto o volante move por detent do encoder
// 20 detents do encoder = ponta a ponta → 32767/20 ≈ 1638
#define PASSOS_POR_DETENT 4        // Encoder KY-040: 4 transições por detent
#define SENSIBILIDADE_DETENT 1638  // Movimento por detent completo

// Debounce do encoder (microsegundos)
#define DEBOUNCE_US 500  // Ignora transições em menos de 500us

// Suavização da saída (0.0 = sem filtro, 1.0 = trava)
#define SUAVIZACAO 0.3f

// Intervalo de atualização (ms)
#define INTERVALO_ATUALIZACAO 5  // 200Hz para resposta imediata

// ============== VARIÁVEIS GLOBAIS ==============

// Criar gamepad Bluetooth
BleGamepad gamepad("ESP32 Volante", "DIY Racing", 100);

// Configuração do gamepad
BleGamepadConfiguration config;

// Contador de passos do encoder (raw, incrementa/decrementa por transição)
volatile int32_t contadorEncoder = 0;

// Tabela de quadratura: [estadoAnterior][estadoAtual] → direção
// Estados: 00=0, 01=1, 10=2, 11=3
// Retorna: 0=inválido, 1=horário, -1=anti-horário
const int8_t TABELA_QUADRATURA[4][4] = {
    // para: 00  01  10  11
    /* 00 */ { 0, -1,  1,  0},
    /* 01 */ { 1,  0,  0, -1},
    /* 10 */ {-1,  0,  0,  1},
    /* 11 */ { 0,  1, -1,  0}
};

// Estado anterior (2 bits: CLK|DT)
volatile uint8_t estadoAnteriorEncoder = 0;

// Debounce
volatile unsigned long ultimaTransicaoMicros = 0;

// Posição suavizada do volante
float posicaoSuavizada = (float)VOLANTE_CENTRO;

// Valor anterior para detectar mudanças
int16_t valorVolanteAnterior = VOLANTE_CENTRO;

// Estado do botão do encoder
bool estadoBotaoEncoder = false;

// Sensor Hall (acelerador)
float hallSuavizado = 0;
int hallRepouso = 0;    // Valor em repouso (sem imã) - capturado no boot
int hallMax = 0;        // Valor máximo detectado (imã perto, lado positivo)
bool hallCalibrado = false;
int16_t aceleradorAnterior = 0;

// ============== FUNÇÕES ==============

/**
 * Interrupção do encoder - máquina de estados de quadratura
 * Usa tabela de lookup para validar transições e eliminar bounce
 */
void IRAM_ATTR lerEncoder() {
    // Debounce temporal
    unsigned long agora = micros();
    if ((agora - ultimaTransicaoMicros) < DEBOUNCE_US) return;
    ultimaTransicaoMicros = agora;
    
    // Lê estado atual dos dois pinos como 2 bits
    uint8_t estadoAtual = (digitalRead(ENCODER_CLK) << 1) | digitalRead(ENCODER_DT);
    
    // Consulta tabela de quadratura
    int8_t direcao = TABELA_QUADRATURA[estadoAnteriorEncoder][estadoAtual];
    
    // Só conta transições válidas E clampa o contador nos limites
    if (direcao != 0) {
        int32_t novo = contadorEncoder + direcao;
        // Limite: PASSOS_POR_DETENT transições por detent, 20 detents por lado
        // = (32767 / SENSIBILIDADE_DETENT) * PASSOS_POR_DETENT de cada lado
        int32_t limiteMax = ((int32_t)(VOLANTE_MAX - VOLANTE_CENTRO) * PASSOS_POR_DETENT) / SENSIBILIDADE_DETENT;
        int32_t limiteMin = -limiteMax;
        if (novo > limiteMax) novo = limiteMax;
        if (novo < limiteMin) novo = limiteMin;
        contadorEncoder = novo;
    }
    
    estadoAnteriorEncoder = estadoAtual;
}

/**
 * Converte contador do encoder em posição do volante com suavização
 */
int16_t obterPosicaoVolante() {
    // Lê contador atomicamente
    noInterrupts();
    int32_t contador = contadorEncoder;
    interrupts();
    
    // Converte transições em posição
    // Cada PASSOS_POR_DETENT transições = 1 detent = SENSIBILIDADE_DETENT unidades
    float posicaoAlvo = (float)VOLANTE_CENTRO + 
                        ((float)contador / (float)PASSOS_POR_DETENT) * (float)SENSIBILIDADE_DETENT;
    
    // Clampa ao range válido
    if (posicaoAlvo > (float)VOLANTE_MAX) posicaoAlvo = (float)VOLANTE_MAX;
    if (posicaoAlvo < (float)VOLANTE_MIN) posicaoAlvo = (float)VOLANTE_MIN;
    
    // Suavização exponencial para giro fluido
    posicaoSuavizada += (1.0f - SUAVIZACAO) * (posicaoAlvo - posicaoSuavizada);
    
    return (int16_t)posicaoSuavizada;
}

/**
 * Lê o sensor Hall e converte para valor do acelerador (0 a 32767)
 * Só usa o lado POSITIVO (valores acima do repouso)
 * 0 = sem aceleração, 32767 = aceleração total
 */
int16_t lerAcelerador() {
    int leitura = analogRead(PINO_HALL);
    
    // Suavização
    hallSuavizado += HALL_SUAVIZACAO * ((float)leitura - hallSuavizado);
    int valorHall = (int)hallSuavizado;
    
    // Só considera valores ACIMA do repouso (lado positivo do imã)
    if (valorHall <= hallRepouso) return 0;
    
    // Auto-calibração: expande o máximo conforme detecta novos valores positivos
    if (valorHall > hallMax) hallMax = valorHall;
    
    // Precisa de range mínimo para considerar calibrado
    int range = hallMax - hallRepouso;
    if (range < 50) return 0;  // Ainda não calibrou o suficiente
    hallCalibrado = true;
    
    // Mapeia: hallRepouso = 0, hallMax = 32767
    long acelerador = ((long)(valorHall - hallRepouso) * 32767L) / (long)range;
    
    // Clampa
    if (acelerador < 0) acelerador = 0;
    if (acelerador > 32767) acelerador = 32767;
    
    return (int16_t)acelerador;
}

/**
 * Centraliza o volante (reset)
 */
void centralizarVolante() {
    noInterrupts();
    contadorEncoder = 0;
    interrupts();
    posicaoSuavizada = (float)VOLANTE_CENTRO;
    Serial.println("Volante centralizado!");
}

/**
 * Exibe informações no Serial Monitor
 */
void exibirDebug(int16_t valorVolante, int16_t valorAcelerador) {
    static unsigned long ultimoDebug = 0;
    
    // Debug a cada 200ms
    if (millis() - ultimoDebug >= 200) {
        float angulo = ((float)(valorVolante - VOLANTE_CENTRO) / (float)VOLANTE_CENTRO) * 450.0f;
        
        int hallRaw = (int)hallSuavizado;
        float acelPct = (valorAcelerador / 32767.0f) * 100.0f;
        
        Serial.print("Volante: ");
        Serial.print(angulo, 1);
        Serial.print("° | Hall raw: ");
        Serial.print(hallRaw);
        Serial.print(" [rep:");
        Serial.print(hallRepouso);
        Serial.print(" max:");
        Serial.print(hallMax);
        Serial.print("] | Acel: ");
        Serial.print(acelPct, 0);
        Serial.println("%");
        
        ultimoDebug = millis();
    }
    
    // Debug do botão do encoder
    bool btnAtual = !digitalRead(ENCODER_SW);
    static bool btnAnterior = false;
    
    if (btnAtual != btnAnterior) {
        Serial.print("Botao Encoder: ");
        Serial.println(btnAtual ? "PRESSIONADO" : "solto");
        btnAnterior = btnAtual;
    }
}

// ============== SETUP ==============

void setup() {
    Serial.begin(115200);
    Serial.println();
    Serial.println("========================================");
    Serial.println("   ESP32 Volante de Corrida v2.0");
    Serial.println("        (Encoder Rotativo)");
    Serial.println("========================================");
    Serial.println();
    
    // Configura os pinos do encoder
    pinMode(ENCODER_CLK, INPUT_PULLUP);
    pinMode(ENCODER_DT, INPUT_PULLUP);
    pinMode(ENCODER_SW, INPUT_PULLUP);
    
    // Configura sensor Hall (acelerador)
    pinMode(PINO_HALL, INPUT);
    analogReadResolution(12);  // 12 bits = 0-4095
    
    // Leitura inicial do Hall para definir repouso
    hallSuavizado = (float)analogRead(PINO_HALL);
    // Média de 20 leituras para repouso estável
    float soma = 0;
    for (int i = 0; i < 20; i++) {
        soma += analogRead(PINO_HALL);
        delay(5);
    }
    hallRepouso = (int)(soma / 20.0f);
    hallSuavizado = (float)hallRepouso;
    hallMax = hallRepouso;
    Serial.print("Hall repouso: ");
    Serial.println(hallRepouso);
    
    // Lê estado inicial dos pinos (2 bits: CLK|DT)
    estadoAnteriorEncoder = (digitalRead(ENCODER_CLK) << 1) | digitalRead(ENCODER_DT);
    ultimaTransicaoMicros = micros();
    
    // Interrupções em AMBOS os pinos para quadratura completa (4x resolução)
    attachInterrupt(digitalPinToInterrupt(ENCODER_CLK), lerEncoder, CHANGE);
    attachInterrupt(digitalPinToInterrupt(ENCODER_DT), lerEncoder, CHANGE);
    
    // Configura o gamepad
    config.setAutoReport(false);  // Controle manual do envio
    config.setControllerType(CONTROLLER_TYPE_GAMEPAD);
    config.setButtonCount(8);     // 8 botões (para expansão futura)
    config.setHatSwitchCount(0);  // Sem D-pad
    
    // Habilita eixos
    config.setIncludeXAxis(true);   // Volante (esquerda/direita)
    config.setIncludeYAxis(true);   // Para acelerador/freio futuros
    config.setIncludeZAxis(true);
    config.setIncludeRxAxis(true);
    config.setIncludeRyAxis(true);
    config.setIncludeRzAxis(true);
    
    // Inicia o gamepad Bluetooth
    gamepad.begin(&config);
    
    Serial.println("Iniciando Bluetooth...");
    Serial.println("Procure por 'ESP32 Volante' no seu PC/celular");
    Serial.println();
    Serial.println("Controles:");
    Serial.println("  - Gire o encoder para virar o volante");
    Serial.println("  - Pressione o encoder para centralizar");
    Serial.println("  - Aproxime o ima do sensor Hall para acelerar");
    Serial.println();
    Serial.println("Calibracao do Hall: aproxime e afaste o ima");
    Serial.println("  Os limites serao detectados automaticamente.");
    Serial.println();
}

// ============== LOOP ==============

void loop() {
    static unsigned long ultimaAtualizacao = 0;
    
    // Atualiza no intervalo definido
    if (millis() - ultimaAtualizacao >= INTERVALO_ATUALIZACAO) {
        ultimaAtualizacao = millis();
        
        // Obtém posição do volante (lida via interrupção)
        int16_t valorVolante = obterPosicaoVolante();
        
        // Lê acelerador (sensor Hall)
        int16_t valorAcelerador = lerAcelerador();
        
        // Lê botão do encoder (centraliza quando pressionado)
        bool novoBotaoEncoder = !digitalRead(ENCODER_SW);
        
        // Centraliza volante quando pressiona o botão
        // if (novoBotaoEncoder && !estadoBotaoEncoder) {
        //     centralizarVolante();
        //     valorVolante = VOLANTE_CENTRO;
        // }
        
        // Só envia se conectado
        if (gamepad.isConnected()) {
            // Verifica se algo mudou (qualquer movimento é enviado)
            bool volanteMudou = (valorVolante != valorVolanteAnterior);
            bool botaoMudou = (novoBotaoEncoder != estadoBotaoEncoder);
            bool aceleradorMudou = (abs(valorAcelerador - aceleradorAnterior) > 200);
            
            if (volanteMudou || botaoMudou || aceleradorMudou) {
                // Eixo X = Volante
                gamepad.setX(valorVolante);
                
                // Eixo Y = Acelerador (0 = nada, 32767 = full throttle)
                gamepad.setY(valorAcelerador);
                
                // Centraliza os outros eixos
                gamepad.setZ(16383);
                gamepad.setRX(16383);
                gamepad.setRY(16383);
                gamepad.setRZ(16383);
                
                // Botão do encoder -> BUTTON_1
                if (novoBotaoEncoder) gamepad.press(BUTTON_1); 
                else gamepad.release(BUTTON_1);
                
                // Envia o relatório
                gamepad.sendReport();
                
                // Salva estados anteriores
                valorVolanteAnterior = valorVolante;
                aceleradorAnterior = valorAcelerador;
            }
            
            estadoBotaoEncoder = novoBotaoEncoder;
        } else {
            // Pisca LED interno quando desconectado
            static bool ledState = false;
            static unsigned long ultimoPisca = 0;
            if (millis() - ultimoPisca > 500) {
                ultimoPisca = millis();
                ledState = !ledState;
            }
        }
        
        // Debug no Serial Monitor
        exibirDebug(valorVolante, valorAcelerador);
    }
}
