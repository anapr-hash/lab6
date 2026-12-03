#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <windows.h>
#include <locale.h>
#include <string.h>

#define MAX_V 20
#define P     0.5
#define P_LOOP 0.5

int read_int(const char* prompt, int lo, int hi)
{
    int x;
    char buf[64];
    for (;;) {
        printf("%s", prompt);
        if (!fgets(buf, sizeof(buf), stdin)) exit(EXIT_FAILURE);
        if (sscanf(buf, "%d", &x) == 1 && x >= lo && x <= hi)
            return x;
        printf("Некорректный ввод. Повторите (диапазон %d..%d).\n", lo, hi);
    }
}

void generate_matrix(int M[MAX_V][MAX_V], int n)
{
    int i, j;
    for (i = 0; i < n; i++)
        for (j = 0; j < n; j++)
            M[i][j] = 0;

    for (i = 0; i < n; i++) {
        if ((double)rand() / RAND_MAX < P_LOOP)
            M[i][i] = 1;
    }
    for (i = 0; i < n; i++) {
        for (j = i + 1; j < n; j++) {
            if ((double)rand() / RAND_MAX < P) {
                M[i][j] = 1;
                M[j][i] = 1;
            }
        }
    }
}

void print_matrix(int M[MAX_V][MAX_V], int n, const char* name)
{
    int i, j;
    printf("Матрица смежности %s (%dx%d):\n", name, n, n);
    printf("     ");
    for (j = 0; j < n; j++) printf("%3d", j + 1);
    printf("\n");
    for (i = 0; i < n; i++) {
        printf("%3d: ", i + 1);
        for (j = 0; j < n; j++) printf("%3d", M[i][j]);
        printf("\n");
    }
    printf("\n");
}

typedef struct {
    int neighbors[MAX_V];
    int count;
} AdjNode;

void build_adj_list(int M[MAX_V][MAX_V], int n, AdjNode adj[MAX_V])
{
    int i, j;
    for (i = 0; i < n; i++) {
        adj[i].count = 0;
        for (j = 0; j < n; j++) {
            if (M[i][j] == 1 && adj[i].count < MAX_V) {
                adj[i].neighbors[adj[i].count++] = j + 1;
            }
        }
    }
}

void print_adj_list(AdjNode adj[MAX_V], int n, const char* name)
{
    int i, k;
    printf("Список смежности %s:\n", name);
    for (i = 0; i < n; i++) {
        printf("  %d -> [", i + 1);
        for (k = 0; k < adj[i].count; k++) {
            printf("%d", adj[i].neighbors[k]);
            if (k < adj[i].count - 1) printf(", ");
        }
        printf("]\n");
    }
    printf("\n");
}

static int has_neighbor(AdjNode* node, int neighbor)
{
    int k;
    for (k = 0; k < node->count; k++)
        if (node->neighbors[k] == neighbor) return 1;
    return 0;
}

static int add_neighbor_unique(AdjNode* node, int neighbor)
{
    if (has_neighbor(node, neighbor)) return 1;
    if (node->count >= MAX_V) return 0;
    node->neighbors[node->count++] = neighbor;
    return 1;
}

static void remove_neighbor(AdjNode* node, int neighbor)
{
    int k, m = 0;
    for (k = 0; k < node->count; k++) {
        if (node->neighbors[k] != neighbor)
            node->neighbors[m++] = node->neighbors[k];
    }
    node->count = m;
}

static void dedup(AdjNode* node)
{
    int k, j, m = 0;
    for (k = 0; k < node->count; k++) {
        int dup = 0;
        for (j = 0; j < m; j++)
            if (node->neighbors[j] == node->neighbors[k]) { dup = 1; break; }
        if (!dup) node->neighbors[m++] = node->neighbors[k];
    }
    node->count = m;
}

static void remove_index_matrix(int M[MAX_V][MAX_V], int* n, int w)
{
    int i, j;
    for (i = w; i < *n - 1; i++)
        for (j = 0; j < *n; j++) M[i][j] = M[i + 1][j];
    for (j = w; j < *n - 1; j++)
        for (i = 0; i < *n - 1; i++) M[i][j] = M[i][j + 1];
    for (j = 0; j < *n; j++) M[*n - 1][j] = 0;
    for (i = 0; i < *n; i++) M[i][*n - 1] = 0;
    (*n)--;
}

//2.1
//отож
void identify_vertices(int M[MAX_V][MAX_V], int* n, int u, int v)
{
    int k, z, w;
    u--; v--;
    if (u == v) { printf("Ошибка: вершины должны быть различны\n"); return; }

    z = (u < v) ? u : v;
    w = (u < v) ? v : u;


    for (k = 0; k < *n; k++) {
        if (k == z || k == w) continue;
        if (M[u][k] || M[v][k]) {
            M[z][k] = 1;
            M[k][z] = 1;
        }
    }
    if (M[u][v] || M[u][u] || M[v][v])
        M[z][z] = 1;
    else
        M[z][z] = 0; remove_index_matrix(M, n, w);

    printf("Отождествление вершин (матрица) %d и %d выполнено.\n", z + 1, w + 1);
}
//стяг
void contract_edge(int M[MAX_V][MAX_V], int* n, int u, int v)
{
    int k, z, w;
    u--; v--;
    if (u == v) { printf("Ошибка: вершины должны быть различны\n"); return; }
    if (M[u][v] != 1) {
        printf("Ошибка: вершины %d и %d не смежны\n", u + 1, v + 1);
        return;
    }

    z = (u < v) ? u : v;
    w = (u < v) ? v : u;

    for (k = 0; k < *n; k++) {
        if (M[u][k] || M[v][k]) {
            M[z][k] = 1;
            M[k][z] = 1;
        }
    }
    M[z][z] = 0;

    remove_index_matrix(M, n, w);

    printf("Стягивание ребра (матрица) %d-%d выполнено.\n", z + 1, w + 1);
}
//расщ
void split_vertex(int M[MAX_V][MAX_V], int* n, int v)
{
    int i, newV;
    v--;
    if (*n >= MAX_V) { printf("Ошибка: переполнение матрицы\n"); return; }
    newV = *n;

    for (i = 0; i <= *n; i++) {
        M[newV][i] = 0;
        M[i][newV] = 0;
    }

    for (i = 0; i < *n; i++) {
        if (i == v) continue;
        if (M[v][i] == 1) {
            M[newV][i] = 1;
            M[i][newV] = 1;
        }
    }

    if (M[v][v] == 1) {
        M[newV][newV] = 1;
        M[v][newV] = 1;
        M[newV][v] = 1;
    }

    (*n)++;
    printf("Расщепление вершины (матрица) %d выполнено.\n", v + 1);
}

//2.2
// отож
void identify_adj(AdjNode adj[MAX_V], int* n, int u, int v)
{
    int i, k, z, w;
    u--; v--;
    if (u == v) { printf("Ошибка: вершины должны быть различны\n"); return; }

    z = (u < v) ? u : v; //поиск мин
    w = (u < v) ? v : u; // поиск макс

    int has_loop = 0;
    if (has_neighbor(&adj[u], v + 1)) has_loop = 1; // ребро
    else if (has_neighbor(&adj[u], u + 1)) has_loop = 1; //петля
    else if (has_neighbor(&adj[v], v + 1)) has_loop = 1;

    AdjNode new_z;
    new_z.count = 0;

    for (k = 0; k < adj[u].count; k++) {
        int nb = adj[u].neighbors[k] - 1;
        if (nb != v && nb != u) add_neighbor_unique(&new_z, nb + 1);
    }
    for (k = 0; k < adj[v].count; k++) {
        int nb = adj[v].neighbors[k] - 1;
        if (nb != u && nb != v) add_neighbor_unique(&new_z, nb + 1);
    }
    if (has_loop) add_neighbor_unique(&new_z, z + 1);//связь была

    for (i = w; i < *n - 1; i++) adj[i] = adj[i + 1]; //удал
    (*n)--;

    for (i = 0; i < *n; i++) {
        if (i == z) continue;

        for (k = 0; k < adj[i].count; k++) {
            int nb = adj[i].neighbors[k] - 1;
            if (nb == u || nb == v || nb == w) { //если удаляемая
                adj[i].neighbors[k] = z + 1;//замен
            }
            else if (nb > w) { 
                adj[i].neighbors[k]--;
            }
        }
        dedup(&adj[i]);
    }

    adj[z] = new_z;

    for (k = 0; k < adj[z].count; k++) {//уменьш номер сседей >w
        if (adj[z].neighbors[k] - 1 > w) adj[z].neighbors[k]--;
    }

    printf("Отождествление вершин (список) %d и %d выполнено.\n", z + 1, w + 1);
}
//стяг
void contract_adj(AdjNode adj[MAX_V], int* n, int u, int v)
{
    int i, k, z, w;
    u--; v--;
    if (u == v) { printf("Ошибка: вершины должны быть различны\n"); return; }
    if (!has_neighbor(&adj[u], v + 1)) {
        printf("Ошибка: вершины %d и %d не смежны (список).\n", u + 1, v + 1);
        return;
    }

    z = (u < v) ? u : v;
    w = (u < v) ? v : u;

    for (i = 0; i < adj[w].count; i++) {
        int nb = adj[w].neighbors[i] - 1;
        if (nb == z || nb == w) continue;//сама или петля
        if (!add_neighbor_unique(&adj[z], nb + 1)) {
            printf("Ошибка: переполнение списка соседей\n");
            return;
        }
    }

    remove_neighbor(&adj[z], u + 1);
    remove_neighbor(&adj[z], v + 1);
    remove_neighbor(&adj[z], z + 1);

    for (i = 0; i < *n; i++) {
        if (i == w) continue;
        for (k = 0; k < adj[i].count; k++) {
            int nb = adj[i].neighbors[k] - 1;
            if (nb == w) adj[i].neighbors[k] = z + 1;
            else if (nb == u && u != z) adj[i].neighbors[k] = z + 1;
        }
    }

    for (i = 0; i < *n; i++) {
        if (i == w) continue;
        dedup(&adj[i]);
    }

    for (i = w; i < *n - 1; i++) adj[i] = adj[i + 1];
    for (i = 0; i < *n - 1; i++) {
        for (k = 0; k < adj[i].count; k++) {
            if (adj[i].neighbors[k] - 1 > w)
                adj[i].neighbors[k]--;
        }
    }
    (*n)--;

    printf("Стягивание ребра (список) %d-%d выполнено.\n", z + 1, w + 1);
}
//расщ
void split_adj(AdjNode adj[MAX_V], int* n, int v)
{
    int i, newV;
    int had_loop;
    v--;
    if (*n >= MAX_V) { printf("Ошибка: переполнение (список)\n"); return; }
    newV = *n;

    adj[newV].count = 0;
    had_loop = has_neighbor(&adj[v], v + 1); //есть ли петля

    for (i = 0; i < adj[v].count; i++) {
        int nb = adj[v].neighbors[i] - 1;
        if (nb == v) continue;
        if (adj[newV].count >= MAX_V) {
            printf("Ошибка: переполнение списка новой вершины\n");
            return;
        }
        adj[newV].neighbors[adj[newV].count++] = nb + 1;
    }

    for (i = 0; i < adj[newV].count; i++) {
        int nb = adj[newV].neighbors[i] - 1;
        if (!add_neighbor_unique(&adj[nb], newV + 1)) {
            printf("Ошибка: переполнение списка соседей\n");
            return;
        }
    }

    if (had_loop) {
        if (!add_neighbor_unique(&adj[v], newV + 1) ||
            !add_neighbor_unique(&adj[newV], v + 1) ||
            !add_neighbor_unique(&adj[newV], newV + 1)) {//
            printf("Ошибка: переполнение списка соседей\n");
            return;
        }
    }

    (*n)++;
    printf("Расщепление вершины (список) %d выполнено (новая вершина %d).\n",
        v + 1, newV + 1);
}

// 3
void op_union(int M1[MAX_V][MAX_V], int n1, int M2[MAX_V][MAX_V], int n2,
    int R[MAX_V][MAX_V], int* nR)
{
    int i, j, n = (n1 > n2) ? n1 : n2;
    *nR = n;
    for (i = 0; i < n; i++)
        for (j = 0; j < n; j++) {
            int a = (i < n1 && j < n1) ? M1[i][j] : 0;
            int b = (i < n2 && j < n2) ? M2[i][j] : 0;
            R[i][j] = a | b;
        }
}

void op_intersection(int M1[MAX_V][MAX_V], int n1, int M2[MAX_V][MAX_V], int n2,
    int R[MAX_V][MAX_V], int* nR)
{
    int i, j, n = (n1 < n2) ? n1 : n2;
    *nR = n;
    for (i = 0; i < n; i++)
        for (j = 0; j < n; j++) R[i][j] = M1[i][j] & M2[i][j];
}

static int is_isolated(int M[MAX_V][MAX_V], int n, int v)
{
    int j;
    for (j = 0; j < n; j++)
        if (M[v][j] != 0) return 0;
    for (j = 0; j < n; j++)
        if (M[j][v] != 0) return 0;
    return 1;
}

static void remove_isolated_vertices(int M[MAX_V][MAX_V], int* n)
{
    int v, k;
    for (v = 0; v < *n; ) {
        if (is_isolated(M, *n, v)) {
            for (k = v; k < *n - 1; k++)
                memcpy(M[k], M[k + 1], sizeof(M[0]));
            for (k = v; k < *n - 1; k++) {
                int i;
                for (i = 0; i < *n - 1; i++)
                    M[i][k] = M[i][k + 1];
            }
            for (k = 0; k < *n; k++) {
                M[*n - 1][k] = 0;
                M[k][*n - 1] = 0;
            }
            (*n)--;
        }
        else v++;
    }
}

void op_ring_sum(int M1[MAX_V][MAX_V], int n1, int M2[MAX_V][MAX_V], int n2,
    int R[MAX_V][MAX_V], int* nR)
{
    int i, j, n = (n1 > n2) ? n1 : n2;
    *nR = n;
    for (i = 0; i < n; i++)
        for (j = 0; j < n; j++) {
            int a = (i < n1 && j < n1) ? M1[i][j] : 0;
            int b = (i < n2 && j < n2) ? M2[i][j] : 0;
            R[i][j] = a ^ b;
        }
    remove_isolated_vertices(R, nR);
}

// 4
void cartesian_product(int M1[MAX_V][MAX_V], int n1,
    int M2[MAX_V][MAX_V], int n2,
    int R[MAX_V][MAX_V], int* rn)
{
    int i1, j1, i2, j2, a, b;
    if (n1 * n2 > MAX_V) {
        printf("Результат не помещается в матрицу");
        *rn = 0;
        return;
    }
    *rn = n1 * n2;

    for (i1 = 0; i1 < n1; i1++) {
        for (j1 = 0; j1 < n2; j1++) {
            a = i1 * n2 + j1;
            for (i2 = 0; i2 < n1; i2++) {
                for (j2 = 0; j2 < n2; j2++) {
                    b = i2 * n2 + j2;
                    R[a][b] = (i1 == i2 && M2[j1][j2]) ||
                        (j1 == j2 && M1[i1][i2]);
                }
            }
        }
    }
}
void print_cartesian_labels(int n1, int n2)
{
    int i, j;
    printf("Соответствиеиндексов вершинам G1 x G2:\n");
    for (i = 0; i < n1; i++) {
        for (j = 0; j < n2; j++)
            printf("%2d:(%d,%d)  ", i * n2 + j + 1, i + 1, j + 1);
        printf("\n");
    }
    printf("\n");
}

int main(void)
{
    SetConsoleOutputCP(1251);
    SetConsoleCP(1251);
    setlocale(LC_ALL, "Russian");

    int M1[MAX_V][MAX_V], M2[MAX_V][MAX_V], R[MAX_V][MAX_V];
    int U[MAX_V][MAX_V], I[MAX_V][MAX_V], X[MAX_V][MAX_V];
    int n1, n2, rn, nU, nI, nX;
    int choice, u, v, graph_choice;

    AdjNode L1[MAX_V], L2[MAX_V];

    srand((unsigned)time(NULL));

    printf("Граф G1\n");
    n1 = read_int("Введите число вершин графа G1 (от 2 до 20): ", 2, MAX_V);

    printf("\nГраф G2\n");
    n2 = read_int("Введите число вершин графа G2 (от 2 до 20): ", 2, MAX_V);
    printf("\n");

    generate_matrix(M1, n1);
    generate_matrix(M2, n2);

    print_matrix(M1, n1, "M1 (граф G1)");
    print_matrix(M2, n2, "M2 (граф G2)");

    build_adj_list(M1, n1, L1);
    build_adj_list(M2, n2, L2);

    print_adj_list(L1, n1, "L1 (граф G1)");
    print_adj_list(L2, n2, "L2 (граф G2)");

    static int S1[MAX_V][MAX_V], S2[MAX_V][MAX_V];
    int s1 = n1, s2 = n2;
    memcpy(S1, M1, sizeof(S1));
    memcpy(S2, M2, sizeof(S2));
    printf("Задание 2.1 (Матрицы)\n");
    printf("Выберите граф для операции:\n1 - G1\n2 - G2\n");
    graph_choice = read_int("Ваш выбор (1-2): ", 1, 2);

    printf("1 - Отождествление вершин\n2 - Стягивание ребра\n3 - Расщепление вершины\n");
    choice = read_int("Выберите операцию (1-3): ", 1, 3);

    {
        int* current_n = (graph_choice == 1) ? &n1 : &n2;
        int (*current_M)[MAX_V] = (graph_choice == 1) ? M1 : M2;

        if (choice == 1) {
            u = read_int("Введите номер первой вершины: ", 1, *current_n);
            v = read_int("Введите номер второй вершины: ", 1, *current_n);
            identify_vertices(current_M, current_n, u, v);
            print_matrix(current_M, *current_n, "Результат отождествления (матрица)");
        }
        else if (choice == 2) {
            u = read_int("Введите номер первой вершины (должны быть смежны): ", 1, *current_n);
            v = read_int("Введите номер второй вершины: ", 1, *current_n);
            contract_edge(current_M, current_n, u, v);
            print_matrix(current_M, *current_n, "Результат стягивания (матрица)");
        }
        else {
            v = read_int("Введите номер вершины для расщепления: ", 1, *current_n);
            split_vertex(current_M, current_n, v);
            print_matrix(current_M, *current_n, "Результат расщепления (матрица)");
        }
    }

    memcpy(M1, S1, sizeof(S1));
    memcpy(M2, S2, sizeof(S2));
    n1 = s1;
    n2 = s2;
    printf("\nЗадание 2.2 (Списки смежности)\n");
    printf("Выберите граф для операции:\n1 - G1\n2 - G2\n");
    graph_choice = read_int("Ваш выбор (1-2): ", 1, 2);

    printf("1 - Отождествление вершин\n2 - Стягивание ребра\n3 - Расщепление вершины\n");
    choice = read_int("Выберите операцию (1-3): ", 1, 3);

    {
        AdjNode* current_L = (graph_choice == 1) ? L1 : L2;
        int* current_n = (graph_choice == 1) ? &n1 : &n2;

        if (choice == 1) {
            u = read_int("Введите номер первой вершины: ", 1, *current_n);
            v = read_int("Введите номер второй вершины: ", 1, *current_n);
            identify_adj(current_L, current_n, u, v);
            print_adj_list(current_L, *current_n, "Результат отождествления (список)");
        }
        else if (choice == 2) {
            u = read_int("Введите номер первой вершины (должны быть смежны): ", 1, *current_n);
            v = read_int("Введите номер второй вершины: ", 1, *current_n);
            contract_adj(current_L, current_n, u, v);
            print_adj_list(current_L, *current_n, "Результат стягивания (список)");
        }
        else {
            v = read_int("Введите номер вершины для расщепления: ", 1, *current_n);
            split_adj(current_L, current_n, v);
            print_adj_list(current_L, *current_n, "Результат расщепления (список)");
        }
    }

    memcpy(M1, S1, sizeof(S1));
    memcpy(M2, S2, sizeof(S2));
    n1 = s1;
    n2 = s2;
    printf("Задание 3 (Бинарные операции)\n");
    op_union(M1, n1, M2, n2, U, &nU);
    print_matrix(U, nU, "Объединение");

    op_intersection(M1, n1, M2, n2, I, &nI);
    print_matrix(I, nI, "Пересечение");

    op_ring_sum(M1, n1, M2, n2, X, &nX);
    print_matrix(X, nX, "Кольцевая сумма");

    printf("\nЗадание 4 (Декартово произведение)\n");
    cartesian_product(M1, n1, M2, n2, R, &rn);
    print_cartesian_labels(n1, n2);

    if (rn <= MAX_V) {
        print_matrix(R, rn, "Результат G1 x G2");
    }
    else {
        printf("Результат G1 x G2 слишком большой для вывода в консоль (%dx%d).\n", rn, rn);
    }

    return 0;
}