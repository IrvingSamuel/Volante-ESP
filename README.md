# 🏎️ Volante de Corrida ESP32

Um volante DIY para jogos de corrida usando ESP32 e um potenciômetro 10K.

## 📋 Componentes Necessários

| Componente | Quantidade | Descrição |
|------------|------------|-----------|
| ESP32 | 1 | Qualquer modelo com Bluetooth |
| Potenciômetro 10K | 1 | Linear (tipo B) |
| Jumpers | 3 | Para conexões |
| Cabo USB | 1 | Para programação |

## 🔌 Diagrama de Conexão

```
                    ESP32
                 +---------+
                 |         |
    [3.3V] <-----|  3V3    |
                 |         |
    [GND]  <-----|  GND    |
                 |         |
    [SINAL]<-----|  GPIO34 |
                 |         |
                 +---------+

    Potenciômetro 10K
    +---+---+---+
    | 1 | 2 | 3 |
    +---+---+---+
      |   |   |
      |   |   +---> 3.3V (ESP32)
      |   +-------> GPIO 34 (ESP32)
      +-----------> GND (ESP32)
```

## 🖼️ Esquema Visual

```
    Potenciômetro (vista frontal)
         _____
        /     \
       |   O   |  <- Eixo giratório (conecte ao volante)
        \_____/
       |  |  |
       1  2  3
       |  |  |
       |  |  +---- 3.3V (fio vermelho)
       |  +------- GPIO34 (fio amarelo/verde)
       +---------- GND (fio preto)
```

## 🚀 Como Usar

### 1. Instalar PlatformIO
Se ainda não tem, instale a extensão PlatformIO no VS Code.

### 2. Compilar e Enviar
```bash
# Na pasta do projeto
pio run --target upload

# Para ver o monitor serial
pio device monitor
```

### 3. Conectar via Bluetooth
1. No Windows/Linux, vá em Configurações → Bluetooth
2. Procure por **"ESP32 Volante"**
3. Pareie o dispositivo
4. O volante aparecerá como um gamepad!

### 4. Configurar no Jogo
1. Abra seu jogo de corrida favorito
2. Vá em Configurações → Controles
3. Selecione "ESP32 Volante" como controle
4. Configure o Eixo X como direção

## 🎮 Jogos Testados

- Assetto Corsa
- Euro Truck Simulator 2
- Forza Horizon (PC)
- Project Cars
- BeamNG.drive

## 🔧 Calibração

### No Windows:
1. Pressione `Win + R`
2. Digite `joy.cpl`
3. Selecione "ESP32 Volante"
4. Clique em "Propriedades"
5. Vá em "Configurações" → "Calibrar"

### No Linux:
```bash
# Instalar jstest
sudo apt install joystick

# Testar o joystick
jstest /dev/input/js0

# Calibrar
jscal /dev/input/js0
```

## 🔨 Montagem do Volante Físico

### Opção 1: Volante Simples (Papelão/MDF)
```
        ___________
       /           \
      |    ( O )    |   <- Potenciômetro no centro
      |             |
       \___________/
            ||
            ||  <- Suporte
          [BASE]
```

### Opção 2: Volante com Impressão 3D
- Procure modelos no Thingiverse: "steering wheel potentiometer"
- O eixo do potenciômetro encaixa no centro do volante

## 📊 Especificações Técnicas

| Parâmetro | Valor |
|-----------|-------|
| Resolução | 12 bits (4096 posições) |
| Taxa de atualização | 100 Hz |
| Latência | < 10ms |
| Alcance Bluetooth | ~10 metros |
| Consumo | ~100mA |

## 🚧 Expansões Futuras

### Adicionar Pedais (Acelerador/Freio)
```cpp
// Conecte mais 2 potenciômetros em GPIO 35 e 36
#define PINO_ACELERADOR 35
#define PINO_FREIO 36

// No loop, adicione:
gamepad.setY(lerAcelerador());   // Acelerador
gamepad.setZ(lerFreio());        // Freio
```

### Adicionar Botões
```cpp
// Conecte botões em GPIOs com pull-up
#define PINO_BOTAO_1 25
#define PINO_BOTAO_2 26

// No setup:
pinMode(PINO_BOTAO_1, INPUT_PULLUP);

// No loop:
if (digitalRead(PINO_BOTAO_1) == LOW) {
    gamepad.press(BUTTON_1);
} else {
    gamepad.release(BUTTON_1);
}
```

### Adicionar Force Feedback (Avançado)
- Requer motor DC ou servo
- Driver de motor (L298N ou similar)
- Biblioteca adicional para FFB

## ❓ Solução de Problemas

| Problema | Solução |
|----------|---------|
| Não aparece no Bluetooth | Reinicie o ESP32, verifique se está carregando |
| Leitura instável | Adicione capacitor 100nF entre sinal e GND |
| Volante invertido | Troque os fios 3.3V e GND do potenciômetro |
| Zona morta grande | Reduza `ZONA_MORTA` no código |
| Resposta lenta | Reduza `FATOR_SUAVIZACAO` no código |

## 📝 Licença

Projeto open source - use e modifique como quiser! 🎉

## 🤝 Contribuições

Sugestões e melhorias são bem-vindas!


