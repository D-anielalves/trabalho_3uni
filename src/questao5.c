#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "ibge_api.h"

#define RAIO_TERRA_KM 6371.0
#define PI 3.14159265358979323846

#define COD_UF 24
#define MUNICIPIO 2409407
#define MUNICIPIO2 2408102
#define LIMITE_KM 20.0
#define MAX_CIDADES 5571 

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
static int coletarCodigo(int codigo, const char *nome, void *contexto) {
    (void)nome;
    ListaCodigos *l = (ListaCodigos *)contexto;
    if (codigo / 100000 == COD_UF && l->quantidade < MAX_CIDADES) {
        l->codigos[l->quantidade++] = codigo;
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
            double d = haversine(cidades[i].latitude, cidades[i].longitude,
                                 cidades[j].latitude, cidades[j].longitude);
            if (d <= LIMITE_KM) {
                peso[i][j] = d;
                peso[j][i] = d;
                arestas++;
            }
        }
    }
    return arestas;
}
static int bfs(int origem, int destino, int pai[], int *visitados) {
    int fila[MAX_CIDADES];
    int visitado[MAX_CIDADES] = {0};
    int inicio = 0, fim = 0;
    for (int i = 0; i < numCidades; i++) {
        pai[i] = -1;
    }
    visitado[origem] = 1;
    fila[fim++] = origem;
    while (inicio < fim) {
        int u = fila[inicio++];
        if (u == destino) {
            break;
        }
        for (int v = 0; v < numCidades; v++) {
            if (peso[u][v] > 0.0 && !visitado[v]) {
                visitado[v] = 1;
                pai[v] = u;
                fila[fim++] = v;
            }
        }
    }
    *visitados = fim;
    return visitado[destino];
}
int main(void) {
    IbgeStatus status;
    status = ibgeListarMunicipios(coletarCodigo, &lista);
    if (status != IBGE_OK) {
        fprintf(stderr, "Erro ao listar: %s\n", ibgeStatusMensagem(status));
        return 1;
    }
    fprintf(stderr, "Municipios da Regiao: %d\n", lista.quantidade);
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
    int pai[MAX_CIDADES];
    int visitados;
    if (!bfs(origem, destino, pai, &visitados)) {
        printf("Nao existe rota entre %s e %s.\n", cidades[origem].nome,
               cidades[destino].nome);
        printf("As conexoes de ate %.0f km nao sao suficientes para ligar as "
               "duas cidades.\n", LIMITE_KM);
        printf("(A busca explorou %d municipios a partir de %s.)\n", visitados,
               cidades[origem].nome);
        return 0;
    }
    int caminho[MAX_CIDADES];
    int tamanho = 0;
    for (int v = destino; v != -1; v = pai[v]) {
        caminho[tamanho++] = v;
    }
    printf("Existe rota entre %s e %s com %d trechos:\n\n",
           cidades[origem].nome, cidades[destino].nome, tamanho - 1);
    double total = 0.0;
    for (int k = tamanho - 1; k >= 0; k--) {
        int v = caminho[k];
        if (k == tamanho - 1) {
            printf("%2d. %s\n", 1, cidades[v].nome);
        } else {
            double trecho = peso[caminho[k + 1]][v];
            total += trecho;
            printf("%2d. %-28s +%.2f km\n", tamanho - k, cidades[v].nome, trecho);
        }
    }
    printf("\nDistancia total: %.2f km\n", total);
    return 0;
}