/*
 * =============================================================================
 *  EMULATEUR CHIP-8 - POINT D'ENTREE PRINCIPAL
 * =============================================================================
 *
 *  Ce fichier relie tout ensemble. C'est le materiel qui connecte
 *  le CPU (chip8.c), l'ecran (display.c) et le clavier (input.c).
 *
 *  BOUCLE D'EMULATION :
 *  ====================
 *  Le materiel reel tourne en continu avec des horloges separees pour le CPU
 *  et les timers. Nous simulons cela avec une boucle logicielle qui effectue
 *  les operations suivantes a chaque image :
 *
 *  1. POLLER LES EVENEMENTS : verifier si l'utilisateur a appuye une touche
 *     ou ferme la fenetre
 *  2. EXECUTER LE CPU : lancer plusieurs instructions par image (~500 Hz au total)
 *  3. METTRE A JOUR LES TIMERS : decrementer les timers de delay et de son a 60 Hz
 *  4. RENDRE : si l'ecran a change, le redessiner
 *
 *  TIMING :
 *  ========
 *  Le CHIP-8 a deux horloges :
 *  - Horloge CPU :   ~500 Hz (500 instructions par seconde)
 *  - Horloge timer : 60 Hz   (les timers tickent 60 fois par seconde)
 *
 *  Comme notre boucle principale tourne a 60 Hz (toutes les ~16,67 ms), nous
 *  executons 500/60 ≈ 8 instructions CPU par image, puis nous tickons les timers une fois.
 *
 *  ORGANISATION DES FICHIERS :
 *  ===========================
 *  src/chip8.h/.c    -> CPU, memoire, opcodes (le cerveau)
 *  src/display.h/.c  -> Fenetre SDL3, rendu (l'ecran)
 *  src/input.h/.c    -> Mapping clavier (la manette)
 *  src/main.c        -> Ce fichier : la carte mere qui relie tout
 * =============================================================================
 */

#include <stdio.h>
#include <SDL3/SDL.h>
#include "chip8.h"
#include "display.h"
#include "input.h"

/* ---- Configuration ---- */
#define CPU_CLOCK_HZ   500   /* Nombre d'instructions executees par seconde par le CPU */
#define TIMER_HZ       60    /* Nombre de fois par seconde ou les timers tickent */
#define INSTRUCTIONS_PER_FRAME (CPU_CLOCK_HZ / TIMER_HZ) /* ~8 instructions par image */

int main(int argc, char* argv[]) {

    /* ======================== */
    /*  ANALYSE DES ARGUMENTS   */
    /* ======================== */
    if (argc < 2) {
        printf("========================================\n");
        printf("  CHIP-8 Emulator\n");
        printf("========================================\n");
        printf("Usage: %s <rom_file.ch8>\n\n", argv[0]);
        printf("Controls:\n");
        printf("  1 2 3 4    ->  CHIP-8 keys 1 2 3 C\n");
        printf("  Q W E R    ->  CHIP-8 keys 4 5 6 D\n");
        printf("  A S D F    ->  CHIP-8 keys 7 8 9 E\n");
        printf("  Z X C V    ->  CHIP-8 keys A 0 B F\n");
        printf("  ESC        ->  Quit\n");
        printf("========================================\n");
        return 1;
    }


    /* ======================== */
    /*  INITIALISER L'ECRAN     */
    /* ======================== */
    Display display;
    if (!display_init(&display)) {
        printf("[MAIN] Failed to initialize display.\n");
        return 1;
    }


    /* ======================== */
    /*  INITIALISER LE CPU CHIP-8 */
    /* ======================== */
    Chip8 chip8;
    chip8_init(&chip8);

    if (!chip8_load_rom(&chip8, argv[1])) {
        printf("[MAIN] Failed to load ROM: %s\n", argv[1]);
        display_destroy(&display);
        return 1;
    }


    /* ======================== */
    /*  BOUCLE PRINCIPALE       */
    /* ======================== */
    /*
     * C'est la boucle centrale de tout emulateur (et de tout moteur de jeu).
     *
     * Nous visons 60 iterations par seconde (60 FPS).
     * A chaque iteration :
     *   1. Gerer les evenements d'entree
     *   2. Executer N cycles CPU
     *   3. Ticker les timers
     *   4. Rendre si necessaire
     *
     * Nous utilisons SDL_GetTicks() pour suivre le temps ecoule et maintenir 60 Hz.
     */
    bool quit = false;
    SDL_Event event;
    uint64_t last_timer_tick = SDL_GetTicks();

    /* Dessiner un ecran noir initial pour que la fenetre ne soit pas vide */
    display_draw(&display, chip8.display);

    while (!quit) {

        /* ---- 1. Gerer les evenements d'entree ---- */
        /*
         * SDL utilise une file d'evenements : chaque pression de touche,
         * clic de souris ou action de fenetre est ajoutee a la file.
         * Nous la vidons a chaque image.
         */
        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_EVENT_QUIT:
                    quit = true;
                    break;

                case SDL_EVENT_KEY_DOWN:
                    if (event.key.key == SDLK_ESCAPE) {
                        quit = true;
                    }
                    input_process_key(chip8.keypad, event.key.key, true);
                    break;

                case SDL_EVENT_KEY_UP:
                    input_process_key(chip8.keypad, event.key.key, false);
                    break;
            }
        }

        /* ---- 2. Verifier si une nouvelle image doit etre produite (60 Hz) ---- */
        uint64_t current_time = SDL_GetTicks();
        uint64_t elapsed = current_time - last_timer_tick;

        /*
         * 16 ms = 1000 ms / 60 Hz (approximativement)
         * Nous ne faisons avancer l'emulateur que lorsque suffisamment de temps reel
         * s'est ecoule. Cela empeche l'emulateur d'aller trop vite sur du materiel puissant.
         */
        if (elapsed >= 16) {
            last_timer_tick = current_time;

            /* ---- 3. Executer les instructions CPU pour cette image ---- */
            /*
             * Nous executons plusieurs instructions par image pour atteindre la vitesse CPU cible.
             * A 60 FPS avec 8 instructions par image : 60 * 8 = 480 Hz ≈ 500 Hz
             */
            for (int i = 0; i < INSTRUCTIONS_PER_FRAME; ++i) {
                chip8_cycle(&chip8);
            }

            /* ---- 4. Ticker les timers a 60 Hz ---- */
            /*
             * Les timers sont maintenant mis a jour SEPAREMENT des cycles CPU.
             * C'est le comportement correct : les timers tournent a 60 Hz fixe,
             * quelle que soit la vitesse de configuration du CPU.
             */
            chip8_update_timers(&chip8);

            /* ---- 5. Rendre si l'ecran a ete modifie ---- */
            if (chip8.draw_flag) {
                chip8.draw_flag = false;
                display_draw(&display, chip8.display);
            }
        }

        /*
         * Ceder le CPU pendant 1 ms pour eviter l'attente active.
         * Sans cela, la boucle tournerait des millions de fois par seconde,
         * consommant 100 % d'un coeur CPU sans raison.
         */
        SDL_Delay(1);
    }


    /* ======================== */
    /*  NETTOYAGE               */
    /* ======================== */
    /*
     * Toujours liberer les ressources a la sortie. En C, il n'existe pas de
     * ramasse-miettes. Si vous ne liberez pas ce que vous allouez, vous creez une
     * fuite memoire.
     * Les ressources SDL (fenetre, renderer, texture) doivent etre detruites explicitement.
     */
    display_destroy(&display);

    printf("[MAIN] Emulator shut down cleanly.\n");
    return 0;
}
