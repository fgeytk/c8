#include "display.h"
#include <stdio.h>

/*
 * =============================================================================
 *  IMPLEMENTATION DU MODULE D'AFFICHAGE
 * =============================================================================
 *
 *  CONCEPT CLE : la chaine de rendu
 *  ---------------------------------
 *  En graphisme moderne, on ne dessine pas directement a l'ecran.
 *  A la place, on suit cette chaine :
 *
 *  1. Ecrire les donnees de pixels dans un tampon en RAM   (notre tableau uint32_t pixels[])
 *  2. Televerser ce tampon vers une texture GPU            (SDL_UpdateTexture)
 *  3. Demander au GPU de dessiner la texture               (SDL_RenderTexture)
 *  4. Presenter le resultat a l'ecran                     (SDL_RenderPresent)
 *
 *  Cela s'appelle le double buffering : on prepare la prochaine image en
 *  arriere-plan pendant que l'image courante est affichee. Cela evite le
 *  tearing de l'ecran (quand on voit la moitie d'une ancienne image et la moitie d'une nouvelle).
 * =============================================================================
 */

bool display_init(Display* display) {
    /*
     * SDL_Init() configure les mecanismes internes de la bibliotheque SDL.
     * SDL_INIT_VIDEO indique a SDL que nous avons besoin du sous-systeme video
     * (fenetres, rendu).
     * En SDL3, la fonction renvoie true en cas de succes (contrairement a SDL2
     * qui renvoyait 0).
     */
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        printf("[DISPLAY] SDL_Init failed: %s\n", SDL_GetError());
        return false;
    }

    /*
     * Creer une fenetre :
     * - Titre affiche dans la barre de titre
     * - Largeur = 64 pixels * facteur d'echelle
     * - Hauteur = 32 pixels * facteur d'echelle
     * - Flags = 0 (aucun flag special comme le plein ecran)
     */
    display->window = SDL_CreateWindow(
        "CHIP-8 Emulator",
        64 * DISPLAY_SCALE,
        32 * DISPLAY_SCALE,
        0
    );
    if (!display->window) {
        printf("[DISPLAY] SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return false;
    }

    /*
     * Creer un renderer : c'est notre interface avec le GPU.
     * Le renderer gere les operations de dessin (textures, formes, etc.).
     * NULL pour le nom du pilote signifie que SDL choisit le meilleur disponible
     * (DirectX, OpenGL, etc.).
     */
    display->renderer = SDL_CreateRenderer(display->window, NULL);
    if (!display->renderer) {
        printf("[DISPLAY] SDL_CreateRenderer failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(display->window);
        SDL_Quit();
        return false;
    }

    /*
     * Creer une texture : une petite image 64x32 hebergee sur le GPU.
     *
     * SDL_PIXELFORMAT_RGBA8888 :
     *   Chaque pixel occupe 4 octets : rouge, vert, bleu, alpha (transparence).
     *   Format 0xRRGGBBAA. Donc 0xFFFFFFFF = blanc, 0x000000FF = noir (opaque).
     *
     * SDL_TEXTUREACCESS_STREAMING :
     *   Nous mettrons a jour cette texture a chaque image depuis la memoire cote CPU.
     *   "Streaming" indique au GPU d'optimiser les transferts frequents.
     */
    display->texture = SDL_CreateTexture(
        display->renderer,
        SDL_PIXELFORMAT_RGBA8888,
        SDL_TEXTUREACCESS_STREAMING,
        64, 32
    );
    if (!display->texture) {
        printf("[DISPLAY] SDL_CreateTexture failed: %s\n", SDL_GetError());
        SDL_DestroyRenderer(display->renderer);
        SDL_DestroyWindow(display->window);
        SDL_Quit();
        return false;
    }

    return true;
}

void display_draw(Display* display, const uint8_t* framebuffer) {
    /*
     * Convertir le framebuffer CHIP-8 en pixels RGBA.
     *
     * Le framebuffer CHIP-8 est un tableau de 64*32 valeurs uint8_t :
     *   0 = pixel eteint (noir)
     *   1 = pixel allume (blanc)
     *
     * Nous devons convertir chaque valeur 0/1 en une couleur RGBA 32 bits complete
     * pour que le GPU puisse l'afficher.
     */
    for (int i = 0; i < 64 * 32; ++i) {
        display->pixels[i] = framebuffer[i] ? DISPLAY_FG_COLOR : DISPLAY_BG_COLOR;
    }

    /*
     * Televerser notre tampon de pixels vers la texture GPU.
     *
     * Parametres :
     *   - texture : texture GPU a mettre a jour
     *   - NULL    : mettre a jour toute la texture (sans sous-region)
     *   - pixels  : pointeur vers nos donnees de pixels en RAM
     *   - pitch   : nombre d'OCTETS par ligne = 64 pixels * 4 octets par pixel = 256
     *              Le pitch (ou stride) indique combien d'octets sauter pour descendre d'une ligne.
     */
    SDL_UpdateTexture(display->texture, NULL, display->pixels, 64 * sizeof(uint32_t));

    /* Effacer l'ecran (le remplir de noir) */
    SDL_RenderClear(display->renderer);

    /*
     * Copier la texture 64x32 sur toute la fenetre.
     * SDL l'etire automatiquement pour remplir la fenetre 640x320.
     * NULL, NULL = utiliser toute la texture source et remplir toute la fenetre cible.
     */
    SDL_RenderTexture(display->renderer, display->texture, NULL, NULL);

    /*
     * Presenter l'image rendue a l'ecran.
     * Tout ce qui a ete dessine ci-dessus etait dans un back buffer cache.
     * Cet appel le bascule vers le front buffer visible.
     */
    SDL_RenderPresent(display->renderer);
}

void display_destroy(Display* display) {
    /* Toujours liberer les ressources dans l'ordre inverse de leur creation */
    if (display->texture)  SDL_DestroyTexture(display->texture);
    if (display->renderer) SDL_DestroyRenderer(display->renderer);
    if (display->window)   SDL_DestroyWindow(display->window);
    SDL_Quit();
}
