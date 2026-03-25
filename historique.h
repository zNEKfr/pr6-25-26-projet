#ifndef HISTORIQUE_H
#define HISTORIQUE_H

#include <stdint.h>

#define LIMITE_ENTREES 1000

struct MessageStocke {
    uint16_t idAuteur;
    uint16_t idGroupe;
    uint16_t indiceMessage;
    uint16_t indiceReponse;
    char texte[512];
    uint16_t longueur;
};

void enregistrerMessage(uint16_t auteur, uint16_t groupe, const char* contenu, uint16_t taille);
int recupererMessage(uint16_t groupe, uint16_t numero, uint16_t reponse, struct MessageStocke* destination);

#endif
