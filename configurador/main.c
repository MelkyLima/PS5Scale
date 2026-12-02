#include <sys/types.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <poll.h>
#include <errno.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#ifndef DATA_DIR
#define DATA_DIR "/data/ps5scale"
#endif
#ifndef SOURCE_PACK
#define SOURCE_PACK "/data/lpz/lossless.pack"
#endif
#define PACK DATA_DIR "/lossless.pack"
#define PREFS DATA_DIR "/motor.txt"
#define PORT 7985
#define LIMIT (64U * 1024U * 1024U)

static uint32_t le32(const unsigned char *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1]<<8 | (uint32_t)p[2]<<16 | (uint32_t)p[3]<<24;
}

static uint64_t aligned(uint32_t n) { return ((uint64_t)n + 3) & ~(uint64_t)3; }

/* Layout from LPZ v1.2.1 source/lsfg/mklsfg.py, LPZPACK1 ABI 2. */
static int valid_pack(FILE *f)
{
    unsigned char h[200];
    struct stat st;
    if (fstat(fileno(f), &st) || !S_ISREG(st.st_mode) || st.st_size < 200 ||
        st.st_size > LIMIT || fread(h, 1, sizeof h, f) != sizeof h) return 0;
    if (memcmp(h, "LPZPACK1", 8) || le32(h+8) != 2) return 0;
    uint32_t kernels=le32(h+16), images=le32(h+20), passes=le32(h+24);
    uint64_t expected=sizeof h + 36ULL*kernels + 24ULL*images + 80ULL*passes +
        4ULL*le32(h+28) + aligned(le32(h+32)) + aligned(le32(h+36));
    return kernels && images && passes && le32(h+36) && expected==(uint64_t)st.st_size;
}

static int installed(void)
{
    FILE *f=fopen(PACK, "rb");
    if (!f) return 0;
    int ok=valid_pack(f);
    fclose(f);
    return ok;
}

static const char *import_pack(void)
{
    FILE *in=fopen(SOURCE_PACK, "rb");
    if (!in) return "Nao foi possivel abrir " SOURCE_PACK;
    char tmp[]=PACK ".XXXXXX";
    int fd=mkstemp(tmp);
    if (fd<0) { fclose(in); return "Erro ao criar arquivo temporario."; }
    FILE *out=fdopen(fd,"w+b");
    if (!out) { close(fd); unlink(tmp); fclose(in); return "Erro ao abrir destino."; }
    unsigned char buf[16384];
    size_t n, total=0;
    int ok=1;
    while ((n=fread(buf,1,sizeof buf,in))>0) {
        total+=n;
        if (total>LIMIT || fwrite(buf,1,n,out)!=n) { ok=0; break; }
    }
    ok=ok && !ferror(in) && !fflush(out) && !fseek(out,0,SEEK_SET) && valid_pack(out);
    fclose(in);
    if (fclose(out)) ok=0;
    if (ok && !rename(tmp,PACK)) return "Pacote importado.";
    unlink(tmp);
    return "Importacao falhou. Confira o formato LPZPACK1 ABI 2 e o armazenamento.";
}

static int save_motor(const char *motor)
{
    char tmp[]=PREFS ".XXXXXX";
    int fd=mkstemp(tmp);
    if (fd<0) return 0;
    size_t len=strlen(motor);
    int ok=write(fd,motor,len)==(ssize_t)len;
    if (close(fd)) ok=0;
    if (ok && !rename(tmp,PREFS)) return 1;
    unlink(tmp);
    return 0;
}

static void respond(int fd,const char *status,const char *body)
{
    char hdr[256];
    snprintf(hdr,sizeof hdr,"HTTP/1.0 %s\r\nContent-Type: text/html; charset=utf-8\r\n"
        "Cache-Control: no-store\r\nX-Frame-Options: DENY\r\nConnection: close\r\nContent-Length: %zu\r\n\r\n",status,strlen(body));
    const char *parts[]={hdr,body};
    for (size_t i=0;i<2;i++) {
        size_t len=strlen(parts[i]), sent=0;
        while (sent<len) {
            ssize_t n=send(fd,parts[i]+sent,len-sent,0);
            if (n<=0) return;
            sent+=(size_t)n;
        }
    }
}

static int serve(int fd,const char *token)
{
    char req[4096]={0}, method[8], path[96];
    size_t used=0;
    while (!strstr(req,"\r\n\r\n")) {
        struct pollfd p={fd,POLLIN,0};
        if (used==sizeof req-1 || poll(&p,1,1000)<=0) return 0;
        ssize_t n=recv(fd,req+used,sizeof req-used-1,0);
        if (n<=0) return 0;
        used+=(size_t)n;
    }
    if (sscanf(req,"%7s %95s",method,path)!=2) return 0;
    const char *msg="";
    if (!strcmp(method,"POST")) {
        size_t prefix=strlen(token)+1;
        if (path[0]!='/' || strncmp(path+1,token,strlen(token)) || path[prefix]!='/') {
            respond(fd,"403 Forbidden","Pedido recusado."); return 0;
        }
        const char *action=path+prefix+1;
        if (!strcmp(action,"sair")) { respond(fd,"200 OK","Configurador encerrado."); return 1; }
        if (!strcmp(action,"importar")) msg=import_pack();
        else if (!strcmp(action,"mihawk") || !strcmp(action,"lossless")) {
            if (!strcmp(action,"lossless") && !installed()) msg="Importe primeiro um pacote valido.";
            else msg=save_motor(action) ? "Preferencia salva." : "Erro ao salvar.";
        } else { respond(fd,"404 Not Found","Opcao desconhecida."); return 0; }
    } else if (strcmp(method,"GET") || strcmp(path,"/")) {
        respond(fd,"404 Not Found","Pagina desconhecida."); return 0;
    }
    char pref[16]={0}, page[2300];
    FILE *f=fopen(PREFS,"r");
    if (f) { (void)fgets(pref,sizeof pref,f); fclose(f); }
    snprintf(page,sizeof page,"<!doctype html><html lang=pt-BR><meta charset=utf-8>"
        "<meta name=viewport content='width=device-width,initial-scale=1'><title>PS5Scale</title>"
        "<style>body{font:18px system-ui;max-width:36em;margin:3em auto;padding:1em}button{padding:.7em;margin:.3em}</style>"
        "<h1>PS5Scale</h1><p>Preferencias para FG 2x em SDR. A renderizacao do jogo continua original.</p>"
        "<p>Motor preferido: <b>%s</b><br>Pacote importado: %s</p><p>%s</p>"
        "<form method=post><button formaction='/%s/importar'>Importar lossless.pack</button>"
        "<button formaction='/%s/mihawk'>Preferir MihawkGen</button>"
        "<button formaction='/%s/lossless'>Preferir Lossless</button>"
        "<button formaction='/%s/sair'>Encerrar</button></form></html>",
        !strcmp(pref,"lossless")?"Lossless":"MihawkGen",installed()?"sim":"nao",msg,token,token,token,token);
    respond(fd,"200 OK",page);
    return 0;
}

int main(void)
{
    if (mkdir(DATA_DIR,0755) && errno!=EEXIST) { perror(DATA_DIR); return 1; }
    int srv=socket(AF_INET,SOCK_STREAM,0);
    if (srv<0) { perror("socket"); return 1; }
    int one=1;
    (void)setsockopt(srv,SOL_SOCKET,SO_REUSEADDR,&one,sizeof one);
    struct sockaddr_in addr={0};
    addr.sin_family=AF_INET; addr.sin_port=htons(PORT);
    if (bind(srv,(struct sockaddr *)&addr,sizeof addr) || listen(srv,4)) {
        perror("porta 7985"); close(srv); return 1;
    }
    char token[33];
    snprintf(token,sizeof token,"%08x%08x%08x%08x",arc4random(),arc4random(),arc4random(),arc4random());
    signal(SIGPIPE,SIG_IGN);
    puts("PS5Scale: abra http://IP-DO-PS5:7985 na rede local."); fflush(stdout);
    time_t end=time(NULL)+600;
    while (time(NULL)<end) {
        struct pollfd p={srv,POLLIN,0};
        if (poll(&p,1,1000)<=0) continue;
        int fd=accept(srv,NULL,NULL);
        if (fd<0) continue;
        int quit=serve(fd,token);
        close(fd);
        if (quit) break;
    }
    close(srv);
    return 0;
}
