/*
 * =============================================================================
 *  IMPLEMENTATION DU CPU CHIP-8
 * =============================================================================
 *
 *  Ce fichier est le coeur de l'emulateur. Il implemente le CPU CHIP-8 complet :
 *  - Initialisation (sequence de demarrage)
 *  - Chargement des ROM
 *  - Le cycle Fetch-Decode-Execute (comment TOUS les processeurs fonctionnent)
 *  - Les 35 opcodes originaux
 *
 *  COMMENT FONCTIONNE UN CPU (simplifie) :
 *  =============================
 *  Chaque CPU au monde (votre telephone, votre PC, une Game Boy) repete la
 *  meme boucle en 3 etapes des milliards de fois par seconde :
 *
 *  1. FETCH :   lire la prochaine instruction depuis la memoire (pointee par le PC)
 *  2. DECODE :  comprendre ce que signifie cette instruction
 *  3. EXECUTE : faire ce que l'instruction demande (additionner, sauter, dessiner, etc.)
 *
 *  Puis on incremente le PC et on recommence. A l'infini.
 *  C'est comme cela que fonctionnent les ordinateurs.
 *
 *  FORMAT DES OPCODES :
 *  ====================
 *  Les instructions CHIP-8 font 2 octets (16 bits) et sont stockees en big-endian.
 *  Nous les decodons en extrayant differents champs de bits :
 *
 *  Exemple d'opcode : 0x8AB4
 *  ├── Premier nibble  (8) :  identifie la categorie d'instruction
 *  ├── Nibble X      (A) :  correspond en general au registre VX (VA ici)
 *  ├── Nibble Y      (B) :  correspond en general au registre VY (VB ici)
 *  └── Nibble N      (4) :  sous-operation ou petite constante
 *
 *  NNN = 0xAB4  (adresse sur 12 bits, utilisee pour les sauts)
 *  NN  = 0xB4   (constante sur 8 bits)
 *  N   = 0x4    (constante sur 4 bits)
 * =============================================================================
 */

#include "chip8.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

/*
 * Sprites de police integres.
 * Chaque caractere (0-F) fait 5 octets de haut et 4 pixels de large.
 *
 * Exemple : le chiffre "0" est stocke ainsi :
 *   0xF0 = 1111 0000  -> ████
 *   0x90 = 1001 0000  -> █  █
 *   0x90 = 1001 0000  -> █  █
 *   0x90 = 1001 0000  -> █  █
 *   0xF0 = 1111 0000  -> ████
 *
 * L'instruction de dessin CHIP-8 (DXYN) lit ces octets en memoire
 * et les combine par XOR sur l'affichage. Les jeux s'en servent pour afficher les scores.
 */
static const uint8_t FONTSET[80] = {
    0xF0, 0x90, 0x90, 0x90, 0xF0, /* 0 */
    0x20, 0x60, 0x20, 0x20, 0x70, /* 1 */
    0xF0, 0x10, 0xF0, 0x80, 0xF0, /* 2 */
    0xF0, 0x10, 0xF0, 0x10, 0xF0, /* 3 */
    0x90, 0x90, 0xF0, 0x10, 0x10, /* 4 */
    0xF0, 0x80, 0xF0, 0x10, 0xF0, /* 5 */
    0xF0, 0x80, 0xF0, 0x90, 0xF0, /* 6 */
    0xF0, 0x10, 0x20, 0x40, 0x40, /* 7 */
    0xF0, 0x90, 0xF0, 0x90, 0xF0, /* 8 */
    0xF0, 0x90, 0xF0, 0x10, 0xF0, /* 9 */
    0xF0, 0x90, 0xF0, 0x90, 0x90, /* A */
    0xE0, 0x90, 0xE0, 0x90, 0xE0, /* B */
    0xF0, 0x80, 0x80, 0x80, 0xF0, /* C */
    0xE0, 0x90, 0x90, 0x90, 0xE0, /* D */
    0xF0, 0x80, 0xF0, 0x80, 0xF0, /* E */
    0xF0, 0x80, 0xF0, 0x80, 0x80  /* F */
};


/* ========================================================================== */
/*  INITIALISATION                                                             */
/* ========================================================================== */

void chip8_init(Chip8* chip8) {
    /*
     * Met a zero l'ETAT COMPLET de la machine.
     * memset remplit sizeof(Chip8) octets a partir de &chip8 avec 0x00.
     * Cela vide la RAM, les registres, l'affichage, le clavier, la pile - tout.
     */
    memset(chip8, 0, sizeof(Chip8));

    /*
     * Place le compteur ordinal au debut de la memoire programme.
     * Les ROM sont chargees a 0x200, donc c'est la que le CPU commence a executer.
     */
    chip8->pc = CHIP8_PROGRAM_START;

    /*
     * Charge les sprites de police en memoire a l'adresse 0x050.
     * Les jeux peuvent les referencer avec l'instruction FX29 pour afficher
     * les chiffres hexadecimaux. Chaque sprite fait 5 octets (5 lignes de 8 pixels).
     */
    memcpy(&chip8->memory[CHIP8_FONTSET_START], FONTSET, sizeof(FONTSET));

    /*
     * Initialise le generateur de nombres aleatoires.
     * L'opcode CXNN genere des nombres aleatoires, et sans initialisation,
     * rand() produirait la meme sequence a chaque execution.
     */
    srand((unsigned int)time(NULL));
}


/* ========================================================================== */
/*  CHARGEMENT DE ROM                                                         */
/* ========================================================================== */

bool chip8_load_rom(Chip8* chip8, const char* filename) {
    /*
     * Ouvre le fichier ROM en mode binaire ("rb").
     * Les ROM sont des donnees binaires brutes - pas des fichiers texte.
     * "rb" indique au systeme de ne faire aucune traduction de fin de ligne.
     */
    FILE* file = fopen(filename, "rb");
    if (!file) {
        printf("[CHIP8] Error: Cannot open ROM file '%s'\n", filename);
        return false;
    }

    /*
     * Mesure la taille du fichier :
     * 1. Se placer a la fin du fichier
     * 2. Demander a ftell() ou nous sommes (= taille du fichier en octets)
     * 3. Revenir au debut pour preparer la lecture
     */
    fseek(file, 0, SEEK_END);
    long rom_size = ftell(file);
    fseek(file, 0, SEEK_SET);

    /*
     * Verification de securite : la ROM doit tenir dans la memoire disponible.
     * La RAM totale fait 4096 octets, et les 512 premiers (0x200) sont reserves,
     * donc la taille maximale d'une ROM est 4096 - 512 = 3584 octets.
     */
    long max_rom_size = CHIP8_MEMORY_SIZE - CHIP8_PROGRAM_START;
    if (rom_size > max_rom_size) {
        printf("[CHIP8] Error: ROM too large (%ld bytes, max %ld)\n", rom_size, max_rom_size);
        fclose(file);
        return false;
    }

    /*
     * Lit toute la ROM en memoire a partir de l'adresse 0x200.
     * Apres cet appel, le code machine du jeu se trouve dans notre tableau RAM,
     * pret a etre execute par le cycle CPU.
     */
    size_t bytes_read = fread(&chip8->memory[CHIP8_PROGRAM_START], 1, rom_size, file);
    fclose(file);

    if ((long)bytes_read != rom_size) {
        printf("[CHIP8] Error: Read %zu bytes, expected %ld\n", bytes_read, rom_size);
        return false;
    }

    printf("[CHIP8] Loaded ROM '%s' (%ld bytes)\n", filename, rom_size);
    return true;
}


/* ========================================================================== */
/*  TIMERS                                                                    */
/* ========================================================================== */

void chip8_update_timers(Chip8* chip8) {
    /*
     * Les timers sont decrements a EXACTEMENT 60 Hz, independamment de la vitesse CPU.
     * C'est crucial : si vous mettiez la decrementation du timer dans chip8_cycle(),
     * les timers tourneraient a la frequence CPU (500+ Hz) et les jeux seraient
     * incroyablement rapides. Le vrai materiel avait des circuits de timer separes.
     *
     * Le delay_timer est utilise par les jeux pour la pause/le timing.
     * Le sound_timer joue un bip tant qu'il est > 0.
     */
    if (chip8->delay_timer > 0) {
        chip8->delay_timer--;
    }

    if (chip8->sound_timer > 0) {
        chip8->sound_timer--;
        /* TODO : Jouer un bip tant que sound_timer > 0 */
    }
}


/* ========================================================================== */
/*  CYCLE CPU : FETCH -> DECODE -> EXECUTE                                     */
/* ========================================================================== */

void chip8_cycle(Chip8* chip8) {

    /* ======================== */
    /*  ETAPE 1 : LECTURE       */
    /* ======================== */
    /*
     * Lit 2 octets en memoire a l'adresse PC courante et les combine
     * en un seul opcode de 16 bits.
     *
     * La memoire est adressee par octet (chaque case contient 8 bits), mais les
     * instructions CHIP-8 font 16 bits. Il faut donc lire DEUX octets consecutifs
     * et les fusionner. C'est ce qu'on appelle l'ordre des octets "big-endian" :
     *
     *   memory[PC]     = 0xA2  (octet fort)
     *   memory[PC + 1] = 0x2A  (octet faible)
     *
     *   opcode = (0xA2 << 8) | 0x2A
     *          =  0xA200     | 0x002A
     *          =  0xA22A
     *
     * Le << 8 decale l'octet fort de 8 positions de bits vers la gauche.
     * Le | (OU) combine les deux moities en une valeur de 16 bits.
     */
    uint16_t opcode = (chip8->memory[chip8->pc] << 8) | chip8->memory[chip8->pc + 1];

    /* Avance PC de 2 octets, pret pour l'instruction suivante */
    chip8->pc += 2;


    /* ======================== */
    /*  ETAPE 2 : DECODAGE      */
    /* ======================== */
    /*
     * Extrait les champs utiles de l'opcode en utilisant un masque de bits (&)
     * et des decalages de bits (>>).
     *
     * Le masquage de bits fonctionne comme un pochoir : l'operateur & ne conserve que
     * les bits ou l'opcode ET le masque valent 1.
     *
     *   opcode = 0x8AB4
     *   opcode & 0x0F00 = 0x0A00  (isole le deuxieme nibble)
     *   0x0A00 >> 8     = 0x000A  (le place a l'extreme droite)
     *   Resultat : x = 0xA (registre VA)
     */
    uint16_t nnn = opcode & 0x0FFF;   /* Adresse 12 bits   (par ex. 0xAB4) */
    uint8_t  nn  = opcode & 0x00FF;   /* Constante 8 bits   (par ex. 0xB4)  */
    uint8_t  n   = opcode & 0x000F;   /* Constante 4 bits   (par ex. 0x4)   */
    uint8_t  x   = (opcode & 0x0F00) >> 8;  /* Index du registre X */
    uint8_t  y   = (opcode & 0x00F0) >> 4;  /* Index du registre Y */


    /* ======================== */
    /*  ETAPE 3 : EXECUTION     */
    /* ======================== */
    /*
     * Le premier nibble (opcode & 0xF000) nous dit QUELLE instruction c'est.
     * Nous utilisons un grand switch pour gerer les 35 opcodes.
     *
     * On appelle cela un decodeur d'instructions et chaque CPU en a un.
     * Les vrais CPU le font en materiel avec des portes logiques.
     * Nous le faisons en logiciel avec un switch - meme idee, beaucoup plus lent, mais lisible.
     */
    switch (opcode & 0xF000) {

        /* ==== 0x0___ : Instructions systeme ==== */
        case 0x0000:
            switch (opcode) {
                case 0x00E0: /* CLS - Effacer l'affichage */
                    memset(chip8->display, 0, sizeof(chip8->display));
                    chip8->draw_flag = true;
                    break;

                case 0x00EE: /* RET - Retour de sous-routine */
                    /*
                     * Depile l'adresse de retour depuis la pile.
                     * --sp decremente d'abord le pointeur de pile, puis lit l'adresse.
                     * C'est ainsi que les retours de fonction marchent au niveau le plus bas.
                     */
                    chip8->sp--;
                    chip8->pc = chip8->stack[chip8->sp];
                    break;

                default:
                    printf("[CPU] Unknown opcode: 0x%04X\n", opcode);
            }
            break;

        /* ==== 0x1NNN : JP addr - Saut a l'adresse NNN ==== */
        case 0x1000:
            /*
             * Saut inconditionnel : place directement le PC.
             * C'est comme un goto - le CPU executera ensuite a partir de NNN.
             * Utilise pour les boucles (retour au debut) et les branchements.
             */
            chip8->pc = nnn;
            break;

        /* ==== 0x2NNN : CALL addr - Appel de sous-routine a NNN ==== */
        case 0x2000:
            /*
             * Sauvegarde le PC courant sur la pile (pour pouvoir revenir plus tard),
             * puis saute a l'adresse NNN.
             *
             * C'est ainsi que fonctionnent les appels de fonction :
             *   1. Empiler l'adresse de retour
             *   2. Sauter vers la fonction
             *   3. La fonction fait son travail
             *   4. La fonction execute RET (00EE), qui depile l'adresse et revient
             */
            chip8->stack[chip8->sp] = chip8->pc;
            chip8->sp++;
            chip8->pc = nnn;
            break;

        /* ==== 0x3XNN : SE Vx, byte - Sauter si Vx == NN ==== */
        case 0x3000:
            /*
             * Saut conditionnel : si le registre Vx vaut la constante NN,
             * saute l'instruction suivante (avance le PC de 2 octets de plus).
             * C'est ainsi que les instructions if sont implementees au niveau CPU.
             */
            if (chip8->V[x] == nn) {
                chip8->pc += 2;
            }
            break;

        /* ==== 0x4XNN : SNE Vx, byte - Sauter si Vx != NN ==== */
        case 0x4000:
            if (chip8->V[x] != nn) {
                chip8->pc += 2;
            }
            break;

        /* ==== 0x5XY0 : SE Vx, Vy - Sauter si Vx == Vy ==== */
        case 0x5000:
            if (chip8->V[x] == chip8->V[y]) {
                chip8->pc += 2;
            }
            break;

        /* ==== 0x6XNN : LD Vx, byte - Definir Vx = NN ==== */
        case 0x6000:
            /*
             * Charge une valeur constante dans un registre.
             * C'est l'instruction la plus basique : "mettre ce nombre dans cette case".
             * Exemple : 0x6A05 signifie "mettre 5 dans le registre VA".
             */
            chip8->V[x] = nn;
            break;

        /* ==== 0x7XNN : ADD Vx, byte - Definir Vx = Vx + NN ==== */
        case 0x7000:
            /*
             * Ajoute une constante a un registre (sans positionner le drapeau de retenue).
             * Note : cela reboucle en cas de depassement (255 + 1 = 0) parce que
             * V[x] est un uint8_t. C'est un comportement voulu.
             */
            chip8->V[x] += nn;
            break;

        /* ==== 0x8___ : Arithmetique et logique ==== */
        case 0x8000:
            /*
             * La famille 0x8 gere tous les calculs et operations logiques entre deux registres.
             * Le dernier nibble (n) determine quelle operation effectuer.
             * Cela correspond directement a l'ALU (unite arithmetique et logique) d'un vrai CPU.
             */
            switch (n) {
                case 0x0: /* LD Vx, Vy - Copier Vy dans Vx */
                    chip8->V[x] = chip8->V[y];
                    break;

                case 0x1: /* OR Vx, Vy - OU bit a bit */
                    chip8->V[x] |= chip8->V[y];
                    break;

                case 0x2: /* AND Vx, Vy - ET bit a bit */
                    chip8->V[x] &= chip8->V[y];
                    break;

                case 0x3: /* XOR Vx, Vy - OU exclusif bit a bit */
                    chip8->V[x] ^= chip8->V[y];
                    break;

                case 0x4: { /* ADD Vx, Vy - Addition avec retenue */
                    /*
                     * Additionne deux registres 8 bits. Si le resultat depasse 255 (le max
                     * pour un uint8_t), on met VF = 1 (drapeau de retenue). Sinon VF = 0.
                     * Nous utilisons un uint16_t pour stocker le resultat et detecter le depassement.
                     *
                     * C'est exactement comme fonctionne le bit de retenue dans les vrais CPU :
                     * il indique si une addition a deborde au-dela de la taille du registre.
                     */
                    uint16_t sum = chip8->V[x] + chip8->V[y];
                    chip8->V[0xF] = (sum > 255) ? 1 : 0;
                    chip8->V[x] = sum & 0xFF;
                    break;
                }

                case 0x5: /* SUB Vx, Vy - Soustraction, VF = PAS d'emprunt */
                    /*
                     * VF vaut 1 si Vx > Vy (aucun emprunt necessaire), 0 sinon.
                     * IMPORTANT : VF doit etre positionne AVANT la soustraction,
                     * au cas ou x == 0xF (on ecraserait le resultat).
                     */
                    chip8->V[0xF] = (chip8->V[x] > chip8->V[y]) ? 1 : 0;
                    chip8->V[x] -= chip8->V[y];
                    break;

                case 0x6: /* SHR Vx - Decalage a droite de 1 */
                    /*
                     * Sauvegarde le bit de poids faible dans VF avant le decalage.
                     * Decaler a droite de 1 equivaut a diviser par 2.
                     *
                     *   Avant : V[x] = 0b00001011 (11)
                     *   VF = 0b00001011 & 0x1 = 1 (le bit qui tombe)
                     *   Apres : V[x] = 0b00000101 (5)
                     */
                    chip8->V[0xF] = chip8->V[x] & 0x1;
                    chip8->V[x] >>= 1;
                    break;

                case 0x7: /* SUBN Vx, Vy - Definir Vx = Vy - Vx, VF = PAS d'emprunt */
                    chip8->V[0xF] = (chip8->V[y] > chip8->V[x]) ? 1 : 0;
                    chip8->V[x] = chip8->V[y] - chip8->V[x];
                    break;

                case 0xE: /* SHL Vx - Decalage a gauche de 1 */
                    /*
                     * Sauvegarde le bit de poids fort dans VF avant le decalage.
                     * Decaler a gauche de 1 equivaut a multiplier par 2.
                     */
                    chip8->V[0xF] = (chip8->V[x] & 0x80) >> 7;
                    chip8->V[x] <<= 1;
                    break;

                default:
                    printf("[CPU] Unknown opcode [0x8___]: 0x%04X\n", opcode);
            }
            break;

        /* ==== 0x9XY0 : SNE Vx, Vy - Sauter si Vx != Vy ==== */
        case 0x9000:
            if (chip8->V[x] != chip8->V[y]) {
                chip8->pc += 2;
            }
            break;

        /* ==== 0xANNN : LD I, addr - Definir I = NNN ==== */
        case 0xA000:
            /*
             * Definie le registre d'index pour qu'il pointe vers une adresse memoire.
             * Le registre I est comme un pointeur - il indique au CPU ou
             * chercher en memoire les donnees de sprite, le stockage BCD, etc.
             */
            chip8->I = nnn;
            break;

        /* ==== 0xBNNN : JP V0, addr - Sauter a V0 + NNN ==== */
        case 0xB000:
            chip8->pc = nnn + chip8->V[0];
            break;

        /* ==== 0xCXNN : RND Vx, byte - Definir Vx = aleatoire ET NN ==== */
        case 0xC000:
            /*
             * Genere un nombre aleatoire (0-255) et le met en ET avec NN.
             * Le ET agit comme un masque pour limiter la plage. Par exemple :
             *   CXFF -> aleatoire 0-255 (aucun masque)
             *   CX0F -> aleatoire 0-15  (le masque ne garde que le nibble faible)
             *   CX01 -> aleatoire 0 ou 1 (pile ou face !)
             */
            chip8->V[x] = (rand() % 256) & nn;
            break;

        /* ==== 0xDXYN : DRW Vx, Vy, nibble - Dessiner un sprite ==== */
        case 0xD000: {
            /*
             * L'opcode le plus complexe - dessiner des sprites a l'ecran.
             *
             * Ceci lit N octets de donnees de sprite en memoire a l'adresse I,
             * et les dessine a la position d'ecran (Vx, Vy).
             *
             * Chaque octet represente une ligne de 8 pixels.
             * Les pixels sont dessines avec XOR :
             *   - Si un pixel est deja allume et que nous dessinons allume : il s'eteint (collision !)
             *   - Si un pixel est eteint et que nous dessinons allume : il s'allume
             *   - VF vaut 1 si au moins un pixel a ete eteint (detection de collision)
             *
             * Le dessin XOR est malin : dessiner deux fois le meme sprite l'efface.
             * C'est ainsi que les jeux CHIP-8 animent sans avoir besoin d'une etape clear.
             *
             * Les coordonnees bouclent aux bords de l'ecran (modulo).
             */
            uint8_t vx = chip8->V[x] % CHIP8_DISPLAY_WIDTH;
            uint8_t vy = chip8->V[y] % CHIP8_DISPLAY_HEIGHT;
            uint8_t height = n;

            chip8->V[0xF] = 0; /* Reinitialise le drapeau de collision */

            for (int row = 0; row < height; row++) {
                if (vy + row >= CHIP8_DISPLAY_HEIGHT) break; /* Coupe au bord inferieur */

                /* Lit une ligne du sprite en memoire */
                uint8_t sprite_byte = chip8->memory[chip8->I + row];

                for (int col = 0; col < 8; col++) {
                    if (vx + col >= CHIP8_DISPLAY_WIDTH) break; /* Coupe au bord droit */

                    /*
                     * Verifie si le bit courant du sprite est active.
                     * Nous utilisons un masque de bits (0x80 >> col) qui commence au bit
                     * le plus a gauche et se decale vers la droite sur les 8 bits :
                     *
                     *   col=0: 0x80 = 10000000  (verifier le bit 7)
                     *   col=1: 0x40 = 01000000  (verifier le bit 6)
                     *   col=2: 0x20 = 00100000  (verifier le bit 5)
                     *   ...
                     *   col=7: 0x01 = 00000001  (verifier le bit 0)
                     */
                    if ((sprite_byte & (0x80 >> col)) != 0) {
                        int pixel_index = (vx + col) + ((vy + row) * CHIP8_DISPLAY_WIDTH);

                        /* Collision : le pixel etait allume et on dessine dessus */
                        if (chip8->display[pixel_index] == 1) {
                            chip8->V[0xF] = 1;
                        }

                        /* Applique le XOR au pixel */
                        chip8->display[pixel_index] ^= 1;
                    }
                }
            }

            chip8->draw_flag = true;
            break;
        }

        /* ==== 0xEX__ : Instructions clavier ==== */
        case 0xE000:
            switch (nn) {
                case 0x9E: /* SKP Vx - Sauter si la touche Vx est enfoncee */
                    if (chip8->keypad[chip8->V[x]]) {
                        chip8->pc += 2;
                    }
                    break;

                case 0xA1: /* SKNP Vx - Sauter si la touche Vx n'est PAS enfoncee */
                    if (!chip8->keypad[chip8->V[x]]) {
                        chip8->pc += 2;
                    }
                    break;

                default:
                    printf("[CPU] Unknown opcode [0xE___]: 0x%04X\n", opcode);
            }
            break;

        /* ==== 0xFX__ : Instructions diverses ==== */
        case 0xF000:
            switch (nn) {
                case 0x07: /* LD Vx, DT - Lire le timer de retard */
                    chip8->V[x] = chip8->delay_timer;
                    break;

                case 0x0A: { /* LD Vx, K - Attendre une pression de touche (BLOQUANT) */
                    /*
                     * Cette instruction ARRETE le CPU jusqu'a ce qu'une touche soit enfoncee.
                     * Nous l'implementons en decrementant PC de 2, afin que le
                     * CPU reexecute cette meme instruction au cycle suivant.
                     * C'est comme une boucle infinie qui ne se brise que sur pression de touche.
                     */
                    bool key_pressed = false;
                    for (int i = 0; i < CHIP8_NUM_KEYS; ++i) {
                        if (chip8->keypad[i]) {
                            chip8->V[x] = i;
                            key_pressed = true;
                            break;
                        }
                    }
                    if (!key_pressed) {
                        chip8->pc -= 2; /* Reexecute cette instruction */
                    }
                    break;
                }

                case 0x15: /* LD DT, Vx - Definir le timer de retard */
                    chip8->delay_timer = chip8->V[x];
                    break;

                case 0x18: /* LD ST, Vx - Definir le timer sonore */
                    chip8->sound_timer = chip8->V[x];
                    break;

                case 0x1E: /* ADD I, Vx - Definir I = I + Vx */
                    chip8->I += chip8->V[x];
                    break;

                case 0x29: /* LD F, Vx - Faire pointer I vers le sprite de police du chiffre Vx */
                    /*
                     * Chaque sprite de police fait 5 octets, stockes de facon sequentielle
                     * a partir de FONTSET_START. Donc le chiffre N est a l'offset N * 5.
                     */
                    chip8->I = CHIP8_FONTSET_START + (chip8->V[x] * 5);
                    break;

                case 0x33: /* LD B, Vx - Stocker le BCD (decimal code binaire) */
                    /*
                     * Prend la valeur dans Vx (0-255) et la separe en
                     * centaines, dizaines et unites, en stockant chaque chiffre a part.
                     *
                     * Exemple : Vx = 234
                     *   memory[I]   = 2  (centaines)
                     *   memory[I+1] = 3  (dizaines)
                     *   memory[I+2] = 4  (unites)
                     *
                     * Les jeux s'en servent pour afficher les scores numeriques a l'ecran.
                     */
                    chip8->memory[chip8->I]     =  chip8->V[x] / 100;
                    chip8->memory[chip8->I + 1] = (chip8->V[x] / 10) % 10;
                    chip8->memory[chip8->I + 2] =  chip8->V[x] % 10;
                    break;

                case 0x55: /* LD [I], Vx - Stocker les registres V0 a Vx en memoire */
                    for (int i = 0; i <= x; ++i) {
                        chip8->memory[chip8->I + i] = chip8->V[i];
                    }
                    break;

                case 0x65: /* LD Vx, [I] - Charger les registres V0 a Vx depuis la memoire */
                    for (int i = 0; i <= x; ++i) {
                        chip8->V[i] = chip8->memory[chip8->I + i];
                    }
                    break;

                default:
                    printf("[CPU] Unknown opcode [0xF___]: 0x%04X\n", opcode);
            }
            break;

        default:
            printf("[CPU] Unknown opcode: 0x%04X\n", opcode);
    }
}
