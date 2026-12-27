# Selfie Screen

Mostra a tela do celular Android em uma placa ESP32 com display de 3,5", para você se ver ao tirar selfie com a câmera traseira. A imagem chega por Wi-Fi e a placa dispara a foto por Bluetooth.

**[Instalar pelo navegador](https://mnrufino.github.io/selfie-screen-esp32/)** · **[Baixar o ZIP](https://github.com/mnrufino/selfie-screen-esp32/releases/latest/download/selfie-screen.zip)** · **[Baixar só o .bin](https://github.com/mnrufino/selfie-screen-esp32/releases/latest/download/SelfieScreen-gravar-em-0x0.bin)**

## Placas

| Placa | Situação |
|---|---|
| ESP32-3248S035**R** (ESP32-035, touch resistivo) | Firmware gravado e iniciado em placa real |
| LCDWIKI E32R35T e Elecrow 3,5" ESP32-32E com touch resistivo | Mesmos pinos de tela e touch no manual; **ainda não testadas** |
| ESP32-3248S035**C** (touch capacitivo) | Não funciona sem adaptar o código |
| ESP32-2432S028 (2,8") e placas ESP32-S3 | Não compatíveis com este `.bin` |

Confira a letra final do modelo antes de gravar. Pinos, fontes e como adaptar: [guias/placas.md](guias/placas.md).

## Instalar

Você precisa de um cabo USB **de dados** e, se a porta não aparecer no Windows, do [driver CH340](https://www.wch-ic.com/downloads/CH341SER_EXE.html).

Gravar substitui o programa que veio na placa. O `gravar.py` é o único dos caminhos abaixo que guarda uma cópia dele antes.

| Caminho | Para quem |
|---|---|
| [Navegador](https://mnrufino.github.io/selfie-screen-esp32/) | Só quer usar. Chrome ou Edge no computador |
| [VS Code](guias/vscode.md) | Quer mudar o código |
| `python gravar.py` (dentro do ZIP) | Quer guardar o programa original e manter o Wi-Fi ao atualizar |

## Primeiro uso

1. Toque nas setas dos cantos da tela para calibrar.
2. No celular, entre no Wi-Fi `SelfieScreen` e abra `192.168.4.1`.
3. Informe o nome e a senha do hotspot do celular e salve.
4. Ligue o hotspot em 2,4 GHz e pareie o Bluetooth com `Selfie Screen`.
5. Instale o [ScreenStream](https://github.com/dkrivoruchko/ScreenStream) e use o modo MJPEG, porta 8080, sem PIN, escala 30% e qualidade JPEG 60.
6. Inicie a transmissão e abra a câmera.

Sem PIN, quem estiver na mesma rede pode ver a tela. Pare a transmissão depois das fotos.

Os botões, o zoom e os ajustes estão no [LEIA-ME](docs/firmware/LEIA-ME.txt).

## Melhorar e integrar

- [Integrações](guias/integracoes.md): câmeras, ffmpeg, Home Assistant e outros firmwares para a mesma placa.
- [Como contribuir](CONTRIBUTING.md): compilar, testar e lançar versões.
- [Contar que testou em uma placa](https://github.com/mnrufino/selfie-screen-esp32/issues/new/choose).

## Pastas

| Pasta | Conteúdo |
|---|---|
| `SelfieScreen/` | Código. `Placa.h` tem os pinos, `Imagem.h` a rede, `Disparo.h` o Bluetooth |
| `docs/` | Site instalador e firmware pronto |
| `guias/` | Placas, VS Code e integrações |
| `exemplos/` | Servidor de imagem para integrar outros programas |

## Licença

[MIT](LICENSE). As bibliotecas [LovyanGFX](https://github.com/lovyan03/LovyanGFX), [NimBLE-Arduino](https://github.com/h2zero/NimBLE-Arduino) e [JPEGDEC](https://github.com/bitbank2/JPEGDEC) têm licenças próprias.
