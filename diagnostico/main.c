#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

extern uint32_t sceLncUtilGetAppIdOfRunningBigApp(void);
extern int sceLncUtilGetAppTitleId(uint32_t app_id, char *title_id);

int main(void)
{
    const uint32_t app_id = sceLncUtilGetAppIdOfRunningBigApp();
    if (app_id == UINT32_MAX) {
        puts("status=sem_aplicativo_principal");
        return 0;
    }

    char title_id[16] = {0};
    const int rc = sceLncUtilGetAppTitleId(app_id, title_id);
    if (rc != 0) {
        printf("status=erro_consulta app_id=%" PRIu32 " retorno=0x%08" PRIx32 "\n",
               app_id, (uint32_t)rc);
        return 1;
    }
    if (sceLncUtilGetAppIdOfRunningBigApp() != app_id) {
        puts("status=aplicativo_mudou_durante_consulta");
        return 1;
    }

    const char allowed[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    if (title_id[9] != '\0' || strspn(title_id, allowed) != 9) {
        puts("status=title_id_invalido");
        return 1;
    }
    printf("status=aplicativo_identificado app_id=%" PRIu32
           " title_id=%s versao=nao_consultada\n", app_id, title_id);
    return 0;
}
