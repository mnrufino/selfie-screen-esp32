# Instalar pelo VS Code

1. Instale o [VS Code](https://code.visualstudio.com/).
2. Em **Extensões** (`Ctrl+Shift+X`), instale **PlatformIO IDE** e reinicie o VS Code quando ele pedir.
3. [Baixe o ZIP](https://github.com/mnrufino/selfie-screen-esp32/releases/latest/download/selfie-screen.zip) e extraia. Quem usa Git pode clonar:

   ```sh
   git clone https://github.com/mnrufino/selfie-screen-esp32.git
   ```

4. Em **Arquivo > Abrir Pasta**, escolha a pasta que contém `platformio.ini`.
5. Espere o PlatformIO preparar o projeto. Na primeira vez ele baixa o compilador; com a primeira compilação, isso pode passar de 30 minutos.
6. Ligue a placa com um cabo USB de dados.
7. Na barra inferior, clique em **✓** para compilar e em **→** para gravar.
8. Clique no ícone de tomada para abrir o monitor serial. Ao iniciar, a placa escreve `Imagem ate ... KB, memoria livre ... KB`.

As bibliotecas são baixadas nas versões certas pelo `platformio.ini`.

Pelo terminal do PlatformIO:

```sh
pio run
pio run -t upload
pio device monitor
```

## Se der errado

| Problema | O que fazer |
|---|---|
| A porta não aparece | Troque o cabo por um de dados e instale o driver CH340 |
| `Failed to connect` | Segure **BOOT** quando a gravação começar |
| Porta errada | Grave com `pio run -t upload --upload-port COM11`, usando a sua porta |
| Porta ocupada | Feche o monitor serial e outros programas que a usam |
| Falha no meio da gravação | Mude `upload_speed` para `115200` em `platformio.ini` |
