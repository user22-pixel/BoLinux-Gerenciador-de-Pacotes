#!/usr/bin/env python3
"""BoLinux - servidor HTTP(S) de teste para o gerenciador de pacotes.

Serve uma pasta com ETag, Last-Modified, 304 e Range (206), como um
repositório de verdade. O modo --truncar corta a primeira resposta de
cada arquivo .bop pela metade, para exercitar a retomada de transferência.

Uso:
  servidor.py --raiz <pasta> [--porta 0] [--tls-cert <pem> --tls-chave <pem>]
              [--truncar]

Ao iniciar, imprime "PORTA <numero>" na saída padrão.
"""
import argparse
import http.server
import os
import ssl
import sys
import threading


class Manipulador(http.server.SimpleHTTPRequestHandler):
    raiz = "."
    truncar = False
    contador = {}
    trava = threading.Lock()

    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=self.raiz, **kwargs)

    def log_message(self, formato, *args):
        sys.stderr.write("SERVIDOR: " + (formato % args) + "\n")

    def do_GET(self):
        caminho = self.translate_path(self.path)
        if not os.path.isfile(caminho):
            self.send_error(404)
            return

        info = os.stat(caminho)
        etag = '"%x-%x"' % (info.st_mtime_ns, info.st_size)
        ultima = self.date_time_string(info.st_mtime)

        if self.headers.get("If-None-Match") == etag:
            self.send_response(304)
            self.send_header("ETag", etag)
            self.end_headers()
            return

        inicio = 0
        faixa = self.headers.get("Range")
        if faixa and faixa.startswith("bytes="):
            pedaco = faixa[len("bytes="):].split("-")[0]
            if pedaco:
                inicio = int(pedaco)
                if inicio >= info.st_size:
                    self.send_response(416)
                    self.end_headers()
                    return
                sys.stderr.write("FAIXA %s inicio=%d\n" % (self.path, inicio))

        with open(caminho, "rb") as arquivo:
            arquivo.seek(inicio)
            dados = arquivo.read()

        if inicio > 0:
            self.send_response(206)
            self.send_header("Content-Range", "bytes %d-%d/%d" %
                             (inicio, info.st_size - 1, info.st_size))
        else:
            self.send_response(200)

        self.send_header("Content-Type", "application/octet-stream")
        self.send_header("Content-Length", str(len(dados)))
        self.send_header("ETag", etag)
        self.send_header("Last-Modified", ultima)
        self.send_header("Accept-Ranges", "bytes")
        self.end_headers()

        cortar = False
        if self.truncar and "/pacotes/" in self.path and self.path.endswith(".bop") and inicio == 0:
            with self.trava:
                n = self.contador.get(self.path, 0)
                self.contador[self.path] = n + 1
                cortar = n == 0

        try:
            if cortar:
                self.wfile.write(dados[: len(dados) // 2])
                self.wfile.flush()
                self.close_connection = True
                return
            self.wfile.write(dados)
        except (BrokenPipeError, ConnectionResetError):
            pass


def principal():
    parser = argparse.ArgumentParser()
    parser.add_argument("--raiz", required=True)
    parser.add_argument("--porta", type=int, default=0)
    parser.add_argument("--tls-cert")
    parser.add_argument("--tls-chave")
    parser.add_argument("--truncar", action="store_true")
    opcoes = parser.parse_args()

    Manipulador.raiz = os.path.abspath(opcoes.raiz)
    Manipulador.truncar = opcoes.truncar

    servidor = http.server.ThreadingHTTPServer(("127.0.0.1", opcoes.porta), Manipulador)

    if opcoes.tls_cert:
        contexto = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        contexto.load_cert_chain(opcoes.tls_cert, opcoes.tls_chave)
        servidor.socket = contexto.wrap_socket(servidor.socket, server_side=True)

    print("PORTA %d" % servidor.server_address[1], flush=True)
    servidor.serve_forever()


if __name__ == "__main__":
    principal()
