#ifndef BOPAC_ARQUITETURA_H
#define BOPAC_ARQUITETURA_H

/* BoLinux - identificação de arquiteturas.

 * Um pacote declara a arquitetura para a qual foi compilado. O BoLinux
 * atual é x86_64; "qualquer" vale para pacotes independentes de
 * arquitetura (documentação, configuração...). */

#define BOPAC_ARQUITETURA_QUALQUER "qualquer"

#if defined(__x86_64__)
#define BOPAC_ARQUITETURA "x86_64"
#elif defined(__i386__)
#define BOPAC_ARQUITETURA "x86"
#elif defined(__aarch64__)
#define BOPAC_ARQUITETURA "aarch64"
#else
#define BOPAC_ARQUITETURA "desconhecida"
#endif

/* O pacote serve no sistema? (mesma arquitetura ou "qualquer") */
int arquitetura_compativel(const char *pacote, const char *sistema);

/* A arquitetura é conhecida/inteligível? */
int arquitetura_valida(const char *arquitetura);

#endif
