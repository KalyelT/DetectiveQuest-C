#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// -------------------- Tipos --------------------

typedef struct Sala {
    char nome[60];
    char pista[120];
    struct Sala *esq;
    struct Sala *dir;
} Sala;

typedef struct NoPista {
    char pista[120];
    struct NoPista *esq;
    struct NoPista *dir;
} NoPista;

typedef struct {
    char pista[120];
    char suspeito[60];
} ParPistaSuspeito;

// -------------------- Prototipos --------------------

Sala **criarSalasASerial(const char **nomes, const char **pistas, int n);
void liberarSalasArray(Sala **arr, int n);

Sala *criarSala(const char *nome, const char *pista);
NoPista *inserirPista(NoPista *raiz, const char *pista);
void mostrarPistas(NoPista *r);
void liberarPistas(NoPista *r);

char *copiarString(const char *s);

void explorarSalas(Sala *atual, Sala *anterior, NoPista **rootPistas,
                   ParPistaSuspeito tabela[], int qtdTabela,
                   char **coletadas, int *qtdColetadas);

void julgamentoFinal(ParPistaSuspeito tabela[], int qtdTabela, char **coletadas, int qtdColetadas,
                     const char **suspeitos, int qtdSuspeitos, const char *culpadoReal);

// -------------------- Implementacoes --------------------

// Cria sala dinamicamente
Sala *criarSala(const char *nome, const char *pista) {
    Sala *s = (Sala*) malloc(sizeof(Sala));
    if (!s) { fprintf(stderr, "Erro de memoria\n"); exit(1); }
    strncpy(s->nome, nome, sizeof(s->nome)-1); s->nome[sizeof(s->nome)-1] = '\0';
    strncpy(s->pista, pista, sizeof(s->pista)-1); s->pista[sizeof(s->pista)-1] = '\0';
    s->esq = s->dir = NULL;
    return s;
}

// Insere pista na BST (evita duplicatas)
NoPista *inserirPista(NoPista *raiz, const char *pista) {
    if (!raiz) {
        NoPista *n = (NoPista*) malloc(sizeof(NoPista));
        if (!n) { fprintf(stderr, "Erro de memoria\n"); exit(1); }
        strncpy(n->pista, pista, sizeof(n->pista)-1); n->pista[sizeof(n->pista)-1] = '\0';
        n->esq = n->dir = NULL;
        return n;
    }
    int c = strcmp(pista, raiz->pista);
    if (c < 0) raiz->esq = inserirPista(raiz->esq, pista);
    else if (c > 0) raiz->dir = inserirPista(raiz->dir, pista);
    return raiz;
}

// Mostrar pistas em ordem (inorder)
void mostrarPistas(NoPista *r) {
    if (!r) return;
    mostrarPistas(r->esq);
    printf("- %s\n", r->pista);
    mostrarPistas(r->dir);
}

void liberarPistas(NoPista *r) {
    if (!r) return;
    liberarPistas(r->esq);
    liberarPistas(r->dir);
    free(r);
}

// duplicador de string (substitui strdup para portabilidade)
char *copiarString(const char *s) {
    size_t n = strlen(s) + 1;
    char *p = malloc(n);
    if (!p) { fprintf(stderr, "Erro de memoria\n"); exit(1); }
    memcpy(p, s, n);
    return p;
}

// cria n salas e liga como arvore binaria completa
Sala **criarSalasASerial(const char **nomes, const char **pistas, int n) {
    if (n <= 0) return NULL;
    Sala **arr = malloc(sizeof(Sala*) * n);
    if (!arr) { fprintf(stderr, "Erro de memoria\n"); exit(1); }
    for (int i = 0; i < n; i++) {
        arr[i] = criarSala(nomes[i], pistas[i]);
    }
    for (int i = 0; i < n; i++) {
        int l = 2*i + 1;
        int r = 2*i + 2;
        if (l < n) arr[i]->esq = arr[l];
        if (r < n) arr[i]->dir = arr[r];
    }
    return arr;
}

void liberarSalasArray(Sala **arr, int n) {
    if (!arr) return;
    for (int i = 0; i < n; i++) free(arr[i]);
    free(arr);
}

// Explorar salas interativamente (permite voltar)
void explorarSalas(Sala *atual, Sala *anterior, NoPista **rootPistas,
                   ParPistaSuspeito tabela[], int qtdTabela,
                   char **coletadas, int *qtdColetadas) {
    if (!atual) return;
    while (1) {
        printf("\nVoce esta em: %s\n", atual->nome);

        if (atual->pista[0] != '\0') {
            // encontra suspeito para a pista
            const char *sus = "(sem suspeito)";
            for (int i = 0; i < qtdTabela; i++) {
                if (strcmp(tabela[i].pista, atual->pista) == 0) {
                    sus = tabela[i].suspeito;
                    break;
                }
            }
            printf("Voce encontrou uma pista: %s (suspeito: %s)\n", atual->pista, sus);
            // adiciona na BST e na lista de coletadas
            *rootPistas = inserirPista(*rootPistas, atual->pista);
            coletadas[*qtdColetadas] = copiarString(atual->pista);
            (*qtdColetadas)++;
            // evita coletar a mesma pista novamente
            atual->pista[0] = '\0';
        } else {
            printf("Nenhuma pista visivel aqui.\n");
        }

        // opcoes de navegacao
        printf("\nEscolha o caminho:\n");
        if (atual->esq) printf(" (e) esquerda -> %s\n", atual->esq->nome);
        if (atual->dir) printf(" (d) direita  -> %s\n", atual->dir->nome);
        if (anterior)   printf(" (v) voltar   -> %s\n", anterior->nome);
        printf(" (s) sair da investigacao\n");
        printf("> ");

        char opc = 's';
        if (scanf(" %c", &opc) != 1) opc = 's';

        if (opc == 'e') {
            if (atual->esq) explorarSalas(atual->esq, atual, rootPistas, tabela, qtdTabela, coletadas, qtdColetadas);
            else printf("Nao existe sala a esquerda.\n");
        } else if (opc == 'd') {
            if (atual->dir) explorarSalas(atual->dir, atual, rootPistas, tabela, qtdTabela, coletadas, qtdColetadas);
            else printf("Nao existe sala a direita.\n");
        } else if (opc == 'v') {
            if (anterior) return; // volta para a chamada anterior
            else printf("Voce esta na entrada, nao ha para onde voltar.\n");
        } else if (opc == 's') {
            printf("Encerrando exploracao e indo para julgamento final.\n");
            return;
        } else {
            printf("Opcao invalida.\n");
        }
    }
}

// julgamento final: mostra pistas com suspeitos, lista suspeitos e checa acusacao
void julgamentoFinal(ParPistaSuspeito tabela[], int qtdTabela, char **coletadas, int qtdColetadas,
                     const char **suspeitos, int qtdSuspeitos, const char *culpadoReal) {
    if (qtdColetadas == 0) {
        printf("\nVoce nao coletou pistas. Nao ha como acusar.\n");
        return;
    }

    // mostra pistas coletadas com o suspeito que cada uma aponta
    printf("\n=== Pistas coletadas e suspeitos associados ===\n");
    for (int i = 0; i < qtdColetadas; i++) {
        const char *sus = "(sem suspeito)";
        for (int j = 0; j < qtdTabela; j++) {
            if (strcmp(tabela[j].pista, coletadas[i]) == 0) { sus = tabela[j].suspeito; break; }
        }
        printf("%d) %s  ->  %s\n", i+1, coletadas[i], sus);
    }

    // mostra lista unica de suspeitos (ja temos array unico 'suspeitos')
    printf("\n=== Suspeitos disponiveis ===\n");
    for (int i = 0; i < qtdSuspeitos; i++) {
        printf("%d) %s\n", i+1, suspeitos[i]);
    }

    int escolha = 0;
    printf("\nEscolha um suspeito pelo numero: ");
    if (scanf("%d", &escolha) != 1) { printf("Entrada invalida.\n"); return; }
    if (escolha < 1 || escolha > qtdSuspeitos) { printf("Numero invalido.\n"); return; }

    const char *acusado = suspeitos[escolha-1];

    // conta quantas pistas coletadas apontam para o acusado
    int cont = 0;
    for (int i = 0; i < qtdColetadas; i++) {
        for (int j = 0; j < qtdTabela; j++) {
            if (strcmp(tabela[j].pista, coletadas[i]) == 0) {
                if (strcmp(tabela[j].suspeito, acusado) == 0) cont++;
                break;
            }
        }
    }

    printf("\nPistas que apontam para %s: %d\n", acusado, cont);

    if (strcmp(acusado, culpadoReal) == 0 && cont >= 2) {
        printf("\n✅ Acusacao correta! %s era o verdadeiro culpado.\n", culpadoReal);
    } else if (strcmp(acusado, culpadoReal) == 0) {
        printf("\n⚠ Acusado correto, mas provas insuficientes. %s escapou.\n", culpadoReal);
    } else {
        printf("\n❌ Acusacao incorreta. O verdadeiro culpado era %s.\n", culpadoReal);
    }
}

// -------------------- Main --------------------

int main() {
    srand((unsigned int) time(NULL));

    // suspeitos (lista unica)
    const char *suspeitos[] = {"Carlos", "Helena", "Marcos", "Roberta"};
    int qtdSuspeitos = sizeof(suspeitos) / sizeof(suspeitos[0]);

    // base de descricoes de pistas (tem que ter pelo menos qtdSuspeitos + 1)
    const char *descricoesBase[] = {
        "Livro aberto sobre venenos",
        "Pegada de lama no tapete",
        "Partitura rasgada",
        "Guardanapo manchado de batom",
        "Copo de vinho quebrado",
        "Carta rasurada",
        "Luvas com terra fresca"
    };
    int nBase = sizeof(descricoesBase) / sizeof(descricoesBase[0]);

    int nPistas = qtdSuspeitos + 1;
    if (nPistas > nBase) nPistas = nBase;

    // escolhe culpado aleatorio
    int idxCulpado = rand() % qtdSuspeitos;
    const char *culpadoReal = suspeitos[idxCulpado];

    // embaralha indices de pistas
    int indices[32];
    for (int i = 0; i < nPistas; i++) indices[i] = i;
    for (int i = nPistas - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int tmp = indices[i]; indices[i] = indices[j]; indices[j] = tmp;
    }

    // prepara tabela pista->suspeito
    ParPistaSuspeito tabela[128];
    int qtdTabela = 0;

    // duas pistas para o culpado
    if (nPistas >= 1) {
        strncpy(tabela[qtdTabela].pista, descricoesBase[indices[0]], sizeof(tabela[qtdTabela].pista)-1);
        tabela[qtdTabela].pista[sizeof(tabela[qtdTabela].pista)-1] = '\0';
        strncpy(tabela[qtdTabela].suspeito, culpadoReal, sizeof(tabela[qtdTabela].suspeito)-1);
        tabela[qtdTabela].suspeito[sizeof(tabela[qtdTabela].suspeito)-1] = '\0';
        qtdTabela++;
    }
    if (nPistas >= 2) {
        strncpy(tabela[qtdTabela].pista, descricoesBase[indices[1]], sizeof(tabela[qtdTabela].pista)-1);
        tabela[qtdTabela].pista[sizeof(tabela[qtdTabela].pista)-1] = '\0';
        strncpy(tabela[qtdTabela].suspeito, culpadoReal, sizeof(tabela[qtdTabela].suspeito)-1);
        tabela[qtdTabela].suspeito[sizeof(tabela[qtdTabela].suspeito)-1] = '\0';
        qtdTabela++;
    }

    // distribui as demais pistas para outros suspeitos (no maximo 1 cada)
    int ptr = 2;
    for (int s = 0; s < qtdSuspeitos && ptr < nPistas; s++) {
        if (s == idxCulpado) continue;
        strncpy(tabela[qtdTabela].pista, descricoesBase[indices[ptr]], sizeof(tabela[qtdTabela].pista)-1);
        tabela[qtdTabela].pista[sizeof(tabela[qtdTabela].pista)-1] = '\0';
        strncpy(tabela[qtdTabela].suspeito, suspeitos[s], sizeof(tabela[qtdTabela].suspeito)-1);
        tabela[qtdTabela].suspeito[sizeof(tabela[qtdTabela].suspeito)-1] = '\0';
        qtdTabela++;
        ptr++;
    }
    // se sobrar, distribui ciclicamente entre os nao culpados
    while (ptr < nPistas) {
        for (int s = 0; s < qtdSuspeitos && ptr < nPistas; s++) {
            if (s == idxCulpado) continue;
            strncpy(tabela[qtdTabela].pista, descricoesBase[indices[ptr]], sizeof(tabela[qtdTabela].pista)-1);
            tabela[qtdTabela].pista[sizeof(tabela[qtdTabela].pista)-1] = '\0';
            strncpy(tabela[qtdTabela].suspeito, suspeitos[s], sizeof(tabela[qtdTabela].suspeito)-1);
            tabela[qtdTabela].suspeito[sizeof(tabela[qtdTabela].suspeito)-1] = '\0';
            qtdTabela++;
            ptr++;
        }
    }

    // Monta salas usando as pistas da tabela (uma sala por pista)
    const char *nomesSalasStatic[] = {
        "Vestibulo", "Biblioteca", "Sala de musica", "Sala de jantar", "Cozinha",
        "Jardim", "Quarto", "Escritorio", "Despensa"
    };
    const char *pistasParaSalas[128];
    for (int i = 0; i < nPistas; i++) pistasParaSalas[i] = tabela[i].pista;

    Sala **salas = criarSalasASerial(nomesSalasStatic, pistasParaSalas, nPistas);
    Sala *raiz = salas[0];

    // estruturas de coleta
    NoPista *rootPistas = NULL;
    char *coletadas[200];
    int qtdColetadas = 0;

    printf("=== DETECTIVE QUEST - NIVEL MESTRE ===\n");
    printf("Comandos: e (esquerda), d (direita), v (voltar), s (sair)\n");

    explorarSalas(raiz, NULL, &rootPistas, tabela, qtdTabela, coletadas, &qtdColetadas);

    printf("\n=== Pistas coletadas (ordenadas) ===\n");
    mostrarPistas(rootPistas);

    // julgamento final
    julgamentoFinal(tabela, qtdTabela, coletadas, qtdColetadas, suspeitos, qtdSuspeitos, culpadoReal);

    // cleanup
    for (int i = 0; i < qtdColetadas; i++) free(coletadas[i]);
    liberarPistas(rootPistas);
    liberarSalasArray(salas, nPistas);

    return 0;
}
