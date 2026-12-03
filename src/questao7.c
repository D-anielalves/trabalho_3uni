#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ibge_api.h"

#define RAIO_TERRA_KM 6371.0
#define PI 3.14159265358979323846

#define LIMITE_KM 15.0
#ifndef MARGEM_LAT
#define MARGEM_LAT 0.15 /* graus; 15 km equivalem a ~0.135 grau de latitude */
#endif
#define MAX_CIDADES 6000
#define TENTATIVAS 3
#define MAX_UFS 28

typedef struct {
    int codigos[MAX_CIDADES];
    int quantidade;
} ListaCodigos;

typedef struct Aresta {
    int destino;
    double peso;
    struct Aresta *proxima;
} Aresta;
static ListaCodigos lista;
static Municipio cidades[MAX_CIDADES];
static Aresta *adjacencia[MAX_CIDADES]; /* adjacencia[i] = vizinhos da cidade i */
static int grau[MAX_CIDADES];           /* total de vizinhos                    */
static int outraUf[MAX_CIDADES];        /* quantos vizinhos sao de outra UF     */
static int numCidades = 0;
static double grausParaRadianos(double graus) {
    return graus * PI / 180.0;
}
static double haversine(double lat1, double lon1, double lat2, double lon2) {
    double phi1 = grausParaRadianos(lat1);
    double phi2 = grausParaRadianos(lat2);
    double dPhi = phi2 - phi1;
    double dLambda = grausParaRadianos(lon2) - grausParaRadianos(lon1);
    double a = sin(dPhi / 2) * sin(dPhi / 2) +
               cos(phi1) * cos(phi2) * sin(dLambda / 2) * sin(dLambda / 2);
    double c = 2 * atan2(sqrt(a), sqrt(1 - a));
    return RAIO_TERRA_KM * c;
}
static int coletarCodigo(int codigo, const char *nome, void *contexto) {
    (void)nome;
    ListaCodigos *l = (ListaCodigos *)contexto;
    if (l->quantidade < MAX_CIDADES) {
        l->codigos[l->quantidade++] = codigo;
    }
    return 1;
}
static void adicionarVizinho(int origem, int destino, double peso) {
    Aresta *nova = (Aresta *)malloc(sizeof(Aresta));
    if (nova == NULL) {
        fprintf(stderr, "Sem memoria.\n");
        exit(1);
    }
    nova->destino = destino;
    nova->peso = peso;
    nova->proxima = adjacencia[origem];
    adjacencia[origem] = nova;
}

static int construirGrafo(void) {
    int arestas = 0;
    for (int i = 0; i < numCidades; i++) {
        for (int j = i + 1; j < numCidades; j++) {
            if (fabs(cidades[i].latitude - cidades[j].latitude) > MARGEM_LAT) {
                continue;
            }
            double d = haversine(cidades[i].latitude, cidades[i].longitude,
                                 cidades[j].latitude, cidades[j].longitude);
            if (d <= LIMITE_KM) {
                adicionarVizinho(i, j, d);
                adicionarVizinho(j, i, d); /* nao direcionado: vale nos dois lados */
                arestas++;
            }
        }
    }
    return arestas;
}
static void calcularGraus(void) {
    for (int u = 0; u < numCidades; u++) {
        for (Aresta *a = adjacencia[u]; a != NULL; a = a->proxima) {
            grau[u]++;
            if (strcmp(cidades[a->destino].uf, cidades[u].uf) != 0) {
                outraUf[u]++;
            }
        }
    }
}
static int compararTexto(const void *a, const void *b) {
    return strcmp((const char *)a, (const char *)b);
}
int main(void) {
    IbgeStatus status = ibgeListarMunicipios(coletarCodigo, &lista);
    if (status != IBGE_OK) {
        fprintf(stderr, "Erro ao listar: %s\n", ibgeStatusMensagem(status));
        return 1;
    }
    fprintf(stderr, "Municipios no Brasil: %d\n", lista.quantidade);
    int falhas = 0;
    for (int i = 0; i < lista.quantidade; i++) {
        status = IBGE_OK;
        for (int tentativa = 0; tentativa < TENTATIVAS; tentativa++) {
            status = ibgeBuscarMunicipio(lista.codigos[i], &cidades[numCidades]);
            if (status == IBGE_OK) {
                break;
            }
        }
        if (status != IBGE_OK) {
            fprintf(stderr, "\nFalha no codigo %d: %s\n", lista.codigos[i],
                    ibgeStatusMensagem(status));
            falhas++;
            continue;
        }
        numCidades++;
        fprintf(stderr, "Consultando %d/%d\r", i + 1, lista.quantidade);
    }
    fprintf(stderr, "\n");
    int arestas = construirGrafo();
    calcularGraus();
    printf("Grafo: %d vertices e %d arestas (limite de %.0f km)\n", numCidades,
           arestas, LIMITE_KM);
    if (falhas > 0) {
        printf("ATENCAO: %d municipios falharam na consulta; o resultado pode "
               "estar incompleto. Rode de novo.\n", falhas);
    }
    printf("\n");
    char ufs[MAX_UFS][IBGE_SIGLA_UF_TAMANHO];
    int numUfs = 0;
    for (int i = 0; i < numCidades; i++) {
        int existe = 0;
        for (int k = 0; k < numUfs; k++) {
            if (strcmp(ufs[k], cidades[i].uf) == 0) {
                existe = 1;
                break;
            }
        }
        if (!existe && numUfs < MAX_UFS) {
            strcpy(ufs[numUfs++], cidades[i].uf);
        }
    }
    qsort(ufs, numUfs, IBGE_SIGLA_UF_TAMANHO, compararTexto);

    printf("%-3s %-28s %-8s %-9s %s\n", "UF", "Municipio", "Codigo", "Vizinhos",
           "De outra UF");
    for (int k = 0; k < numUfs; k++) {
        int maior = -1;
        for (int i = 0; i < numCidades; i++) {
            if (strcmp(cidades[i].uf, ufs[k]) == 0 && grau[i] > maior) {
                maior = grau[i];
            }
        }
        for (int i = 0; i < numCidades; i++) {
            if (strcmp(cidades[i].uf, ufs[k]) == 0 && grau[i] == maior) {
                printf("%-3s %-28s %-8d %-9d %d\n", ufs[k], cidades[i].nome,
                       cidades[i].codigo, grau[i], outraUf[i]);
            }
        }
    }
    return 0;
}