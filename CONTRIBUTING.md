# Contribuindo

Obrigado por considerar contribuir com este projeto.

## Fluxo recomendado

1. Crie uma branch a partir da main.
2. Faça commits pequenos e descritivos.
3. Rode build local antes de abrir PR.
4. Abra Pull Request usando o template.

## Validacao local

### Firmware (ESP32)

```bash
pio run
```

### Visualizador C#

```bash
dotnet build --configuration Release visualizador-csharp/VolanteVisual/VolanteVisual.csproj
```

### Visualizador Python

```bash
python -m py_compile visualizador/volante_visual.py
```

## Convencoes

- Prefira nomes claros e comentarios objetivos.
- Evite alterar arquivos nao relacionados na mesma PR.
- Nunca commite segredos, tokens ou credenciais.
