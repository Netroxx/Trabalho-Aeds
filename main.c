/* =========================================================================
 *  HOTEL DESCANSO GARANTIDO
 *  Sistema de gestao hoteleira - Trabalho de AEDS
 *
 *  Compilar (Windows / Linux):   gcc main.c -o hotel
 *  Executar:                     hotel        (ou ./hotel no Linux)
 *
 *  Os dados ficam salvos em arquivos binarios na mesma pasta do programa:
 *  clientes.bin, funcionarios.bin, quartos.bin e estadias.bin
 * ========================================================================= */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>

#ifdef _WIN32
  #include <windows.h>
  #ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
    #define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
  #endif
#else
  #include <unistd.h>
#endif

#define ARQ_CLIENTES      "clientes.bin"
#define ARQ_FUNCIONARIOS  "funcionarios.bin"
#define ARQ_QUARTOS       "quartos.bin"
#define ARQ_ESTADIAS      "estadias.bin"

#define PONTOS_POR_DIARIA 10
#define LARGURA_CAIXA     64   /* largura interna das molduras */
#define LARGURA_FICHA     54   /* largura interna das fichas/recibos */

/* =========================================================================
 *  ESTRUTURAS
 * ========================================================================= */

typedef struct {
    int  codigo;
    char nome[50];
    char endereco[100];
    char telefone[20];
} Cliente;

typedef struct {
    int   codigo;
    char  nome[50];
    char  telefone[20];
    char  cargo[30];
    float salario;
} Funcionario;

typedef struct {
    int   numero;
    int   quantidadeHospedes;      /* capacidade maxima do quarto */
    float valorDiaria;
    char  status[12];              /* "ocupado" ou "desocupado" */
} Quarto;

typedef struct {
    int   codigo;
    char  dataEntrada[11];         /* dd/mm/aaaa */
    char  dataSaida[11];           /* dd/mm/aaaa */
    int   quantidadeDiarias;
    int   codigoCliente;
    int   numeroQuarto;
    int   quantidadeHospedes;
    int   ativa;                   /* 1 = hospedado, 0 = baixa ja realizada */
    float valorTotal;
} Estadia;

/* =========================================================================
 *  CONSOLE, CORES E UTF-8
 * ========================================================================= */

static int usarCores = 0;
static int consoleWindows = 0;

#define COR(c)  (usarCores ? (c) : "")
#define RST     COR("\033[0m")
#define NEG     COR("\033[1m")
#define FRACO   COR("\033[2m")
#define VERM    COR("\033[91m")
#define VERDE   COR("\033[92m")
#define AMAR    COR("\033[93m")
#define AZUL    COR("\033[94m")
#define CIANO   COR("\033[96m")
#define CINZA   COR("\033[90m")
#define DOUR    COR("\033[38;5;179m")

static void configurarConsole(void) {
#ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD modo = 0;
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    if (hOut != INVALID_HANDLE_VALUE && GetConsoleMode(hOut, &modo)) {
        consoleWindows = 1;
        if (SetConsoleMode(hOut, modo | ENABLE_VIRTUAL_TERMINAL_PROCESSING))
            usarCores = 1;
        SetConsoleTitleA("Hotel Descanso Garantido");
    }
    /* buffer completo: evita que caracteres UTF-8 sejam "quebrados" na tela */
    setvbuf(stdout, NULL, _IOFBF, 1 << 14);
#else
    const char *term = getenv("TERM");
    usarCores = isatty(STDOUT_FILENO) && !(term && strcmp(term, "dumb") == 0);
#endif
}

static void limparTela(void) {
    if (usarCores) {
        fputs("\033[2J\033[3J\033[H", stdout);
    }
#ifdef _WIN32
    else if (consoleWindows) {
        fflush(stdout);
        system("cls");
    }
#endif
    else {
        putchar('\n');
    }
}

/* Quantidade de caracteres visiveis de uma string UTF-8 */
static int larguraUtf8(const char *s) {
    int n = 0;
    for (; *s; s++)
        if (((unsigned char)*s & 0xC0) != 0x80) n++;
    return n;
}

/* Copia src para dst (tamanho tam) sem cortar um caractere UTF-8 ao meio */
static void copiarUtf8(char *dst, const char *src, size_t tam) {
    size_t n = strlen(src);
    if (n >= tam) {
        n = tam - 1;
        while (n > 0 && ((unsigned char)src[n] & 0xC0) == 0x80) n--;
    }
    memcpy(dst, src, n);
    dst[n] = '\0';
}

static void repetir(const char *s, int n) {
    int i;
    for (i = 0; i < n; i++) fputs(s, stdout);
}

/* Imprime o texto ocupando exatamente "largura" colunas (corta com "…") */
static void imprimirAjustado(const char *s, int largura) {
    int n = larguraUtf8(s), chars = 0;
    const char *p = s;
    if (n <= largura) {
        fputs(s, stdout);
        repetir(" ", largura - n);
        return;
    }
    while (*p) {
        if (((unsigned char)*p & 0xC0) != 0x80) {
            if (chars == largura - 1) break;
            chars++;
        }
        putchar(*p++);
    }
    fputs("…", stdout);
}

static void imprimirDireita(const char *s, int largura) {
    int n = larguraUtf8(s);
    if (n < largura) repetir(" ", largura - n);
    imprimirAjustado(s, n < largura ? n : largura);
}

static void imprimirCentralizado(const char *s, int largura) {
    int n = larguraUtf8(s);
    int esq = (largura - n) / 2;
    if (esq < 0) esq = 0;
    repetir(" ", esq);
    imprimirAjustado(s, largura - esq);
}

/* =========================================================================
 *  MENSAGENS E MOLDURAS
 * ========================================================================= */

static void mensagem(const char *cor, const char *icone, const char *fmt, va_list ap) {
    printf("  %s%s%s%s ", NEG, cor, icone, RST);
    printf("%s", cor);
    vprintf(fmt, ap);
    printf("%s\n", RST);
}

static void sucesso(const char *fmt, ...) {
    va_list ap; va_start(ap, fmt); mensagem(VERDE, "✓", fmt, ap); va_end(ap);
}
static void erro(const char *fmt, ...) {
    va_list ap; va_start(ap, fmt); mensagem(VERM, "✗", fmt, ap); va_end(ap);
}
static void aviso(const char *fmt, ...) {
    va_list ap; va_start(ap, fmt); mensagem(AMAR, "!", fmt, ap); va_end(ap);
}
static void info(const char *fmt, ...) {
    va_list ap; va_start(ap, fmt); mensagem(CIANO, "i", fmt, ap); va_end(ap);
}

static void cabecalho(const char *titulo, const char *subtitulo) {
    limparTela();
    printf("\n  %s╭", DOUR); repetir("─", LARGURA_CAIXA); printf("╮%s\n", RST);
    printf("  %s│%s%s", DOUR, RST, NEG);
    imprimirCentralizado(titulo, LARGURA_CAIXA);
    printf("%s%s│%s\n", RST, DOUR, RST);
    if (subtitulo) {
        printf("  %s│%s%s", DOUR, RST, CINZA);
        imprimirCentralizado(subtitulo, LARGURA_CAIXA);
        printf("%s%s│%s\n", RST, DOUR, RST);
    }
    printf("  %s╰", DOUR); repetir("─", LARGURA_CAIXA); printf("╯%s\n\n", RST);
}

/* ---- Fichas (caixas com pares rotulo/valor) ---- */

static void fichaInicio(const char *titulo) {
    int resto = LARGURA_FICHA - 3 - larguraUtf8(titulo);
    printf("  %s╭─ %s%s%s%s ", DOUR, RST, NEG, titulo, RST);
    printf("%s", DOUR); repetir("─", resto > 0 ? resto : 0); printf("╮%s\n", RST);
}

static void fichaLinha(const char *rotulo, const char *valor, const char *cor) {
    printf("  %s│%s %s", DOUR, RST, CINZA);
    imprimirAjustado(rotulo, 18);
    printf("%s%s", RST, cor);
    imprimirAjustado(valor, LARGURA_FICHA - 20);
    printf("%s %s│%s\n", RST, DOUR, RST);
}

static void fichaSeparador(void) {
    printf("  %s├", DOUR); repetir("─", LARGURA_FICHA); printf("┤%s\n", RST);
}

static void fichaFim(void) {
    printf("  %s╰", DOUR); repetir("─", LARGURA_FICHA); printf("╯%s\n", RST);
}

/* ---- Tabelas ---- */

typedef struct {
    const char *titulo;
    int largura;
    int direita;    /* 1 = alinhar a direita (numeros) */
} Coluna;

static void tabelaBorda(const Coluna *c, int n, const char *e, const char *m, const char *d) {
    int i;
    printf("  %s%s", CINZA, e);
    for (i = 0; i < n; i++) {
        repetir("─", c[i].largura + 2);
        fputs(i < n - 1 ? m : d, stdout);
    }
    printf("%s\n", RST);
}

static void tabelaCabecalho(const Coluna *c, int n) {
    int i;
    tabelaBorda(c, n, "┌", "┬", "┐");
    printf("  %s│%s", CINZA, RST);
    for (i = 0; i < n; i++) {
        printf(" %s%s", NEG, DOUR);
        if (c[i].direita) imprimirDireita(c[i].titulo, c[i].largura);
        else              imprimirAjustado(c[i].titulo, c[i].largura);
        printf("%s %s│%s", RST, CINZA, RST);
    }
    putchar('\n');
    tabelaBorda(c, n, "├", "┼", "┤");
}

static void tabelaInicioLinha(void) { printf("  %s│%s", CINZA, RST); }
static void tabelaFimLinha(void)    { putchar('\n'); }

static void tabelaCelula(const Coluna *col, const char *texto, const char *cor) {
    printf(" %s", cor);
    if (col->direita) imprimirDireita(texto, col->largura);
    else              imprimirAjustado(texto, col->largura);
    printf("%s %s│%s", RST, CINZA, RST);
}

static void tabelaRodape(const Coluna *c, int n) { tabelaBorda(c, n, "└", "┴", "┘"); }

/* =========================================================================
 *  ENTRADA DE DADOS (sempre validada - nunca trava com entrada invalida)
 * ========================================================================= */

static void encerrarPorFimDeEntrada(void) {
    printf("\n\n  %sEntrada encerrada. Até logo!%s\n\n", CINZA, RST);
    fflush(stdout);
    exit(0);
}

static void removerFimDeLinha(char *s) { s[strcspn(s, "\r\n")] = '\0'; }

static void aparar(char *s) {
    char *ini = s;
    size_t n;
    while (*ini && isspace((unsigned char)*ini)) ini++;
    if (ini != s) memmove(s, ini, strlen(ini) + 1);
    n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) s[--n] = '\0';
}

/* Le uma linha inteira do teclado (com suporte a acentos no Windows) */
static void lerLinha(char *buf, size_t tam) {
    char tmp[2048];
    fflush(stdout);
#ifdef _WIN32
    {
        HANDLE hIn = GetStdHandle(STD_INPUT_HANDLE);
        DWORD modo;
        if (hIn != INVALID_HANDLE_VALUE && GetConsoleMode(hIn, &modo)) {
            wchar_t wbuf[512];
            DWORD lidos = 0;
            if (!ReadConsoleW(hIn, wbuf, 511, &lidos, NULL) || lidos == 0)
                encerrarPorFimDeEntrada();
            wbuf[lidos] = L'\0';
            if (wbuf[0] == 0x1A) encerrarPorFimDeEntrada();          /* Ctrl+Z */
            if (lidos == 511 && wbuf[510] != L'\n') {                /* descarta o excesso */
                wchar_t lixo[256];
                DWORD n2 = 0;
                do {
                    if (!ReadConsoleW(hIn, lixo, 255, &n2, NULL) || n2 == 0) break;
                } while (lixo[n2 - 1] != L'\n');
            }
            if (!WideCharToMultiByte(CP_UTF8, 0, wbuf, -1, tmp, (int)sizeof tmp, NULL, NULL))
                tmp[0] = '\0';
            removerFimDeLinha(tmp);
            copiarUtf8(buf, tmp, tam);
            return;
        }
    }
#endif
    if (!fgets(tmp, sizeof tmp, stdin)) encerrarPorFimDeEntrada();
    if (!strchr(tmp, '\n')) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) { }
    }
    removerFimDeLinha(tmp);
    copiarUtf8(buf, tmp, tam);
}

static void prompt(const char *rotulo) {
    printf("  %s›%s %s: ", CIANO, RST, rotulo);
}

static void pausar(void) {
    char lixo[8];
    printf("\n  %sPressione ENTER para voltar ao menu...%s", CINZA, RST);
    lerLinha(lixo, sizeof lixo);
}

static int converterInteiro(const char *s, int *out) {
    char *fim;
    long v;
    if (!*s) return 0;
    v = strtol(s, &fim, 10);
    while (*fim && isspace((unsigned char)*fim)) fim++;
    if (*fim || fim == s || v < -2000000000L || v > 2000000000L) return 0;
    *out = (int)v;
    return 1;
}

static void lerTexto(const char *rotulo, char *dst, size_t tam) {
    char buf[512];
    for (;;) {
        prompt(rotulo);
        lerLinha(buf, sizeof buf);
        aparar(buf);
        if (buf[0]) {
            copiarUtf8(dst, buf, tam);
            if (strlen(buf) >= tam)
                aviso("Texto muito longo, foi abreviado para: %s", dst);
            return;
        }
        erro("Este campo é obrigatório.");
    }
}

static int lerInteiro(const char *rotulo, int min, int max) {
    char buf[64];
    int v;
    for (;;) {
        prompt(rotulo);
        lerLinha(buf, sizeof buf);
        aparar(buf);
        if (converterInteiro(buf, &v) && v >= min && v <= max) return v;
        erro("Digite um número inteiro entre %d e %d.", min, max);
    }
}

/* Le um codigo novo. ENTER aceita a sugestao; 0 cancela (retorna 0). */
static int lerCodigoNovo(const char *rotulo, int sugestao) {
    char texto[160], buf[64];
    int v;
    snprintf(texto, sizeof texto, "%s %s[ENTER = %d · 0 = cancelar]%s",
             rotulo, CINZA, sugestao, RST);
    for (;;) {
        prompt(texto);
        lerLinha(buf, sizeof buf);
        aparar(buf);
        if (!buf[0]) return sugestao;
        if (converterInteiro(buf, &v) && v >= 0) return v;
        erro("Código inválido. Use um número inteiro positivo.");
    }
}

/* Aceita 150 / 150.5 / 150,50 / 1.500,00 */
static double lerReal(const char *rotulo, double min, double max) {
    char buf[64], limpo[64];
    int i, j;
    double v;
    char *fim;
    for (;;) {
        prompt(rotulo);
        lerLinha(buf, sizeof buf);
        aparar(buf);
        if (strchr(buf, ',')) {
            for (i = 0, j = 0; buf[i]; i++) {
                if (buf[i] == '.') continue;
                limpo[j++] = (buf[i] == ',') ? '.' : buf[i];
            }
            limpo[j] = '\0';
        } else {
            strcpy(limpo, buf);
        }
        v = strtod(limpo, &fim);
        if (limpo[0] && fim != limpo && *fim == '\0' && v >= min && v <= max) return v;
        erro("Digite um valor válido (ex.: 150,00).");
    }
}

static void lerTelefone(const char *rotulo, char *dst, size_t tam) {
    char buf[128];
    int i, digitos, valido;
    for (;;) {
        prompt(rotulo);
        lerLinha(buf, sizeof buf);
        aparar(buf);
        digitos = 0;
        valido = buf[0] != '\0';
        for (i = 0; buf[i]; i++) {
            if (isdigit((unsigned char)buf[i])) digitos++;
            else if (!strchr(" ()-+", buf[i])) valido = 0;
        }
        if (valido && digitos >= 8 && digitos <= 15 && strlen(buf) < tam) {
            strcpy(dst, buf);
            return;
        }
        erro("Telefone inválido. Ex.: (31) 99999-9999");
    }
}

static int confirmar(const char *pergunta) {
    char buf[16], texto[160];
    snprintf(texto, sizeof texto, "%s %s[S/N]%s", pergunta, CINZA, RST);
    for (;;) {
        prompt(texto);
        lerLinha(buf, sizeof buf);
        aparar(buf);
        if (buf[0] == 's' || buf[0] == 'S') return 1;
        if (buf[0] == 'n' || buf[0] == 'N') return 0;
        erro("Responda S ou N.");
    }
}

/* =========================================================================
 *  DATAS E VALORES
 * ========================================================================= */

static int diasNoMes(int m, int a) {
    static const int dias[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    int bissexto = (a % 4 == 0 && a % 100 != 0) || a % 400 == 0;
    return (m == 2 && bissexto) ? 29 : dias[m - 1];
}

/* Numero absoluto do dia (permite subtrair datas de meses/anos diferentes) */
static long diaAbsoluto(int d, int m, int a) {
    long era, yoe, doy, doe;
    a -= (m <= 2);
    era = a / 400;
    yoe = a - era * 400;
    doy = (153L * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097L + doe;
}

static int interpretarData(const char *s, int *d, int *m, int *a) {
    char extra;
    if (sscanf(s, "%d/%d/%d%c", d, m, a, &extra) != 3) return 0;
    if (*a < 1900 || *a > 2100 || *m < 1 || *m > 12) return 0;
    if (*d < 1 || *d > diasNoMes(*m, *a)) return 0;
    return 1;
}

static long diaDaData(const char *s) {
    int d, m, a;
    if (!interpretarData(s, &d, &m, &a)) return -1;
    return diaAbsoluto(d, m, a);
}

/* Le uma data valida, grava "dd/mm/aaaa" em dst e devolve o dia absoluto */
static long lerData(const char *rotulo, char dst[11]) {
    char buf[64], texto[128], fmt[32];
    int d, m, a;
    snprintf(texto, sizeof texto, "%s %s(dd/mm/aaaa)%s", rotulo, CINZA, RST);
    for (;;) {
        prompt(texto);
        lerLinha(buf, sizeof buf);
        aparar(buf);
        if (interpretarData(buf, &d, &m, &a)) {
            snprintf(fmt, sizeof fmt, "%02d/%02d/%04d", d, m, a);
            copiarUtf8(dst, fmt, 11);
            return diaAbsoluto(d, m, a);
        }
        erro("Data inválida. Use o formato dd/mm/aaaa (ex.: 25/12/2026).");
    }
}

/* Diarias = noites entre a entrada e a saida (minimo de 1 diaria) */
static int calcularDiarias(long entrada, long saida) {
    long n = saida - entrada;
    return n < 1 ? 1 : (int)n;
}

static int periodosSeSobrepoem(long e1, long s1, long e2, long s2) {
    if (s1 <= e1) s1 = e1 + 1;
    if (s2 <= e2) s2 = e2 + 1;
    return e1 < s2 && e2 < s1;
}

/* Formata valores no padrao brasileiro: R$ 1.234,56 */
static const char *moeda(double v, char *buf, size_t tam) {
    char dig[32], agrupado[48];
    unsigned long long centavos;
    int neg = v < 0, len = 0, i, j = 0;
    if (neg) v = -v;
    centavos = (unsigned long long)(v * 100.0 + 0.5);
    {
        unsigned long long inteiro = centavos / 100;
        do { dig[len++] = (char)('0' + inteiro % 10); inteiro /= 10; } while (inteiro);
    }
    for (i = len - 1; i >= 0; i--) {
        agrupado[j++] = dig[i];
        if (i > 0 && i % 3 == 0) agrupado[j++] = '.';
    }
    agrupado[j] = '\0';
    snprintf(buf, tam, "%sR$ %s,%02d", neg ? "-" : "", agrupado, (int)(centavos % 100));
    return buf;
}

/* Busca sem diferenciar maiusculas/minusculas */
static int contemTexto(const char *texto, const char *busca) {
    size_t i, j, nt = strlen(texto), nb = strlen(busca);
    if (nb == 0) return 1;
    for (i = 0; i + nb <= nt; i++) {
        for (j = 0; j < nb; j++)
            if (tolower((unsigned char)texto[i + j]) != tolower((unsigned char)busca[j])) break;
        if (j == nb) return 1;
    }
    return 0;
}

/* =========================================================================
 *  ARQUIVOS BINARIOS
 * ========================================================================= */

static void inicializarArquivos(void) {
    const char *arquivos[] = { ARQ_CLIENTES, ARQ_FUNCIONARIOS, ARQ_QUARTOS, ARQ_ESTADIAS };
    int i;
    for (i = 0; i < 4; i++) {
        FILE *f = fopen(arquivos[i], "ab");
        if (!f) {
            printf("Erro ao criar o arquivo %s\n", arquivos[i]);
            exit(1);
        }
        fclose(f);
    }
}

/* Carrega todos os registros do arquivo em um vetor (liberar com free) */
static void *carregarTodos(const char *arquivo, size_t tam, int *qtd) {
    FILE *f = fopen(arquivo, "rb");
    long bytes;
    void *dados;
    int n;
    *qtd = 0;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    bytes = ftell(f);
    rewind(f);
    n = (int)(bytes / (long)tam);
    if (n <= 0) { fclose(f); return NULL; }
    dados = malloc((size_t)n * tam);
    if (!dados) { fclose(f); return NULL; }
    *qtd = (int)fread(dados, tam, (size_t)n, f);
    fclose(f);
    return dados;
}

static int anexarRegistro(const char *arquivo, const void *reg, size_t tam) {
    FILE *f = fopen(arquivo, "ab");
    int ok;
    if (!f) return 0;
    ok = fwrite(reg, tam, 1, f) == 1;
    fclose(f);
    return ok;
}

static int regravarRegistro(const char *arquivo, int indice, const void *reg, size_t tam) {
    FILE *f = fopen(arquivo, "r+b");
    int ok;
    if (!f) return 0;
    if (fseek(f, (long)indice * (long)tam, SEEK_SET) != 0) { fclose(f); return 0; }
    ok = fwrite(reg, tam, 1, f) == 1;
    fclose(f);
    return ok;
}

static int contarRegistros(const char *arquivo, size_t tam) {
    FILE *f = fopen(arquivo, "rb");
    long bytes;
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    bytes = ftell(f);
    fclose(f);
    return (int)(bytes / (long)tam);
}

/* Todas as structs comecam com o codigo (int); estas funcoes aproveitam isso */
static int codigoDoRegistro(const void *dados, size_t tam, int i) {
    int codigo;
    memcpy(&codigo, (const char *)dados + (size_t)i * tam, sizeof codigo);
    return codigo;
}

/* Devolve o indice do registro com esse codigo, ou -1 */
static int indiceDoCodigo(const char *arquivo, size_t tam, int codigo, void *saida) {
    int n, i, achou = -1;
    void *dados = carregarTodos(arquivo, tam, &n);
    for (i = 0; i < n; i++) {
        if (codigoDoRegistro(dados, tam, i) == codigo) {
            if (saida) memcpy(saida, (char *)dados + (size_t)i * tam, tam);
            achou = i;
            break;
        }
    }
    free(dados);
    return achou;
}

static int proximoCodigo(const char *arquivo, size_t tam) {
    int n, i, maior = 0;
    void *dados = carregarTodos(arquivo, tam, &n);
    for (i = 0; i < n; i++) {
        int c = codigoDoRegistro(dados, tam, i);
        if (c > maior) maior = c;
    }
    free(dados);
    return maior + 1;
}

static const char *nomeDoCliente(const Cliente *v, int n, int codigo) {
    int i;
    for (i = 0; i < n; i++)
        if (v[i].codigo == codigo) return v[i].nome;
    return "(cliente removido)";
}

/* Atualiza o status do quarto conforme existam estadias ativas nele */
static void atualizarStatusQuarto(int numero) {
    int nq, ne, i, ocupado = 0;
    Quarto *q = carregarTodos(ARQ_QUARTOS, sizeof(Quarto), &nq);
    Estadia *e = carregarTodos(ARQ_ESTADIAS, sizeof(Estadia), &ne);
    for (i = 0; i < ne; i++)
        if (e[i].ativa && e[i].numeroQuarto == numero) ocupado = 1;
    for (i = 0; i < nq; i++) {
        if (q[i].numero == numero) {
            memset(q[i].status, 0, sizeof q[i].status);
            strcpy(q[i].status, ocupado ? "ocupado" : "desocupado");
            regravarRegistro(ARQ_QUARTOS, i, &q[i], sizeof(Quarto));
        }
    }
    free(q);
    free(e);
}

/* =========================================================================
 *  TABELAS DE CADA ENTIDADE
 * ========================================================================= */

static void tabelaClientes(const Cliente *v, int n) {
    static const Coluna col[] = {
        { "Cód.", 5, 1 }, { "Nome", 24, 0 }, { "Endereço", 26, 0 }, { "Telefone", 16, 0 }
    };
    char buf[32];
    int i;
    tabelaCabecalho(col, 4);
    for (i = 0; i < n; i++) {
        snprintf(buf, sizeof buf, "%d", v[i].codigo);
        tabelaInicioLinha();
        tabelaCelula(&col[0], buf, AMAR);
        tabelaCelula(&col[1], v[i].nome, NEG);
        tabelaCelula(&col[2], v[i].endereco, "");
        tabelaCelula(&col[3], v[i].telefone, "");
        tabelaFimLinha();
    }
    tabelaRodape(col, 4);
}

static void tabelaFuncionarios(const Funcionario *v, int n) {
    static const Coluna col[] = {
        { "Cód.", 5, 1 }, { "Nome", 24, 0 }, { "Cargo", 18, 0 },
        { "Telefone", 16, 0 }, { "Salário", 14, 1 }
    };
    char buf[32], din[48];
    int i;
    tabelaCabecalho(col, 5);
    for (i = 0; i < n; i++) {
        snprintf(buf, sizeof buf, "%d", v[i].codigo);
        tabelaInicioLinha();
        tabelaCelula(&col[0], buf, AMAR);
        tabelaCelula(&col[1], v[i].nome, NEG);
        tabelaCelula(&col[2], v[i].cargo, "");
        tabelaCelula(&col[3], v[i].telefone, "");
        tabelaCelula(&col[4], moeda(v[i].salario, din, sizeof din), VERDE);
        tabelaFimLinha();
    }
    tabelaRodape(col, 5);
}

static void tabelaQuartos(const Quarto *v, int n) {
    static const Coluna col[] = {
        { "Quarto", 6, 1 }, { "Capacidade", 12, 0 }, { "Diária", 14, 1 }, { "Situação", 12, 0 }
    };
    char num[16], cap[32], din[48];
    int i;
    tabelaCabecalho(col, 4);
    for (i = 0; i < n; i++) {
        int ocupado = strcmp(v[i].status, "ocupado") == 0;
        snprintf(num, sizeof num, "%d", v[i].numero);
        snprintf(cap, sizeof cap, "%d hóspede%s", v[i].quantidadeHospedes,
                 v[i].quantidadeHospedes == 1 ? "" : "s");
        tabelaInicioLinha();
        tabelaCelula(&col[0], num, AMAR);
        tabelaCelula(&col[1], cap, "");
        tabelaCelula(&col[2], moeda(v[i].valorDiaria, din, sizeof din), VERDE);
        tabelaCelula(&col[3], ocupado ? "● Ocupado" : "● Livre", ocupado ? VERM : VERDE);
        tabelaFimLinha();
    }
    tabelaRodape(col, 4);
}

static void tabelaEstadias(const Estadia *v, int n, const Cliente *cli, int ncli, int mostrarCliente) {
    static const Coluna col[] = {
        { "Cód.", 4, 1 }, { "Cliente", 18, 0 }, { "Quarto", 6, 1 }, { "Entrada", 10, 0 },
        { "Saída", 10, 0 }, { "Diár.", 5, 1 }, { "Total", 13, 1 }, { "Situação", 10, 0 }
    };
    Coluna c[8];
    char cod[16], qto[16], dia[16], din[48];
    int i, k, nc;
    /* sem a coluna "Cliente" quando a tabela ja e de um cliente especifico */
    for (i = 0, nc = 0; i < 8; i++)
        if (i != 1 || mostrarCliente) c[nc++] = col[i];
    tabelaCabecalho(c, nc);
    for (i = 0; i < n; i++) {
        k = 0;
        snprintf(cod, sizeof cod, "%d", v[i].codigo);
        snprintf(qto, sizeof qto, "%d", v[i].numeroQuarto);
        snprintf(dia, sizeof dia, "%d", v[i].quantidadeDiarias);
        tabelaInicioLinha();
        tabelaCelula(&c[k++], cod, AMAR);
        if (mostrarCliente) tabelaCelula(&c[k++], nomeDoCliente(cli, ncli, v[i].codigoCliente), NEG);
        tabelaCelula(&c[k++], qto, "");
        tabelaCelula(&c[k++], v[i].dataEntrada, "");
        tabelaCelula(&c[k++], v[i].dataSaida, "");
        tabelaCelula(&c[k++], dia, "");
        tabelaCelula(&c[k++], moeda(v[i].valorTotal, din, sizeof din), VERDE);
        tabelaCelula(&c[k++], v[i].ativa ? "● Ativa" : "Finalizada", v[i].ativa ? AZUL : CINZA);
        tabelaFimLinha();
    }
    tabelaRodape(c, nc);
}

/* Pede codigo ou nome e devolve o cliente escolhido (1) ou 0 se nao achou */
static int selecionarCliente(Cliente *saida) {
    char busca[64];
    int n, i, codigo, k = 0, ok = 0;
    Cliente *v = carregarTodos(ARQ_CLIENTES, sizeof(Cliente), &n);
    Cliente *achados;

    if (n == 0) {
        aviso("Nenhum cliente cadastrado ainda.");
        free(v);
        return 0;
    }
    achados = malloc((size_t)n * sizeof(Cliente));
    lerTexto("Código ou nome do cliente", busca, sizeof busca);

    if (converterInteiro(busca, &codigo)) {
        for (i = 0; i < n; i++)
            if (v[i].codigo == codigo) achados[k++] = v[i];
    } else {
        for (i = 0; i < n; i++)
            if (contemTexto(v[i].nome, busca)) achados[k++] = v[i];
    }

    if (k == 0) {
        erro("Nenhum cliente encontrado para \"%s\".", busca);
    } else if (k == 1) {
        *saida = achados[0];
        ok = 1;
    } else {
        putchar('\n');
        info("Foram encontrados %d clientes:", k);
        tabelaClientes(achados, k);
        for (;;) {
            codigo = lerInteiro("Digite o código do cliente desejado (0 = cancelar)", 0, 2000000000);
            if (codigo == 0) break;
            for (i = 0; i < k; i++)
                if (achados[i].codigo == codigo) { *saida = achados[i]; ok = 1; break; }
            if (ok) break;
            erro("Esse código não está na lista acima.");
        }
    }
    free(achados);
    free(v);
    return ok;
}

/* =========================================================================
 *  FUNCIONALIDADES
 * ========================================================================= */

static void cadastrarCliente(void) {
    Cliente c;
    char buf[32];
    memset(&c, 0, sizeof c);
    cabecalho("NOVO CLIENTE", "Cadastro de hóspedes");

    c.codigo = lerCodigoNovo("Código do cliente", proximoCodigo(ARQ_CLIENTES, sizeof(Cliente)));
    if (c.codigo == 0) { aviso("Cadastro cancelado."); pausar(); return; }
    if (indiceDoCodigo(ARQ_CLIENTES, sizeof(Cliente), c.codigo, NULL) >= 0) {
        erro("Já existe um cliente cadastrado com o código %d.", c.codigo);
        pausar();
        return;
    }
    lerTexto("Nome", c.nome, sizeof c.nome);
    lerTexto("Endereço", c.endereco, sizeof c.endereco);
    lerTelefone("Telefone", c.telefone, sizeof c.telefone);

    putchar('\n');
    if (anexarRegistro(ARQ_CLIENTES, &c, sizeof c)) {
        snprintf(buf, sizeof buf, "%d", c.codigo);
        fichaInicio("Cliente cadastrado");
        fichaLinha("Código", buf, AMAR);
        fichaLinha("Nome", c.nome, NEG);
        fichaLinha("Endereço", c.endereco, "");
        fichaLinha("Telefone", c.telefone, "");
        fichaFim();
        sucesso("Cliente cadastrado com sucesso!");
    } else {
        erro("Não foi possível salvar o cliente.");
    }
    pausar();
}

static void cadastrarFuncionario(void) {
    Funcionario f;
    char buf[32], din[48];
    memset(&f, 0, sizeof f);
    cabecalho("NOVO FUNCIONÁRIO", "Cadastro da equipe do hotel");

    f.codigo = lerCodigoNovo("Código do funcionário", proximoCodigo(ARQ_FUNCIONARIOS, sizeof(Funcionario)));
    if (f.codigo == 0) { aviso("Cadastro cancelado."); pausar(); return; }
    if (indiceDoCodigo(ARQ_FUNCIONARIOS, sizeof(Funcionario), f.codigo, NULL) >= 0) {
        erro("Já existe um funcionário cadastrado com o código %d.", f.codigo);
        pausar();
        return;
    }
    lerTexto("Nome", f.nome, sizeof f.nome);
    lerTelefone("Telefone", f.telefone, sizeof f.telefone);
    lerTexto("Cargo (ex.: Recepcionista)", f.cargo, sizeof f.cargo);
    f.salario = (float)lerReal("Salário (R$)", 0.0, 10000000.0);

    putchar('\n');
    if (anexarRegistro(ARQ_FUNCIONARIOS, &f, sizeof f)) {
        snprintf(buf, sizeof buf, "%d", f.codigo);
        fichaInicio("Funcionário cadastrado");
        fichaLinha("Código", buf, AMAR);
        fichaLinha("Nome", f.nome, NEG);
        fichaLinha("Cargo", f.cargo, "");
        fichaLinha("Telefone", f.telefone, "");
        fichaLinha("Salário", moeda(f.salario, din, sizeof din), VERDE);
        fichaFim();
        sucesso("Funcionário cadastrado com sucesso!");
    } else {
        erro("Não foi possível salvar o funcionário.");
    }
    pausar();
}

static void cadastrarQuarto(void) {
    Quarto q;
    char buf[32], din[48];
    memset(&q, 0, sizeof q);
    cabecalho("NOVO QUARTO", "Cadastro de acomodações");

    q.numero = lerCodigoNovo("Número do quarto", proximoCodigo(ARQ_QUARTOS, sizeof(Quarto)));
    if (q.numero == 0) { aviso("Cadastro cancelado."); pausar(); return; }
    if (indiceDoCodigo(ARQ_QUARTOS, sizeof(Quarto), q.numero, NULL) >= 0) {
        erro("O quarto %d já está cadastrado.", q.numero);
        pausar();
        return;
    }
    q.quantidadeHospedes = lerInteiro("Capacidade (quantidade de hóspedes)", 1, 20);
    q.valorDiaria = (float)lerReal("Valor da diária (R$)", 0.01, 1000000.0);
    strcpy(q.status, "desocupado");

    putchar('\n');
    if (anexarRegistro(ARQ_QUARTOS, &q, sizeof q)) {
        fichaInicio("Quarto cadastrado");
        snprintf(buf, sizeof buf, "%d", q.numero);
        fichaLinha("Número", buf, AMAR);
        snprintf(buf, sizeof buf, "%d hóspede(s)", q.quantidadeHospedes);
        fichaLinha("Capacidade", buf, "");
        fichaLinha("Diária", moeda(q.valorDiaria, din, sizeof din), VERDE);
        fichaLinha("Situação", "● Livre", VERDE);
        fichaFim();
        sucesso("Quarto cadastrado com sucesso!");
    } else {
        erro("Não foi possível salvar o quarto.");
    }
    pausar();
}

static void cadastrarEstadia(void) {
    static const Coluna col[] = {
        { "Quarto", 6, 1 }, { "Capacidade", 14, 0 }, { "Diária", 14, 1 }, { "Total estimado", 16, 1 }
    };
    Estadia e;
    Cliente cli;
    Quarto *quartos = NULL, *disponiveis = NULL, quartoEscolhido;
    Estadia *estadias = NULL;
    int nq, ne, nd = 0, i, j, numero, idxQuarto = -1;
    long diaEntrada, diaSaida;
    char buf[64], din[48];

    memset(&e, 0, sizeof e);
    cabecalho("CHECK-IN", "Cadastro de nova estadia");

    if (contarRegistros(ARQ_CLIENTES, sizeof(Cliente)) == 0) {
        erro("Cadastre um cliente antes de criar uma estadia (opção 1).");
        pausar();
        return;
    }
    if (contarRegistros(ARQ_QUARTOS, sizeof(Quarto)) == 0) {
        erro("Cadastre um quarto antes de criar uma estadia (opção 3).");
        pausar();
        return;
    }

    e.codigo = lerCodigoNovo("Código da estadia", proximoCodigo(ARQ_ESTADIAS, sizeof(Estadia)));
    if (e.codigo == 0) { aviso("Check-in cancelado."); pausar(); return; }
    if (indiceDoCodigo(ARQ_ESTADIAS, sizeof(Estadia), e.codigo, NULL) >= 0) {
        erro("Já existe uma estadia com o código %d.", e.codigo);
        pausar();
        return;
    }

    if (!selecionarCliente(&cli)) { pausar(); return; }
    e.codigoCliente = cli.codigo;
    info("Cliente: %s%s%s (código %d)", NEG, cli.nome, RST, cli.codigo);

    e.quantidadeHospedes = lerInteiro("Quantidade de hóspedes", 1, 20);
    diaEntrada = lerData("Data de entrada", e.dataEntrada);
    for (;;) {
        diaSaida = lerData("Data de saída", e.dataSaida);
        if (diaSaida >= diaEntrada) break;
        erro("A data de saída não pode ser anterior à data de entrada.");
    }
    e.quantidadeDiarias = calcularDiarias(diaEntrada, diaSaida);

    /* procura quartos com capacidade suficiente e livres no periodo */
    quartos = carregarTodos(ARQ_QUARTOS, sizeof(Quarto), &nq);
    estadias = carregarTodos(ARQ_ESTADIAS, sizeof(Estadia), &ne);
    disponiveis = malloc((size_t)(nq > 0 ? nq : 1) * sizeof(Quarto));
    for (i = 0; i < nq; i++) {
        int livre = quartos[i].quantidadeHospedes >= e.quantidadeHospedes;
        for (j = 0; livre && j < ne; j++) {
            if (estadias[j].ativa && estadias[j].numeroQuarto == quartos[i].numero &&
                periodosSeSobrepoem(diaEntrada, diaSaida,
                                    diaDaData(estadias[j].dataEntrada), diaDaData(estadias[j].dataSaida)))
                livre = 0;
        }
        if (livre) disponiveis[nd++] = quartos[i];
    }

    putchar('\n');
    if (nd == 0) {
        erro("Nenhum quarto disponível para %d hóspede(s) nesse período.", e.quantidadeHospedes);
        goto fim;
    }

    info("Quartos disponíveis para %d hóspede(s) · %d diária(s):",
         e.quantidadeHospedes, e.quantidadeDiarias);
    tabelaCabecalho(col, 4);
    for (i = 0; i < nd; i++) {
        tabelaInicioLinha();
        snprintf(buf, sizeof buf, "%d", disponiveis[i].numero);
        tabelaCelula(&col[0], buf, AMAR);
        snprintf(buf, sizeof buf, "até %d pessoa%s", disponiveis[i].quantidadeHospedes,
                 disponiveis[i].quantidadeHospedes == 1 ? "" : "s");
        tabelaCelula(&col[1], buf, "");
        tabelaCelula(&col[2], moeda(disponiveis[i].valorDiaria, din, sizeof din), "");
        tabelaCelula(&col[3], moeda((double)disponiveis[i].valorDiaria * e.quantidadeDiarias, din, sizeof din), VERDE);
        tabelaFimLinha();
    }
    tabelaRodape(col, 4);

    for (;;) {
        numero = lerInteiro("Número do quarto escolhido (0 = cancelar)", 0, 2000000000);
        if (numero == 0) { aviso("Check-in cancelado."); goto fim; }
        for (i = 0; i < nd; i++)
            if (disponiveis[i].numero == numero) { quartoEscolhido = disponiveis[i]; idxQuarto = i; break; }
        if (idxQuarto >= 0) break;
        erro("Escolha um dos quartos da lista acima.");
    }

    e.numeroQuarto = quartoEscolhido.numero;
    e.valorTotal = quartoEscolhido.valorDiaria * (float)e.quantidadeDiarias;
    e.ativa = 1;

    if (!anexarRegistro(ARQ_ESTADIAS, &e, sizeof e)) {
        erro("Não foi possível salvar a estadia.");
        goto fim;
    }
    atualizarStatusQuarto(e.numeroQuarto);

    putchar('\n');
    fichaInicio("Estadia confirmada");
    snprintf(buf, sizeof buf, "%d", e.codigo);
    fichaLinha("Estadia nº", buf, AMAR);
    fichaLinha("Cliente", cli.nome, NEG);
    snprintf(buf, sizeof buf, "%d", e.numeroQuarto);
    fichaLinha("Quarto", buf, "");
    snprintf(buf, sizeof buf, "%d", e.quantidadeHospedes);
    fichaLinha("Hóspedes", buf, "");
    snprintf(buf, sizeof buf, "%s → %s", e.dataEntrada, e.dataSaida);
    fichaLinha("Período", buf, "");
    snprintf(buf, sizeof buf, "%d × %s", e.quantidadeDiarias, moeda(quartoEscolhido.valorDiaria, din, sizeof din));
    fichaLinha("Diárias", buf, "");
    fichaSeparador();
    fichaLinha("Total previsto", moeda(e.valorTotal, din, sizeof din), VERDE);
    fichaFim();
    sucesso("Check-in realizado com sucesso!");

fim:
    free(quartos);
    free(estadias);
    free(disponiveis);
    pausar();
}

static void darBaixaEstadia(void) {
    Estadia *v, *ativas, e;
    Cliente *cli;
    Quarto q;
    int n, ncli, na = 0, i, codigo, idx = -1;
    char buf[64], din[48];

    cabecalho("CHECK-OUT", "Dar baixa em uma estadia");

    v = carregarTodos(ARQ_ESTADIAS, sizeof(Estadia), &n);
    cli = carregarTodos(ARQ_CLIENTES, sizeof(Cliente), &ncli);
    ativas = malloc((size_t)(n > 0 ? n : 1) * sizeof(Estadia));
    for (i = 0; i < n; i++)
        if (v[i].ativa) ativas[na++] = v[i];

    if (na == 0) {
        aviso("Não há estadias ativas no momento.");
        goto fim;
    }

    info("Estadias ativas:");
    tabelaEstadias(ativas, na, cli, ncli, 1);

    for (;;) {
        codigo = lerInteiro("Código da estadia para dar baixa (0 = cancelar)", 0, 2000000000);
        if (codigo == 0) { aviso("Check-out cancelado."); goto fim; }
        for (i = 0; i < n; i++)
            if (v[i].codigo == codigo) { idx = i; break; }
        if (idx >= 0 && v[idx].ativa) break;
        erro(idx >= 0 ? "Essa estadia já foi finalizada." : "Estadia não encontrada.");
        idx = -1;
    }
    e = v[idx];

    /* recalcula o valor com a diaria atual do quarto */
    if (indiceDoCodigo(ARQ_QUARTOS, sizeof(Quarto), e.numeroQuarto, &q) >= 0)
        e.valorTotal = q.valorDiaria * (float)e.quantidadeDiarias;

    putchar('\n');
    fichaInicio("RECIBO");
    snprintf(buf, sizeof buf, "%d", e.codigo);
    fichaLinha("Estadia nº", buf, AMAR);
    fichaLinha("Cliente", nomeDoCliente(cli, ncli, e.codigoCliente), NEG);
    snprintf(buf, sizeof buf, "%d", e.numeroQuarto);
    fichaLinha("Quarto", buf, "");
    snprintf(buf, sizeof buf, "%s → %s", e.dataEntrada, e.dataSaida);
    fichaLinha("Período", buf, "");
    snprintf(buf, sizeof buf, "%d diária(s)", e.quantidadeDiarias);
    fichaLinha("Diárias", buf, "");
    fichaSeparador();
    fichaLinha("TOTAL A PAGAR", moeda(e.valorTotal, din, sizeof din), VERDE);
    fichaFim();
    putchar('\n');

    if (!confirmar("Confirmar o check-out?")) {
        aviso("Check-out cancelado.");
        goto fim;
    }

    e.ativa = 0;
    if (!regravarRegistro(ARQ_ESTADIAS, idx, &e, sizeof e)) {
        erro("Não foi possível atualizar a estadia.");
        goto fim;
    }
    atualizarStatusQuarto(e.numeroQuarto);
    sucesso("Check-out realizado! Valor total: %s", moeda(e.valorTotal, din, sizeof din));
    sucesso("O quarto %d está liberado.", e.numeroQuarto);

fim:
    free(v);
    free(cli);
    free(ativas);
    pausar();
}

static void pesquisarCliente(void) {
    char busca[64];
    int n, i, k = 0, codigo, porCodigo;
    Cliente *v, *achados;

    cabecalho("PESQUISAR CLIENTE", "Busque pelo código ou por parte do nome");
    v = carregarTodos(ARQ_CLIENTES, sizeof(Cliente), &n);
    if (n == 0) { aviso("Nenhum cliente cadastrado ainda."); free(v); pausar(); return; }

    lerTexto("Código ou nome", busca, sizeof busca);
    porCodigo = converterInteiro(busca, &codigo);
    achados = malloc((size_t)n * sizeof(Cliente));
    for (i = 0; i < n; i++)
        if (porCodigo ? v[i].codigo == codigo : contemTexto(v[i].nome, busca))
            achados[k++] = v[i];

    putchar('\n');
    if (k == 0) {
        erro("Nenhum cliente encontrado para \"%s\".", busca);
    } else {
        tabelaClientes(achados, k);
        info("%d cliente(s) encontrado(s).", k);
    }
    free(achados);
    free(v);
    pausar();
}

static void pesquisarFuncionario(void) {
    char busca[64];
    int n, i, k = 0, codigo, porCodigo;
    Funcionario *v, *achados;

    cabecalho("PESQUISAR FUNCIONÁRIO", "Busque pelo código ou por parte do nome");
    v = carregarTodos(ARQ_FUNCIONARIOS, sizeof(Funcionario), &n);
    if (n == 0) { aviso("Nenhum funcionário cadastrado ainda."); free(v); pausar(); return; }

    lerTexto("Código ou nome", busca, sizeof busca);
    porCodigo = converterInteiro(busca, &codigo);
    achados = malloc((size_t)n * sizeof(Funcionario));
    for (i = 0; i < n; i++)
        if (porCodigo ? v[i].codigo == codigo : contemTexto(v[i].nome, busca))
            achados[k++] = v[i];

    putchar('\n');
    if (k == 0) {
        erro("Nenhum funcionário encontrado para \"%s\".", busca);
    } else {
        tabelaFuncionarios(achados, k);
        info("%d funcionário(s) encontrado(s).", k);
    }
    free(achados);
    free(v);
    pausar();
}

static void mostrarEstadiasCliente(void) {
    Cliente c;
    Estadia *v, *doCliente;
    int n, i, k = 0, diarias = 0;
    double total = 0;
    char din[48];

    cabecalho("ESTADIAS DO CLIENTE", "Histórico de hospedagens");
    if (!selecionarCliente(&c)) { pausar(); return; }

    v = carregarTodos(ARQ_ESTADIAS, sizeof(Estadia), &n);
    doCliente = malloc((size_t)(n > 0 ? n : 1) * sizeof(Estadia));
    for (i = 0; i < n; i++) {
        if (v[i].codigoCliente == c.codigo) {
            doCliente[k++] = v[i];
            diarias += v[i].quantidadeDiarias;
            total += v[i].valorTotal;
        }
    }

    putchar('\n');
    info("Cliente: %s%s%s (código %d)", NEG, c.nome, RST, c.codigo);
    if (k == 0) {
        aviso("Esse cliente ainda não possui estadias.");
    } else {
        tabelaEstadias(doCliente, k, NULL, 0, 0);
        info("%d estadia(s) · %d diária(s) · total %s", k, diarias, moeda(total, din, sizeof din));
    }
    free(v);
    free(doCliente);
    pausar();
}

static void calcularPontosFidelidade(void) {
    Cliente c;
    Estadia *v;
    int n, i, estadias = 0, diarias = 0, pontos;
    char buf[64];

    cabecalho("PONTOS DE FIDELIDADE", "10 pontos para cada diária");
    if (!selecionarCliente(&c)) { pausar(); return; }

    v = carregarTodos(ARQ_ESTADIAS, sizeof(Estadia), &n);
    for (i = 0; i < n; i++) {
        if (v[i].codigoCliente == c.codigo) {
            estadias++;
            diarias += v[i].quantidadeDiarias;
        }
    }
    free(v);
    pontos = diarias * PONTOS_POR_DIARIA;

    putchar('\n');
    fichaInicio("Programa de fidelidade");
    fichaLinha("Cliente", c.nome, NEG);
    snprintf(buf, sizeof buf, "%d", estadias);
    fichaLinha("Estadias", buf, "");
    snprintf(buf, sizeof buf, "%d", diarias);
    fichaLinha("Diárias", buf, "");
    fichaSeparador();
    snprintf(buf, sizeof buf, "★ %d pontos", pontos);
    fichaLinha("PONTOS", buf, AMAR);
    fichaFim();
    pausar();
}

/* ---- Listagens ---- */

static void listarClientes(void) {
    int n;
    Cliente *v;
    cabecalho("CLIENTES", "Todos os clientes cadastrados");
    v = carregarTodos(ARQ_CLIENTES, sizeof(Cliente), &n);
    if (n == 0) aviso("Nenhum cliente cadastrado ainda.");
    else { tabelaClientes(v, n); info("Total: %d cliente(s).", n); }
    free(v);
    pausar();
}

static void listarFuncionarios(void) {
    int n;
    Funcionario *v;
    cabecalho("FUNCIONÁRIOS", "Equipe do hotel");
    v = carregarTodos(ARQ_FUNCIONARIOS, sizeof(Funcionario), &n);
    if (n == 0) aviso("Nenhum funcionário cadastrado ainda.");
    else { tabelaFuncionarios(v, n); info("Total: %d funcionário(s).", n); }
    free(v);
    pausar();
}

static void listarQuartos(void) {
    int n, i, livres = 0;
    Quarto *v;
    cabecalho("QUARTOS", "Situação das acomodações");
    v = carregarTodos(ARQ_QUARTOS, sizeof(Quarto), &n);
    if (n == 0) {
        aviso("Nenhum quarto cadastrado ainda.");
    } else {
        for (i = 0; i < n; i++) if (strcmp(v[i].status, "ocupado") != 0) livres++;
        tabelaQuartos(v, n);
        info("%d quarto(s) · %s%d livre(s)%s · %s%d ocupado(s)%s",
             n, VERDE, livres, RST, VERM, n - livres, RST);
    }
    free(v);
    pausar();
}

static void listarEstadias(void) {
    int n, ncli, i, ativas = 0;
    Estadia *v;
    Cliente *cli;
    cabecalho("ESTADIAS", "Todas as hospedagens registradas");
    v = carregarTodos(ARQ_ESTADIAS, sizeof(Estadia), &n);
    cli = carregarTodos(ARQ_CLIENTES, sizeof(Cliente), &ncli);
    if (n == 0) {
        aviso("Nenhuma estadia registrada ainda.");
    } else {
        for (i = 0; i < n; i++) if (v[i].ativa) ativas++;
        tabelaEstadias(v, n, cli, ncli, 1);
        info("%d estadia(s) · %d ativa(s) · %d finalizada(s)", n, ativas, n - ativas);
    }
    free(v);
    free(cli);
    pausar();
}

/* =========================================================================
 *  MENU PRINCIPAL
 * ========================================================================= */

static void itemMenu(const char *numero, const char *texto) {
    if (!numero) { repetir(" ", 34); return; }
    printf("   %s%s%3s%s  ", NEG, AMAR, numero, RST);
    imprimirAjustado(texto, 26);
}

static void tituloSecao(const char *esq, const char *dir) {
    printf("   %s%s", NEG, DOUR);
    imprimirAjustado(esq, 34);
    printf("%s%s", dir, RST);
    putchar('\n');
}

static void desenharMenu(const char *mensagemErro) {
    int nc, nf, nq, ne, i, livres = 0, ativas = 0;
    Quarto *q = carregarTodos(ARQ_QUARTOS, sizeof(Quarto), &nq);
    Estadia *e = carregarTodos(ARQ_ESTADIAS, sizeof(Estadia), &ne);
    nc = contarRegistros(ARQ_CLIENTES, sizeof(Cliente));
    nf = contarRegistros(ARQ_FUNCIONARIOS, sizeof(Funcionario));
    for (i = 0; i < nq; i++) if (strcmp(q[i].status, "ocupado") != 0) livres++;
    for (i = 0; i < ne; i++) if (e[i].ativa) ativas++;
    free(q);
    free(e);

    limparTela();
    printf("\n  %s╔", DOUR); repetir("═", LARGURA_CAIXA); printf("╗%s\n", RST);
    printf("  %s║%s", DOUR, RST); repetir(" ", LARGURA_CAIXA); printf("%s║%s\n", DOUR, RST);
    printf("  %s║%s%s%s", DOUR, RST, NEG, DOUR);
    imprimirCentralizado("H O T E L    D E S C A N S O", LARGURA_CAIXA);
    printf("%s%s║%s\n", RST, DOUR, RST);
    printf("  %s║%s%s%s", DOUR, RST, NEG, DOUR);
    imprimirCentralizado("G A R A N T I D O", LARGURA_CAIXA);
    printf("%s%s║%s\n", RST, DOUR, RST);
    printf("  %s║%s%s", DOUR, RST, CINZA);
    imprimirCentralizado("─────  Sistema de Gestão Hoteleira  ─────", LARGURA_CAIXA);
    printf("%s%s║%s\n", RST, DOUR, RST);
    printf("  %s║%s", DOUR, RST); repetir(" ", LARGURA_CAIXA); printf("%s║%s\n", DOUR, RST);
    printf("  %s╚", DOUR); repetir("═", LARGURA_CAIXA); printf("╝%s\n", RST);

    /* painel resumo */
    printf("   %sClientes%s %s%d%s   %s·%s   %sFuncionários%s %s%d%s   %s·%s   "
           "%sQuartos livres%s %s%d/%d%s   %s·%s   %sHospedados%s %s%d%s\n\n",
           CINZA, RST, NEG, nc, RST, CINZA, RST,
           CINZA, RST, NEG, nf, RST, CINZA, RST,
           CINZA, RST, livres ? VERDE : VERM, livres, nq, RST, CINZA, RST,
           CINZA, RST, AZUL, ativas, RST);

    tituloSecao("CADASTROS", "ESTADIAS");
    itemMenu("1", "Novo cliente");        itemMenu("4", "Check-in (nova estadia)");  putchar('\n');
    itemMenu("2", "Novo funcionário");    itemMenu("5", "Check-out (dar baixa)");    putchar('\n');
    itemMenu("3", "Novo quarto");                                                     putchar('\n');
    putchar('\n');
    tituloSecao("CONSULTAS", "LISTAGENS");
    itemMenu("6", "Pesquisar cliente");      itemMenu("10", "Clientes");      putchar('\n');
    itemMenu("7", "Pesquisar funcionário");  itemMenu("11", "Funcionários");  putchar('\n');
    itemMenu("8", "Estadias de um cliente"); itemMenu("12", "Quartos");       putchar('\n');
    itemMenu("9", "Pontos de fidelidade");   itemMenu("13", "Estadias");      putchar('\n');
    putchar('\n');
    printf("   %s%s%3s%s  %sSair%s\n", NEG, VERM, "0", RST, VERM, RST);
    printf("\n  %s", CINZA); repetir("─", LARGURA_CAIXA + 2); printf("%s\n", RST);
    if (mensagemErro && mensagemErro[0]) erro("%s", mensagemErro);
}

int main(void) {
    char buf[32], msg[96] = "";
    int opcao;

    configurarConsole();
    inicializarArquivos();

    for (;;) {
        desenharMenu(msg);
        msg[0] = '\0';
        prompt("Escolha uma opção");
        lerLinha(buf, sizeof buf);
        aparar(buf);
        if (!converterInteiro(buf, &opcao)) opcao = -1;

        switch (opcao) {
            case 1:  cadastrarCliente();          break;
            case 2:  cadastrarFuncionario();      break;
            case 3:  cadastrarQuarto();           break;
            case 4:  cadastrarEstadia();          break;
            case 5:  darBaixaEstadia();           break;
            case 6:  pesquisarCliente();          break;
            case 7:  pesquisarFuncionario();      break;
            case 8:  mostrarEstadiasCliente();    break;
            case 9:  calcularPontosFidelidade();  break;
            case 10: listarClientes();            break;
            case 11: listarFuncionarios();        break;
            case 12: listarQuartos();             break;
            case 13: listarEstadias();            break;
            case 0:
                limparTela();
                printf("\n  %s%sObrigado por usar o Hotel Descanso Garantido. Até logo!%s\n\n",
                       NEG, DOUR, RST);
                fflush(stdout);
                return 0;
            default:
                snprintf(msg, sizeof msg, "Opção \"%s\" inválida. Escolha um número do menu.",
                         buf[0] ? buf : " ");
        }
    }
}
