// Zoom, enquadramento e miniatura.
// Nao depende do Arduino: recebe os blocos do JPEG e devolve faixas prontas para a tela.
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>

constexpr int VIS_L = 320, VIS_A = 416;  // area da imagem na tela
constexpr float ZOOM_MAX = 4.0f;         // 1.0 = tela inteira do celular visivel

struct Vista {
  float zoom = 0;  // 0 = ainda nao escolhido: preenche a largura
  float cx = 0.5f, cy = 0.5f;  // ponto da imagem que fica no centro da tela
  bool operator!=(const Vista &o) const { return zoom != o.zoom || cx != o.cx || cy != o.cy; }
};

inline float limita(float v, float a, float b) { return v < a ? a : v > b ? b : v; }

class Quadro {
  uint16_t _col[VIS_L], _lin[VIS_A];  // pixel de origem de cada pixel da tela
  uint16_t _faixa[VIS_L * 8];
  static constexpr uint16_t FORA = 0xFFFF;

 public:
  static constexpr int MINI_L = 56, MINI_A = 108;
  uint8_t mini[MINI_L * MINI_A];  // miniatura em RGB332
  int miniL = 0, miniA = 0;
  int reducao = 0;                // 0=1:1, 1=1/2, 2=1/4, 3=1/8 na decodificacao
  int w = 0, h = 0;               // tamanho depois da reducao
  int x0 = 0, y0 = 0, x1 = 0, y1 = 0;  // parte da tela coberta pela imagem
  float visL = 1, visA = 1;       // fracao da imagem que aparece
  int ultimaLinha = 0;            // ultima linha de origem usada

  static float ajuste(int larg, int alt) { return fminf((float)VIS_L / larg, (float)VIS_A / alt); }

  // Corrige a vista para nao sair da imagem e prepara o quadro.
  void prepara(int larg, int alt, Vista &v) {
    float cabe = ajuste(larg, alt);
    if (v.zoom <= 0) v.zoom = (float)VIS_L / larg / cabe;
    v.zoom = limita(v.zoom, 1.0f, ZOOM_MAX);
    float z = cabe * v.zoom;
    visL = fminf(1.0f, VIS_L / (larg * z));
    visA = fminf(1.0f, VIS_A / (alt * z));
    v.cx = limita(v.cx, visL / 2, 1 - visL / 2);
    v.cy = limita(v.cy, visA / 2, 1 - visA / 2);

    for (reducao = 0; reducao < 3 && z * (2 << reducao) <= 1.0f; reducao++) {}
    w = larg >> reducao;
    h = alt >> reducao;
    eixo(_col, VIS_L, w, v.cx, z * larg / w, x0, x1);
    eixo(_lin, VIS_A, h, v.cy, z * alt / h, y0, y1);
    ultimaLinha = y1 > y0 ? _lin[y1 - 1] : 0;

    float m = fminf((float)MINI_L / larg, (float)MINI_A / alt);
    int l = (int)(larg * m), a = (int)(alt * m);
    if (l < 1) l = 1;
    if (a < 1) a = 1;
    if (l != miniL || a != miniA) memset(mini, 0, sizeof mini);
    miniL = l;
    miniA = a;
  }

  // livre(y, xa, xb): faixa [xa,xb) da linha y que a imagem pode usar
  // envia(x, y, l, a, pixels)
  template <class Livre, class Envia>
  void bloco(const uint16_t *px, int bx, int by, int bl, int ba, int passo, Livre livre, Envia envia) {
    int ya, yb, xa, xb;
    if (!trecho(_lin, y0, y1, by, by + ba, ya, yb) || !trecho(_col, x0, x1, bx, bx + bl, xa, xb)) return;
    for (int y = ya; y < yb;) {
      int la, lb;
      livre(y, la, lb);
      int xi = xa > la ? xa : la, xf = xb < lb ? xb : lb, n = 0;
      for (; n < 8 && y + n < yb; n++) {
        int a2, b2;
        livre(y + n, a2, b2);
        if (a2 != la || b2 != lb) break;
        const uint16_t *o = px + (_lin[y + n] - by) * passo - bx;
        uint16_t *d = _faixa + n * (xf > xi ? xf - xi : 0);
        for (int x = xi; x < xf; x++) *d++ = o[_col[x]];
      }
      if (xf > xi) envia(xi, y, xf - xi, n, _faixa);
      y += n;
    }
  }

  // Aproveita o mesmo bloco (pixels em big-endian) para atualizar a miniatura.
  void blocoMini(const uint16_t *px, int bx, int by, int bl, int ba, int passo) {
    for (int ty = 0; ty < miniA; ty++) {
      int sy = (2 * ty + 1) * h / (2 * miniA);
      if (sy < by) continue;
      if (sy >= by + ba) break;
      for (int tx = 0; tx < miniL; tx++) {
        int sx = (2 * tx + 1) * w / (2 * miniL);
        if (sx < bx) continue;
        if (sx >= bx + bl) break;
        uint16_t v = px[(sy - by) * passo + sx - bx];
        v = (uint16_t)(v << 8 | v >> 8);
        mini[ty * miniL + tx] = (uint8_t)((v >> 8 & 0xE0) | (v >> 6 & 0x1C) | (v >> 3 & 0x03));
      }
    }
  }

 private:
  static void eixo(uint16_t *t, int n, int orig, float c, float z, int &a, int &b) {
    float ini = n / 2.0f - c * orig * z;
    a = n;
    b = 0;
    for (int i = 0; i < n; i++) {
      int s = (int)floorf((i + 0.5f - ini) / z);
      if (s < 0 || s >= orig) {
        t[i] = FORA;
        continue;
      }
      t[i] = (uint16_t)s;
      if (i < a) a = i;
      b = i + 1;
    }
    if (b < a) a = b = 0;
  }
  // Trecho [a,b) da tela cuja origem esta em [ini,fim)
  static bool trecho(const uint16_t *t, int i, int f, int ini, int fim, int &a, int &b) {
    while (i < f && t[i] < ini) i++;
    a = i;
    while (i < f && t[i] < fim) i++;
    b = i;
    return b > a;
  }
};
