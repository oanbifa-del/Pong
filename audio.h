
#ifndef AUDIO_H
#define AUDIO_H

#include <SDL2/SDL_mixer.h>
#include <stdbool.h>

void initAudio(void);
void stopPongMusic(void);

void setSoundEffectsEnabled(bool enabled);
void setMusicEnabled(bool enabled);

void playPaddle1Sound(void);
void playPaddle2Sound(void);
void playWallSound(void);
void playPongMusic(void);
void playScore1Sound(void);
void playScore2Sound(void);

void closeAudio(void);

#endif
