"""Entrega um arquivo JPEG para a Selfie Screen em http://IP:8080/jpeg.

Uso: python servidor_jpeg.py quadro.jpg [porta]
O arquivo e lido a cada pedido: basta outro programa atualiza-lo.
"""
import sys
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

LIMITE = 48 * 1024  # TAM_MAX em SelfieScreen.ino


class Servidor(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"
    arquivo = Path("quadro.jpg")

    def do_GET(self):
        if self.path != "/jpeg":
            return self.send_error(404)
        try:
            dados = self.arquivo.read_bytes()
        except OSError:
            return self.send_error(503, "Imagem indisponivel")
        if len(dados) > LIMITE:
            print(f"Aviso: {len(dados) // 1024} KB. A placa aceita ate 48 KB.")
        self.send_response(200)
        self.send_header("Content-Type", "image/jpeg")
        self.send_header("Content-Length", str(len(dados)))
        self.end_headers()
        self.wfile.write(dados)

    def log_message(self, *args):
        pass


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    Servidor.arquivo = Path(sys.argv[1])
    porta = int(sys.argv[2]) if len(sys.argv) > 2 else 8080
    print(f"Servindo {Servidor.arquivo} na porta {porta}. Ctrl+C para parar.")
    ThreadingHTTPServer(("", porta), Servidor).serve_forever()
