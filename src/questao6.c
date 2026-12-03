#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "ibge_api.h"

#define RAIO_TERRA_KM 6371.0
#define PI 3.14159265358979323846

#define MUNICIPIO 2409407
#define MUNICIPIO2 2507507
#define LIMITE_KM 30.0
#define MAX_CIDADES 5571
#define INFINITO 1e18

typedef struct {
    int codigos[MAX_CIDADES];
    int quantidade;
} ListaCodigos;

static ListaCodigos lista;
static Municipio cidades[MAX_CIDADES];
static double peso[MAX_CIDADES][MAX_CIDADES];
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
static double distanciaEntre(int i, int j) { // Distancia entre as cidades de posicao i e j do vetor.
    return haversine(cidades[i].latitude, cidades[i].longitude,
                     cidades[j].latitude, cidades[j].longitude);
}
static int coletarCodigo(int codigo, const char *nome, void *contexto) {
    (void)nome;
    ListaCodigos *l = (ListaCodigos *)contexto;

    int uf = codigo / 100000;
    if ((uf == 23 || uf == 24 || uf == 25) && l->quantidade < MAX_CIDADES) {
        l->codigos[l->quantidade++] = codigo; // CE, RN, PB
    }
    return 1;
}
static int indicePorCodigo(int codigo) {
    for (int i = 0; i < numCidades; i++) {
        if (cidades[i].codigo == codigo) {
            return i;
        }
    }
    return -1;
}
static int construirGrafo(void) {
    int arestas = 0;
    for (int i = 0; i < numCidades; i++) {
        for (int j = i + 1; j < numCidades; j++) {
            double d = distanciaEntre(i, j);
            if (d <= LIMITE_KM) {
                peso[i][j] = d;
                peso[j][i] = d;
                arestas++;
            }
        }
    }
    return arestas;
}
static void DFS(int origem, int destino, double dist[], int pai[]) {
    int fechado[MAX_CIDADES] = {0};

    for (int i = 0; i < numCidades; i++) {
        dist[i] = INFINITO;
        pai[i] = -1;
    }
    dist[origem] = 0.0;

    for (;;) {// Escolhe, entre as nao fechadas, a mais proxima da origem.
        int u = -1;
        for (int i = 0; i < numCidades; i++) {
            if (!fechado[i] && dist[i] < INFINITO &&
                (u == -1 || dist[i] < dist[u])) {
                u = i;
            }
        }
        if (u == -1 || u == destino) {
            break; //nada mais alcancavel, ou ja temos o destino 
        }
        fechado[u] = 1;
        for (int v = 0; v < numCidades; v++) {
            if (peso[u][v] > 0.0 && !fechado[v] &&
                dist[u] + peso[u][v] < dist[v]) {
                dist[v] = dist[u] + peso[u][v];
                pai[v] = u;
            }
        }
    }
}
static double limiteMinimo(int origem, int destino) {
    double gargalo[MAX_CIDADES];
    int fechado[MAX_CIDADES] = {0};
    for (int i = 0; i < numCidades; i++) {
        gargalo[i] = INFINITO;
    }
    gargalo[origem] = 0.0;
    for (;;) {
        int u = -1;
        for (int i = 0; i < numCidades; i++) {
            if (!fechado[i] && (u == -1 || gargalo[i] < gargalo[u])) {
                u = i;
            }
        }
        if (u == -1 || u == destino) {
            break;
        }
        fechado[u] = 1;
        for (int v = 0; v < numCidades; v++) {
            if (!fechado[v]) {
                double d = distanciaEntre(u, v);
                double maior = d > gargalo[u] ? d : gargalo[u];
                if (maior < gargalo[v]) {
                    gargalo[v] = maior;
                }
            }
        }
    }
    return gargalo[destino];
}
int main(void) {
    IbgeStatus status;
    status = ibgeListarMunicipios(coletarCodigo, &lista);
    if (status != IBGE_OK) {
        fprintf(stderr, "Erro ao listar: %s\n", ibgeStatusMensagem(status));
        return 1;
    }
    fprintf(stderr, "Municipios encontrados: %d\n", lista.quantidade);
    for (int i = 0; i < lista.quantidade; i++) {
        status = ibgeBuscarMunicipio(lista.codigos[i], &cidades[numCidades]);
        if (status != IBGE_OK) {
            fprintf(stderr, "\nAviso: falha no codigo %d (%s)\n",
                    lista.codigos[i], ibgeStatusMensagem(status));
            continue;
        }
        numCidades++;
        fprintf(stderr, "Consultando %d/%d\r", i + 1, lista.quantidade);
    }
    fprintf(stderr, "\n");
    int arestas = construirGrafo();
    printf("Grafo: %d vertices e %d arestas (limite de %.0f km)\n\n",
           numCidades, arestas, LIMITE_KM);
    int origem = indicePorCodigo(MUNICIPIO);
    int destino = indicePorCodigo(MUNICIPIO2);
    if (origem < 0 || destino < 0) {
        fprintf(stderr, "Municipios nao foram carregadas.\n");
        return 1;
    }
    static double dist[MAX_CIDADES];
    static int pai[MAX_CIDADES];
    DFS(origem, destino, dist, pai);
    if (dist[destino] >= INFINITO) {
        printf("Nao existe rota entre %s e %s com arestas de ate %.0f km.\n",
               cidades[origem].nome, cidades[destino].nome, LIMITE_KM);
        printf("Limite minimo que tornaria a rota possivel: %.2f km "
               "(o maior salto da melhor rota).\n",
               limiteMinimo(origem, destino));
        return 0;
    }
    static int caminho[MAX_CIDADES];
    int tamanho = 0;
    for (int v = destino; v != -1; v = pai[v]) {
        caminho[tamanho++] = v;
    }
    printf("Menor rota entre %s e %s:\n\n", cidades[origem].nome,
           cidades[destino].nome);
    printf("%2d. %s (%s)\n", 1, cidades[origem].nome, cidades[origem].uf);
    for (int k = tamanho - 2; k >= 0; k--) {
        int v = caminho[k];
        double trecho = peso[caminho[k + 1]][v];
        printf("%2d. %-28s (%s)  +%.2f km\n", tamanho - k, cidades[v].nome,
               cidades[v].uf, trecho);
    }
    printf("\nTrechos: %d | Distancia total: %.2f km\n", tamanho - 1,
           dist[destino]);
    return 0;
}