# Integrações

## Enviar imagens de outro programa

A placa não depende do ScreenStream. Ela pede uma imagem por vez:

```
GET /jpeg HTTP/1.1
```

O servidor precisa responder:

- código `200` com `Content-Length`;
- um JPEG comum (baseline, não progressivo) de até 48 KB;
- sem senha e sem HTTPS. `401` e `403` aparecem na placa como "ScreenStream com PIN".

Na configuração da placa (`192.168.4.1`), informe o IP e a porta desse servidor.

### Servidor pronto

[`exemplos/servidor_jpeg.py`](../exemplos/servidor_jpeg.py) entrega um arquivo JPEG à placa e o lê de novo a cada pedido. Qualquer programa que atualize o arquivo passa a funcionar com ela. Só precisa de Python 3:

```sh
python exemplos/servidor_jpeg.py quadro.jpg
```

Use apenas em rede confiável: quem estiver nela consegue ver a imagem.

### Câmera IP, com ffmpeg

Em outro terminal, troque o endereço pelo da sua câmera:

```sh
ffmpeg -i rtsp://IP-DA-CAMERA/stream -vf "fps=5,scale=320:-2" -q:v 8 -update 1 -atomic_writing 1 -y quadro.jpg
```

### Home Assistant

O Home Assistant pode gravar o quadro com a ação `camera.snapshot` em uma pasta liberada em `allowlist_external_dirs`. Rode o servidor de exemplo apontando para esse arquivo. Este caminho ainda não foi testado com a placa.

## Usar o botão em outros programas

Por Bluetooth, a placa é um controle de mídia comum (BLE HID) que aperta **volume +**. Um programa que aceite essa tecla como atalho pode reagir ao botão. Para enviar outra tecla, mude o mapa em `SelfieScreen/Disparo.h`.

## Outros firmwares para a mesma placa

Eles **substituem** o Selfie Screen; não rodam junto. Para voltar, grave este projeto de novo.

| Projeto | Para quê |
|---|---|
| [openHASP](https://www.openhasp.com/latest/hardware/sunton/esp32-3248s035/) | Painel de automação residencial por MQTT |
| [ESPHome](https://esphome.io/components/display/mipi_spi/) | Painel do Home Assistant; touch pelo componente [XPT2046](https://esphome.io/components/touchscreen/xpt2046/) |
| [esp32-smartdisplay](https://github.com/rzeldent/esp32-smartdisplay) | Biblioteca para criar telas com LVGL nas placas Sunton |
| [ESP32-Cheap-Yellow-Display](https://github.com/witnessmenow/ESP32-Cheap-Yellow-Display) | Exemplos da comunidade, focados na placa de 2,8" |
