
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <errno.h>
#include "../protocole.h"
#include "historique.h"
#include "Groupe.h"

int enregistrer_message_groupe(struct Groupe *grouptab, uint16_t id_groupe, uint16_t id_auteur, char *contenu, uint16_t len) {
    int index_g = id_groupe;
    
    if (index_g >= 100) {
        perror("impossiilité de creer le groupe, index non convenancle");
        return -1;
    }

    struct Groupe *g = &grouptab[index_g];

    if (g->nbmessage >= 1000) {
    perror("nb de message elevé");
    return -1;
    }


    struct MessageStocke *Message= (struct MessageStocke *) malloc(sizeof(struct MessageStocke));
    if (Message == NULL){
        perror("message nulle");
        return -1;
    } 
    Message->idAuteur = id_auteur;
    Message->idGroupe = id_groupe;
    Message->indiceReponse = 0; // à modifier mais on garde pour l'instant
    Message->indiceMessage = g->nbmessage;
    Message->longueur = len;
    
    memset(Message->texte, 0, 512);
    int taille_a_copier = (len < 511) ? len : 511;
    memcpy(Message->texte, contenu, taille_a_copier);

    g->messages[g->nbmessage] = Message;
    g->nbmessage++;

    return 0; 
}



int recuperer_Message_groupe(struct Groupe *groupetab, uint16_t idgroupe, uint16_t idmessage, uint16_t idrep, uint16_t max_envoi, struct MessageStocke **resultat) {
    
    int index_recherche = 0;
    int tmpdepart = -1;

    if (idgroupe >= 100) return 0; 
    struct Groupe *g = &groupetab[idgroupe];

    //cas où l'on veut tout l'historique depuis ke premier mess 
    if (idmessage == 0 && idrep == 0) {
    int index_recherche = 0;
        for (int j = 0; index_recherche < max_envoi && j < g->nbmessage; j++) {
            resultat[index_recherche++] = g->messages[j];
        }
        return index_recherche;
    }

    for (int i = 0; i < g->nbmessage; i++) {
        if (g->messages[i]->indiceMessage == idmessage && g->messages[i]->indiceReponse == idrep) {
            tmpdepart = i;
            break;
        }
    }
    if (tmpdepart == -1) return 0;
    for (int j = tmpdepart + 1;  index_recherche < max_envoi && j < g->nbmessage; j++) { //le billet initial est ] de la liste
        resultat[index_recherche] = g->messages[j];
        index_recherche++;
    }

    return index_recherche; 
}