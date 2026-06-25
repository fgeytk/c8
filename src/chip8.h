#ifndef CHIP8_H
#define CHIP8_H

#include <stdint.h>
#include <stdbool.h>

/*
 * =============================================================================
 *  MODULE CPU CHIP-8 - Le cerveau de notre machine virtuelle
 * =============================================================================
 *
 *  Ce fichier definit l'etat COMPLET du systeme CHIP-8.
 *  Voyez la structure Chip8 comme la carte mere : elle contient tout,
 *  les registres CPU, la RAM, le tampon d'affichage et l'etat des entrees.
 *
 *  PLAN MEMOIRE CHIP-8 :
 *  +------------------+ 0x000
 *  | Reserve          |  (0x000 - 0x04F) A l'origine, l'interprete CHIP-8 lui-meme
 *  +------------------+ 0x050
 *  | Donnees de police|  (0x050 - 0x09F) Sprites integres pour les chiffres hexadecimaux 0-F
 *  +------------------+ 0x0A0
 *  | Inutilise        |  (0x0A0 - 0x1FF)
 *  +------------------+ 0x200
 *  | Programme (ROM)  |  (0x200 - 0xFFF) C'est ici que vit votre jeu !
 *  +------------------+ 0xFFF
 *
 *  POURQUOI 0x200 ?
 *  Sur l'ordinateur COSMAC VIP d'origine, l'interprete CHIP-8 occupait
 *  les adresses 0x000 a 0x1FF. Les programmes etaient charges apres l'interprete.
 *  Nous conservons cette convention meme si notre emulateur n'occupe pas cet espace.
 *
 *  REGISTRES :
 *  - V0 a VF : 16 registres generaux de 8 bits (comme des variables).
 *    VF est special : le CPU l'utilise comme drapeau (retenue, collision, etc.).
 *  - I  : registre index de 16 bits - pointe vers des emplacements memoire (sprites, donnees)
 *  - PC : compteur ordinal de 16 bits - adresse de la prochaine instruction a executer
 *  - SP : pointeur de pile - indique la profondeur des appels de sous-routines
 *
 *  TIMERS :
 *  Les deux decrementent exactement a 60 Hz (60 fois par seconde).
 *  - Timer de retard : utilise par les jeux pour le timing (par ex. "attendre 30 images")
 *  - Timer de son : lorsqu'il est > 0, un bip est joue. Lorsqu'il atteint 0, silence.
 * =============================================================================
 */

/* ---- Constantes ---- */
#define CHIP8_MEMORY_SIZE    4096
#define CHIP8_DISPLAY_WIDTH  64
#define CHIP8_DISPLAY_HEIGHT 32
#define CHIP8_STACK_SIZE     16
#define CHIP8_NUM_REGISTERS  16
#define CHIP8_NUM_KEYS       16
#define CHIP8_PROGRAM_START  0x200   /* Adresse ou les ROM sont chargees en memoire */
#define CHIP8_FONTSET_START  0x050   /* Adresse ou sont stockes les sprites de police integres */

/* ---- Etat complet de la machine ---- */
typedef struct {
    /* === MEMOIRE === */
    uint8_t  memory[CHIP8_MEMORY_SIZE];

    /* === REGISTRES CPU === */
    uint8_t  V[CHIP8_NUM_REGISTERS]; /* V0-VF : registres generaux */
    uint16_t I;                       /* Registre index : pointe vers des adresses memoire */
    uint16_t pc;                      /* Compteur ordinal : adresse de l'instruction courante */

    /* === PILE D'APPEL ===
     * Lorsque le CPU appelle une sous-routine (opcode 2NNN), il doit se souvenir
     * de l'adresse de retour quand la sous-routine se termine (opcode 00EE).
     * La pile stocke ces adresses de retour. Elle supporte 16 niveaux d'imbrication.
     */
    uint16_t stack[CHIP8_STACK_SIZE];
    uint16_t sp;                      /* Pointeur de pile : index de la prochaine case libre */

    /* === TIMERS ===
     * Les deux decrementent a 60 Hz. Ils sont mis a jour separement de l'horloge CPU.
     * C'est important : le CPU tourne a ~500 Hz, mais les timers tic-tent toujours a 60 Hz.
     */
    uint8_t  delay_timer;
    uint8_t  sound_timer;

    /* === ENTREE ===
     * 16 touches (0x0 a 0xF). Chaque element vaut 1 (appuyee) ou 0 (relachee).
     */
    uint8_t  keypad[CHIP8_NUM_KEYS];

    /* === AFFICHAGE ===
     * Framebuffer monochrome 64x32. Chaque octet vaut soit 0 (eteint) soit 1 (allume).
     * Stocke comme un tableau 1D : pixel en (x, y) = display[x + y * 64]
     */
    uint8_t  display[CHIP8_DISPLAY_WIDTH * CHIP8_DISPLAY_HEIGHT];
    bool     draw_flag;  /* Mis a true lorsque l'affichage doit etre redessine */

} Chip8;

/* ---- API publique ---- */

/* Reinitialiser la machine a son etat initial (vider la memoire, charger les polices, regler PC a 0x200) */
void chip8_init(Chip8* chip8);

/* Charger une ROM en memoire a partir de l'adresse 0x200. Renvoie true en cas de succes. */
bool chip8_load_rom(Chip8* chip8, const char* filename);

/* Executer exactement UNE instruction CPU (Lecture -> Decodage -> Execution). */
void chip8_cycle(Chip8* chip8);

/* Decrementer les timers de retard et de son. A appeler exactement a 60 Hz. */
void chip8_update_timers(Chip8* chip8);

#endif /* CHIP8_H */
