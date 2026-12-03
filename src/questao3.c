#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "ibge_api.h"
#define RAIO_TERRA_KM 6371.0 // Raio médio da Terra em quilômetros.
#define PI 3.14159265358979323846 // Valor de pi.
#define MUNICIPIO  2409407 // Código do município de Pau dos Ferros.
#define MUNICIPIO2 2408003 // Código do município de Mossoró.
#define MAX_CIDADES 5571 // Numero máximo 
#define COD_UF 24 // numero da UF do RN
#define LIMITE_KM 100.0 // Limite de distância em quilômetros.
typedef struct {
    int codigo[MAX_CIDADES];
    int quantidade;
} listacodigos;
typedef struct{
    char nome[IBGE_NOME_TAMANHO];
    double distancia_municipio1;
    double distancia_municipio2;
} resultado;
static double graus_para_radianos(double graus) {
    return graus * (PI / 180.0);
}
static double haversine(double lat1, double lon1, double lat2, double lon2){
    double phil = graus_para_radianos(lat1);
    double phil2 = graus_para_radianos(lat2);
    double deltaPhi = phil2 - phil;
    double deltaLambda = graus_para_radianos(lon2) - graus_para_radianos(lon1);
    double a=sin(deltaPhi / 2) * sin(deltaPhi / 2) +
             cos(phil) * cos(phil2) *sin(deltaLambda / 2) * sin(deltaLambda / 2);
    double c=2* atan2(sqrt(a), sqrt(1- a));
    return RAIO_TERRA_KM * c;
}
static int coletarcodigos(int codigo, const char *nome, void *contexto){
    (void)nome; // Evita aviso de variável não utilizada.
    listacodigos *lista = (listacodigos *)contexto;
    if(codigo / 100000 == COD_UF){
        if(lista->quantidade < MAX_CIDADES){
            lista->codigo[lista->quantidade++] = codigo;
        }
    }
    return 1; // Continua a iteração.
}

int main(void){
    Municipio municipio1, municipio2;
    listacodigos lista = { .quantidade = 0 };
    static resultado resultados[MAX_CIDADES];
    int total = 0;
    IbgeStatus status;

    status = ibgeBuscarMunicipio(MUNICIPIO, &municipio1);
    if(status != IBGE_OK){
        fprintf(stderr, "Erro ao buscar o município 1: %s\n",ibgeStatusMensagem(status));
        return 1;
    }
    status = ibgeBuscarMunicipio(MUNICIPIO2, &municipio2);
    if(status != IBGE_OK){
        fprintf(stderr, "Erro ao buscar o município 2: %s\n",ibgeStatusMensagem(status));
        return 1;
    }
    status = ibgeListarMunicipios(coletarcodigos, &lista);
    if(status != IBGE_OK){
        fprintf(stderr, "Erro ao listar municípios: %s\n",ibgeStatusMensagem(status));
        return 1;
    }
    fprintf(stderr, "Total de municípios encontrados: %d\n", lista.quantidade);

    for(int i=0; i < lista.quantidade; i++){
        Municipio municipio;
        status = ibgeBuscarMunicipio(lista.codigo[i], &municipio);
        if(status != IBGE_OK){
            fprintf(stderr, "Erro ao buscar o município %d: %s\n", lista.codigo[i], ibgeStatusMensagem(status));
            continue;
    }
    double distancia1 = haversine(municipio1.latitude, municipio1.longitude, municipio.latitude, municipio.longitude);
    double distancia2 = haversine(municipio2.latitude, municipio2.longitude, municipio.latitude, municipio.longitude);
    if(distancia1 <= LIMITE_KM && distancia2 <= LIMITE_KM){
        resultado *r = &resultados[total++];
        strcpy(r->nome, municipio.nome);
        r->distancia_municipio1 = distancia1;
        r->distancia_municipio2 = distancia2;
    }
    fprintf(stderr, "consultando %d/%d\r", i + 1, lista.quantidade);
    

}
fprintf(stderr, "\n");
printf("Municipios desejados a ate %.0f km dos dois municipios:\n\n", LIMITE_KM);
printf("%-28s %-16s %s\n", "Municipio", "Dist.municipio 1", "Dist.Municipio 2");
for(int i = 0; i<total; i++){
    printf("%-28s %-16.2f %.2f\n", resultados[i].nome,
        resultados[i].distancia_municipio1, resultados[i].distancia_municipio2);

}
printf("\nQuantidade de municipios encontrados: %d\n", total);
return 0;
}