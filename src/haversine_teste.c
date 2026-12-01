#include <stdio.h>
#include <math.h>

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
int main() {
    /* Natal e Pau dos ferros, coordenadas em graus */
    double d= haversine(-5.801900, -35.222700, -6.102950, -38.158300);
    printf("Distancia entre Natal e Pau dos ferros: %.2f km\n", d);
    return 0;
}