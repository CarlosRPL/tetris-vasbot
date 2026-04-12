#include <stdio.h>
#include <vector>
#include <queue>
#include <cstdlib>
#include <ctime>
#include <unistd.h>
using namespace std;

#define BOARD_LINHAS 20
#define BOARD_COLUNAS 10
#define LOOPS_POR_TICK 60
#define TIME 6000
struct Peca {
    int id;
    int formato[4][4];
};

int board[BOARD_LINHAS][BOARD_COLUNAS] = {0};
vector<Peca> lista_de_pecas;
int buffer = -1;

int peca_x, peca_y;
int peca_formato[4][4];
int peca_id;

int pontuacao = 0;
bool jogo_ativo = true;
int contador_loops = 0;

double evaluate_board(int b[BOARD_LINHAS][BOARD_COLUNAS]){

double boardvalue[BOARD_LINHAS][BOARD_COLUNAS] = {0}
        for (int i=0;i:)


return boardvalue
}

void inicializar_pecas() {
    lista_de_pecas = {
        {0, {
            {0,0,0,0},
            {1,1,1,1},
            {0,0,0,0},
            {0,0,0,0}
        }},
        {1, {
            {0,1,1,0},
            {0,1,1,0},
            {0,0,0,0},
            {0,0,0,0}
        }},
        {2, {
            {0,1,0,0},
            {1,1,1,0},
            {0,0,0,0},
            {0,0,0,0}
        }},
        {3, {
            {0,1,1,0},
            {1,1,0,0},
            {0,0,0,0},
            {0,0,0,0}
        }},
        {4, {
            {1,1,0,0},
            {0,1,1,0},
            {0,0,0,0},
            {0,0,0,0}
        }},
        {5, {
            {1,0,0,0},
            {1,1,1,0},
            {0,0,0,0},
            {0,0,0,0}
        }},
        {6, {
            {0,0,1,0},
            {1,1,1,0},
            {0,0,0,0},
            {0,0,0,0}
        }}
    };
}

queue<int> sequencia;

void configurar_fila() {
    while ((int)sequencia.size() <= 7) {
        vector<int> saco = {0, 1, 2, 3, 4, 5, 6};
        for (int i = 6; i > 0; i--) {
            int j = rand() % (i + 1);
            int tmp = saco[i];
            saco[i] = saco[j];
            saco[j] = tmp;
        }
        for (int id : saco) sequencia.push(id);
    }
}

void copiar_formato(int dest[4][4], int src[4][4]) {
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            dest[i][j] = src[i][j];
}

void limpar_peca_do_board() {
    for (int i = 0; i < BOARD_LINHAS; i++)
        for (int j = 0; j < BOARD_COLUNAS; j++)
            if (board[i][j] == 2)
                board[i][j] = 0;
}

void escrever_peca_no_board(int valor) {
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            if (peca_formato[i][j]) {
                int ny = peca_y + i;
                int nx = peca_x + j;
                if (ny >= 0 && ny < BOARD_LINHAS && nx >= 0 && nx < BOARD_COLUNAS)
                    board[ny][nx] = valor;
            }
}

bool colisao(int px, int py, int forma[4][4]) {
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            if (forma[i][j]) {
                int nx = px + j;
                int ny = py + i;
                if (nx < 0 || nx >= BOARD_COLUNAS || ny >= BOARD_LINHAS) return true;
                if (ny >= 0 && board[ny][nx] == 1) return true;
            }
    return false;
}

int limpar_linhas() {
    int linhas_limpas = 0;
    for (int i = BOARD_LINHAS - 1; i >= 0; i--) {
        bool completa = true;
        for (int j = 0; j < BOARD_COLUNAS; j++)
            if (board[i][j] != 1) { completa = false; break; }
        if (completa) {
            linhas_limpas++;
            for (int k = i; k > 0; k--)
                for (int j = 0; j < BOARD_COLUNAS; j++)
                    board[k][j] = board[k-1][j];
            for (int j = 0; j < BOARD_COLUNAS; j++) board[0][j] = 0;
            i++;
        }
    }
    return linhas_limpas;
}

void spawnar_peca() {
    configurar_fila();
    peca_id = sequencia.front();
    sequencia.pop();
    copiar_formato(peca_formato, lista_de_pecas[peca_id].formato);
    peca_x = 3;
    peca_y = 0;
}

void rotacionar() {
    int temp[4][4];
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            temp[j][3-i] = peca_formato[i][j];

    limpar_peca_do_board();
    if (!colisao(peca_x, peca_y, temp))
        copiar_formato(peca_formato, temp);
    escrever_peca_no_board(2);
}

void mover(int dx) {
    limpar_peca_do_board();
    if (!colisao(peca_x + dx, peca_y, peca_formato))
        peca_x += dx;
    escrever_peca_no_board(2);
}

void tick() {
    limpar_peca_do_board();

    if (!colisao(peca_x, peca_y + 1, peca_formato)) {
        peca_y++;
        escrever_peca_no_board(2);
    } else {
        escrever_peca_no_board(1);

        int linhas = limpar_linhas();
        int pts[] = {0, 100, 300, 500, 800};
        if (linhas <= 4) pontuacao += pts[linhas];

        spawnar_peca();
        if (colisao(peca_x, peca_y, peca_formato)) {
            jogo_ativo = false;
            return;
        }
        escrever_peca_no_board(2);
    }
}

void loop() {
    if (!jogo_ativo) return;

    contador_loops++;
    if (contador_loops >= LOOPS_POR_TICK) {
        contador_loops = 0;
        tick();
    }
}

void desenhar() {
    printf("\033[H");
    printf("Pontuacao: %d\n", pontuacao);
    printf("+----------+\n");
    for (int i = 0; i < BOARD_LINHAS; i++) {
        printf("|");
        for (int j = 0; j < BOARD_COLUNAS; j++) {
            if      (board[i][j] == 2) printf("#");
            else if (board[i][j] == 1) printf("X");
            else                       printf(" ");
        }
        printf("|\n");
    }
    printf("+----------+\n");
}

int main() {
    srand(time(NULL));
    inicializar_pecas();
    configurar_fila();
    spawnar_peca();
    escrever_peca_no_board(2);
    printf("\033[2J");

    while (jogo_ativo) {
        loop();
        desenhar();
        usleep(1000000 / TIME);
    }

    printf("Fim de jogo. Pontuacao: %d\n", pontuacao);
    return 0;
}
