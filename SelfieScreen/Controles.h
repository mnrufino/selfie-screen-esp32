// Controles sobre a imagem: miniatura com a area visivel, botao Centro e barra de zoom.
#pragma once
#include "Zoom.h"

constexpr int PAINEL_L = 64;                 // coluna da miniatura (canto superior esquerdo)
constexpr int ZOOM_L = 46;                   // coluna da barra de zoom (direita)
constexpr int TRILHO_Y0 = 66, TRILHO_Y1 = VIS_A - 66;

enum class Gesto { NENHUM, IMAGEM, ARRASTA, ZOOM, MINI };

inline int painelA(const Quadro &q) { return q.miniA + 8 + 24 + 42; }
inline int botaoCentroY(const Quadro &q) { return q.miniA + 8 + 24; }
inline bool centralizado(const Vista &v) { return fabsf(v.cx - 0.5f) < 0.02f && fabsf(v.cy - 0.5f) < 0.02f; }

inline int zoomParaY(float z) { return TRILHO_Y1 - (int)(logf(z) / logf(ZOOM_MAX) * (TRILHO_Y1 - TRILHO_Y0)); }
inline float yParaZoom(int y) {
  return powf(ZOOM_MAX, limita((float)(TRILHO_Y1 - y) / (TRILHO_Y1 - TRILHO_Y0), 0, 1));
}

// Linha por linha, ja com a moldura e a mira: assim a miniatura nao pisca.
template <class T>
void desenhaMini(T &t, const Quadro &q, const Vista &v) {
  static uint8_t linha[Quadro::MINI_L];
  const int ox = (PAINEL_L - q.miniL) / 2, oy = 4;
  const uint8_t cor = centralizado(v) ? 0x1C : 0xFC;  // verde ou amarelo
  int xa = (int)((v.cx - q.visL / 2) * q.miniL + 0.5f), xb = (int)((v.cx + q.visL / 2) * q.miniL + 0.5f) - 1;
  int ya = (int)((v.cy - q.visA / 2) * q.miniA + 0.5f), yb = (int)((v.cy + q.visA / 2) * q.miniA + 0.5f) - 1;
  int mx = (int)(v.cx * q.miniL), my = (int)(v.cy * q.miniA);
  for (int y = 0; y < q.miniA; y++) {
    memcpy(linha, q.mini + y * q.miniL, q.miniL);
    for (int x = 0; x < q.miniL; x++) {
      bool dentro = x >= xa && x <= xb && y >= ya && y <= yb;
      bool borda = dentro && (x - xa < 2 || xb - x < 2 || y - ya < 2 || yb - y < 2);
      bool mira = (x == mx && abs(y - my) <= 4) || (y == my && abs(x - mx) <= 4);
      if (borda || mira) linha[x] = cor;
      else if (!dentro) linha[x] = (linha[x] >> 1) & 0x6D;  // escurece o que fica de fora
    }
    t.pushImage(ox, oy + y, q.miniL, 1, (const lgfx::rgb332_t *)linha);
  }
}

template <class T>
void desenhaControles(T &t, const Quadro &q, const Vista &v) {
  const uint16_t fundo = t.color565(20, 22, 26), botao = t.color565(60, 64, 74);
  const int ox = (PAINEL_L - q.miniL) / 2;
  // painel esquerdo, sem apagar a miniatura
  t.fillRect(0, 0, PAINEL_L, 4, fundo);
  t.fillRect(0, 4, ox, q.miniA, fundo);
  t.fillRect(ox + q.miniL, 4, PAINEL_L - ox - q.miniL, q.miniA, fundo);
  t.fillRect(0, 4 + q.miniA, PAINEL_L, painelA(q) - 4 - q.miniA, fundo);
  char s[12];
  snprintf(s, sizeof s, "%.1fx", v.zoom);
  t.setTextDatum(lgfx::middle_center);
  t.setFont(&lgfx::fonts::FreeSansBold9pt7b);
  t.setTextColor(TFT_WHITE, fundo);
  t.drawString(s, PAINEL_L / 2, q.miniA + 19);
  int by = botaoCentroY(q);
  t.fillRoundRect(3, by, PAINEL_L - 6, 38, 6, botao);
  t.setFont(&lgfx::fonts::FreeSans9pt7b);
  t.setTextColor(TFT_WHITE, botao);
  t.drawString("Centro", PAINEL_L / 2, by + 19);

  // barra de zoom
  const int x = VIS_L - ZOOM_L, c = x + ZOOM_L / 2, k = zoomParaY(v.zoom);
  t.fillRect(x, 0, ZOOM_L, 48, fundo);
  t.fillRect(x, VIS_A - 48, ZOOM_L, 48, fundo);
  t.fillRoundRect(x + 4, 4, ZOOM_L - 8, 38, 6, botao);
  t.fillRoundRect(x + 4, VIS_A - 42, ZOOM_L - 8, 38, 6, botao);
  t.fillRect(c - 8, 22, 17, 3, TFT_WHITE);
  t.fillRect(c - 1, 15, 3, 17, TFT_WHITE);
  t.fillRect(c - 8, VIS_A - 24, 17, 3, TFT_WHITE);
  t.fillRect(x, 48, ZOOM_L, k - 14 - 48, fundo);
  t.fillRect(x, k + 15, ZOOM_L, VIS_A - 48 - k - 15, fundo);
  t.fillRect(x, k - 14, ZOOM_L, 29, fundo);
  if (k - 14 > TRILHO_Y0) t.fillRect(c - 2, TRILHO_Y0, 5, k - 14 - TRILHO_Y0, botao);
  if (TRILHO_Y1 > k + 14) t.fillRect(c - 2, k + 14, 5, TRILHO_Y1 - k - 14, TFT_ORANGE);
  t.fillCircle(c, k, 14, TFT_ORANGE);
}
