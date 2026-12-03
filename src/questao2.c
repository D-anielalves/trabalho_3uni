#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "ibge_api.h"
#define RAIO_TERRA_KM 6371.0 // Raio médio da Terra em quilômetros.
#define PI 3.14159265358979323846 // Valor de pi.
#define MUNICIPIO  2409407 // Código do município de Pau dos Ferros.
#define MAX_CIDADES 5571 // Numero máximo somando RN + CE + PB = 574
#define TOP 10 // Número de municípios mais próximos a serem exibidos.

typedef struct {
    int codigo[MAX_CIDADES]; // Código do município.
    int quantidade; // Quantidade de municípios.
} listaMunicipios;
typedef struct {
    int codigo; // Código do município.
    char nome[IBGE_NOME_TAMANHO]; // Nome do município.
    char uf[IBGE_SIGLA_UF_TAMANHO]; // Unidade federativa do município.
    double distancia; // Distância aproximada do município em relação a Pau dos Ferros.   
} resultado;

static double grausparaRadianos(double graus) {
    return graus * (PI / 180.0);
}
static double haversine(double lat1, double lon1, double lat2, double lon2){
    double phil = grausparaRadianos(lat1);
    double phil2 = grausparaRadianos(lat2);
    double deltaPhi = phil2 - phil;
    double deltaLambda = grausparaRadianos(lon2) - grausparaRadianos(lon1);
    double a=sin(deltaPhi / 2) * sin(deltaPhi / 2) +
             cos(phil) * cos(phil2) *sin(deltaLambda / 2) * sin(deltaLambda / 2);
    double c=2* atan2(sqrt(a), sqrt(1- a));
    return RAIO_TERRA_KM * c;
}
static int coletarMunicipio(int codigo, const char *nome, void *contexto) {
    (void)nome;
    listaMunicipios *lista = (listaMunicipios *)contexto;
    int uf = codigo / 100000; // Extrai a UF do código do município.
    if (uf == 24 || uf == 23 || uf == 25) { // RN, CE ou PB
        if (lista->quantidade < MAX_CIDADES) {
            lista->codigo[lista->quantidade] = codigo;
            lista->quantidade++;
        }
    }
    return 1; // Continua a listagem.
}
static int comparardistancia(const void *a, const void *b) {
    const resultado *ra = (const resultado *)a;
    const resultado *rb = (const resultado *)b;
    if (ra->distancia < rb->distancia) return -1;
    if (ra->distancia > rb->distancia) return 1;
    return 0;
}
int main(void){
    Municipio referencia;
    listaMunicipios lista = { .quantidade = 0 };
    static resultado resultados[MAX_CIDADES];
    int total= 0;
    IbgeStatus status;

    status = ibgeBuscarMunicipio(MUNICIPIO, &referencia);
    if (status != IBGE_OK) {
        fprintf(stderr, "Erro na consulta: %s\n",
                ibgeStatusMensagem(status));
        return 1;
    }
    status = ibgeListarMunicipios(coletarMunicipio, &lista);
    if (status != IBGE_OK) {
        fprintf(stderr, "Erro na listagem: %s\n",
                ibgeStatusMensagem(status));
        return 1;
    }
    fprintf(stderr, "Total de municípios coletados: %d\n", lista.quantidade);
    for (int i = 0; i < lista.quantidade; i++){
        int codigo = lista.codigo[i];
        if (codigo == MUNICIPIO) {continue;} // Ignora o município de interesse. 
        Municipio municipio;
        status = ibgeBuscarMunicipio(codigo, &municipio);
        if (status != IBGE_OK) {
            fprintf(stderr, "\nErro no codigo %d: %s\n", codigo, ibgeStatusMensagem(status));
                continue;
        }
    resultado *r = &resultados[total++];
    r->codigo = municipio.codigo;
    strcpy(r->nome, municipio.nome);
    strcpy(r->uf, municipio.uf);
    r->distancia = haversine(referencia.latitude, referencia.longitude, 
        municipio.latitude, municipio.longitude);
    fprintf(stderr, "Consultando %d/%d\r", i + 1, lista.quantidade);
    }
    fprintf(stderr, "\n");
    qsort(resultados, total, sizeof(resultado), comparardistancia);
    printf("Os %d municípios mais proximos de %s:\n\n", TOP, referencia.nome);
    printf("%-4s %-28s %-8s %s\n", "Posição", "Município", "Codigo", "Distância (km)");
    for (int i = 0; i < TOP && i < total; i++) {
        printf("%-4d %-28s %-8d %.2f\n", i + 1, resultados[i].nome,
               resultados[i].codigo, resultados[i].distancia);
    }
    return 0;
}