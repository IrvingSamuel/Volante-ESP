#!/bin/bash
# Script para executar o visualizador do volante
cd "$(dirname "$0")"
source venv/bin/activate
python volante_visual.py
