#include "menu.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <stdbool.h>
#include <stdio.h>
#include "audio.h"

// Desenha um texto na tela
void drawText(SDL_Renderer *renderer,
              TTF_Font *font,
              const char *texto,
              int x,
              int y,
              SDL_Color cor)
{
    SDL_Surface *surface =
        TTF_RenderUTF8_Blended(font, texto, cor);

    if (!surface)
    {
        printf("Erro ao criar texto: %s\n", TTF_GetError());
        return;
    }

    SDL_Texture *texture =
        SDL_CreateTextureFromSurface(renderer, surface);

    SDL_Rect destino;

    destino.x = x;
    destino.y = y;
    destino.w = surface->w;
    destino.h = surface->h;

    SDL_RenderCopy(renderer, texture, NULL, &destino);

    SDL_DestroyTexture(texture);
    SDL_FreeSurface(surface);
}

// Desenha um retângulo ao redor da opção selecionada.
void drawSelectionRect(SDL_Renderer *renderer,
                       TTF_Font *font,
                       const char *texto,
                       int x, int y,
                       SDL_Color cor)
{
    int largura, altura;

    if (TTF_SizeUTF8(font, texto, &largura, &altura) != 0)
        return;

    SDL_Rect borda = {
        x - 20,
        y - 10,
        largura + 36,
        altura + 20};

    // Faz o retângulo piscar a cada 400 milissegundos.
    Uint32 tempo = SDL_GetTicks();

    if ((tempo / 400) % 2 == 0)
    {
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

        SDL_SetRenderDrawColor(renderer, 200, 80, 100, 90);
        SDL_RenderFillRect(renderer, &borda);
    }
}

// Tela de preparação/menu antes do jogo ------------------

bool showMenu(SDL_Renderer *renderer, Dificuldade *dificuldade)
{
    TTF_Font *fontTitulo = TTF_OpenFont(
        "assets/fonts/Orbitron-Bold.ttf", 110);

    TTF_Font *fontTexto = TTF_OpenFont(
        "assets/fonts/Orbitron-Bold.ttf", 32);

    TTF_Font *fontPequeno = TTF_OpenFont(
        "assets/fonts/Orbitron-Bold.ttf", 20);

    if (!fontTitulo || !fontTexto || !fontPequeno)
    {
        printf("Erro ao carregar fonte do menu: %s\n", TTF_GetError());

        if (fontTitulo)
            TTF_CloseFont(fontTitulo);
        if (fontTexto)
            TTF_CloseFont(fontTexto);
        if (fontPequeno)
            TTF_CloseFont(fontPequeno);

        return true;
    }

    bool esperando = true;
    bool sair = false;
    bool modoIA = true;
    bool emOpcoes = false;

    int opcaoSelecionada = 0;
    int linhaSelecionada = 0;

    // Valores confirmados.
    int dificuldadeAtual = FACIL;
    bool efeitosAtivos = true;
    bool musicaAtiva = true;

    // Valores temporários.
    int dificuldadeTemp = dificuldadeAtual;
    bool efeitosTemp = efeitosAtivos;
    bool musicaTemp = musicaAtiva;

    *dificuldade = FACIL;

    SDL_Event event;

    SDL_Color laranja = {255, 165, 0, 255};
    SDL_Color verde = {57, 255, 20, 255};
    SDL_Color azul = {0, 180, 255, 255};
    SDL_Color vermelho = {255, 0, 10, 255};
    SDL_Color branco = {255, 255, 255, 255};

    while (esperando)
    {
        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_QUIT)
            {
                sair = true;
                esperando = false;
            }

            if (event.type == SDL_KEYDOWN)
            {
                SDL_Keycode tecla = event.key.keysym.sym;

                if (emOpcoes)
                {
                    // Navegação entre as três linhas.
                    if (tecla == SDLK_UP)
                        linhaSelecionada = (linhaSelecionada + 2) % 3;

                    if (tecla == SDLK_DOWN)
                        linhaSelecionada = (linhaSelecionada + 1) % 3;

                    // Navegação horizontal entre os valores.
                    if (tecla == SDLK_LEFT || tecla == SDLK_RIGHT)
                    {
                        int direcao = (tecla == SDLK_RIGHT) ? 1 : -1;

                        if (linhaSelecionada == 0)
                        {
                            dificuldadeTemp =
                                (dificuldadeTemp + direcao + 3) % 3;
                        }
                        else if (linhaSelecionada == 1)
                        {
                            efeitosTemp = !efeitosTemp;
                        }
                        else
                        {
                            musicaTemp = !musicaTemp;
                        }
                    }

                    // Confirma somente a linha selecionada.
                    if (tecla == SDLK_RETURN)
                    {
                        if (linhaSelecionada == 0)
                        {
                            dificuldadeAtual = dificuldadeTemp;
                            *dificuldade = (Dificuldade)dificuldadeAtual;
                        }
                        else if (linhaSelecionada == 1)
                        {
                            efeitosAtivos = efeitosTemp;
                            setSoundEffectsEnabled(efeitosAtivos);
                        }
                        else
                        {
                            musicaAtiva = musicaTemp;
                            setMusicEnabled(musicaAtiva);
                        }
                    }

                    // Descarta alterações não confirmadas.
                    if (tecla == SDLK_ESCAPE)
                    {
                        dificuldadeTemp = dificuldadeAtual;
                        efeitosTemp = efeitosAtivos;
                        musicaTemp = musicaAtiva;

                        emOpcoes = false;
                    }
                }
                else
                {
                    if (tecla == SDLK_ESCAPE)
                    {
                        sair = true;
                        esperando = false;
                    }

                    if (tecla == SDLK_UP)
                        opcaoSelecionada = (opcaoSelecionada + 2) % 3;

                    if (tecla == SDLK_DOWN)
                        opcaoSelecionada = (opcaoSelecionada + 1) % 3;

                    if (tecla == SDLK_RETURN)
                    {
                        if (opcaoSelecionada == 0)
                        {
                            modoIA = true;
                            esperando = false;
                        }
                        else if (opcaoSelecionada == 1)
                        {
                            modoIA = false;
                            esperando = false;
                        }
                        else
                        {
                            emOpcoes = true;
                            linhaSelecionada = 0;
                        }
                    }
                }
            }
        }

        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        drawText(renderer, fontTitulo, "-= PONG 2026 =-",
                 SCREEN_WIDTH / 2 - 530, 100, laranja);

        if (!emOpcoes)
        {
            drawText(renderer, fontTexto, "SELECIONE O MODO DE JOGO",
                     SCREEN_WIDTH / 2 - 300, 330, laranja);

            if (opcaoSelecionada == 0)
                drawSelectionRect(renderer, fontTexto,
                                  "1 JOGADOR X I. ARTIFICIAL",
                                  SCREEN_WIDTH / 2 - 300, 470, verde);

            drawText(renderer, fontTexto,
                     "1 JOGADOR X I. ARTIFICIAL",
                     SCREEN_WIDTH / 2 - 300, 470,
                     opcaoSelecionada == 0 ? verde : azul);

            if (opcaoSelecionada == 1)
                drawSelectionRect(renderer, fontTexto,
                                  "2 JOGADORES",
                                  SCREEN_WIDTH / 2 - 300, 570, verde);

            drawText(renderer, fontTexto,
                     "2 JOGADORES",
                     SCREEN_WIDTH / 2 - 300, 570,
                     opcaoSelecionada == 1 ? verde : azul);

            if (opcaoSelecionada == 2)
                drawSelectionRect(renderer, fontTexto,
                                  "CONFIGURAÇÕES",
                                  SCREEN_WIDTH / 2 - 300, 670, verde);

            drawText(renderer, fontTexto,
                     "CONFIGURAÇÕES",
                     SCREEN_WIDTH / 2 - 300, 670,
                     opcaoSelecionada == 2 ? verde : azul);

            drawText(renderer, fontPequeno,
                     "SETAS - SELECIONAR",
                     SCREEN_WIDTH / 2 - 300, 800, azul);

            drawText(renderer, fontPequeno,
                     "ENTER - CONFIRMAR",
                     SCREEN_WIDTH / 2 - 300, 850, vermelho);

            drawText(renderer, fontPequeno,
                     "ESC - SAIR",
                     SCREEN_WIDTH / 2 - 300, 900, vermelho);
            // Comandos da partida (coluna à direita)
            drawText(renderer, fontPequeno,
                     "DURANTE A PARTIDA:",
                     SCREEN_WIDTH / 2 + 100, 800, laranja);

            drawText(renderer, fontPequeno,
                     "F1 - VOLTAR AO MENU",
                     SCREEN_WIDTH / 2 + 100, 840, azul);

            drawText(renderer, fontPequeno,
                     "BARRA DE ESPAÇO - PAUSAR",
                     SCREEN_WIDTH / 2 + 100, 870, azul);

            drawText(renderer, fontPequeno,
                     "ESC - SAIR DO JOGO",
                     SCREEN_WIDTH / 2 + 100, 900, vermelho);
        }
        else
        {
            drawText(renderer, fontTexto, "CONFIGURAÇÕES",
                     SCREEN_WIDTH / 2 - 180, 330, laranja);

            // Linha 1: dificuldade.
            drawText(renderer, fontTexto,
                     "NÍVEL DE DIFICULDADE:",
                     180, 460, laranja);

            if (linhaSelecionada == 0)
            {
                const char *opcoes[] = {"FÁCIL", "MÉDIO", "DIFÍCIL"};
                int posicoes[] = {1120, 1280, 1440};

                drawSelectionRect(renderer, fontTexto,
                                  opcoes[dificuldadeTemp],
                                  posicoes[dificuldadeTemp], 460, verde);
            }

            drawText(renderer, fontTexto, "FÁCIL",
                     1120, 460,
                     (linhaSelecionada == 0 && dificuldadeTemp == 0 &&
                      dificuldadeAtual != 0)
                         ? verde
                     : dificuldadeAtual == 0 ? branco
                                             : azul);

            drawText(renderer, fontTexto, "MÉDIO",
                     1280, 460,
                     (linhaSelecionada == 0 && dificuldadeTemp == 1 &&
                      dificuldadeAtual != 1)
                         ? verde
                     : dificuldadeAtual == 1 ? branco
                                             : azul);

            drawText(renderer, fontTexto, "DIFÍCIL",
                     1440, 460,
                     (linhaSelecionada == 0 && dificuldadeTemp == 2 &&
                      dificuldadeAtual != 2)
                         ? verde
                     : dificuldadeAtual == 2 ? branco
                                             : azul);
            // Linha 2: efeitos sonoros.
            drawText(renderer, fontTexto,
                     "EFEITOS SONOROS:",
                     180, 570, laranja);

            if (linhaSelecionada == 1)
                drawSelectionRect(renderer, fontTexto,
                                  efeitosTemp ? "ON" : "OFF",
                                  efeitosTemp ? 1120 : 1280, 570, verde);

            drawText(renderer, fontTexto, "ON",
                     1120, 570,
                     (linhaSelecionada == 1 && efeitosTemp && !efeitosAtivos)
                         ? verde
                     : efeitosAtivos ? branco
                                     : azul);

            drawText(renderer, fontTexto, "OFF",
                     1280, 570,
                     (linhaSelecionada == 1 && !efeitosTemp && efeitosAtivos)
                         ? verde
                     : !efeitosAtivos ? branco
                                      : azul);

            // Linha 3: música.
            drawText(renderer, fontTexto,
                     "MÚSICA:",
                     180, 680, laranja);

            if (linhaSelecionada == 2)
                drawSelectionRect(renderer, fontTexto,
                                  musicaTemp ? "ON" : "OFF",
                                  musicaTemp ? 1120 : 1280, 680, verde);

            drawText(renderer, fontTexto, "ON",
                     1120, 680,
                     (linhaSelecionada == 2 && musicaTemp && !musicaAtiva)
                         ? verde
                     : musicaAtiva ? branco
                                   : azul);

            drawText(renderer, fontTexto, "OFF",
                     1280, 680,
                     (linhaSelecionada == 2 && !musicaTemp && musicaAtiva)
                         ? verde
                     : !musicaAtiva ? branco
                                    : azul);

            drawText(renderer, fontPequeno,
                     "SETAS - NAVEGAR / ALTERAR",
                     SCREEN_WIDTH / 2 - 300, 800, azul);

            drawText(renderer, fontPequeno,
                     "ENTER - CONFIRMAR",
                     SCREEN_WIDTH / 2 - 300, 840, verde);

            drawText(renderer, fontPequeno,
                     "ESC - VOLTAR",
                     SCREEN_WIDTH / 2 - 300, 880, vermelho);
        }

        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }

    if (sair)
    {
        SDL_Event eventoSair = {.type = SDL_QUIT};
        SDL_PushEvent(&eventoSair);
    }
    TTF_CloseFont(fontTitulo);
    TTF_CloseFont(fontTexto);
    TTF_CloseFont(fontPequeno);

    return modoIA;
}

/*
void showMenu(SDL_Renderer *renderer)
{
    TTF_Font *fontTitulo =
        TTF_OpenFont(
            "assets/fonts/Orbitron-Bold.ttf",
            70
        );

    TTF_Font *fontTexto =
        TTF_OpenFont(
            "assets/fonts/Orbitron-Bold.ttf",
            40
        );

    TTF_Font *fontTextoPequeno = TTF_OpenFont(
        "assets/fonts/Orbitron-Bold.ttf",
        35
    );

    if (!fontTitulo || !fontTexto)
    {
        printf("Erro ao carregar fonte do menu: %s\n",
               TTF_GetError());
        return;
    }

    bool esperando = true;

    SDL_Event event;

    while (esperando)
    {

        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_QUIT)
            {
                esperando = false;
            }

            if (event.type == SDL_KEYDOWN &&
                event.key.keysym.sym == SDLK_RETURN)
            {
                esperando = false;
            }
        }

        // Fundo preto
        SDL_SetRenderDrawColor(
            renderer,
            0,
            0,
            0,
            255
        );

        SDL_RenderClear(renderer);

        // Cores da identidade visual
        SDL_Color laranja =
            {255, 165, 0, 255};

        SDL_Color verde =
            {57, 255, 20, 255};

        SDL_Color azul =
            {0, 180, 255, 255};

        SDL_Color vermelho =
            {255, 0, 10, 255};

        // Título
        drawText(
            renderer,
            fontTitulo,
            "-= PREPARE-SE =-",
            SCREEN_WIDTH/2 - 376,
            80,
            laranja
        );

        // Jogador 1
        drawText(
            renderer,
            fontTexto,
            "JOGADOR 1",
            350,
            280,
            verde
        );

        drawText(
            renderer,
            fontTexto,
            "W  -  SUBIR",
            350,
            385,
            azul
        );

        drawText(
            renderer,
            fontTexto,
            "S  -  DESCER",
            350,
            470,
            azul
        );

        // Jogador 2
        drawText(
            renderer,
            fontTexto,
            "JOGADOR 2",
            1280,
            280,
            verde
        );

        drawText(
            renderer,
            fontTexto,
            "UP    -  SUBIR",
            1220,
            385,
            azul
        );

        drawText(
            renderer,
            fontTexto,
            "DOWN  -  DESCER",
            1220,
            470,
            azul
        );
        drawText(
            renderer,
            fontTexto,
            "ESC - Sair",
            350,
            590,
            laranja
        );
        drawText(
            renderer,
            fontTexto,
            "F1 - Reset",
            350,
            660,
            laranja
        );
        drawText(
            renderer,
            fontTexto,
            "SPACE - Pausar",
            350,
            730,
            laranja
        );

        // Texto piscante do ENTER
        Uint32 tempo =
            SDL_GetTicks();

        if ((tempo / 500) % 2 == 0)
        {
            drawText(
                renderer,
                fontTextoPequeno,
                "PRESSIONE ENTER PARA COMECAR...",
                SCREEN_WIDTH/2 - 384,
                850,
                vermelho
            );
        }

        SDL_RenderPresent(renderer);

        SDL_Delay(16);
    }

    TTF_CloseFont(fontTitulo);
    TTF_CloseFont(fontTexto);
}
*/
