#include "historique.h"
#include <string.h>

static struct MessageStocke journal[LIMITE_ENTREES]; //tableau de struct où tous les messages sont enregistrées
static int compteurMessages = 0; // Si on garde cette implémentation verfier que compteurMessages <<< à  LIMITE_ENTREES
//On pourrait peut refaire une organisation où on aurait directement une struct groupe où les messages seront stockés et où faire un historique permet de ne pas mélanger tous les messages et les recuperer plus rapidement ?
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

