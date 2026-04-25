#ifndef gamelib_h
#define gamelib_h

// --- robine varie da portarsi dietro ---

// sti qua sono gli oggetti che scegli all'inizio o compri
// occhio: iniziano da 0, serve per l'indice degli array dopo
enum tipo_oggetto { emf, spirit_box, videocamera, calmante, sale };

// sti qua invece li trovi per terra mentre giri
// partono da 5 così non facciamo casino con quelli sopra
enum tipo_oggetto_zona { adrenalina = 5, cento_dollari, coltello, nessun_oggetto };

// queste sono le prove che servono per vincere
// se raccogli la prova_emf (9) ti serve l'oggetto emf (0) nello zaino
enum tipo_prova { prova_emf = 9, prova_spirit_box, prova_videocamera, nessuna_prova };

// i posti dove puoi andare a morire male
enum tipo_zona { caravan, cucina, soggiorno, camera, bagno, garage, seminterrato };

// --- le strutture (il cuore del delirio) ---

typedef struct zona_mappa {
    enum tipo_zona zona;      // che stanza è?
    enum tipo_prova prova;    // c'è una prova? (90% no se hai sfiga)
    enum tipo_oggetto_zona oggetto; // c'è qualche drop utile?
    struct zona_mappa* prossima_zona; // puntatore alla prossima stanza (lista concatenata)
} zona_mappa;

typedef struct giocatore {
    char nome_giocatore[100];
    int sanita_mentale;       // se arriva a 0 ciao proprio
    zona_mappa* posizione;    // dove sta il poveretto ora
    unsigned char zaino[4];   // qua ci ficchiamo i valori delle enum (0-11)
    int eliminato;            // flag: 0 sei vivo, 1 sei un fantasma pure tu
} giocatore;

// --- le tre funzioni che il prof vuole vedere nel main ---
void imposta_gioco();
void gioca();
void termina_gioco();

#endif