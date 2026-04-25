Phalsofobia - Progetto universitario realizzato in C
Il "gioco" simula un’indagine paranormale in cui un team di investigatori (da 1 a 4 giocatori) esplora una mappa generata dinamicamente per raccogliere prove.
L’obiettivo è raccogliere tutte le prove necessarie per vincere, prima che la sanità mentale dei giocatori si esaurisca a causa degli attacchi del fantasma.

Architettura modulare:
main.c → gestione input/output
gamelib.c → logica di gioco
gamelib.h → def

Compilazione ed Esecuzione:
gcc -Wall -std=c11 main.c gamelib.c -o main
./main

Gioco:
Creazione dei giocatori e scelta della difficoltà
Generazione e gestione della mappa di gioco
Esplorazione delle stanze e raccolta oggetti
Interazione con eventi casuali e gestione della sanità mentale