#include "controle.h"
#include <stdbool.h>
#include "config.h" //configurações de janela

#define DEAD_ZONE 8000

static SDL_Joystick *joystick1 = NULL;
static SDL_Joystick *joystick2 = NULL;

void inicializarControles(void)
{
    SDL_JoystickEventState(SDL_ENABLE);

    int quantidade = SDL_NumJoysticks();

    if (quantidade > 0)
        joystick1 = SDL_JoystickOpen(0);

    if (quantidade > 1)
        joystick2 = SDL_JoystickOpen(1);

    printf("Joysticks encontrados: %d\n", quantidade);
}

void fecharControles(void)
{
    if (joystick1)
        SDL_JoystickClose(joystick1);

    if (joystick2)
        SDL_JoystickClose(joystick2);
}

void atualizarControles(
    SDL_Rect *ball,
    SDL_Rect *paddle1,
    SDL_Rect *paddle2,
    int *paddle1Velocity,
    int *paddle2Velocity,
    bool modoIA,
    Dificuldade dificuldade)
{
    const Uint8 *teclas = SDL_GetKeyboardState(NULL);

    int paddleSpeed = 12;
    int aiSpeed = 10;
    int aiTolerance = 12;

    if (dificuldade == MEDIO)
    {
        paddleSpeed = 16;
        aiSpeed = 14;
        aiTolerance = 8;
    }
    else if (dificuldade == AVANCADO)
    {
        paddleSpeed = 20;
        aiSpeed = 18;
        aiTolerance = 4;
    }

    *paddle1Velocity = 0;
    *paddle2Velocity = 0;

    // Jogador 1: joystick 1
    if (joystick1)
    {
        Sint16 eixo = SDL_JoystickGetAxis(joystick1, 1);

        if (eixo < -DEAD_ZONE)
            *paddle1Velocity = -paddleSpeed;
        else if (eixo > DEAD_ZONE)
            *paddle1Velocity = paddleSpeed;
    }

    // Jogador 1: teclado (W/S)
    if (teclas[SDL_SCANCODE_W])
        *paddle1Velocity = -paddleSpeed;
    else if (teclas[SDL_SCANCODE_S])
        *paddle1Velocity = paddleSpeed;

    if (modoIA)
    {
        // IA - Etapa 1: identifica o centro da bola e da raquete
        int centroBola = ball->y + ball->h / 2;
        int centroRaquete = paddle2->y + paddle2->h / 2;

        // IA - Etapa 2: movimenta com velocidade limitada
        // A tolerância evita pequenos movimentos desnecessários
        if (centroBola < centroRaquete - aiTolerance)
            *paddle2Velocity = -aiSpeed;
        else if (centroBola > centroRaquete + aiTolerance)
            *paddle2Velocity = aiSpeed;
        else
            *paddle2Velocity = 0;
    }
    else
    {
        // Jogador 2: joystick 2
        if (joystick2)
        {
            Sint16 eixo = SDL_JoystickGetAxis(joystick2, 1);

            if (eixo < -DEAD_ZONE)
                *paddle2Velocity = -paddleSpeed;
            else if (eixo > DEAD_ZONE)
                *paddle2Velocity = paddleSpeed;
        }

        // Jogador 2: teclado (setas)
        if (teclas[SDL_SCANCODE_UP])
            *paddle2Velocity = -paddleSpeed;
        else if (teclas[SDL_SCANCODE_DOWN])
            *paddle2Velocity = paddleSpeed;
    }

    // Aplica os movimentos
    paddle1->y += *paddle1Velocity;
    paddle2->y += *paddle2Velocity;

    // Limita o movimento à arena
    if (paddle1->y < PLAYFIELD_MARGIN_TOP)
        paddle1->y = PLAYFIELD_MARGIN_TOP;

    if (paddle1->y > SCREEN_HEIGHT - PLAYFIELD_MARGIN_BOTTOM - paddle1->h + 8)
        paddle1->y = SCREEN_HEIGHT - PLAYFIELD_MARGIN_BOTTOM - paddle1->h + 8;

    if (paddle2->y < PLAYFIELD_MARGIN_TOP)
        paddle2->y = PLAYFIELD_MARGIN_TOP;

    if (paddle2->y > SCREEN_HEIGHT - PLAYFIELD_MARGIN_BOTTOM - paddle2->h + 8)
        paddle2->y = SCREEN_HEIGHT - PLAYFIELD_MARGIN_BOTTOM - paddle2->h + 8;
}