#ifndef VITORIA_H
#define VITORIA_H

#include <SDL2/SDL.h>
#include <stdbool.h>

typedef struct
{
    void *formato;
    void *codec;
    void *frame;
    void *frameRGB;
    void *buffer;
    void *escala;
    SDL_Texture *textura;

    SDL_Thread *threadVideo;
    SDL_mutex *mutex;
    SDL_cond *condicao;

    int largura;
    int altura;
    int vencedor;

    Uint32 tempoInicio;
    bool ativo;
    bool mensagemVisivel;
    bool fimVideo;
    bool quadroPronto;
    SDL_atomic_t encerrarThread;

} TelaVitoria;

bool iniciarVitoria(TelaVitoria *vitoria,
                    SDL_Renderer *renderer,
                    int vencedor);

bool atualizarVitoria(TelaVitoria *vitoria,
                      SDL_Renderer *renderer);

void encerrarVitoria(TelaVitoria *vitoria);

#endif
