/* BoLinux - identificação de arquiteturas. */
#include <string.h>

#include "bopac/arquitetura.h"

int arquitetura_compativel(const char *pacote, const char *sistema)
{
    if (pacote == NULL || sistema == NULL)
        return 0;

    if (strcmp(pacote, BOPAC_ARQUITETURA_QUALQUER) == 0)
        return 1;

    return strcmp(pacote, sistema) == 0;
}

int arquitetura_valida(const char *arquitetura)
{
    if (arquitetura == NULL || *arquitetura == '\0')
        return 0;

    for (const char *p = arquitetura; *p != '\0'; p++) {
        int ok = (*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') ||
                 (*p >= '0' && *p <= '9') || *p == '_' || *p == '-';
        if (!ok)
            return 0;
    }

    return 1;
}
