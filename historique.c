#include "historique.h"
#include <string.h>

static struct MessageStocke journal[LIMITE_ENTREES];
static int compteurMessages = 0;

void enregistrerMessage(uint16_t auteur, uint16_t groupe, const char* contenu, uint16_t taille) {
    if (compteurMessages >= LIMITE_ENTREES) {
        return; 
    }

    struct MessageStocke* entree = &journal[compteurMessages];

    entree->idAuteur = auteur;
    entree->idGroupe = groupe;
    entree->indiceMessage = compteurMessages;
    entree->indiceReponse = 0; 
    entree->longueur = taille;

    int limiteCopie = (taille < 511) ? taille : 511;
    memcpy(entree->texte, contenu, limiteCopie);
    entree->texte[limiteCopie] = '\0';

    compteurMessages++;
}

int recupererMessage(uint16_t groupe, uint16_t numero, uint16_t reponse, struct MessageStocke* destination) {
    // faudrai l'implementer 
    return 0;
}
