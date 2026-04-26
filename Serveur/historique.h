#include <stdint.h>

#ifndef HISTORIQUE_H
#define HISTORIQUE_H

#define LIMITE_ENTREES 1000

struct MessageStocke {
    uint16_t idAuteur;
    uint16_t idGroupe;
    uint16_t indiceMessage;
    uint16_t indiceReponse;
    uint16_t longueur;
    char texte[512];
};

struct msgStock{
    uint16_t idAuteur;
    uint16_t indiceMessage;
    uint16_t indiceReponse;
    uint16_t longueur;
    char texte[512];
};

void saveMsg(uint16_t auteur,uint16_t grp, const char* content,uint16_t taille);

int recupMessage(uint16_t grp, uint16_t num, uint16_t rep, struct msgStock* dest);
#endif