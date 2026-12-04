#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ibge_api.h"

#define COD_UF 24
#define MAX_CIDADES 5571
#define RAIO_TERRA_KM 6371.0 // Raio médio da Terra em quilômetros.
#define PI 3.14159265358979323846 // Valor de pi.
#define TOP 10 // Quantidade dos MAIORES municípios

typedef struct {
    int codigo[MAX_CIDADES]; // Código do município.
    int quantidade; // Quantidade de municípios.
} listaMunicipios;
typedef struct {
    int codigo; // Código do município.
    char nome[IBGE_NOME_TAMANHO]; // Nome do município.
    char uf[IBGE_SIGLA_UF_TAMANHO]; // Unidade federativa do município.
    double distancia; // Distancia do municipio
} resultado;
static int coletarMunicipio(int codigo, const char *nome, void *contexto) {
    (void)nome;
    listaMunicipios *lista = (listaMunicipios *)contexto;
    int uf = codigo / 100000; // Extrai a UF do código do município.
    if (uf == 24) { // RN
        if (lista->quantidade < MAX_CIDADES) {
            lista->codigo[lista->quantidade] = codigo;
            lista->quantidade++;
        }
    }
    return 1; // Continua a listagem.
}
int main(void) {
    listaMunicipios lista = { .quantidade = 0 };
    static resultado resultados[MAX_CIDADES];
    IbgeStatus status;
    status = ibgeListarMunicipios(coletarMunicipio, &lista);
    if (status != IBGE_OK) {
        fprintf(stderr, "Erro na listagem: %s\n",
                ibgeStatusMensagem(status));
        return 1;
    }
    fprintf(stderr, "Total de municípios coletados: %d\n", lista.quantidade);

     return 0;
}