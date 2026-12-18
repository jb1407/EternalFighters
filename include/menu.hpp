#ifndef MENU_HPP
#define MENU_HPP

#include "raylib.h"

class AudioManager;

// Estados de las pantallas del juego y el menú principal
typedef enum {
    SCREEN_MAIN_MENU = 0,
    SCREEN_MODE_SELECT,
    SCREEN_DIFFICULTY_SELECT,
    SCREEN_STAGE_MUSIC_SELECT,
    SCREEN_INSTRUCTIONS,
    SCREEN_SETTINGS,
    SCREEN_LOADING,
    SCREEN_GAME_PLAYING
} GameScreen;

// Declaración de las funciones públicas del menú (compatibles con llamadas previas)
void ActualizarMenu(GameScreen *currentScreen, int *selectedDifficulty, bool *esDosJugadores);
void ActualizarMenu(GameScreen *currentScreen,
                    int *selectedDifficulty,
                    bool *esDosJugadores,
                    int *selectedTrack,
                    AudioManager *audio = nullptr);

void DibujarMenu(GameScreen currentScreen, int selectedDifficulty, bool esDosJugadores);
void DibujarMenu(GameScreen currentScreen,
                 int selectedDifficulty,
                 bool esDosJugadores,
                 int selectedTrack = 0,
                 Texture2D stagePreviewTex = Texture2D{},
                 const char *trackName = "Shadowlord");

#endif