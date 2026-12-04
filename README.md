# Trabalho da 3ª unidade: grafos com municípios do IBGE

Programas em C que consultam municípios na API do IBGE, calculam distâncias pela fórmula de Haversine e resolvem problemas com grafos.

Discente: Daniel de Oliveira Alves

## Requisitos

- Linux x86-64 (a biblioteca `lib/libibge.so` é compilada para essa arquitetura)
- `gcc` e `make`
- `curl` instalado e acesso à internet (a biblioteca usa o `curl` para consultar o IBGE)

## Como compilar e executar

Compile um programa por vez, na raiz do projeto:

```bash
make questao1
./questao1
```

O programa `consulta_cidade` recebe o código IBGE como argumento:

```bash
make consulta_cidade
./consulta_cidade 2409407
```

## Estrutura

| Caminho | Conteúdo |
| --- | --- |
| `include/ibge_api.h` | Interface da biblioteca: tipo `Municipio` e funções de consulta |
| `lib/libibge.so` | Biblioteca de acesso à API do IBGE |
| `src/` | Código-fonte das questões e dos testes |
| `makefile` | Regras de compilação |
| `rota.svg` | Desenho da rota gerado pela questão 8 |

Programas auxiliares: `listarMunicipios`, `consulta_cidade` e `haversine_teste`.

## Distância de Haversine

É a distância em linha reta sobre a superfície da Terra entre dois pontos dados por latitude e longitude (raio médio de 6371 km). Não considera estradas. As coordenadas de cada município são o centro da caixa envolvente da malha municipal do IBGE.

O `haversine_teste`, com coordenadas fixas de Natal e Pau dos Ferros, resulta em **326,38 km**.

## Questões

| Questão | Problema | Técnica |
| --- | --- | --- |
| 1 | Distância entre Pau dos Ferros e Mossoró | Haversine |
| 2 | 10 municípios do RN, CE e PB mais próximos de Pau dos Ferros | Haversine e `qsort` |
| 3 | Municípios do RN a até 100 km de Pau dos Ferros e de Mossoró | Filtro por distância |
| 5 | Rota de Pau dos Ferros a Natal com trechos de até 20 km (RN) | Busca em largura (BFS) |
| 6 | Menor rota de Pau dos Ferros a João Pessoa com trechos de até 30 km (CE, RN, PB) | Dijkstra |
| 7 | Município com mais vizinhos a até 15 km em cada UF | Grafo com listas de adjacência |
| 8 | Menor ciclo saindo de Acari e passando por 19 municípios | Held-Karp (caixeiro viajante) |

### Questão 1

Consulta os dois municípios pelos códigos 2409407 e 2408003, mostra os dados de cada um e calcula a distância. O resultado é a distância de grande círculo, em linha reta sobre a superfície, e não a de uma rota por rodovias.

**Resultado obtido:**

Codigo: 2409407
Municipio: Pau dos Ferros
UF: RN
Regiao: Nordeste
Latitude aproximada: -6.102950
Longitude aproximada: -38.158300
Codigo: 2408003
Municipio: Mossoró
UF: RN
Regiao: Nordeste
Latitude aproximada: -5.185750
Longitude aproximada: -37.347100
Distancia aproximada entre Pau dos Ferros e Mossoró: 135.86 km

### Questão 2

Lista os municípios, mantém os do RN, CE e PB, calcula a distância de cada um até Pau dos Ferros, ordena e mostra os 10 primeiros, sem incluir Pau dos Ferros.

**Resultado obtido:**

Total de municípios coletados: 574
Consultando 574/574
Os 10 municípios mais proximos de Pau dos Ferros:

Posição Município                   Codigo   Distância (km)
1    Francisco Dantas             2403905  9.38
2    São Francisco do Oeste      2411908  12.58
3    Rafael Fernandes             2410504  13.21
4    Encanto                      2403301  16.80
5    Portalegre                   2410207  17.13
6    Serrinha dos Pintos          2413557  18.87
7    Ereré                       2304277  19.31
8    Marcelino Vieira             2407302  19.84
9    Água Nova                   2400406  20.94
10   Taboleiro Grande             2413805  22.96

### Questão 3

Calcula, para cada município do RN, a distância até Pau dos Ferros e até Mossoró. Mostra os que estão a até 100 km **dos dois**. As próprias cidades de referência não são excluídas explicitamente pelo código.

**Resultado obtido:**

Total de municípios encontrados: 167
consultando 167/167
Municipios desejados a ate 100 km dos dois municipios:

Municipio                    Dist.municipio 1 Dist.Municipio 2
Apodi                        61.85            75.67
Campo Grande                 96.03            79.22
Caraúbas                    72.90            70.67
Felipe Guerra                83.70            52.18
Itaú                        41.73            94.38
Janduís                     76.38            91.14
Olho d'Água do Borges       51.31            97.06
Severiano Melo               41.94            95.15

Quantidade de municipios encontrados: 8

### Questão 5

Os vértices são os municípios do RN. Há aresta entre dois deles se a distância for de até 20 km, armazenada em matriz de adjacência. A BFS encontra a rota com **menos trechos**, que não é necessariamente a de menor distância. Se não houver rota, o programa informa quantos municípios foram alcançados.

**Resultado obtido:**

Municipios da Regiao: 167
Consultando 167/167
Grafo: 167 vertices e 318 arestas (limite de 20 km)

Nao existe rota entre Pau dos Ferros e Natal.
As conexoes de ate 20 km nao sao suficientes para ligar as duas cidades.
(A busca explorou 40 municipios a partir de Pau dos Ferros.)

### Questão 6

Os vértices são os municípios do CE, RN e PB, com arestas de até 30 km. O algoritmo de Dijkstra (na função `DFS` do código) encontra a rota de menor distância total. Se não houver rota, o programa calcula o menor limite por trecho que a tornaria possível.

**Resultado obtido:**

Municipios desejados: 574
Consultando 574/574
Grafo: 574 vertices e 2368 arestas (limite de 30 km)

Menor rota entre Pau dos Ferros e João Pessoa:

 1. Pau dos Ferros (RN)
 2. Antônio Martins             (RN)  +29.05 km
 3. Catolé do Rocha             (PB)  +26.66 km
 4. São Bento                   (PB)  +28.82 km
 5. Serra Negra do Norte         (RN)  +19.25 km
 6. São João do Sabugi         (RN)  +23.29 km
 7. Várzea                      (PB)  +17.51 km
 8. São José do Sabugi         (PB)  +26.13 km
 9. Equador                      (RN)  +18.73 km
10. São Vicente do Seridó      (PB)  +23.95 km
11. Olivedos                     (PB)  +22.60 km
12. Pocinhos                     (PB)  +19.96 km
13. Montadas                     (PB)  +17.46 km
14. Matinhas                     (PB)  +19.11 km
15. Juarez Távora               (PB)  +22.08 km
16. Gurinhém                    (PB)  +14.16 km
17. Riachão do Poço            (PB)  +16.47 km
18. Cruz do Espírito Santo      (PB)  +20.12 km
19. João Pessoa                 (PB)  +25.69 km

Trechos: 18 | Distancia total: 391.06 km

### Questão 7

Os vértices são todos os municípios do Brasil, com arestas de até 15 km em listas de adjacência. Antes de calcular a Haversine, o programa descarta pares com diferença de latitude acima de 0,15 grau. Cada consulta tem até 3 tentativas. Para cada UF, mostra o município de maior grau (com empates) e quantos vizinhos são de outra UF.

**Resultado obtido:**

```text
[colar aqui a saída de ./questao7]
```

### Questão 8

Monta um grafo completo com 19 municípios e resolve o caixeiro viajante de forma exata com programação dinâmica (Held-Karp).

- Tempo: O(n² · 2ⁿ)
- Memória: O(n · 2ⁿ)

**Distância total: 993,81 km**

| Ordem | Município | Trecho (km) |
| --- | --- | --- |
| 0 | Acari (origem) | - |
| 1 | Bodó | 56,67 |
| 2 | Barcelona | 56,22 |
| 3 | Brejinho | 65,52 |
| 4 | Baía Formosa | 43,86 |
| 5 | Arez | 30,33 |
| 6 | Bom Jesus | 47,92 |
| 7 | Bento Fernandes | 42,94 |
| 8 | Angicos | 80,82 |
| 9 | Afonso Bezerra | 22,97 |
| 10 | Alto do Rodrigues | 16,26 |
| 11 | Assú | 44,81 |
| 12 | Areia Branca | 63,45 |
| 13 | Baraúna | 69,37 |
| 14 | Apodi | 66,29 |
| 15 | Água Nova | 81,40 |
| 16 | Alexandria | 40,48 |
| 17 | Antônio Martins | 18,38 |
| 18 | Almino Afonso | 19,93 |
| 19 | Acari (volta) | 126,18 |

As distâncias são geográficas (Haversine). A distância rodoviária mostrada pelo Google Maps é diferente, porque segue o traçado das estradas.

![Rota de menor distância a partir de Acari](rota.svg)
