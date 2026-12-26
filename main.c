#include <SDL2/SDL.h>
#include <SDL2/SDL2_gfxPrimitives.h>
#include <stdbool.h>
#include <stdlib.h>
#include <time.h>
#include <SDL2/SDL_ttf.h>
#include "audio.h"
#include "intro.h"
#include "menu.h"
#include <SDL2/SDL_image.h>
#include "controle.h"
#include "vitoria.h"

// Configurações da janela
#include "config.h"

int ballVelX, ballVelY;
// Velocidade da raquete
int paddle1Velocity = 0;
int paddle2Velocity = 0;
// Declaração das Texturas
SDL_Texture *texturaBola = NULL;
SDL_Texture *texturaMoldura = NULL;
SDL_Texture *texturaRaquete = NULL;
SDL_Texture *texturaRaquete2 = NULL;

// =====================================================
//      Funções do jogo
// =====================================================

// Mostra a Introdução
void showIntro(SDL_Renderer *renderer);

// Reinicia a bola no centro da tela e sorteia uma nova direção inicial.
void resetBall(SDL_Rect *ball)
{
    ball->x = SCREEN_WIDTH / 2 - 10;
    ball->y = SCREEN_HEIGHT / 2 - 10;
    ball->w = 22;
    ball->h = 22;

    ballVelX = (rand() % 2) ? 15 : -15;
    ballVelY = (rand() % 7) - 4;
}

// Atualiza toda a lógica do jogo
void updateGame(SDL_Rect *ball,
                SDL_Rect *paddle1,
                SDL_Rect *paddle2,
                int paddle1Velocity,
                int paddle2Velocity,
                Dificuldade dificuldade)
{
    // Move a bola
    ball->x += ballVelX;
    ball->y += ballVelY;

    // Rebote/colisão nas linhas verdes da arena
    if (ball->y <= PLAYFIELD_MARGIN_TOP + 10)
    {
        ballVelY = abs(ballVelY);    // sempre para baixo
        playWallSound();
    }
    else if (ball->y + ball->h >= SCREEN_HEIGHT - PLAYFIELD_MARGIN_BOTTOM - 3)
    {
        ballVelY = -abs(ballVelY);   // sempre para cima
        playWallSound();
    }

    float multiplicadorVelocidade = 1.0f;

    if (dificuldade == MEDIO)
        multiplicadorVelocidade = 1.20f;
    else if (dificuldade == AVANCADO)
        multiplicadorVelocidade = 1.40f;

    // Colisão com as raquetes
    if (SDL_HasIntersection(ball, paddle1))
    {
        playPaddle1Sound();
        ballVelX = abs(ballVelX);    // raquete esquerda: vai para a direita
        

        if (paddle1Velocity != 0)
            ballVelX *= multiplicadorVelocidade;

        ballVelY += paddle1Velocity / 2;
    }

    SDL_Rect paddle2Colisao = *paddle2;
    paddle2Colisao.x -= 9;
    if (SDL_HasIntersection(ball, &paddle2Colisao))
    {
        playPaddle2Sound();
        ballVelX = -abs(ballVelX);   // raquete direita: vai para a esquerda

        if (paddle2Velocity != 0)
            ballVelX *= multiplicadorVelocidade; // altera a velocidade caso a requete esteja se movendo

        ballVelY += paddle2Velocity / 2;
    }
}
// Processa eventos da SDL e o movimento das raquetes
void processInput(bool *running,
                  SDL_Window *window,
                  SDL_Renderer *renderer,
                  bool *fullscreen,
                  SDL_Rect *paddle1,
                  SDL_Rect *paddle2,
                  SDL_Rect *ball,
                  int *score1,
                  int *score2,
                  int *paddle1Velocity,
                  int *paddle2Velocity, bool *paused,
                  bool *modoIA,
                  Dificuldade *dificuldade)
{
    SDL_Event event;

    while (SDL_PollEvent(&event))
    {
        // Fecha o jogo
        if (event.type == SDL_QUIT)
            *running = false;

        // Tecla ESC encerra o jogo
        if (event.type == SDL_KEYDOWN &&
            event.key.keysym.sym == SDLK_ESCAPE)
        {
            *running = false;
        }
        // F1 volta para a tela de preparação
        if (event.type == SDL_KEYDOWN &&
            event.key.keysym.sym == SDLK_F1)
        {
            resetBall(ball);

            *score1 = 0;
            *score2 = 0;

            Mix_HaltMusic(); // para a música do jogo

            *modoIA = showMenu(renderer, dificuldade); // volta para tela de preparação
            playPongMusic();                            // reinicia a música ao voltar ao jogo
        }

        // Espaço pausa/despausa o jogo
        if (event.type == SDL_KEYDOWN &&
            event.key.keysym.sym == SDLK_SPACE)
        {
            *paused = !(*paused);
        }

        // Alterna entre janela e tela cheia
        if (event.type == SDL_KEYDOWN &&
            event.key.keysym.sym == SDLK_F11)
        {
            *fullscreen = !(*fullscreen);

            SDL_SetWindowFullscreen(
                window,
                *fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
        }
    }

    // Atualiza controles
    atualizarControles(
        ball,
        paddle1,
        paddle2,
        paddle1Velocity,
        paddle2Velocity,
        *modoIA, *dificuldade);
}

// Atualiza o placar e verifica o vencedor
int updateScore(SDL_Rect *ball, int *score1, int *score2)
{
    if (ball->x < PLAYFIELD_MARGIN_X)
    {
        (*score2)++;
        playScore2Sound();

        if (*score2 >= MAX_SCORE)
            return 2;

        resetBall(ball);
    }

    if (ball->x + ball->w > SCREEN_WIDTH - PLAYFIELD_MARGIN_X)
    {
        (*score1)++;
        playScore1Sound();

        if (*score1 >= MAX_SCORE)
            return 1;

        resetBall(ball);
    }

    return 0;
}

// Renderiza o PLACAR no Topo da Tela

// Renderiza o placar como um painel de LEDs
#define LED_X 7   // largura de cada célula
#define LED_Y 5   // altura de cada célula

// Cada número é uma matriz 5x7 (1 bit por LED)
static const Uint8 DIGITOS[10][7] = {
    {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E}, {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E},
    {0x0E,0x11,0x01,0x02,0x04,0x08,0x1F}, {0x1F,0x02,0x04,0x02,0x01,0x11,0x0E},
    {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02}, {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E},
    {0x06,0x08,0x10,0x1E,0x11,0x11,0x0E}, {0x1F,0x01,0x02,0x04,0x08,0x08,0x08},
    {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E}, {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C}};

static void acenderLed(SDL_Renderer *r, int x, int y, SDL_Color c)
{
    filledEllipseRGBA(r, x, y, LED_X,       LED_Y,       c.r, c.g, c.b, 25);
    filledEllipseRGBA(r, x, y, LED_X * 0.7, LED_Y * 0.7, c.r, c.g, c.b, 60);
    filledEllipseRGBA(r, x, y, LED_X * 0.4, LED_Y * 0.4, c.r, c.g, c.b, 255);
}

static void desenharDigito(SDL_Renderer *r, int n, int x, int y, SDL_Color c)
{
    for (int lin = 0; lin < 7; lin++)
        for (int col = 0; col < 5; col++)
            if (DIGITOS[n][lin] & (0x10 >> col))
                acenderLed(r, x + col * LED_X, y + lin * LED_Y, c);
}

// Renderiza o placar como um painel de LEDs
void renderScore(SDL_Renderer *renderer, int score1, int score2)
{
    const int colunas = 29, linhas = 9;
    SDL_Rect painel = {SCREEN_WIDTH / 2 - colunas * LED_X / 2, 14,
                       colunas * LED_X, linhas * LED_Y};

    SDL_SetRenderDrawColor(renderer, 10, 10, 15, 255);
    SDL_RenderFillRect(renderer, &painel);

    // centro da primeira célula
    int x0 = painel.x + LED_X / 2, y0 = painel.y + LED_Y / 2;

    // LEDs apagados (quadriculado)
    for (int lin = 0; lin < linhas; lin++)
        for (int col = 0; col < colunas; col++)
            filledEllipseRGBA(renderer, x0 + col * LED_X, y0 + lin * LED_Y,
                              LED_X * 0.35, LED_Y * 0.35, 45, 45, 55, 255);

    SDL_Color azul = {0, 180, 255, 255};
    SDL_Color vermelho = {255, 40, 60, 255};
    SDL_Color laranja = {255, 145, 0, 255};
    int y = y0 + LED_Y;

    desenharDigito(renderer, score1 / 10 % 10, x0 + 1 * LED_X, y, laranja);
    desenharDigito(renderer, score1 % 10, x0 + 7 * LED_X, y, laranja);
    desenharDigito(renderer, score2 / 10 % 10, x0 + 17 * LED_X, y, laranja);
    desenharDigito(renderer, score2 % 10, x0 + 23 * LED_X, y, laranja);

    // Dois pontos centrais
    acenderLed(renderer, x0 + 14 * LED_X, y + 2 * LED_Y, laranja);
    acenderLed(renderer, x0 + 14 * LED_X, y + 4 * LED_Y, laranja);
}

// ---------------------------------------
// Renderiza as raquetes azul e vermelha.
void renderPaddle(SDL_Renderer *renderer, SDL_Rect *paddle)
{
    SDL_Rect destino = *paddle;
    destino.w = destino.h * 0.8;
    destino.x -= (destino.w - paddle->w - 8) / 2;

    if (paddle->x < SCREEN_WIDTH / 2)
        destino.x -= 18;

    SDL_Texture *textura = (paddle->x < SCREEN_WIDTH / 2)
                               ? texturaRaquete
                               : texturaRaquete2;

    SDL_RenderCopy(renderer, textura, NULL, &destino);
}

// Desenha todos os elementos da partida
void renderGame(SDL_Renderer *renderer,
                SDL_Rect *ball,
                SDL_Rect *paddle1,
                SDL_Rect *paddle2,
                int score1,
                int score2)
{
    // Limpa a tela
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);

    // 5. Desenha a moldura por cima
    SDL_Rect destinoMoldura = {
        -22,
        -24,
        SCREEN_WIDTH + 44,
        SCREEN_HEIGHT + 107};

    SDL_RenderCopy(renderer, texturaMoldura, NULL, &destinoMoldura);

    // renderiza as raquetes
    renderPaddle(renderer, paddle1);
    renderPaddle(renderer, paddle2);

    SDL_SetRenderDrawColor(renderer, 80, 185, 85, 132); // Verde neon

    // Desenha as MARGENS superior e inferior

    // Margem superior
    for (int i = 0; i <= 3; i++)
        SDL_RenderDrawLine(renderer,
                           PLAYFIELD_MARGIN_X, PLAYFIELD_MARGIN_TOP + i,
                           SCREEN_WIDTH - PLAYFIELD_MARGIN_X - 1, PLAYFIELD_MARGIN_TOP + i);

    // Margem inferior
    for (int i = 0; i <= 3; i++)
        SDL_RenderDrawLine(renderer,
                           PLAYFIELD_MARGIN_X, SCREEN_HEIGHT - PLAYFIELD_MARGIN_BOTTOM + i,
                           SCREEN_WIDTH - PLAYFIELD_MARGIN_X - 2, SCREEN_HEIGHT - PLAYFIELD_MARGIN_BOTTOM + i);

    // Bordas Laterais Vermelhas
    SDL_Rect bordaEsquerda = {
        PLAYFIELD_MARGIN_X,
        PLAYFIELD_MARGIN_TOP + 1.1,
        9,
        SCREEN_HEIGHT - PLAYFIELD_MARGIN_TOP - PLAYFIELD_MARGIN_BOTTOM + 2};

    SDL_Rect bordaDireita = {
        SCREEN_WIDTH - PLAYFIELD_MARGIN_X - 10,
        PLAYFIELD_MARGIN_TOP + 1.1,
        9,
        SCREEN_HEIGHT - PLAYFIELD_MARGIN_TOP - PLAYFIELD_MARGIN_BOTTOM + 2};

    // Linha central verde transparente
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 40, 250, 30, 80);

    SDL_Rect linhaCentral = {
        SCREEN_WIDTH / 2 - 4,
        PLAYFIELD_MARGIN_TOP + 4,
        9,
        SCREEN_HEIGHT - PLAYFIELD_MARGIN_TOP - PLAYFIELD_MARGIN_BOTTOM - 4};

    SDL_RenderFillRect(renderer, &linhaCentral);

    SDL_Rect destinoBola = {
        ball->x - 3,
        ball->y - 3,
        ball->w + 4,
        ball->h + 4};

    SDL_RenderCopy(renderer, texturaBola, NULL, &destinoBola); // renderiza a BOLA
    SDL_SetRenderDrawColor(renderer, 255, 0, 80, 170);
    SDL_RenderFillRect(renderer, &bordaEsquerda); // BORDAS
    SDL_RenderFillRect(renderer, &bordaDireita);
    renderScore(renderer, score1, score2);

    // Atualiza a tela
    SDL_RenderPresent(renderer);
}

// =====================================================
//          Função MAIN() - Programa Principal
// =====================================================
int main()
{
    srand(time(NULL));
    bool fullscreen = false;
    bool paused = false;
    bool modoIA = true;
    Dificuldade dificuldade = FACIL;

    // Inicializa a SDL
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK) != 0)
    {
        printf("Erro ao inicializar SDL: %s\n", SDL_GetError());
        return 1;
    }

    inicializarControles();

    // Incializa imagem do logo
    if (!(IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG))
    {
        printf("Erro ao inicializar SDL_image: %s\n", IMG_GetError());
        return 1;
    }

    // Inicia o audio
    initAudio();
    // Inicializa o TTF
    if (TTF_Init() == -1)
    {
        printf("Erro ao inicializar SDL_ttf: %s\n", TTF_GetError());
        return 1;
    }

    // Cria a janela
    SDL_Window *window = SDL_CreateWindow(
        "Pong",
        SDL_WINDOWPOS_CENTERED,
        0,
        SCREEN_WIDTH,
        SCREEN_HEIGHT,
        SDL_WINDOW_SHOWN | SDL_WINDOW_FULLSCREEN);

    SDL_ShowCursor(SDL_DISABLE); // Oculta o MOUSE

    // Cria o renderizador
    SDL_Renderer *renderer = SDL_CreateRenderer(
        window,
        -1,
        SDL_RENDERER_ACCELERATED |
            SDL_RENDERER_PRESENTVSYNC);

    // Carrega a bola
    SDL_Surface *superficieBola = IMG_Load("assets/images/bola.png");

    if (!superficieBola)
    {
        printf("Erro ao carregar bola: %s\n", IMG_GetError());
        return 1;
    }

    texturaBola = SDL_CreateTextureFromSurface(renderer, superficieBola);
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "2");
    SDL_FreeSurface(superficieBola);
    //..............................................
    // Carrega a Moldura
    SDL_Surface *superficieMoldura = IMG_Load("assets/images/moldura_tubos.png");

    if (!superficieMoldura)
    {
        printf("Erro ao carregar moldura: %s\n", IMG_GetError());
        return 1;
    }

    texturaMoldura = SDL_CreateTextureFromSurface(renderer, superficieMoldura);
    SDL_FreeSurface(superficieMoldura);

    // Carrega as RAQUETES 1 e 2
    SDL_Surface *superficieRaquete = IMG_Load("assets/images/raquete.png");

    if (!superficieRaquete)
    {
        printf("Erro ao carregar raquete: %s\n", IMG_GetError());
        return 1;
    }

    texturaRaquete = SDL_CreateTextureFromSurface(renderer, superficieRaquete);
    SDL_FreeSurface(superficieRaquete);
    // Raquete2 --------------------------
    SDL_Surface *superficieRaquete2 =
        IMG_Load("assets/images/raquete2.png");

    if (!superficieRaquete2)
    {
        printf("Erro ao carregar raquete2: %s\n", IMG_GetError());
        return 1;
    }

    texturaRaquete2 = SDL_CreateTextureFromSurface(renderer, superficieRaquete2);
    SDL_FreeSurface(superficieRaquete2);

    // Mostra a Intro com áudio incorporado ao vídeo
    showIntro(renderer);

    // Mostra o Menu
    modoIA = showMenu(renderer, &dificuldade);

    // Objetos do jogo
    SDL_Rect paddle1 = {
        PLAYFIELD_MARGIN_X + 40,
        SCREEN_HEIGHT / 2 - 50,
        20,
        100};

    SDL_Rect paddle2 = {
        SCREEN_WIDTH - PLAYFIELD_MARGIN_X - 50,
        SCREEN_HEIGHT / 2 - 50,
        20,
        100};

    SDL_Rect ball;

    // Placares
    int score1 = 0;
    int score2 = 0;

    resetBall(&ball);

    bool running = true;

    playPongMusic();

    // =================================================
    // Loop principal
    // =================================================
    int vencedor = 0;
    TelaVitoria telaVitoria = {0};
    while (running)
    {
        if (vencedor == 0)
        {
            processInput(&running, window, renderer, &fullscreen,
                         &paddle1, &paddle2, &ball, &score1, &score2,
                         &paddle1Velocity, &paddle2Velocity, &paused, &modoIA, &dificuldade);

            if (!paused)
            {
                updateGame(&ball, &paddle1, &paddle2,
                           paddle1Velocity, paddle2Velocity, dificuldade);

                vencedor = updateScore(&ball, &score1, &score2);

                if (vencedor != 0)
                    paused = true;
            }

            renderGame(renderer, &ball, &paddle1, &paddle2, score1, score2);
        }
        else
        {
            // Inicia a reprodução apenas uma vez.
            if (!telaVitoria.ativo)
            {
                stopPongMusic();
                if (!iniciarVitoria(&telaVitoria, renderer, vencedor))
                {
                    printf("Erro ao iniciar a tela de vitória.\n");
                    running = false;
                }
            }

            SDL_Event evento;

            while (SDL_PollEvent(&evento))
            {
                if (evento.type == SDL_QUIT)
                    running = false;

                if (evento.type == SDL_KEYDOWN)
                {
                    encerrarVitoria(&telaVitoria);
                    vencedor = 0;
                    score1 = 0;
                    score2 = 0;
                    paused = false;

                    paddle1.y = SCREEN_HEIGHT / 2 - 50;
                    paddle2.y = SCREEN_HEIGHT / 2 - 50;

                    resetBall(&ball);

                    modoIA = showMenu(renderer, &dificuldade);
                    playPongMusic(); // nova partida
                    break;
                }
            }

            // Atualiza o vídeo e verifica se terminou.
            if (vencedor != 0 && telaVitoria.ativo)
            {
                if (!atualizarVitoria(&telaVitoria, renderer))
                {
                    encerrarVitoria(&telaVitoria);
                    vencedor = 0;
                    score1 = 0;
                    score2 = 0;
                    paused = false;

                    paddle1.y = SCREEN_HEIGHT / 2 - 50;
                    paddle2.y = SCREEN_HEIGHT / 2 - 50;

                    resetBall(&ball);

                    modoIA = showMenu(renderer, &dificuldade);
                    playPongMusic(); // nova partida
                }
            }
        }

        SDL_Delay(1000 / 60);
    }

    // Liberação dos recursos
    if (telaVitoria.ativo)          // caso saia durante o vídeo
        encerrarVitoria(&telaVitoria);

    SDL_DestroyTexture(texturaBola);
    SDL_DestroyTexture(texturaMoldura);
    SDL_DestroyTexture(texturaRaquete);
    SDL_DestroyTexture(texturaRaquete2);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);

    fecharControles();
    closeAudio();
    TTF_Quit();
    IMG_Quit();
    SDL_Quit();
    return 0;
}
