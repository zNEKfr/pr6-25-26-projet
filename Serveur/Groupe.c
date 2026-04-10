
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <errno.h>
#include "protocole.h"
#include "historique.h"
#include "Groupe.h"

int enregistrer_message_groupe(struct Groupe *grouptab, uint16_t id_groupe, uint16_t id_auteur, char *contenu, uint16_t len) {
    int index_g = id_groupe;
    
    if (index_g < 0 || index_g >= 100) {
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
    Message->indiceMessage = g->nbmessage;
    Message->longueur = len;
    
    memset(Message->texte, 0, 512);
    int taille_a_copier = (len < 511) ? len : 511;
    memcpy(Message->texte, contenu, taille_a_copier);

    g->messages[g->nbmessage] = Message;
    g->nbmessage++;

    return 0; 
}