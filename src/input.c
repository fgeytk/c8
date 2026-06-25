#include "input.h"

/*
 * =============================================================================
 *  IMPLEMENTATION DU MODULE D'ENTREE
 * =============================================================================
 *
 *  CONCEPT CLE : entree par scrutation vs entree pilotee par evenements
 *  ---------------------------------------------------------------------
 *  Il existe deux facons de gerer les entrees :
 *
 *  1. SCRUTATION : verifier a chaque image "la touche X est-elle appuyee maintenant ?"
 *     - Simple, mais gaspille du CPU a verifier des touches qui ne sont pas appuyees
 *
 *  2. PILOTEE PAR EVENEMENTS : reagir seulement quand l'etat d'une touche change (pression/relachement)
 *     - Plus efficace, et c'est ce que nous utilisons ici via SDL_PollEvent()
 *
 *  Nous stockons l'etat dans un tableau keypad[16] :
 *    keypad[0x5] = 1  signifie "la touche CHIP-8 5 est actuellement enfoncee"
 *    keypad[0x5] = 0  signifie "la touche CHIP-8 5 est relachee"
 * =============================================================================
 */

bool input_process_key(uint8_t* keypad, SDL_Keycode key, bool is_pressed) {
    /*
     * Associer les keycodes SDL aux indices de touches CHIP-8.
     *
     * Nous utilisons une simple table de correspondance : lorsque l'utilisateur
     * appuie sur '1' sur son clavier, nous mettons keypad[0x1] (touche CHIP-8 1).
     * Ce mapping suit la disposition CHIP-8 standard montree dans le header.
     *
     * NOTE : SDL_Keycode utilise des lettres majuscules (SDLK_A, SDLK_Q, etc.)
     * independamment de l'etat de Verr Maj.
     */
    int chip8_key = -1;

    switch (key) {
        /* Rang 1 : 1 2 3 4 -> touches CHIP-8 1 2 3 C */
        case SDLK_1: chip8_key = 0x1; break;
        case SDLK_2: chip8_key = 0x2; break;
        case SDLK_3: chip8_key = 0x3; break;
        case SDLK_4: chip8_key = 0xC; break;

        /* Rang 2 : Q W E R -> touches CHIP-8 4 5 6 D */
        case SDLK_Q: chip8_key = 0x4; break;
        case SDLK_W: chip8_key = 0x5; break;
        case SDLK_E: chip8_key = 0x6; break;
        case SDLK_R: chip8_key = 0xD; break;

        /* Rang 3 : A S D F -> touches CHIP-8 7 8 9 E */
        case SDLK_A: chip8_key = 0x7; break;
        case SDLK_S: chip8_key = 0x8; break;
        case SDLK_D: chip8_key = 0x9; break;
        case SDLK_F: chip8_key = 0xE; break;

        /* Rang 4 : Z X C V -> touches CHIP-8 A 0 B F */
        case SDLK_Z: chip8_key = 0xA; break;
        case SDLK_X: chip8_key = 0x0; break;
        case SDLK_C: chip8_key = 0xB; break;
        case SDLK_V: chip8_key = 0xF; break;

        default: return false; /* Pas une touche CHIP-8 */
    }

    keypad[chip8_key] = is_pressed ? 1 : 0;
    return true;
}
