#ifndef INPUT_H
#define INPUT_H

#include <SDL3/SDL.h>
#include <stdbool.h>
#include <stdint.h>

/*
 * =============================================================================
 *  MODULE D'ENTREE - Le clavier de notre machine virtuelle
 * =============================================================================
 *
 *  Le CHIP-8 dispose d'un pave hexadecimal a 16 touches :
 *
 *    CHIP-8 d'origine      Votre clavier (QWERTY)
 *    +-+-+-+-+              +-+-+-+-+
 *    |1|2|3|C|              |1|2|3|4|
 *    +-+-+-+-+              +-+-+-+-+
 *    |4|5|6|D|              |Q|W|E|R|
 *    +-+-+-+-+              +-+-+-+-+
 *    |7|8|9|E|              |A|S|D|F|
 *    +-+-+-+-+              +-+-+-+-+
 *    |A|0|B|F|              |Z|X|C|V|
 *    +-+-+-+-+              +-+-+-+-+
 *
 *  Nous devons traduire les scancodes des claviers modernes en indices de touches CHIP-8.
 *  Cela s'appelle le mapping des touches - un concept utilise dans tous les emulateurs
 *  et moteurs de jeu.
 *
 *  POURQUOI UN MODULE SEPARE ?
 *  Separrer la gestion des entrees du CPU garde le code modulaire.
 *  Si vous voulez plus tard ajouter la prise en charge d'une manette ou remapper les touches,
 *  il suffit de modifier ce fichier - le CPU n'a pas besoin de connaitre les claviers.
 * =============================================================================
 */

/*
 * Traiter un evenement clavier SDL et mettre a jour l'etat du pave CHIP-8.
 *
 * keypad :    tableau de 16 elements representant l'etat de chaque touche (0=relachee, 1=enfoncee)
 * key :       keycode SDL qui a ete presse/relache
 * is_pressed : true si la touche vient d'etre enfoncee, false si elle a ete relachee
 *
 * Renvoie : true si la touche correspondait a une touche CHIP-8 valide, false sinon
 */
bool input_process_key(uint8_t* keypad, SDL_Keycode key, bool is_pressed);

#endif /* INPUT_H */
