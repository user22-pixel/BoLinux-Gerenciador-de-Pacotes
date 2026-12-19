# BoLinux - Gerenciador de Pacotes (libbopac)
#
# Alvos:
#   make            compila a biblioteca e as ferramentas internas
#   make testes     compila e executa os testes
#   make limpar     apaga os artefatos

CC      ?= gcc
CFLAGS  ?= -O2 -Wall -Wextra -Wno-unused-parameter
CPPFLAGS += -Iinclude
LIBS     = -lssl -lcrypto

PASTA_BUILD = build

FONTES   = $(wildcard src/*.c)
OBJETOS  = $(patsubst src/%.c,$(PASTA_BUILD)/%.o,$(FONTES))
BIBLIOTECA = $(PASTA_BUILD)/libbopac.a

FERRAMENTAS = $(PASTA_BUILD)/gerar-indice $(PASTA_BUILD)/gerar-chave \
              $(PASTA_BUILD)/assinar $(PASTA_BUILD)/empacotar

TESTES = $(PASTA_BUILD)/teste-versao $(PASTA_BUILD)/teste-formato \
         $(PASTA_BUILD)/teste-sha256 $(PASTA_BUILD)/teste-url \
         $(PASTA_BUILD)/teste-pacote $(PASTA_BUILD)/teste-repositorio

.PHONY: all testes limpar

all: $(BIBLIOTECA) $(FERRAMENTAS)

$(PASTA_BUILD):
	mkdir -p $(PASTA_BUILD)

$(PASTA_BUILD)/%.o: src/%.c | $(PASTA_BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BIBLIOTECA): $(OBJETOS)
	ar rcs $@ $^

$(PASTA_BUILD)/gerar-indice: ferramentas/gerar-indice.c $(BIBLIOTECA)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(BIBLIOTECA) -o $@ $(LIBS)

$(PASTA_BUILD)/gerar-chave: ferramentas/gerar-chave.c $(BIBLIOTECA)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(BIBLIOTECA) -o $@ $(LIBS)

$(PASTA_BUILD)/assinar: ferramentas/assinar.c $(BIBLIOTECA)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(BIBLIOTECA) -o $@ $(LIBS)

$(PASTA_BUILD)/empacotar: ferramentas/empacotar.c $(BIBLIOTECA)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(BIBLIOTECA) -o $@ $(LIBS)

$(PASTA_BUILD)/teste-%: testes/teste-%.c $(BIBLIOTECA)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Itestes $< $(BIBLIOTECA) -o $@ $(LIBS)

testes: $(TESTES)
	./testes/testar.sh

limpar:
	rm -rf $(PASTA_BUILD)
