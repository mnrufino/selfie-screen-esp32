# Como contribuir

1. Faça um fork e crie uma branch.
2. Compile com `pio run`. Veja o [guia do VS Code](guias/vscode.md).
3. Teste em uma placa e diga qual no pull request. Se não testou, diga também.
4. Abra o pull request. O GitHub compila o código automaticamente.

Não envie `backup-original.bin` (programa do fabricante) nem `gravacao.log`.

## Onde mexer

| Quero | Arquivo |
|---|---|
| Outra placa | `Placa.h` e [guias/placas.md](guias/placas.md) |
| Outra fonte de imagem | `Imagem.h` e [guias/integracoes.md](guias/integracoes.md) |
| Outra tecla Bluetooth | `Disparo.h` |
| Zoom e botões | `Zoom.h` e `Controles.h` |

## Ideias em aberto

- Suporte à ESP32-3248S035C (touch capacitivo).
- Teste na LCDWIKI E32R35T e na Elecrow de 3,5".
- Atualização pelo site sem apagar o Wi-Fi e a calibração.

## Lançar uma versão

O firmware do site e da release é o de `docs/firmware`. Só troque depois de testar em uma placa.

1. Compile e copie `.pio/build/esp32-3248s035r/firmware.factory.bin` para `docs/firmware/SelfieScreen-gravar-em-0x0.bin`.
2. Rode `python docs/firmware/gravar.py` e teste na placa.
3. Atualize `version` em `docs/firmware/manifest.json` e faça o commit.
4. Crie a tag com o mesmo número, por exemplo `v1.1.0`, e envie. O GitHub cria a release com o `.bin` e o `.zip`.
