"""Grava o Selfie Screen na placa ESP32-035 (porta USB-SERIAL CH340).

Guarda antes uma copia do programa atual em backup-original.bin.
Tudo o que acontece fica registrado em gravacao.log.
"""
import os
import subprocess
import sys
import time
import venv
from pathlib import Path

AQUI = Path(__file__).resolve().parent
BIN = AQUI / "SelfieScreen-gravar-em-0x0.bin"
BACKUP = AQUI / "backup-original.bin"
LOG = AQUI / "gravacao.log"
VENV = AQUI / ".ferramentas"
PY = VENV / ("Scripts/python.exe" if os.name == "nt" else "bin/python")
TAM_FLASH = 4 * 1024 * 1024


def diz(texto):
    print(texto, flush=True)
    with LOG.open("a", encoding="utf-8") as f:
        f.write(texto + "\n")


def roda(*args):
    """Executa mostrando a saida; devolve (codigo, texto)."""
    diz("> " + " ".join(str(a) for a in args[1:]))
    p = subprocess.Popen([str(a) for a in args], stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                         text=True, encoding="utf-8", errors="replace",
                         env={**os.environ, "PYTHONIOENCODING": "utf-8"})
    linhas = []
    for linha in p.stdout:
        linhas.append(linha)
        diz(linha.rstrip())
    return p.wait(), "".join(linhas)


def acha_porta():
    from serial.tools import list_ports
    portas = [p.device for p in list_ports.comports() if p.vid == 0x1A86]
    if len(portas) != 1:
        diz(f"ERRO: esperava uma placa CH340 e encontrei {len(portas)}: {portas}")
        diz("Ligue so a placa ESP32-035 no USB e rode de novo.")
        sys.exit(2)
    return portas[0]


def esptool(porta, baud, *args):
    return roda(PY, "-m", "esptool", "--chip", "esp32", "--port", porta, "--baud", baud, *args)


def partes(porta):
    """O que gravar. Se a placa ja tem este programa, pula 0x9000-0xDFFF,
    onde ficam o Wi-Fi, a calibracao do touch e o zoom."""
    novo = BIN.read_bytes()
    atual = VENV / "particoes.bin"
    codigo, _ = esptool(porta, 115200, "read-flash", "0x8000", "0xC00", atual)
    if codigo or atual.read_bytes() != novo[0x8000:0x8C00]:
        diz("Gravacao completa.")
        return ["0x0", BIN]
    inicio, resto = VENV / "inicio.bin", VENV / "resto.bin"
    inicio.write_bytes(novo[:0x9000])
    resto.write_bytes(novo[0xE000:])
    diz("Atualizacao: Wi-Fi e calibracao serao mantidos.")
    return ["0x0", inicio, "0xe000", resto]


def ouve(porta, segundos=12):
    """Reinicia a placa e registra o que ela diz pela serial."""
    import serial
    diz(f"--- Reiniciando e ouvindo a placa por {segundos} s ---")
    s = serial.Serial()
    s.port, s.baudrate, s.timeout = porta, 115200, 0.3
    s.dtr = s.rts = False
    s.open()
    s.rts = True
    time.sleep(0.15)
    s.rts = False
    fim = time.time() + segundos
    dados = b""
    while time.time() < fim:
        dados += s.read(512)
    s.close()
    diz(dados.decode("utf-8", "replace").strip() or "(a placa nao enviou nada)")


def principal():
    porta = acha_porta()
    diz(f"Placa encontrada em {porta}")
    codigo, texto = esptool(porta, 115200, "flash-id")
    if codigo:
        diz("ERRO: nao consegui falar com a placa. Segure BOOT ao iniciar e tente de novo.")
        return 3
    if "4MB" not in texto:
        diz("ERRO: a memoria nao e de 4 MB. Nada foi gravado.")
        return 4

    if not (BACKUP.exists() and BACKUP.stat().st_size == TAM_FLASH):
        diz("--- Guardando copia do programa atual (uns 2 minutos) ---")
        tmp = BACKUP.with_suffix(".parcial")
        for baud in (460800, 115200):
            codigo, _ = esptool(porta, baud, "read-flash", "0", hex(TAM_FLASH), tmp)
            if codigo == 0 and tmp.stat().st_size == TAM_FLASH:
                os.replace(tmp, BACKUP)
                break
        else:
            diz("ERRO: a copia falhou. Nada foi gravado.")
            return 5

    diz("--- Gravando o Selfie Screen ---")
    alvo = partes(porta)
    for baud in (460800, 115200):
        codigo, texto = esptool(porta, baud, "write-flash", *alvo)
        if codigo == 0 and texto.count("Hash of data verified") == len(alvo) // 2:
            break
    else:
        diz("ERRO: a gravacao falhou. Tente de novo ou troque o cabo USB.")
        return 6
    ouve(porta)
    diz("PRONTO: gravado e conferido. Olhe a tela da placa.")
    return 0


if __name__ == "__main__":
    if Path(sys.prefix).resolve() != VENV.resolve():
        LOG.write_text("", encoding="utf-8")
        diz("--- Preparando o gravador ---")
        if not PY.exists():
            venv.create(VENV, with_pip=True)
        codigo, _ = roda(PY, "-m", "pip", "install", "--quiet", "--disable-pip-version-check", "esptool==5.3.1")
        if codigo:
            diz("ERRO: nao consegui instalar o esptool. Confira a internet.")
            sys.exit(1)
        sys.exit(subprocess.call([str(PY), str(Path(__file__).resolve())]))
    sys.exit(principal())
