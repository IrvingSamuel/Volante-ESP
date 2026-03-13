#!/usr/bin/env python3
"""
Visualizador de Volante - VERSÃO SIMPLES COM OPENGL
"""

import pygame
from pygame.locals import *
from OpenGL.GL import *
from OpenGL.GLU import *
import math
import sys

LARGURA = 800
ALTURA = 600


def desenhar_circulo(raio, segmentos=60):
    """Desenha um círculo usando OpenGL"""
    glBegin(GL_LINE_LOOP)
    for i in range(segmentos):
        ang = 2 * math.pi * i / segmentos
        glVertex2f(math.cos(ang) * raio, math.sin(ang) * raio)
    glEnd()


def desenhar_volante(angulo):
    """Desenha o volante simples"""
    glPushMatrix()
    glRotatef(angulo, 0, 0, 1)
    
    # Círculo cinza (aro do volante)
    glColor3f(0.5, 0.5, 0.5)
    glLineWidth(15)
    desenhar_circulo(0.6)
    
    # Linha vermelha indicadora (no topo)
    glColor3f(1.0, 0.2, 0.2)
    glLineWidth(8)
    glBegin(GL_LINES)
    glVertex2f(0, 0.45)
    glVertex2f(0, 0.65)
    glEnd()
    
    # Centro do volante
    glColor3f(0.3, 0.3, 0.3)
    glBegin(GL_TRIANGLE_FAN)
    glVertex2f(0, 0)
    for i in range(31):
        ang = 2 * math.pi * i / 30
        glVertex2f(math.cos(ang) * 0.15, math.sin(ang) * 0.15)
    glEnd()
    
    glPopMatrix()


def desenhar_texto(x, y, texto, fonte, cor=(255, 255, 255)):
    """Renderiza texto usando Pygame e mostra no OpenGL"""
    text_surface = fonte.render(texto, True, cor)
    text_data = pygame.image.tostring(text_surface, "RGBA", True)
    w, h = text_surface.get_size()
    
    glWindowPos2d(x, y)
    glDrawPixels(w, h, GL_RGBA, GL_UNSIGNED_BYTE, text_data)


def main():
    pygame.init()
    pygame.joystick.init()
    
    # Criar janela OpenGL
    pygame.display.set_mode((LARGURA, ALTURA), DOUBLEBUF | OPENGL)
    pygame.display.set_caption("Racing Wheel - ESP32")
    
    # Configurar OpenGL
    glMatrixMode(GL_PROJECTION)
    glLoadIdentity()
    gluOrtho2D(-1, 1, -1, 1)
    glMatrixMode(GL_MODELVIEW)
    glEnable(GL_BLEND)
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA)
    glEnable(GL_LINE_SMOOTH)
    
    clock = pygame.time.Clock()
    fonte = pygame.font.Font(None, 36)
    
    # Joystick
    joystick = None
    conectado = False
    
    def verificar_joystick():
        nonlocal joystick, conectado
        pygame.joystick.quit()
        pygame.joystick.init()
        if pygame.joystick.get_count() > 0:
            joystick = pygame.joystick.Joystick(0)
            joystick.init()
            conectado = True
        else:
            conectado = False
            joystick = None
    
    verificar_joystick()
    
    angulo = 0.0
    ultimo_check = pygame.time.get_ticks()
    
    while True:
        for evento in pygame.event.get():
            if evento.type == QUIT:
                pygame.quit()
                sys.exit()
            elif evento.type == KEYDOWN:
                if evento.key == K_ESCAPE:
                    pygame.quit()
                    sys.exit()
                elif evento.key == K_r:
                    verificar_joystick()
            elif evento.type in (JOYDEVICEADDED, JOYDEVICEREMOVED):
                verificar_joystick()
        
        # Verificar joystick periodicamente
        agora = pygame.time.get_ticks()
        if not conectado and agora - ultimo_check > 2000:
            verificar_joystick()
            ultimo_check = agora
        
        # Ler joystick
        if conectado and joystick:
            try:
                valor = joystick.get_axis(0)
                angulo = -valor * 450  # Negativo para girar na direção certa
            except:
                conectado = False
        
        # Limpar tela
        glClear(GL_COLOR_BUFFER_BIT)
        glLoadIdentity()
        
        # Desenhar volante
        desenhar_volante(angulo)
        
        # FPS e status
        fps = clock.get_fps()
        cor_fps = (0, 255, 0) if fps >= 55 else (255, 255, 0) if fps >= 30 else (255, 0, 0)
        desenhar_texto(LARGURA - 120, ALTURA - 30, f"FPS: {fps:.0f}", fonte, cor_fps)
        
        status = "Conectado" if conectado else "Aguardando..."
        cor_status = (0, 255, 0) if conectado else (255, 100, 100)
        desenhar_texto(10, ALTURA - 30, status, fonte, cor_status)
        
        pygame.display.flip()
        clock.tick(60)


if __name__ == "__main__":
    main()
