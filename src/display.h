#ifndef DISPLAY_H
#define DISPLAY_H

#include <SDL3/SDL.h>
#include <stdbool.h>
#include <stdint.h>

/*
 * =============================================================================
 *  MODULE D'AFFICHAGE - L'ecran de notre machine virtuelle
 * =============================================================================
 *
 *  Le CHIP-8 a un affichage monochrome de 64x32 pixels.
 *  Chaque pixel est soit allume (blanc), soit eteint (noir).
 *
 *  Comme 64x32 est minuscule sur les ecrans modernes, on le met a l'echelle
 *  avec un facteur (DISPLAY_SCALE). Une echelle de 10 signifie que chaque
 *  pixel CHIP-8 devient un bloc de 10x10 sur votre ecran, ce qui donne une
 *  fenetre de 640x320.
 *
 *  FONCTIONNEMENT :
 *  1. Le CPU CHIP-8 ecrit des 0 et des 1 dans un simple tableau (le framebuffer)
 *  2. Ce module convertit ce tableau en pixels colores (format RGBA)
 *  3. SDL3 envoie ces pixels au GPU sous forme de texture
 *  4. Le GPU etire la petite texture 64x32 pour remplir la fenetre
 *
 *  C'est exactement ainsi que fonctionne le materiel graphique reel :
 *  CPU -> Framebuffer -> Texture GPU -> Ecran
 * =============================================================================
 */

#define DISPLAY_SCALE 10
#define DISPLAY_FG_COLOR 0xFFFFFFFF  /* Premier plan : blanc (RGBA) */
#define DISPLAY_BG_COLOR 0x000000FF  /* Arriere-plan : noir (RGBA) */

typedef struct {
    SDL_Window*   window;
    SDL_Renderer* renderer;
    SDL_Texture*  texture;
    uint32_t      pixels[64 * 32]; /* Tampon de pixels envoye au GPU */
} Display;

/* Initialiser SDL3, creer la fenetre, le renderer et la texture. Renvoie true en cas de succes. */
bool display_init(Display* display);

/* Convertir le framebuffer CHIP-8 (0 et 1) en vrais pixels et les rendre a l'ecran. */
void display_draw(Display* display, const uint8_t* framebuffer);

/* Liberer toutes les ressources SDL. Toujours appeler avant de quitter. */
void display_destroy(Display* display);

#endif /* DISPLAY_H */
