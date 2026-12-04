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

```text
[colar aqui a saída de ./questao1]
```

### Questão 2

Lista os municípios, mantém os do RN, CE e PB, calcula a distância de cada um até Pau dos Ferros, ordena e mostra os 10 primeiros, sem incluir Pau dos Ferros.

**Resultado obtido:**

```text
[colar aqui a saída de ./questao2]
```

### Questão 3

Calcula, para cada município do RN, a distância até Pau dos Ferros e até Mossoró. Mostra os que estão a até 100 km **dos dois**. As próprias cidades de referência não são excluídas explicitamente pelo código.

**Resultado obtido:**

```text
[colar aqui a saída de ./questao3]
```

### Questão 5

Os vértices são os municípios do RN. Há aresta entre dois deles se a distância for de até 20 km, armazenada em matriz de adjacência. A BFS encontra a rota com **menos trechos**, que não é necessariamente a de menor distância. Se não houver rota, o programa informa quantos municípios foram alcançados.

**Resultado obtido:**

```text
[colar aqui a saída de ./questao5]
```

### Questão 6

Os vértices são os municípios do CE, RN e PB, com arestas de até 30 km. O algoritmo de Dijkstra (na função `DFS` do código) encontra a rota de menor distância total. Se não houver rota, o programa calcula o menor limite por trecho que a tornaria possível.

**Resultado obtido:**

```text
[colar aqui a saída de ./questao6]
```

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
