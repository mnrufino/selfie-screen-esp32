/*
  SELFIE SCREEN - tela de selfie para Android
  Placa: ESP32-035 / ESP32-3248S035R (ESP32 comum, tela 3,5" 320x480, touch resistivo)

  Imagem : Wi-Fi, pelo app ScreenStream (modo MJPEG) no celular
  Disparo: Bluetooth, a placa aperta "volume +"

  Arduino IDE
    Placa ............ ESP32 Dev Module
    Partition Scheme . Huge APP (3MB No OTA/1MB SPIFFS)
    Bibliotecas ...... LovyanGFX, NimBLE-Arduino (2.x), JPEGDEC
*/
#include <DNSServer.h>
#include <JPEGDEC.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>

#include "Placa.h"
#include "Disparo.h"
#include "Imagem.h"
#include "Controles.h"

static const char *NOME = "Selfie Screen";
static const uint16_t PORTA_PADRAO = 8080;
static const int LARG = 320, ALT = 480, BARRA = 64, ALT_IMG = ALT - BARRA;
static const size_t TAM_MAX = 48 * 1024;
static const int REDE_X = 40, REDE_Y = 346, REDE_L = 240, REDE_A = 52;  // botao "Trocar Wi-Fi"

static Tela tft;
static Disparo disparo;
static Preferences prefs;
static JPEGDEC *jpeg = nullptr;
static uint8_t *buf = nullptr;
static size_t bufCap = 0;

static String ssid, senha, ipFixo;
static uint16_t porta = PORTA_PADRAO;

// ---------------------------------------------------------------- estado
static bool mostrandoImagem = false;
static bool botaoRede = false;  // "Trocar Wi-Fi" esta na tela
static String avisoAtual;
static uint32_t disparaEm = 0;  // 0 = sem contagem
static int numeroNaTela = -1;
static bool tocando = false, bleAntes = false;
static uint32_t ultimoToque = 0, flashAte = 0;

// Zoom e enquadramento
static Quadro quadro;
static Vista vista, vistaSalva;
static bool controles = false;        // miniatura e barra de zoom na tela
static uint32_t controlesAte = 0;
static const uint32_t CONTROLES_MS = 7000;

static void led(bool r, bool g, bool b) {
  digitalWrite(PIN_LED_R, !r);
  digitalWrite(PIN_LED_G, !g);
  digitalWrite(PIN_LED_B, !b);
}

// ---------------------------------------------------------------- desenho
static void botaoTempo(int cx, const char *txt, bool ativo) {
  uint16_t cor = ativo ? TFT_ORANGE : tft.color565(45, 48, 56);
  tft.fillRoundRect(cx - 40, ALT_IMG + 10, 80, 44, 10, cor);
  tft.setTextColor(ativo ? TFT_BLACK : TFT_WHITE, cor);
  tft.setFont(&fonts::FreeSansBold9pt7b);
  tft.setTextDatum(middle_center);
  tft.drawString(txt, cx, ALT_IMG + 32);
}

static void desenhaBarra(int tempoAtivo = 0) {
  bool ble = disparo.conectado();
  tft.fillRect(0, ALT_IMG, LARG, BARRA, TFT_BLACK);
  botaoTempo(52, "3 s", tempoAtivo == 3);
  botaoTempo(LARG - 52, "10 s", tempoAtivo == 10);
  // O botao de foto fica branco com o Bluetooth ligado e cinza sem ele
  uint16_t cor = ble ? TFT_WHITE : tft.color565(90, 90, 90);
  tft.fillCircle(LARG / 2, ALT_IMG + 32, 28, cor);
  tft.fillCircle(LARG / 2, ALT_IMG + 32, 24, TFT_BLACK);
  tft.fillCircle(LARG / 2, ALT_IMG + 32, 20, cor);
  bleAntes = ble;
}

// As fontes nao tem acentos: por isso os textos da tela sao sem acento.
static void aviso(const String &titulo, const String &texto, bool comBotaoRede = false) {
  String chave = titulo + "|" + texto;
  if (!mostrandoImagem && chave == avisoAtual) return;
  avisoAtual = chave;
  mostrandoImagem = false;
  botaoRede = comBotaoRede;
  controles = false;
  tft.clearClipRect();
  tft.fillRect(0, 0, LARG, ALT_IMG, TFT_BLACK);
  tft.setTextDatum(top_center);
  tft.setFont(&fonts::FreeSansBold12pt7b);
  tft.setTextColor(TFT_ORANGE, TFT_BLACK);
  tft.drawString(titulo, LARG / 2, 90);
  tft.setFont(&fonts::FreeSans9pt7b);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  int y = 150, ini = 0;
  while (ini <= (int)texto.length()) {
    int f = texto.indexOf('\n', ini);
    if (f < 0) f = texto.length();
    tft.drawString(texto.substring(ini, f), LARG / 2, y);
    y += 26;
    ini = f + 1;
  }
  if (botaoRede) {
    tft.fillRoundRect(REDE_X, REDE_Y, REDE_L, REDE_A, 10, TFT_ORANGE);
    tft.setFont(&fonts::FreeSansBold12pt7b);
    tft.setTextDatum(middle_center);
    tft.setTextColor(TFT_BLACK, TFT_ORANGE);
    tft.drawString("Trocar Wi-Fi", LARG / 2, REDE_Y + REDE_A / 2);
  }
}

static void desenhaNumero(int n) {
  tft.clearClipRect();
  tft.fillCircle(LARG / 2, 60, 42, TFT_BLACK);
  tft.setFont(&fonts::FreeSansBold24pt7b);
  tft.setTextDatum(middle_center);
  tft.setTextColor(TFT_ORANGE, TFT_BLACK);
  tft.drawNumber(n, LARG / 2, 60);
}

// ---------------------------------------------------------------- acoes
static void tiraFoto() {
  disparaEm = 0;
  numeroNaTela = -1;
  if (disparo.foto()) {
    led(false, true, false);
  } else {
    led(true, false, false);  // vermelho: Bluetooth nao conectado
  }
  flashAte = millis() + 400;
  desenhaBarra();
}

static void iniciaContagem(int s) {
  if (disparaEm) {  // tocar de novo cancela
    disparaEm = 0;
    numeroNaTela = -1;
    desenhaBarra();
    return;
  }
  disparaEm = millis() + s * 1000UL;
  if (!disparaEm) disparaEm = 1;
  desenhaBarra(s);
}

// Reinicia direto na configuracao. A rede atual so muda quando outra for salva.
static void trocaRede() {
  prefs.putBool("trocar", true);
  aviso("Trocar Wi-Fi", "Reiniciando...");
  ESP.restart();
}

static void mostraControles() {
  controles = true;
  controlesAte = millis() + CONTROLES_MS;
}

static void salvaVista() {
  if (!(vista != vistaSalva)) return;
  prefs.putBytes("vista", &vista, sizeof vista);
  vistaSalva = vista;
}

// Dedo na area da imagem. inicio = primeiro contato.
static Gesto gestoNaImagem(Gesto g, bool inicio, int x, int y, int &antX, int &antY) {
  if (inicio) {
    antX = x;
    antY = y;
    if (controles && x >= VIS_L - ZOOM_L) {
      mostraControles();
      if (y < 48) vista.zoom = limita(vista.zoom * 1.25f, 1, ZOOM_MAX);
      else if (y >= VIS_A - 48) vista.zoom = limita(vista.zoom / 1.25f, 1, ZOOM_MAX);
      else g = Gesto::ZOOM;
    } else if (controles && x < PAINEL_L && y < painelA(quadro)) {
      mostraControles();
      if (y >= botaoCentroY(quadro)) vista.cx = vista.cy = 0.5f;
      else if (y < quadro.miniA + 8) g = Gesto::MINI;
    } else {
      return Gesto::IMAGEM;
    }
  }
  if (g == Gesto::ZOOM) {
    vista.zoom = yParaZoom(y);
  } else if (g == Gesto::MINI && quadro.miniA) {
    vista.cx = limita((float)(x - (PAINEL_L - quadro.miniL) / 2) / quadro.miniL, 0, 1);
    vista.cy = limita((float)(y - 4) / quadro.miniA, 0, 1);
  } else if (g == Gesto::IMAGEM && (abs(x - antX) > 10 || abs(y - antY) > 10)) {
    g = Gesto::ARRASTA;  // passou do tremor normal do dedo
    antX = x;
    antY = y;
  } else if (g == Gesto::ARRASTA) {
    // a imagem acompanha o dedo
    vista.cx = limita(vista.cx - (x - antX) * quadro.visL / VIS_L, quadro.visL / 2, 1 - quadro.visL / 2);
    vista.cy = limita(vista.cy - (y - antY) * quadro.visA / VIS_A, quadro.visA / 2, 1 - quadro.visA / 2);
    antX = x;
    antY = y;
  }
  if (g != Gesto::NENHUM && g != Gesto::IMAGEM) mostraControles();
  return g;
}

// Pode rodar no meio da recepcao ou do desenho de uma imagem.
static void cuidaDoToque() {
  static uint32_t ultimaLeitura = 0;
  static Gesto gesto = Gesto::NENHUM;
  static int antX, antY;
  uint32_t agora = millis();
  if (agora - ultimaLeitura < 20) return;
  ultimaLeitura = agora;

  int32_t x, y;
  bool t = digitalRead(PIN_TOUCH_IRQ) == LOW && tft.getTouch(&x, &y);
  if (t) {
    bool novo = !tocando && agora - ultimoToque > 120;
    if (novo && botaoRede && x >= REDE_X && x < REDE_X + REDE_L && y >= REDE_Y && y < REDE_Y + REDE_A) trocaRede();
    if (novo && y >= ALT_IMG) {
      if (x < 105) iniciaContagem(3);
      else if (x > LARG - 105) iniciaContagem(10);
      else tiraFoto();
    } else if (mostrandoImagem && (novo ? y < ALT_IMG : gesto != Gesto::NENHUM)) {
      gesto = gestoNaImagem(novo ? Gesto::NENHUM : gesto, novo, x, y, antX, antY);
    }
    ultimoToque = agora;
    tocando = true;
  } else if (tocando && agora - ultimoToque > 100) {  // ignora falhas curtas do touch
    tocando = false;
    if (gesto == Gesto::IMAGEM && mostrandoImagem) {  // toque simples mostra ou esconde
      if (controles) controlesAte = agora;
      else mostraControles();
    }
    gesto = Gesto::NENHUM;
  }
}

static void cuidaDoResto() {
  uint32_t agora = millis();
  if (flashAte && (int32_t)(agora - flashAte) >= 0) {
    flashAte = 0;
    led(false, false, false);
  }
  if (disparaEm) {
    int32_t falta = disparaEm - agora;
    if (falta <= 0) {
      tiraFoto();
    } else {
      int n = (falta + 999) / 1000;
      if (n != numeroNaTela) {
        numeroNaTela = n;
        led(true, true, false);
        flashAte = agora + 120;
        if (!mostrandoImagem) desenhaNumero(n);
      }
    }
  }
  if (controles && !tocando && (int32_t)(agora - controlesAte) >= 0) {
    controles = false;
    salvaVista();
  }
  if (!disparaEm && disparo.conectado() != bleAntes) desenhaBarra();

  // BOOT apertado por 3 s: apaga as configuracoes e reinicia
  static uint32_t boot = 0;
  if (digitalRead(PIN_BOOT) == HIGH) boot = 0;
  else if (!boot) boot = agora;
  else if (agora - boot > 3000) {
    prefs.clear();
    aviso("Apagado", "Solte o botao BOOT");
    while (digitalRead(PIN_BOOT) == LOW) delay(10);
    ESP.restart();
  }
}

static void espera() {
  cuidaDoToque();
  cuidaDoResto();
  delay(1);
}

// ---------------------------------------------------------------- imagem
static WiFiClient cliente;
static Imagem<WiFiClient, uint32_t (*)(), void (*)()> imagem(cliente, [] { return (uint32_t)millis(); }, espera);

static bool comControles = false;  // valor de "controles" fixo durante o quadro
static bool parouAntes = false;

static void areaLivre(int y, int &xa, int &xb) {
  xa = comControles && y < painelA(quadro) ? PAINEL_L : 0;
  xb = comControles ? VIS_L - ZOOM_L : VIS_L;
}

static int desenhaBloco(JPEGDRAW *d) {
  if (!comControles && d->y > quadro.ultimaLinha) {  // o resto nao aparece: economiza tempo
    parouAntes = true;
    return 0;
  }
  quadro.bloco(d->pPixels, d->x, d->y, d->iWidthUsed, d->iHeight, d->iWidth, areaLivre,
               [](int x, int y, int l, int a, uint16_t *px) { tft.pushImage(x, y, l, a, (lgfx::swap565_t *)px); });
  if (comControles) quadro.blocoMini(d->pPixels, d->x, d->y, d->iWidthUsed, d->iHeight, d->iWidth);
  cuidaDoToque();
  return 1;
}

// Pinta de preto so o que a imagem nao cobre.
static void limpaBordas() {
  auto pinta = [](int x, int y, int l, int a) {
    if (l <= 0 || a <= 0) return;
    if (!comControles) {
      tft.fillRect(x, y, l, a, TFT_BLACK);
      return;
    }
    int p = painelA(quadro);  // desvia dos controles
    tft.setClipRect(PAINEL_L, 0, VIS_L - PAINEL_L - ZOOM_L, p);
    tft.fillRect(x, y, l, a, TFT_BLACK);
    tft.setClipRect(0, p, VIS_L - ZOOM_L, VIS_A - p);
    tft.fillRect(x, y, l, a, TFT_BLACK);
    tft.clearClipRect();
  };
  pinta(0, 0, VIS_L, quadro.y0);
  pinta(0, quadro.y1, VIS_L, VIS_A - quadro.y1);
  pinta(0, quadro.y0, quadro.x0, quadro.y1 - quadro.y0);
  pinta(quadro.x1, quadro.y0, VIS_L - quadro.x1, quadro.y1 - quadro.y0);
}

static bool mostraImagem(size_t n) {
  static Vista desenhada;
  static int largAntes = 0, altAntes = 0;
  if (!jpeg->openRAM(buf, n, desenhaBloco)) return false;
  int larg = jpeg->getWidth(), alt = jpeg->getHeight();
  quadro.prepara(larg, alt, vista);
  Vista v = vista;  // o dedo pode mudar a vista durante o desenho
  bool mudou = !mostrandoImagem || v != desenhada || controles != comControles || larg != largAntes || alt != altAntes;
  comControles = controles;
  if (!mostrandoImagem) tft.fillRect(0, 0, LARG, ALT_IMG, TFT_BLACK);
  mostrandoImagem = true;
  botaoRede = false;
  if (mudou) {
    limpaBordas();
    if (comControles) desenhaControles(tft, quadro, v);
    desenhada = v;
    largAntes = larg;
    altAntes = alt;
  }
  static const int opcao[] = {0, JPEG_SCALE_HALF, JPEG_SCALE_QUARTER, JPEG_SCALE_EIGHTH};
  jpeg->setPixelType(RGB565_BIG_ENDIAN);
  parouAntes = false;
  bool ok = jpeg->decode(0, 0, opcao[quadro.reducao]) || parouAntes;
  jpeg->close();
  if (comControles) desenhaMini(tft, quadro, v);
  if (disparaEm && numeroNaTela > 0) desenhaNumero(numeroNaTela);
  return ok;
}

// ---------------------------------------------------------------- configuracao
static String html(const String &v) {
  String s = v;
  s.replace("&", "&amp;");
  s.replace("\"", "&quot;");
  s.replace("<", "&lt;");
  return s;
}

static void portalDeConfiguracao() {
  // Procura antes de abrir a rede propria: a busca derrubaria o celular conectado
  aviso("Configuracao", "Procurando redes...");
  WiFi.mode(WIFI_STA);
  int total = WiFi.scanNetworks();
  static String redes;
  for (int i = 0; i < total; i++) {
    String nome = html(WiFi.SSID(i));
    String opcao = "<option value=\"" + nome + "\">";
    if (nome.isEmpty() || redes.indexOf(opcao) >= 0) continue;  // oculta ou repetida
    redes += opcao + nome + "</option>";
  }
  WiFi.scanDelete();
  WiFi.mode(WIFI_AP);
  WiFi.softAP("SelfieScreen");
  delay(200);
  static WebServer web(80);
  static DNSServer dns;
  dns.start(53, "*", WiFi.softAPIP());

  auto pagina = [] {
    web.send(200, "text/html; charset=utf-8",
             "<!doctype html><html lang=pt-BR><meta name=viewport content='width=device-width'>"
             "<title>Selfie Screen</title><style>body{font:18px sans-serif;max-width:420px;margin:24px auto;padding:0 16px}"
             "input,select{width:100%;box-sizing:border-box;font-size:18px;padding:12px;margin:6px 0 18px}"
             "button{font-size:20px;padding:14px;width:100%}</style><h2>Selfie Screen</h2>"
             "<form method=post action=/salvar><label>Redes encontradas (2,4 GHz)"
             "<select onchange='if(this.value)ssid.value=this.value'><option value=''>Escolha ou digite abaixo</option>" + redes + "</select></label>"
             "<label>Nome do hotspot do celular (ou Wi-Fi)"
             "<input id=ssid name=ssid required maxlength=32 autocapitalize=none value=\"" + html(ssid) + "\"></label>"
             "<label>Senha<input name=senha maxlength=63 autocapitalize=none></label>"
             "<label>IP do celular (deixe vazio se usar o hotspot)"
             "<input name=ip placeholder='ex.: 192.168.0.25'></label>"
             "<label>Porta do ScreenStream<input name=porta type=number value=8080></label>"
             "<button>Salvar</button></form>");
  };
  web.on("/", pagina);
  web.onNotFound([] {
    web.sendHeader("Location", "http://192.168.4.1/");
    web.send(302, "text/plain", "");
  });
  web.on("/salvar", HTTP_POST, [] {
    String s = web.arg("ssid"), ip = web.arg("ip");
    ip.trim();
    long p = web.arg("porta").toInt();
    IPAddress a;
    if (s.isEmpty() || (ip.length() && !a.fromString(ip)) || p < 1 || p > 65535) {
      web.send(400, "text/html; charset=utf-8", "Confira o nome da rede, o IP e a porta. <a href='/'>Voltar</a>");
      return;
    }
    prefs.putString("ssid", s);
    prefs.putString("senha", web.arg("senha"));
    prefs.putString("ip", ip);
    prefs.putUShort("porta", p);
    web.send(200, "text/html; charset=utf-8", "<h2>Salvo!</h2>Agora ligue o hotspot do celular.");
    delay(1000);
    ESP.restart();
  });
  web.begin();
  aviso("Configuracao", "1. No celular, entre no Wi-Fi\nSelfieScreen (sem senha)\n\n2. Abra no navegador:\n192.168.4.1\n\n3. Escolha a rede e\ninforme a senha" + String(ssid.isEmpty() ? "" : "\n\nPara desistir, aperte RST"));
  for (;;) {
    dns.processNextRequest();
    web.handleClient();
    delay(2);
  }
}

static void calibraTouch() {
  uint16_t cal[8];
  if (prefs.getBytes("cal", cal, sizeof cal) == sizeof cal) {
    tft.setTouchCalibrate(cal);
    return;
  }
  tft.fillScreen(TFT_BLACK);
  tft.setFont(&fonts::FreeSans9pt7b);
  tft.setTextDatum(middle_center);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawString("Toque nas setas dos cantos", LARG / 2, ALT / 2);
  tft.calibrateTouch(cal, TFT_ORANGE, TFT_BLACK, 24);
  prefs.putBytes("cal", cal, sizeof cal);
  tft.fillScreen(TFT_BLACK);
}

// ---------------------------------------------------------------- Arduino
void setup() {
  Serial.begin(115200);
  pinMode(PIN_BOOT, INPUT_PULLUP);
  pinMode(PIN_TOUCH_IRQ, INPUT);
  for (int p : {PIN_LED_R, PIN_LED_G, PIN_LED_B}) pinMode(p, OUTPUT);
  led(false, false, false);

  tft.init();
  tft.setRotation(0);
  tft.setBrightness(200);
  tft.fillScreen(TFT_BLACK);

  prefs.begin("selfie", false);
  calibraTouch();

  ssid = prefs.getString("ssid", "");
  senha = prefs.getString("senha", "");
  ipFixo = prefs.getString("ip", "");
  porta = prefs.getUShort("porta", PORTA_PADRAO);
  if (prefs.getBytes("vista", &vista, sizeof vista) != sizeof vista || !(vista.zoom >= 0 && vista.zoom <= ZOOM_MAX)) vista = Vista();
  vistaSalva = vista;
  bool trocar = prefs.getBool("trocar", false);
  if (trocar) prefs.remove("trocar");  // vale uma vez: desligar a placa cancela
  if (ssid.isEmpty() || trocar) portalDeConfiguracao();  // nao retorna

  // Memoria grande primeiro, antes de Wi-Fi e Bluetooth dividirem o espaco
  for (bufCap = TAM_MAX; bufCap >= 24 * 1024 && !buf; ) {
    buf = (uint8_t *)malloc(bufCap);
    if (!buf) bufCap -= 4 * 1024;
  }
  jpeg = new (std::nothrow) JPEGDEC();
  if (!buf || !jpeg) {
    aviso("Erro", "Memoria insuficiente");
    for (;;) delay(1000);
  }
  disparo.begin(NOME);
  desenhaBarra();
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(ssid.c_str(), senha.c_str());
  Serial.printf("Imagem ate %u KB, memoria livre %u KB\n", (unsigned)(bufCap / 1024), (unsigned)(ESP.getFreeHeap() / 1024));
}

static void pausa(uint32_t ms) {
  uint32_t t = millis();
  while (millis() - t < ms) espera();
}

void loop() {
  espera();

  static uint32_t semRede = 0;
  if (WiFi.status() != WL_CONNECTED) {
    cliente.stop();
    aviso("Procurando Wi-Fi", "Ligue o hotspot do celular:\n" + ssid + "\n\nNao conecta? Use a faixa\nde 2,4 GHz no hotspot.", true);
    if (millis() - semRede > 15000) {  // o hotspot pode ter sido ligado depois
      semRede = millis();
      WiFi.disconnect();
      WiFi.begin(ssid.c_str(), senha.c_str());
    }
    pausa(200);
    return;
  }
  semRede = millis();

  IPAddress ip = WiFi.gatewayIP();  // no hotspot, o celular e o gateway
  if (ipFixo.length()) ip.fromString(ipFixo);
  String host = ip.toString();

  static int falhas = 0;
  static uint32_t quadros = 0, inicio = millis();
  Busca r = imagem.buscar(ip, host.c_str(), porta, buf, bufCap);
  if (r == Busca::OK && !mostraImagem(imagem.tamanho)) r = Busca::FALHOU;

  if (r == Busca::OK) {
    falhas = 0;
    quadros++;
    if (millis() - inicio >= 5000) {
      Serial.printf("%.1f fps, %u KB por imagem, memoria livre %u KB\n", quadros * 1000.0 / (millis() - inicio),
                    (unsigned)(imagem.tamanho / 1024), (unsigned)(ESP.getFreeHeap() / 1024));
      quadros = 0;
      inicio = millis();
    }
    return;
  }
  if (r == Busca::GRANDE_DEMAIS) {
    aviso("Imagem grande demais", String(imagem.tamanho / 1024) + " KB (limite " + String(bufCap / 1024) + " KB)\n\nNo ScreenStream, reduza\nTamanho da imagem\ne Qualidade JPEG");
  } else if (r == Busca::PIN) {
    aviso("ScreenStream com PIN", "Desative o PIN no app");
  } else if (++falhas >= 3) {  // ignora falhas isoladas
    aviso("Abra o ScreenStream", "Modo MJPEG\nToque em Iniciar transmissao\n\nProcurando em\n" + host + ":" + String(porta), true);
  }
  pausa(500);
}
