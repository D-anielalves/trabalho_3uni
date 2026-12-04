#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "ibge_api.h"

#define RAIO_TERRA_KM 6371.0
#define PI 3.14159265358979323846

#define N 19        /* municipios do exercicio */
#define M (N - 1)   /* todos menos a origem (Acari) */
#define TENTATIVAS 3
#define INFINITO 1e18

/* Acari TEM que ser o primeiro: o indice 0 e' a origem do percurso. */
static const int CODIGOS[N] = {
    2400109, /* Acari */           2400208, /* Assu */
    2400307, /* Afonso Bezerra */  2400406, /* Agua Nova */
    2400505, /* Alexandria */      2400604, /* Almino Afonso */
    2400703, /* Alto do Rodrigues */ 2400802, /* Angicos */
    2400901, /* Antonio Martins */ 2401008, /* Apodi */
    2401107, /* Areia Branca */    2401206, /* Arez */
    2401404, /* Baia Formosa */    2401453, /* Barauna */
    2401503, /* Barcelona */       2401602, /* Bento Fernandes */
    2401651, /* Bodo */            2401701, /* Bom Jesus */
    2401800  /* Brejinho */
};

static Municipio cidades[N];
static double d[N][N]; /* d[i][j] = distancia de Haversine entre i e j */
static double dp[1 << M][M];
static signed char anterior[1 << M][M];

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

/* Caixeiro viajante exato (Held-Karp). Preenche rota[0..N] com os indices
   das cidades (rota[0] = rota[N] = 0) e devolve a distancia total. */
static double resolverTsp(int rota[]) {
    int todos = (1 << M) - 1;

    for (int mask = 0; mask <= todos; mask++) {
        for (int j = 0; j < M; j++) {
            dp[mask][j] = INFINITO;
            anterior[mask][j] = -1;
        }
    }
    /* Caso base: origem -> j, visitando so a cidade j. */
    for (int j = 0; j < M; j++) {
        dp[1 << j][j] = d[0][j + 1];
    }

    /* dp[mask][j] = menor custo saindo de Acari, visitando EXATAMENTE as
       cidades de "mask" e terminando em j. */
    for (int mask = 1; mask <= todos; mask++) {
        for (int j = 0; j < M; j++) {
            if (!(mask & (1 << j)) || dp[mask][j] >= INFINITO) {
                continue;
            }
            for (int k = 0; k < M; k++) {
                if (mask & (1 << k)) {
                    continue; /* k ja foi visitada */
                }
                int novo = mask | (1 << k);
                double custo = dp[mask][j] + d[j + 1][k + 1];
                if (custo < dp[novo][k]) {
                    dp[novo][k] = custo;
                    anterior[novo][k] = (signed char)j;
                }
            }
        }
    }

    /* Fecha o ciclo: ultima cidade -> Acari. */
    double melhor = INFINITO;
    int ultima = -1;
    for (int j = 0; j < M; j++) {
        double total = dp[todos][j] + d[j + 1][0];
        if (total < melhor) {
            melhor = total;
            ultima = j;
        }
    }

    /* Reconstroi o percurso de tras para frente. */
    rota[0] = 0;
    rota[N] = 0;
    int mask = todos;
    int j = ultima;
    for (int pos = N - 1; pos >= 1; pos--) {
        rota[pos] = j + 1;
        int anteriorJ = anterior[mask][j];
        mask ^= (1 << j);
        j = anteriorJ;
    }
    return melhor;
}
static void gerarSvg(const int rota[], const int ordem[]) {
    FILE *f = fopen("rota.svg", "w");
    if (f == NULL) {
        fprintf(stderr, "Nao consegui criar rota.svg\n");
        return;
    }
    const double AREA_LARGURA = 740.0, MARGEM = 80.0, FOLGA_TEXTO = 140.0;

    double minLat = cidades[0].latitude, maxLat = minLat;
    double minLon = cidades[0].longitude, maxLon = minLon;
    for (int i = 1; i < N; i++) {
        if (cidades[i].latitude < minLat) minLat = cidades[i].latitude;
        if (cidades[i].latitude > maxLat) maxLat = cidades[i].latitude;
        if (cidades[i].longitude < minLon) minLon = cidades[i].longitude;
        if (cidades[i].longitude > maxLon) maxLon = cidades[i].longitude;
    }

    /* 1 grau de longitude e' mais curto que 1 de latitude: corrige com cos. */
    double fatorLon = cos(grausParaRadianos((minLat + maxLat) / 2));
    /* Escala pela largura; a altura do desenho segue a proporcao real. */
    double escala = AREA_LARGURA / ((maxLon - minLon) * fatorLon);
    double LARGURA = 2 * MARGEM + AREA_LARGURA + FOLGA_TEXTO;
    double ALTURA = 2 * MARGEM + (maxLat - minLat) * escala;

    fprintf(f, "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");
    fprintf(f, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%.0f\" "
               "height=\"%.0f\" viewBox=\"0 0 %.0f %.0f\">\n",
            LARGURA, ALTURA, LARGURA, ALTURA);
    fprintf(f, "<rect width=\"100%%\" height=\"100%%\" fill=\"white\"/>\n");
    fprintf(f, "<text x=\"%.0f\" y=\"30\" font-size=\"18\" "
               "font-family=\"sans-serif\">Rota de menor distancia a partir de "
               "%s</text>\n", MARGEM, cidades[0].nome);

    /* Percurso: uma polilinha passando pelas cidades na ordem da rota. */
    fprintf(f, "<polyline fill=\"none\" stroke=\"#d33\" stroke-width=\"2\" "
               "points=\"");
    for (int p = 0; p <= N; p++) {
        const Municipio *m = &cidades[rota[p]];
        fprintf(f, "%.1f,%.1f ", MARGEM + (m->longitude - minLon) * fatorLon * escala,
                MARGEM + (maxLat - m->latitude) * escala);
    }
    fprintf(f, "\"/>\n");

    /* Cidades: a origem em vermelho, as demais em azul, com a ordem. */
    for (int i = 0; i < N; i++) {
        double x = MARGEM + (cidades[i].longitude - minLon) * fatorLon * escala;
        double y = MARGEM + (maxLat - cidades[i].latitude) * escala;
        fprintf(f, "<circle cx=\"%.1f\" cy=\"%.1f\" r=\"5\" fill=\"%s\"/>\n",
                x, y, i == 0 ? "#d33" : "#36c");
        fprintf(f, "<text x=\"%.1f\" y=\"%.1f\" font-size=\"11\" "
                   "font-family=\"sans-serif\">%d. %s</text>\n",
                x + 8, y - 6, ordem[i], cidades[i].nome);
    }
    fprintf(f, "</svg>\n");
    fclose(f);
}
int main(void) {
    /* 1. Consulta as 19 cidades (com tentativas, como nas outras questoes). */
    for (int i = 0; i < N; i++) {
        IbgeStatus status = IBGE_OK;
        for (int t = 0; t < TENTATIVAS; t++) {
            status = ibgeBuscarMunicipio(CODIGOS[i], &cidades[i]);
            if (status == IBGE_OK) {
                break;
            }
        }
        if (status != IBGE_OK) {
            fprintf(stderr, "Erro no codigo %d: %s\n", CODIGOS[i],
                    ibgeStatusMensagem(status));
            return 1;
        }
    }

    /* 2. Grafo completo: peso de toda aresta = distancia de Haversine. */
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            d[i][j] = haversine(cidades[i].latitude, cidades[i].longitude,
                                cidades[j].latitude, cidades[j].longitude);
        }
    }

    /* 3. Resolve e mostra. */
    int rota[N + 1];
    double total = resolverTsp(rota);

    printf("Rota de menor distancia partindo de %s (%d municipios):\n\n",
           cidades[0].nome, N);
    printf("%3s  %-24s %s\n", "Ord", "Municipio", "Trecho (km)");
    printf("%3d  %-24s %s\n", 0, cidades[0].nome, "-");
    for (int p = 1; p <= N; p++) {
        double trecho = d[rota[p - 1]][rota[p]];
        printf("%3d  %-24s %.2f%s\n", p, cidades[rota[p]].nome, trecho,
               p == N ? "  (volta a origem)" : "");
    }
    printf("\nDistancia total: %.2f km\n", total);
    int ordem[N];
    for (int p = 0; p < N; p++) {
        ordem[rota[p]] = p;
    }
    gerarSvg(rota, ordem);
    printf("Mapas gerados: rota.svg\n");
    return 0;
}