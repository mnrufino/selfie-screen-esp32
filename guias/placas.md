# Placas compatíveis

O firmware espera ESP32 comum (não S2, S3 ou C3), 4 MB de flash, tela ST7796 de 320×480 e touch resistivo XPT2046.

| Placa | Tela | Touch | Usa este `.bin`? |
|---|---|---|---|
| ESP32-3248S035R / ESP32-035 | ST7796 320×480 | XPT2046 | Sim. Gravado e iniciado em placa real |
| LCDWIKI E32R35T | ST7796 320×480 | XPT2046 | Deve funcionar, falta testar |
| Elecrow 3,5" ESP32-32E, touch resistivo | ST7796 320×480 | XPT2046 | Deve funcionar, falta testar |
| LCDWIKI E32N35T | ST7796 320×480 | Sem touch | Não: a calibração inicial exige o touch |
| ESP32-3248S035C | ST7796 320×480 | GT911 (I2C) | Não: precisa de outro driver de touch |
| ESP32-2432S028 (2,8") | 240×320 | XPT2046 em outros pinos | Não: tela e pinos diferentes |

Na E32R35T e na Elecrow, o LED vermelho fica no IO22 e o IO4 liga o amplificador de áudio. O aviso vermelho não deve acender; para corrigir, troque `PIN_LED_R` em `Placa.h`.

## Pinos usados

| Função | GPIO |
|---|---|
| SPI SCLK / MOSI / MISO (tela e touch) | 14 / 13 / 12 |
| Tela CS / DC / luz | 15 / 2 / 27 |
| Touch CS / IRQ | 33 / 36 |
| LED vermelho | 4 |
| LED verde e azul | 17 e 16 (algumas fontes invertem os dois) |
| Botão BOOT | 0 |

## Adaptar para outra placa

1. Copie os pinos do esquema da sua placa para `SelfieScreen/Placa.h`.
2. Troque `Panel_ST7796` e `Touch_XPT2046` pelos drivers da [LovyanGFX](https://github.com/lovyan03/LovyanGFX) que servem à sua placa.
3. Se a tela não for de 320×480, ajuste `LARG` e `ALT` em `SelfieScreen.ino` e as medidas em `Zoom.h` e `Controles.h`.
4. Cores em negativo: mude `invert`. Vermelho e azul trocados: mude `rgb_order`.
5. Compile, teste na placa e abra um pull request.

Na **ESP32-3248S035C**, o touch GT911 usa SDA 33, SCL 32, RST 25 e INT 21. Além do driver, é preciso rever a leitura de `PIN_TOUCH_IRQ` em `cuidaDoToque()` e a calibração, que o touch capacitivo dispensa.

## Fontes

- [Definições das placas Sunton R e C](https://github.com/rzeldent/platformio-espressif32-sunton)
- [LCDWIKI E32R35T / E32N35T](https://www.lcdwiki.com/3.5inch_ESP32-32E_Display)
- [Elecrow 3,5" ESP32](https://www.elecrow.com/wiki/3.5_320x480_ESP32_LCD_Touch_Display_With_WiFi_and_BTBLE.html)
