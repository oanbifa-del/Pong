#include "audio.h"
#include <SDL2/SDL_mixer.h>
#include <stdio.h>

// Música de fundo
static Mix_Music *pongMusic = NULL;

// Sons das colisões
static Mix_Chunk *paddle1Sound = NULL; // Nota Dó - raquete 1
static Mix_Chunk *paddle2Sound = NULL; // Nota Ré - raquete 2
static Mix_Chunk *wallSound = NULL;    // Nota Mi - parede
static Mix_Chunk *score1Sound = NULL;
static Mix_Chunk *score2Sound = NULL;

// Estados das configurações de áudio.
static bool soundEffectsEnabled = true;
static bool musicEnabled = true;
static bool resumeMusicWhenEnabled = false;

// Inicializa o sistema de áudio e carrega os arquivos
void initAudio()
{
    if (Mix_OpenAudio(44100,
                      MIX_DEFAULT_FORMAT,
                      2,
                      2048) < 0)
    {
        printf("Erro ao inicializar áudio: %s\n",
               Mix_GetError());
        return;
    }

    // Música de fundo
    pongMusic = Mix_LoadMUS(
        "assets/sounds/pongMusic.mp3");

    // Sons das colisões
    paddle1Sound = Mix_LoadWAV(
        "assets/sounds/xilofonC.wav");

    paddle2Sound = Mix_LoadWAV(
        "assets/sounds/xilofonD.wav");

    wallSound = Mix_LoadWAV(
        "assets/sounds/xilofonE.wav");

    score1Sound = Mix_LoadWAV(
        "assets/sounds/scoreC.wav");

    score2Sound = Mix_LoadWAV(
        "assets/sounds/scoreDm.wav");

    // Verifica carregamento dos arquivos

    if (!pongMusic)
        printf("Erro ao carregar pongMusic.mp3: %s\n",
               Mix_GetError());

    if (!paddle1Sound)
        printf("Erro ao carregar xilofonC.wav: %s\n",
               Mix_GetError());

    if (!paddle2Sound)
        printf("Erro ao carregar xilofonD.wav: %s\n",
               Mix_GetError());

    if (!wallSound)
        printf("Erro ao carregar xilofonE.wav: %s\n",
               Mix_GetError());
    if (!score1Sound)
        printf("Erro ao carregar xilofonE.wav: %s\n",
               Mix_GetError());
    if (!score2Sound)
        printf("Erro ao carregar xilofonE.wav: %s\n",
               Mix_GetError());
}

// Interrompe a música de fundo.
void stopPongMusic(void)
{
    Mix_HaltMusic();
    resumeMusicWhenEnabled = false;
}

// Liga ou desliga os efeitos sonoros.
void setSoundEffectsEnabled(bool enabled)
{
    soundEffectsEnabled = enabled;

    if (!enabled)
        Mix_HaltChannel(-1);
}

// Liga ou desliga a música de fundo.
void setMusicEnabled(bool enabled)
{
    if (musicEnabled == enabled)
        return;

    if (!enabled)
    {
        resumeMusicWhenEnabled = Mix_PlayingMusic() == 1;
        Mix_HaltMusic();
    }
    else if (resumeMusicWhenEnabled && pongMusic)
    {
        Mix_PlayMusic(pongMusic, -1);
        resumeMusicWhenEnabled = false;
    }

    musicEnabled = enabled;
}

void playPongMusic()
{
    if (musicEnabled && pongMusic)
    {
        Mix_PlayMusic(pongMusic, -1);
    }
}

// Toca som da raquete 1 (Dó)
void playPaddle1Sound()
{
    if (soundEffectsEnabled && paddle1Sound)
    {
        Mix_PlayChannel(-1, paddle1Sound, 0);
    }
}

// Toca som da raquete 2 (Ré)
void playPaddle2Sound()
{
    if (soundEffectsEnabled && paddle2Sound)
    {
        Mix_PlayChannel(-1, paddle2Sound, 0);
    }
}

// Toca som da colisão com a parede (Mi)
void playWallSound()
{
    if (soundEffectsEnabled && wallSound)
    {
        Mix_PlayChannel(-1, wallSound, 0);
    }
}

void playScore1Sound()
{
    if (soundEffectsEnabled && score1Sound)
    {
        Mix_PlayChannel(-1, score1Sound, 0);
    }
}

void playScore2Sound()
{
    if (soundEffectsEnabled && score2Sound)
    {
        Mix_PlayChannel(-1, score2Sound, 0);
    }
}

// Libera memória e encerra o áudio
void closeAudio()
{

    if (paddle1Sound)
        Mix_FreeChunk(paddle1Sound);

    if (paddle2Sound)
        Mix_FreeChunk(paddle2Sound);

    if (wallSound)
        Mix_FreeChunk(wallSound);

    if (score1Sound)
        Mix_FreeChunk(score1Sound);

    if (score2Sound)
        Mix_FreeChunk(score2Sound);

    if (pongMusic)
        Mix_FreeMusic(pongMusic);

    Mix_CloseAudio();
}
