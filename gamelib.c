#include "gamelib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// --- variabili che servono solo a noi qui dentro ---
static giocatore* giocatori[4];      // array di puntatori ai poveri cristi
static int num_giocatori = 0;        // quanti ne abbiamo in partita
static int prob_fantasma = 0;        // quanto ci fa male il fantasma (0-100)
static zona_mappa* pfirst = NULL;    // l'inizio della lista delle stanze
static zona_mappa* plast = NULL;     // la fine, utile per aggiungere roba veloce
static int prove_caravan[3] = {0};   // quante prove abbiamo nel caravan (EMF, spirit_box, videocamera)
// --- prototipi delle funzioni locali (così il compilatore non rompe) ---
static void inserisci_zona();
static void cancella_zona();
static void crea_mappa();
static void turno_giocatore(giocatore* g);
// zona speciale dove si parte sempre
static zona_mappa caravan_zona = {caravan, nessuna_prova, nessun_oggetto, NULL};

// --- helper: funzioni veloci per non scrivere 1000 switch ---
// queste servono per stampare i nomi invece dei numeri delle enum

static const char* prendi_nome_zona(enum tipo_zona z) {
    const char* nomi[] = {"caravan", "cucina", "soggiorno", "camera", "bagno", "garage", "seminterrato"};
    return nomi[z];
}

static const char* get_nome_oggetto(int obj) {
    switch(obj) {
        case 5: return "adrenalina";
        case 6: return "100 dollari";
        case 7: return "coltello";
        default: return "nessun oggetto";
    }
}

static const char* get_nome_prova(int prova) {
    switch(prova) {
        case 9: return "prova EMF";
        case 10: return "prova spirit box";
        case 11: return "prova videocamera";
        default: return "nessuna prova";
    }
}

// questa funzione controlla se abbiamo vinto (tutte e 3 le prove nel caravan)
static int controlla_vittoria() {
    return (prove_caravan[0] > 0 && prove_caravan[1] > 0 && prove_caravan[2] > 0);
}
static void crea_mappa() {
    int scelta_mappa;
    do {
        printf("\n--- menu mappa ---\n");
        printf("1) aggiungi una zona (ne servono almeno 2-3 per divertirsi)\n");
        printf("2) cancella ultima zona\n");
        printf("3) finisci e torna al menu principale\n");
        printf("scelta: ");
        scanf("%d", &scelta_mappa);
        while(getchar() != '\n');

        switch(scelta_mappa) {
            case 1: inserisci_zona(); break;
            case 2: cancella_zona(); break;
            case 3: 
                if(pfirst == NULL) printf("non puoi giocare senza stanze!\n");
                else printf("mappa salvata.\n");
                break;
            default: printf("scelta non valida.\n");
        }
    } while (scelta_mappa != 3 || pfirst == NULL);
}

void imposta_gioco() {
    // se c'era già una partita, puliamo tutto prima di rifarla
    // evita di occupare memoria all'infinito (memory leak)
    termina_gioco(); 

    printf("\n--- settaggio partita ---\n");
    
    // 1. quanti siamo?
    do {
        printf("quanti giocatori siete? (1-4): ");
        if (scanf("%d", &num_giocatori) != 1) num_giocatori = 0;
        while(getchar() != '\n'); // pulisci buffer
    } while (num_giocatori < 1 || num_giocatori > 4);

    // 2. creiamo i giocatori uno per uno
    for (int i = 0; i < num_giocatori; i++) {
        giocatori[i] = (giocatore*) malloc(sizeof(giocatore)); // alloca spazio
        
        printf("nome giocatore %d: ", i + 1);
        fgets(giocatori[i]->nome_giocatore, 100, stdin);
        giocatori[i]->nome_giocatore[strcspn(giocatori[i]->nome_giocatore, "\n")] = 0; // toglie l'invio
        
        giocatori[i]->sanita_mentale = 100;
        giocatori[i]->eliminato = 0;
        giocatori[i]->posizione = &caravan_zona; // tutti iniziano al calduccio nel caravan
        
        // zaino vuoto (usiamo '/' come avevi deciso tu)
        memset(giocatori[i]->zaino, '/', 4);
        
        printf("giocatore %s creato e pronto a morire!\n", giocatori[i]->nome_giocatore);
    }

    // 3. difficoltà (serve per la probabilità del fantasma)
    int diff;
    do {
        printf("scegli difficolta' (1=easy, 2=medium, 3=nightmare): ");
        scanf("%d", &diff);
        while(getchar() != '\n');
    } while (diff < 1 || diff > 3);
    
    prob_fantasma = (diff == 1) ? 20 : (diff == 2) ? 50 : 80;
    printf("gioco impostato. ora ricordati di creare la mappa (prossimo step)!\n");
crea_mappa();

  }

// questa funzione crea una singola zona e la attacca alla fine della lista
static void inserisci_zona() {
    // allochiamo lo spazio per la nuova stanza
    zona_mappa* nuova = (zona_mappa*) malloc(sizeof(zona_mappa));
    if (nuova == NULL) {
        printf("memoria finita, il pc sta implodendo!\n");
        return;
    }

    // 1. settiamo i dati della stanza a caso
    nuova->zona = (rand() % 6) + 1; // pesca tra cucina (1) e seminterrato (6)
    
    // decidiamo se c'e' una prova (40% nessuna, 60% una delle tre)
    int r_prova = rand() % 100;
    if (r_prova < 40) nuova->prova = nessuna_prova;
    else nuova->prova = (rand() % 3) + 9; // pesca tra 9, 10 o 11

    // decidiamo l'oggetto a terra (stessa logica ignorante)
    int r_obj = rand() % 100;
    if (r_obj < 25) nuova->oggetto = adrenalina;
    else if (r_obj < 50) nuova->oggetto = cento_dollari;
    else if (r_obj < 75) nuova->oggetto = coltello;
    else nuova->oggetto = nessun_oggetto;

    nuova->prossima_zona = NULL; // per ora non punta a niente

    // 2. attacchiamo la stanza alla lista
    if (pfirst == NULL) {
        // e' la prima stanza che creiamo!
        pfirst = nuova;
        plast = nuova;
        // il caravan punta sempre alla prima stanza creata
        caravan_zona.prossima_zona = pfirst;
    } else {
        // la attacchiamo dopo l'ultima che abbiamo messo
        plast->prossima_zona = nuova;
        plast = nuova; // ora l'ultima e' questa qui
    }

    printf("aggiunta zona: %s (oggetto: %d, prova: %d)\n", 
            prendi_nome_zona(nuova->zona), nuova->oggetto, nuova->prova);
}

// questa serve a cancellare l'ultima zona se hai cambiato idea
static void cancella_zona() {
    if (pfirst == NULL) {
        printf("non c'e' niente da cancellare, sveglia!\n");
        return;
    }

    if (pfirst == plast) {
        // c'e' solo una stanza
        free(pfirst);
        pfirst = NULL;
        plast = NULL;
        caravan_zona.prossima_zona = NULL;
    } else {
        // dobbiamo trovare la penultima stanza per staccare l'ultima
        zona_mappa* penultima = pfirst;
        while (penultima->prossima_zona != plast) {
            penultima = penultima->prossima_zona;
        }
        free(plast); // liberiamo l'ultima
        penultima->prossima_zona = NULL; // la penultima diventa ultima
        plast = penultima;
    }
    printf("ultima zona rimossa con successo.\n");
}

// questa funzione gestisce il turno del singolo giocatore
static void turno_giocatore(giocatore* g) {
    if (g->eliminato) {return;}

    int scelta = 0;
    printf("\n--- turno di %s ---\n", g->nome_giocatore);
    printf("sanita' mentale: %d | posizione: %s\n", 
            g->sanita_mentale, prendi_nome_zona(g->posizione->zona));
    
    printf("che vuoi fare?\n");
    printf("1) avanza alla prossima stanza\n");
    printf("2) cerca oggetti per terra\n");
    printf("3) prova a raccogliere una prova\n");
    printf("4) torna verso il caravan\n");
    printf("5) passa il turno\n");
    printf("6) usa un oggetto\n");
    printf("scelta: ");
    scanf("%d", &scelta);
    while(getchar() != '\n');

    switch(scelta) {
        case 1:
            if (g->posizione->prossima_zona != NULL) {
                g->posizione = g->posizione->prossima_zona;
                printf("sei entrato in: %s\n", prendi_nome_zona(g->posizione->zona));
                
                // Rigenerare la prova con probabilità (40% nessuna, 60% una delle tre)
                int r_prova = rand() % 100;
                if (r_prova < 40) {
                    g->posizione->prova = nessuna_prova;
                    printf("Nessuna prova in questa zona.\n");
                } else {
                    g->posizione->prova = (rand() % 3) + 9; // genera 9, 10 o 11
                    printf("C'e' una prova qui: %s\n", get_nome_prova(g->posizione->prova));
                }
            } else {
                printf("muro! non c'e' nulla dopo questa stanza.\n");
            }
            break;
        
           case 2: // cerca oggetti
    if (g->posizione->oggetto != nessun_oggetto) {
        int preso = 0;
        for (int i = 0; i < 4; i++) {
            if (g->zaino[i] == '/') { // cerco slot vuoto
                g->zaino[i] = g->posizione->oggetto;
                printf("hai raccolto: %s!\n", get_nome_oggetto(g->posizione->oggetto));
                g->posizione->oggetto = nessun_oggetto; // la stanza ora è vuota
                preso = 1;
                break;
            }
        }
        if (!preso) printf("zaino pieno! non puoi prendere altro.\n");
    } else {
        printf("hai frugato ovunque, ma in questa stanza non c'e' nulla.\n");
    }
    break;
            printf("hai frugato in giro...\n"); 
            break;
        case 3:
            printf("stai cercando prove...\n");
            if(g->posizione->prova != nessuna_prova){
              int preso = 0;
              for (int i = 0; i < 4; i++)
              {
                
            if (g->zaino[i] == '/') { // cerco slot vuoto
                g->zaino[i] = g->posizione->prova;
                printf("hai raccolto: %s!\n", get_nome_prova(g->posizione->prova));
                g->posizione->prova = nessuna_prova; // la stanza ora è vuota
                preso = 1;
                break;
            }
        }
        if (!preso) printf("zaino pieno! non puoi prendere altro.\n");
    } else {
        printf("hai frugato ovunque, ma in questa stanza non c'e' nulla.\n");
    }
    break;
    
            case 4:
            printf("stai scappando verso il caravan...\n");
            g->posizione = &caravan_zona;
            printf("sei al sicuro (per ora) nel caravan.\n");
            
            // Nel caravan: deposita le prove
            printf("\nVuoi depositare le prove nel caravan?\n");
            for (int i = 0; i < 4; i++) {
                if (g->zaino[i] == 9) { // prova EMF
                    printf("- Hai una prova EMF! Depositi? (s/n): ");
                    char risposta;
                    scanf(" %c", &risposta);
                    while(getchar() != '\n');
                    if (risposta == 's' || risposta == 'S') {
                        prove_caravan[0]++;
                        g->zaino[i] = '/';
                        printf("Prova EMF depositata nel caravan!\n");
                    }
                }
                else if (g->zaino[i] == 10) { // prova spirit box
                    printf("- Hai una prova Spirit Box! Depositi? (s/n): ");
                    char risposta;
                    scanf(" %c", &risposta);
                    while(getchar() != '\n');
                    if (risposta == 's' || risposta == 'S') {
                        prove_caravan[1]++;
                        g->zaino[i] = '/';
                        printf("Prova Spirit Box depositata nel caravan!\n");
                    }
                }
                else if (g->zaino[i] == 11) { // prova videocamera
                    printf("- Hai una prova Videocamera! Depositi? (s/n): ");
                    char risposta;
                    scanf(" %c", &risposta);
                    while(getchar() != '\n');
                    if (risposta == 's' || risposta == 'S') {
                        prove_caravan[2]++;
                        g->zaino[i] = '/';
                        printf("Prova Videocamera depositata nel caravan!\n");
                    }
                }
            }
            
            // Mostra lo stato delle prove nel caravan
            printf("\nProve nel caravan: EMF=%d, Spirit Box=%d, Videocamera=%d\n",
                    prove_caravan[0], prove_caravan[1], prove_caravan[2]);
            break;
      case 5:
            printf("hai passato il turno. il fantasma ringrazia.\n");
            break;
        case 6:
            printf("che oggetto vuoi usare?\n");
            printf("Oggetti nel zaino:\n");
            int scelta_obj = 0;
            for (int i = 0; i < 4; i++) {
                if (g->zaino[i] != '/' && g->zaino[i] >= 5 && g->zaino[i] <= 7) {
                    printf("(%d) %s\n", i+1, get_nome_oggetto(g->zaino[i]));
                }
            }
            printf("Scelta (0 per annullare): ");
            scanf("%d", &scelta_obj);
            while(getchar() != '\n');
            
            if (scelta_obj >= 1 && scelta_obj <= 4) {
                int idx = scelta_obj - 1;
                if (g->zaino[idx] == 5) { // adrenalina
                    printf("Usi l'adrenalina! Avanzi di 2 zone!\n");
                    for (int j = 0; j < 2; j++) {
                        if (g->posizione->prossima_zona != NULL) {
                            g->posizione = g->posizione->prossima_zona;
                        }
                    }
                    printf("Sei in: %s\n", prendi_nome_zona(g->posizione->zona));
                    g->zaino[idx] = '/';
                } 
                else if (g->zaino[idx] == 6) { // cento_dollari
                    printf("Usi i 100 dollari! Riduci la probabilita' del fantasma!\n");
                    printf("Fantasma ha meno voglia di fare danni stavolta!\n");
                    g->zaino[idx] = '/';
                } 
                else if (g->zaino[idx] == 7) { // coltello
                    printf("Usi il coltello! Attacchi un giocatore nella stessa zona!\n");
                    int colpito = 0;
                    for (int i = 0; i < num_giocatori; i++) {
                        if (giocatori[i]->posizione == g->posizione && giocatori[i] != g) {
                            giocatori[i]->sanita_mentale -= 30;
                            if (giocatori[i]->sanita_mentale <= 0) {
                                giocatori[i]->sanita_mentale = 0;
                                giocatori[i]->eliminato = 1;
                                printf("%s e' stato colpito e e' impazzito!\n", giocatori[i]->nome_giocatore);
                            } else {
                                printf("%s e' stato colpito! Sanita' -30!\n", giocatori[i]->nome_giocatore);
                            }
                            colpito = 1;
                            break;
                        }
                    }
                    if (!colpito) printf("Non c'e' nessuno da colpire qui!\n");
                    g->zaino[idx] = '/';
                }
            }
            break;
        default:
            printf("scelta del cavolo, hai perso il turno per la confusione.\n");
    }

    // --- il momento della sfiga: attacco del fantasma ---
    // dopo ogni azione, c'e' una chance che il fantasma ti becchi
    if (rand() % 100 < prob_fantasma) {
        printf("!!! attenzione: il fantasma ti ha tirato i piedi !!!\n");
        g->sanita_mentale -= 15;
        if (g->sanita_mentale <= 0) {
            g->sanita_mentale = 0;
            g->eliminato = 1;
            printf("sei impazzito del tutto! sei fuori dai giochi.\n");
        }
    }
}

// questa e' la funzione principale chiamata dal main
void gioca() {
    if (num_giocatori == 0 || pfirst == NULL) {
        printf("ma dove vai? imposta il gioco e la mappa prima!\n");
        return;
    }

    int partita_finita = 0;

    while (!partita_finita) {
        int vivi = 0;

        // facciamo giocare tutti quelli che non sono ancora schiattati
        for (int i = 0; i < num_giocatori; i++) {
            if (!giocatori[i]->eliminato) {
                turno_giocatore(giocatori[i]);
                vivi++;
            }
        }

        // se sono tutti eliminati, il gioco finisce
        if (vivi == 0) {
            printf("\n--- game over: il fantasma ha vinto e voi siete tutti matti ---\n");
            partita_finita = 1;
        }

        // controlla se abbiamo vinto (tutte le prove nel caravan)
        if (controlla_vittoria()) {
            printf("\n*** VITTORIA! AVETE TROVATO TUTTE LE PROVE! ***\n");
            printf("Il fantasma e' stato identificato: SIETE GENI!\n");
            partita_finita = 1;
        }
    }
}

void termina_gioco() {
    printf("\npulizia della memoria in corso...\n");

    // 1. liberiamo la lista delle zone
    // dobbiamo farlo con un puntatore temporaneo altrimenti perdiamo il filo
    zona_mappa* corrente = pfirst;
    while (corrente != NULL) {
        zona_mappa* temp = corrente; // salviamo la stanza attuale
        corrente = corrente->prossima_zona; // passiamo alla prossima
        free(temp); // ora possiamo distruggere quella vecchia
    }
    pfirst = NULL;
    plast = NULL;
    caravan_zona.prossima_zona = NULL;
    prove_caravan[0] = 0;
    prove_caravan[1] = 0;
    prove_caravan[2] = 0;

    // 2. liberiamo i giocatori
    for (int i = 0; i < 4; i++) {
        if (giocatori[i] != NULL) {
            free(giocatori[i]); // libera la memoria del povero cristo
            giocatori[i] = NULL; // importantissimo: rimettiamo a null per evitare errori futuri
        }
    }

    num_giocatori = 0;
    printf("tutto pulito. alla prossima!\n");
}