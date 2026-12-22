#ifndef CONTROLE_H
#define CONTROLE_H
#include "config.h"
#include <stdbool.h>
#include <SDL2/SDL.h>

void inicializarControles(void);
void fecharControles(void);

void atualizarControles(
    SDL_Rect *ball,
    SDL_Rect *paddle1,
    SDL_Rect *paddle2,
    int *paddle1Velocity,
    int *paddle2Velocity,
    bool modoIA, Dificuldade dificuldade
);

#endif
