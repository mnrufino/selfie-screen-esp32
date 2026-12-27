// Busca de imagens do ScreenStream.
// Pede uma foto da tela por vez (/jpeg) em vez do video continuo (/mjpeg):
// assim a placa recebe sempre a imagem mais nova e o atraso nao se acumula.
#pragma once
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

enum class Busca { OK, SEM_CONEXAO, PIN, OCUPADO, GRANDE_DEMAIS, FALHOU };

// Cliente: connect(ip,porta,ms) connected() available() read() read(buf,n) print() stop()
// espera(): chamada enquanto nao ha dados (le o touch, cede tempo ao sistema)
template <class Cliente, class Relogio, class Espera>
class Imagem {
  Cliente &_c;
  Relogio _ms;
  Espera _espera;
  static constexpr uint32_t LIMITE_MS = 4000;

  bool linha(char *s, size_t n) {
    size_t i = 0;
    uint32_t t = _ms();
    for (;;) {
      if (_c.available() > 0) {
        int b = _c.read();
        if (b < 0) continue;
        if (b == '\n') break;
        if (b != '\r' && i + 1 < n) s[i++] = (char)b;
      } else {
        if (!_c.connected() || _ms() - t > LIMITE_MS) return false;
        _espera();
      }
    }
    s[i] = 0;
    return true;
  }

 public:
  size_t tamanho = 0;  // bytes da ultima imagem (ou o tamanho recusado)

  Imagem(Cliente &c, Relogio ms, Espera e) : _c(c), _ms(ms), _espera(e) {}

  template <class Ip>
  Busca buscar(Ip ip, const char *host, uint16_t porta, uint8_t *buf, size_t cap) {
    if (!_c.connected()) {
      _c.stop();
      if (!_c.connect(ip, porta, 2000)) return Busca::SEM_CONEXAO;
    }
    char s[160];
    snprintf(s, sizeof s, "GET /jpeg HTTP/1.1\r\nHost: %s:%u\r\nConnection: keep-alive\r\n\r\n", host, (unsigned)porta);
    _c.print(s);

    if (!linha(s, sizeof s) || strncmp(s, "HTTP/1.", 7) != 0) return fim(Busca::FALHOU);
    int codigo = atoi(s + 9);
    long total = -1;
    bool fechar = false;
    for (;;) {
      if (!linha(s, sizeof s)) return fim(Busca::FALHOU);
      if (!s[0]) break;
      if (!strncasecmp(s, "content-length:", 15)) total = atol(s + 15);
      else if (!strncasecmp(s, "connection:", 11) && strcasestr(s, "close")) fechar = true;
    }
    if (codigo == 401 || codigo == 403) return fim(Busca::PIN);
    if (codigo == 503 || codigo == 429) return fim(Busca::OCUPADO);
    if (codigo != 200 || total <= 0) return fim(Busca::FALHOU);
    tamanho = (size_t)total;
    if (tamanho > cap) return fim(Busca::GRANDE_DEMAIS);

    size_t lido = 0;
    uint32_t t = _ms();
    while (lido < tamanho) {
      int n = _c.available() > 0 ? _c.read(buf + lido, tamanho - lido) : 0;
      if (n > 0) {
        lido += n;
        t = _ms();
      } else {
        if (!_c.connected() || _ms() - t > LIMITE_MS) return fim(Busca::FALHOU);
        _espera();
      }
    }
    if (fechar) _c.stop();
    return Busca::OK;
  }

 private:
  Busca fim(Busca r) {
    _c.stop();
    return r;
  }
};
