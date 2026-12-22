
#include "intro.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>
#include <errno.h>

void showIntro(SDL_Renderer *renderer)
{
    SDL_Window *janela = SDL_RenderGetWindow(renderer);

    if (janela)
        SDL_HideWindow(janela);

    pid_t processo = fork();

    if (processo == 0)
    {
        execlp(
            "ffplay",
            "ffplay",
            "-autoexit",
            "-fs",
            "-loglevel", "error",
            "assets/images/intro_pong_final.mp4",
            (char *)NULL
        );

        _exit(127);
    }

    if (processo < 0)
    {
        printf("Erro ao iniciar a introdução.\n");
    }
    else
    {
        int status;
        pid_t resultado;

        do
        {
            resultado = waitpid(processo, &status, 0);
        }
        while (resultado < 0 && errno == EINTR);

        if (resultado < 0 || !WIFEXITED(status) ||
            WEXITSTATUS(status) != 0)
            printf("Erro na reprodução da introdução.\n");
    }

    if (janela)
    {
        SDL_ShowWindow(janela);
        SDL_RaiseWindow(janela);
    }
}
