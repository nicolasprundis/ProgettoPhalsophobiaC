#include "gamelib.h"
#include <stdio.h>
#include <stdlib.h>

// questo è il file principale. serve solo a lanciare le funzioni
// che stanno dentro gamelib.c. non scriverci troppa roba qua!

int main() {
    int scelta = 0;
    int fine_programma = 0;

    printf("--- benvenuto su phalsophobia (versione tarocca) ---\n");
    printf("premi invio per continuare...\n");
    while(getchar() != '\n'); // aspetta che premi invio

    do {
        printf("\n=== menu principale ===\n");
        printf("1) imposta partita (fallo sempre per primo!)\n");
        printf("2) inizia a giocare\n");
        printf("3) chiudi tutto e scappa\n");
        printf("scelta: ");

        // controllo che l'utente inserisca un numero e non lettere
        if (scanf("%d", &scelta) != 1) {
            printf("oh, devi mettere un numero! riprova.\n");
            while(getchar() != '\n'); // pulisce il buffer se scrivi cavolate
            continue;
        }

        switch(scelta) {
            case 1:
                imposta_gioco(); // crea i giocatori e la mappa
                break;
            case 2:
                gioca(); // fa partire i turni (sperando non crashi)
                break;
            case 3:
                termina_gioco(); // libera la memoria e pulisce tutto
                fine_programma = 1;
                break;
            default:
                printf("numero sbagliato, metti 1, 2 o 3!\n");
        }

    } while(!fine_programma);

    printf("ci becchiamo alla prossima infestazione!\n");
    return 0;
}