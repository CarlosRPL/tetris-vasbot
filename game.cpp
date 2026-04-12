#include <stdio.h>
#include <vector>
#include <queue>
#include <cstdlib>
#include <ctime>
#include <unistd.h>
using namespace std;
// Forward declarations
void salvar_estado();
void copiar_formato(int dest[4][4], int src[4][4]);
void limpar_peca_do_board();
void escrever_peca_no_board(int valor);
bool colisao(int px, int py, int forma[4][4]);
int  limpar_linhas();
void spawnar_peca();
void rotacionar();
void mover(int dx);
void calcular_melhor_jogada();
#define BL 20
#define BC 10
#define LOOPS_POR_TICK 60
#define TIME 600000
struct Peca {
    int id;
    int formato[4][4];
};

int board[BL][BC] = {0};
vector<Peca> lista_de_pecas;
int buffer = -1;

int peca_x, peca_y;
int peca_formato[4][4];
int peca_id;

int pontuacao = 0;
bool jogo_ativo = true;
int contador_loops = 0;

double evaluate_board(int b[BL][BC]){

    double score = 0;

    int heights[BC] = {0};
    int holes = 0;

    for (int j = 0; j < BC; j++) {
        bool foundBlock = false;
        for (int i = 0; i < BL; i++) {
            if (b[i][j] == 1 && !foundBlock) {
                heights[j] = BL - i;
                foundBlock = true;
            }
            if (foundBlock && b[i][j] == 0)
                holes++;
        }
    }

    int totalHeight = 0;
    for (int j = 0; j < BC; j++) totalHeight += heights[j];
    score -= totalHeight * 5;

    score -= holes * 10;

    int bumpiness = 0;
    for (int j = 0; j < BC - 1; j++)
        bumpiness += abs(heights[j] - heights[j + 1]);
    score -= bumpiness * 3;

    return score;
}

bool colisao_board(int px, int py, int forma[4][4], int b[BL][BC]) {
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            if (forma[i][j]) {
                int nx = px + j, ny = py + i;
                if (nx < 0 || nx >= BC || ny >= BL) return true;
                if (ny >= 0 && b[ny][nx] == 1) return true;
            }
    return false;
}

void rotacionar_forma(int src[4][4], int dst[4][4]) {
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            dst[j][3-i] = src[i][j];
}

void simular_limpar_linhas(int b[BL][BC]) {
    for (int i = BL - 1; i >= 0; i--) {
        bool completa = true;
        for (int j = 0; j < BC; j++)
            if (b[i][j] != 1) { completa = false; break; }
        if (completa) {
            for (int k = i; k > 0; k--)
                for (int j = 0; j < BC; j++)
                    b[k][j] = b[k-1][j];
            for (int j = 0; j < BC; j++) b[0][j] = 0;
            i++;
        }
    }
}

int bot_rot_alvo   = 0;
int bot_x_alvo     = 0;
int bot_rot_feitos = 0;
bool bot_descendo  = false;
int bot_contador   = 0;
#define BOT_VELOCIDADE 4  // frames entre cada ação

void calcular_melhor_jogada() {
    int b[BL][BC];
    for (int i = 0; i < BL; i++)
        for (int j = 0; j < BC; j++)
            b[i][j] = (board[i][j] == 1) ? 1 : 0;

    double melhor_score = -1e18;
    bot_rot_alvo = 0;
    bot_x_alvo   = peca_x;

    int forma_rot[4][4];
    copiar_formato(forma_rot, peca_formato);

    for (int rot = 0; rot < 4; rot++) {
        for (int x = -2; x < BC; x++) {
            if (colisao_board(x, peca_y, forma_rot, b)) continue;

            // simula queda (hard drop)
            int y = peca_y;
            while (!colisao_board(x, y + 1, forma_rot, b)) y++;

            // copia board e coloca a peça
            int b2[BL][BC];
            for (int i = 0; i < BL; i++)
                for (int j = 0; j < BC; j++)
                    b2[i][j] = b[i][j];

            for (int i = 0; i < 4; i++)
                for (int j = 0; j < 4; j++)
                    if (forma_rot[i][j]) {
                        int ny = y + i, nx = x + j;
                        if (ny >= 0 && ny < BL && nx >= 0 && nx < BC)
                            b2[ny][nx] = 1;
                    }

            simular_limpar_linhas(b2);

            double s = evaluate_board(b2);
            if (s > melhor_score) {
                melhor_score   = s;
                bot_rot_alvo   = rot;
                bot_x_alvo     = x;
            }
        }

        // próxima rotação
        int temp[4][4];
        rotacionar_forma(forma_rot, temp);
        copiar_formato(forma_rot, temp);
    }

    bot_rot_feitos = 0;
    bot_descendo   = false;
    bot_contador   = 0;
}

void hard_drop() {
    limpar_peca_do_board();
    while (!colisao(peca_x, peca_y + 1, peca_formato))
        peca_y++;
    escrever_peca_no_board(1);
    salvar_estado();
    int linhas = limpar_linhas();
    int pts[] = {0, 100, 300, 500, 800};
    if (linhas <= 4) pontuacao += pts[linhas];
    spawnar_peca();
    if (colisao(peca_x, peca_y, peca_formato)) {
        jogo_ativo = false;
        bot_descendo = false;
        return;
    }
    escrever_peca_no_board(2);
    calcular_melhor_jogada();  // calcula jogada para a próxima peça
}

void bot_step() {

 // ← sai antes de desenhar
  bot_contador++;
    if (bot_contador < BOT_VELOCIDADE) return;
    bot_contador = 0;

    if (bot_descendo) {
    hard_drop();
        return;
    }

    // 1. rotaciona até chegar na rotação alvo
    if (bot_rot_feitos < bot_rot_alvo) {
        rotacionar();
        bot_rot_feitos++;
        return;
    }

    // 2. move horizontalmente até o x alvo
    if (peca_x < bot_x_alvo) { mover(1);  return; }
    if (peca_x > bot_x_alvo) { mover(-1); return; }

    // 3. está na posição, pode dropar
    bot_descendo = true;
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
    for (int i = 0; i < BL; i++)
        for (int j = 0; j < BC; j++)
            if (board[i][j] == 2)
                board[i][j] = 0;
}

void escrever_peca_no_board(int valor) {
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            if (peca_formato[i][j]) {
                int ny = peca_y + i;
                int nx = peca_x + j;
                if (ny >= 0 && ny < BL && nx >= 0 && nx < BC)
                    board[ny][nx] = valor;
            }
}

bool colisao(int px, int py, int forma[4][4]) {
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            if (forma[i][j]) {
                int nx = px + j;
                int ny = py + i;
                if (nx < 0 || nx >= BC || ny >= BL) return true;
                if (ny >= 0 && board[ny][nx] == 1) return true;
            }
    return false;
}

int limpar_linhas() {
    int linhas_limpas = 0;
    for (int i = BL - 1; i >= 0; i--) {
        bool completa = true;
        for (int j = 0; j < BC; j++)
            if (board[i][j] != 1) { completa = false; break; }
        if (completa) {
            linhas_limpas++;
            for (int k = i; k > 0; k--)
                for (int j = 0; j < BC; j++)
                    board[k][j] = board[k-1][j];
            for (int j = 0; j < BC; j++) board[0][j] = 0;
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
    bot_step();
}

void salvar_estado() {
    FILE* f = fopen("game.log", "a");
    if (!f) return;

    fprintf(f, "=== Frame | Pontuacao: %d ===\n", pontuacao);
    fprintf(f, "+----------+\n");
    for (int i = 0; i < BL; i++) {
        fprintf(f, "|");
        for (int j = 0; j < BC; j++) {
            if      (board[i][j] == 2) fprintf(f, "#");
            else if (board[i][j] == 1) fprintf(f, "X");
            else                       fprintf(f, " ");
        }
        fprintf(f, "|\n");
    }
    fprintf(f, "+----------+\n\n");
    fclose(f);
}

void desenhar() {
    printf("\033[H");
    printf("Pontuacao: %d\n", pontuacao);
    printf("+----------+\n");
    for (int i = 0; i < BL; i++) {
        printf("|");
        for (int j = 0; j < BC; j++) {
            if      (board[i][j] == 2) printf("#");
            else if (board[i][j] == 1) printf("X");
            else                       printf(" ");
        }
        printf("|\n");
    }
    printf("+----------+\n");
}

int main() {
    remove("game.log");
    srand(time(NULL));
    inicializar_pecas();
    configurar_fila();
    spawnar_peca();
    escrever_peca_no_board(2);
    calcular_melhor_jogada();
    printf("\033[2J");

    while (jogo_ativo) {
        loop();
        desenhar();
        usleep(1000000 / TIME);
    }

    printf("Fim de jogo. Pontuacao: %d\n", pontuacao);
    return 0;
}
