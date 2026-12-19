# BoLinux - executa os testes do gerenciador de pacotes.
#
# Uso: ./testes/testar.sh
set -euo pipefail

RAIZ="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$RAIZ"

make -s build/teste-versao build/teste-formato build/teste-sha256 \
    build/teste-url build/teste-pacote

echo "== Testes unitários =="
build/teste-versao
build/teste-formato
build/teste-sha256
build/teste-url
build/teste-pacote

echo
echo "== Teste de integração (HTTP/HTTPS local) =="
./testes/integracao.sh

echo
echo "Todos os testes passaram."
