#!/usr/bin/env bash
# BoLinux - teste de integração do gerenciador de pacotes.
#
# Sobe servidores HTTP e HTTPS locais com um repositório de verdade
# (índice assinado, pacote .bop) e roda o cliente contra eles.
#
# Uso: ./testes/integracao.sh
set -euo pipefail

RAIZ="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$RAIZ"

make -s all build/teste-repositorio

BASE="$(mktemp -d "${TMPDIR:-/tmp}/bopac-integracao.XXXXXX")"
PIDS=()

encerrar_servidores() {
    for pid in "${PIDS[@]:-}"; do
        kill "$pid" 2>/dev/null || true
        wait "$pid" 2>/dev/null || true
    done
    rm -rf "$BASE"
}
trap encerrar_servidores EXIT

echo "== Repositório de teste: $BASE =="

mkdir -p "$BASE/repo/pacotes/teste" "$BASE/chaves" "$BASE/tls" "$BASE/fonte/arquivos/programas"

# 1. Chaves do repositório
./build/gerar-chave "$BASE/chaves" principal > /dev/null

# 2. Um pacote de exemplo
cat > "$BASE/fonte/PACOTE" <<'EOF'
formato = 1

[pacote]
nome = teste
versao = 1.2.3
build = 0.19.2026
arquitetura = x86_64
descricao = Pacote de teste da infraestrutura
dependencia = libbo >= 0.1
fornece = teste

[arquivo]
caminho = programas/teste
modo = 0755
EOF

printf '#!/bin/sh\necho teste\n' > "$BASE/fonte/arquivos/programas/teste"
chmod 755 "$BASE/fonte/arquivos/programas/teste"

./build/empacotar "$BASE/fonte" "$BASE/repo/pacotes/teste/teste-1.2.3-x86_64.bop" > /dev/null

# 3. Índice assinado
./build/gerar-indice "$BASE/repo" principal "$BASE/chaves/principal.privada.pem" > /dev/null

# 4. Cópia com o índice adulterado (assinatura não confere)
cp -a "$BASE/repo" "$BASE/repo-ruim"
printf '\n# adulterado\n' >> "$BASE/repo-ruim/indice.bop"
mkdir -p "$BASE/repo/ruim"
cp -a "$BASE/repo-ruim/." "$BASE/repo/ruim/"

# 5. Certificado TLS de teste
openssl req -x509 -newkey rsa:2048 -nodes \
    -keyout "$BASE/tls/chave.pem" -out "$BASE/tls/cert.pem" \
    -days 2 -subj "/CN=127.0.0.1" \
    -addext "subjectAltName=IP:127.0.0.1,DNS:localhost" > /dev/null 2>&1

iniciar_servidor() {
    local saida="$1"
    shift
    python3 testes/servidor.py "$@" > "$saida" 2> "$saida.log" &
    PIDS+=($!)

    for _ in $(seq 1 100); do
        if [ -s "$saida" ]; then
            return 0
        fi
        sleep 0.05
    done

    echo "ERRO: servidor não iniciou" >&2
    exit 1
}

iniciar_servidor "$BASE/http.saida" --raiz "$BASE/repo" --truncar
iniciar_servidor "$BASE/https.saida" --raiz "$BASE/repo" --truncar \
    --tls-cert "$BASE/tls/cert.pem" --tls-chave "$BASE/tls/chave.pem"

PORTA_HTTP="$(awk '/PORTA/ {print $2}' "$BASE/http.saida")"
PORTA_HTTPS="$(awk '/PORTA/ {print $2}' "$BASE/https.saida")"

echo
echo "== HTTP (porta $PORTA_HTTP) =="
./build/teste-repositorio "http://127.0.0.1:$PORTA_HTTP" "$BASE/http" \
    "$BASE/chaves/principal.publica.pem"

echo
echo "== HTTPS (porta $PORTA_HTTPS) =="
SSL_CERT_FILE="$BASE/tls/cert.pem" ./build/teste-repositorio \
    "https://127.0.0.1:$PORTA_HTTPS" "$BASE/https" \
    "$BASE/chaves/principal.publica.pem"

# A retomada só é considerada testada se o servidor viu uma faixa (Range).
for log in "$BASE/http.saida.log" "$BASE/https.saida.log"; do
    if ! grep -q "^FAIXA" "$log"; then
        echo "FALHOU: nenhuma retomada (Range) registrada em $log" >&2
        exit 1
    fi
done

echo
echo "Retomada de transferência confirmada (Range) nos dois servidores."
echo "Integração concluída com sucesso."
