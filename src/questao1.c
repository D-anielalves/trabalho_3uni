#include <stdio.h>
#include <math.h>
#include "ibge_api.h"

#define RAIO_TERRA_KM 6371.0 // Raio médio da Terra em quilômetros.
#define PI 3.14159265358979323846 // Valor de pi.

static double grausParaRadianos(double graus) {
    return graus * (PI / 180.0);
}
static double haversine(double lat1, double lon1, double lat2, double lon2){
    double phil = grausParaRadianos(lat1);
    double phil2 = grausParaRadianos(lat2);
    double deltaPhi = phil2 - phil;
    double deltaLambda = grausParaRadianos(lon2) - grausParaRadianos(lon1);
    double a=sin(deltaPhi / 2) * sin(deltaPhi / 2) +
             cos(phil) * cos(phil2) *sin(deltaLambda / 2) * sin(deltaLambda / 2);
    double c=2* atan2(sqrt(a), sqrt(1- a));
    return RAIO_TERRA_KM * c;
}
static void mostrarmunicipios(const Municipio *m){
    printf("Codigo: %d\n", m->codigo);  // Mostra o código.
    printf("Municipio: %s\n", m->nome); // Mostra o nome.
    printf("UF: %s\n", m->uf);          // Mostra a UF.
    printf("Regiao: %s\n", m->regiao);  // Mostra a região.
    printf("Latitude aproximada: %.6f\n",
           m->latitude); // Mostra a latitude.
    printf("Longitude aproximada: %.6f\n",
           m->longitude); // Mostra a longitude.
}
int main(void){
    Municipio origem, destino;
    IbgeStatus status;

    status = ibgeBuscarMunicipio(2409407, &origem); // Consulta o município de Pau dos ferros.
    if (status != IBGE_OK) {                          // Verifica a consulta.
        fprintf(stderr, "Erro na consulta: %s\n",
                ibgeStatusMensagem(status)); // Mostra o erro.
        return 1;                            
    }
    status = ibgeBuscarMunicipio(2408003, &destino); // Consulta o município de Mossoró.
    if (status != IBGE_OK) {                          // Verifica a consulta.
        fprintf(stderr, "Erro na consulta: %s\n",
                ibgeStatusMensagem(status)); // Mostra o erro.
        return 1;                            
    }
    mostrarmunicipios(&origem); // Mostra os dados do município de origem.
    mostrarmunicipios(&destino); // Mostra os dados do município de destino.
    double distancia = haversine(origem.latitude, origem.longitude,
                                    destino.latitude, destino.longitude); // Calcula a distância.
    printf("Distancia aproximada entre %s e %s: %.2f km\n",
           origem.nome, destino.nome, distancia); // Mostra a distância.
    return 0;
}