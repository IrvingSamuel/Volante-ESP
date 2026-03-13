using System;
using System.IO;
using System.Numerics;
using System.Threading;
using Raylib_cs;

namespace VolanteVisual
{
    class Program
    {
        const int LARGURA = 800;
        const int ALTURA = 600;
        const int FPS_ALVO = 60;

        // Valor raw do joystick
        static int valorRaw = 16383; // Centro agora é 16383
        static int aceleradorRaw = 0; // Eixo Y = acelerador (0 a 32767)
        static bool conectado = false;
        static bool rodando = true;

        // Estado dos botões
        static bool botao1 = false;      // Botão 1
        static bool botao2 = false;      // Botão 2
        static bool botao3 = false;      // Botão 3
        static bool botao4 = false;      // Botão 4
        static bool botao5 = false;      // Botão 5

        // Calibração - valores raw (novo range: 0 a 32767, centro em 16383)
        static int calibMin = -32767;       // Limite esquerdo (raw)
        static int calibMax = 32767;   // Limite direito (raw)
        static bool calibrado = false;

        static void LerJoystick()
        {
            while (rodando)
            {
                try
                {
                    using (var fs = new FileStream("/dev/input/js0", FileMode.Open, FileAccess.Read))
                    {
                        conectado = true;
                        byte[] buffer = new byte[8];
                        
                        while (rodando && fs.Read(buffer, 0, 8) == 8)
                        {
                            short value = BitConverter.ToInt16(buffer, 4);
                            byte type = buffer[6];
                            byte number = buffer[7];
                            
                            // type 2 = eixo
                            if ((type & 0x02) != 0)
                            {
                                if (number == 0) valorRaw = value;        // Eixo X = volante
                                if (number == 1) aceleradorRaw = value;   // Eixo Y = acelerador
                            }
                            
                            // type 1 = botão
                            if ((type & 0x01) != 0)
                            {
                                bool pressionado = value == 1;
                                switch (number)
                                {
                                    case 0: botao1 = pressionado; break;
                                    case 1: botao2 = pressionado; break;
                                    case 2: botao3 = pressionado; break;
                                    case 3: botao4 = pressionado; break;
                                    case 4: botao5 = pressionado; break;
                                }
                            }
                        }
                    }
                }
                catch
                {
                    conectado = false;
                    Thread.Sleep(1000);
                }
            }
        }

        static float MapearValor(int raw, int minIn, int maxIn, float minOut, float maxOut)
        {
            // Mapeia o valor raw para o range de saída
            if (maxIn == minIn) return 0;
            float resultado = (raw - minIn) * (maxOut - minOut) / (maxIn - minIn) + minOut;
            // Clampar o resultado
            if (resultado < minOut) resultado = minOut;
            if (resultado > maxOut) resultado = maxOut;
            return resultado;
        }

        static void Main(string[] args)
        {
            // Iniciar thread de leitura do joystick
            Thread threadJoystick = new Thread(LerJoystick);
            threadJoystick.IsBackground = true;
            threadJoystick.Start();

            Raylib.InitWindow(LARGURA, ALTURA, "Racing Wheel - ESP32 [Calibravel]");
            Raylib.SetTargetFPS(FPS_ALVO);

            float angulo = 0f;

            while (!Raylib.WindowShouldClose())
            {
                // Teclas de calibração
                if (Raylib.IsKeyPressed(KeyboardKey.KEY_LEFT) || Raylib.IsKeyPressed(KeyboardKey.KEY_A))
                {
                    calibMin = valorRaw;
                    calibrado = true;
                    Console.WriteLine($"Limite ESQUERDO definido: {calibMin}");
                }
                if (Raylib.IsKeyPressed(KeyboardKey.KEY_RIGHT) || Raylib.IsKeyPressed(KeyboardKey.KEY_D))
                {
                    calibMax = valorRaw;
                    calibrado = true;
                    Console.WriteLine($"Limite DIREITO definido: {calibMax}");
                }
                if (Raylib.IsKeyPressed(KeyboardKey.KEY_R))
                {
                    calibMin = -32767;
                    calibMax = 32767;
                    calibrado = false;
                    Console.WriteLine("Calibração resetada");
                }

                // Calcular ângulo baseado na calibração
                // Mapeia de [calibMin, calibMax] para [-450, +450]
                angulo = MapearValor(valorRaw, calibMin, calibMax, -450f, 450f);

                // Desenhar
                Raylib.BeginDrawing();
                Raylib.ClearBackground(new Color(30, 30, 35, 255));

                // Centro da tela
                int centroX = LARGURA / 2;
                int centroY = ALTURA / 2;
                float raio = 180f;

                // Círculo cinza (aro do volante)
                Raylib.DrawCircleLines(centroX, centroY, raio, Color.GRAY);
                Raylib.DrawCircleLines(centroX, centroY, raio - 1, Color.GRAY);
                Raylib.DrawCircleLines(centroX, centroY, raio - 2, Color.GRAY);

                // Calcular posição do indicador vermelho (rotacionado)
                float anguloRad = (angulo - 90f) * MathF.PI / 180f;
                float indicadorX1 = centroX + MathF.Cos(anguloRad) * (raio - 40f);
                float indicadorY1 = centroY + MathF.Sin(anguloRad) * (raio - 40f);
                float indicadorX2 = centroX + MathF.Cos(anguloRad) * (raio + 10f);
                float indicadorY2 = centroY + MathF.Sin(anguloRad) * (raio + 10f);

                // Linha vermelha indicadora
                Raylib.DrawLineEx(
                    new Vector2(indicadorX1, indicadorY1),
                    new Vector2(indicadorX2, indicadorY2),
                    8f,
                    Color.RED
                );

                // Centro do volante
                Raylib.DrawCircle(centroX, centroY, 50, Color.DARKGRAY);

                // Status de conexão
                string status = conectado ? "Conectado" : "Aguardando gamepad...";
                Color corStatus = conectado ? Color.GREEN : Color.RED;
                Raylib.DrawText(status, 20, 20, 20, corStatus);

                // FPS
                int fps = Raylib.GetFPS();
                Color corFps = fps >= 55 ? Color.GREEN : (fps >= 30 ? Color.YELLOW : Color.RED);
                Raylib.DrawText($"FPS: {fps}", LARGURA - 90, 20, 20, corFps);

                // Ângulo
                Raylib.DrawText($"Angulo: {angulo:+0.0;-0.0}", centroX - 60, ALTURA - 100, 24, Color.WHITE);

                // Valor RAW
                Raylib.DrawText($"Raw: {valorRaw}", centroX - 50, ALTURA - 70, 20, Color.GRAY);

                // Instruções de calibração
                Color corCalib = calibrado ? Color.GREEN : Color.ORANGE;
                Raylib.DrawText("=== CALIBRACAO ===", 20, ALTURA - 130, 18, Color.WHITE);
                Raylib.DrawText($"Esq (A/<-): {calibMin}", 20, ALTURA - 105, 16, corCalib);
                Raylib.DrawText($"Dir (D/->): {calibMax}", 20, ALTURA - 85, 16, corCalib);
                Raylib.DrawText("R: Reset", 20, ALTURA - 65, 16, Color.GRAY);
                
                // Instrução principal
                if (!calibrado)
                {
                    Raylib.DrawText("Gire para ESQUERDA e pressione A", centroX - 140, 60, 18, Color.ORANGE);
                    Raylib.DrawText("Gire para DIREITA e pressione D", centroX - 140, 85, 18, Color.ORANGE);
                }

                // ===== ACELERADOR (barra lateral) =====
                int barraX = 30;
                int barraY = 80;
                int barraLarg = 30;
                int barraAlt = 280;
                
                // Converte aceleradorRaw (-32767 a 32767) para 0-100%
                float acelPct = (aceleradorRaw + 32767f) / 65534f;
                if (acelPct < 0) acelPct = 0;
                if (acelPct > 1) acelPct = 1;
                int barraPreenchida = (int)(barraAlt * acelPct);
                
                // Fundo da barra
                Raylib.DrawRectangle(barraX, barraY, barraLarg, barraAlt, Color.DARKGRAY);
                Raylib.DrawRectangleLines(barraX, barraY, barraLarg, barraAlt, Color.WHITE);
                
                // Preenchimento de baixo para cima (verde → amarelo → vermelho)
                if (barraPreenchida > 0)
                {
                    int yFill = barraY + barraAlt - barraPreenchida;
                    Color corBarra;
                    if (acelPct < 0.5f)
                        corBarra = Color.GREEN;
                    else if (acelPct < 0.8f)
                        corBarra = Color.YELLOW;
                    else
                        corBarra = Color.RED;
                    Raylib.DrawRectangle(barraX + 1, yFill, barraLarg - 2, barraPreenchida, corBarra);
                }
                
                // Label e porcentagem
                Raylib.DrawText("ACEL", barraX - 2, barraY - 22, 16, Color.WHITE);
                Raylib.DrawText($"{(int)(acelPct * 100)}%", barraX, barraY + barraAlt + 8, 16, Color.GREEN);

                // ===== BOTÕES =====
                int btnX = LARGURA - 220;
                int btnY = ALTURA - 180;
                int btnSize = 35;
                int btnGap = 42;

                Raylib.DrawText("BOTOES", btnX + 50, btnY - 30, 18, Color.WHITE);

                // Linha superior: B1, B2, B3
                DesenharBotao(btnX, btnY, btnSize, "B1", botao1, Color.BLUE);
                DesenharBotao(btnX + btnGap, btnY, btnSize, "B2", botao2, Color.RED);
                DesenharBotao(btnX + btnGap * 2, btnY, btnSize, "B3", botao3, Color.GREEN);
                
                // Linha inferior: B4, B5
                DesenharBotao(btnX + (int)(btnGap * 0.5f), btnY + btnGap + 10, btnSize, "B4", botao4, Color.YELLOW);
                DesenharBotao(btnX + (int)(btnGap * 1.5f), btnY + btnGap + 10, btnSize, "B5", botao5, Color.PURPLE);

                Raylib.EndDrawing();
            }

            rodando = false;
            Raylib.CloseWindow();
        }

        static void DesenharBotao(int x, int y, int tamanho, string nome, bool pressionado, Color cor)
        {
            Color corFundo = pressionado ? cor : Color.DARKGRAY;
            Color corTexto = pressionado ? Color.BLACK : Color.LIGHTGRAY;
            
            Raylib.DrawRectangle(x, y, tamanho, tamanho, corFundo);
            Raylib.DrawRectangleLines(x, y, tamanho, tamanho, Color.WHITE);
            
            // Centralizar texto
            int textWidth = Raylib.MeasureText(nome, 10);
            Raylib.DrawText(nome, x + (tamanho - textWidth) / 2, y + tamanho + 5, 10, corTexto);
        }
    }
}
