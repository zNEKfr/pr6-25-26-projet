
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

    if (id_groupe >= 100) {
        fprintf(stderr, "err l'id du groupe %d est pas valide (doit être entre 0 et 99)\n", id_groupe);
        return -1;
    }

    struct Groupe *g = &grouptab[id_groupe];
    if (g->nbmessage >= 1000) {
        fprintf(stderr, "err groupe %d a atteint le nombre max de messages (1000)\n", id_groupe);
        return -1;
    }

    struct MessageStocke *Message = (struct MessageStocke *) malloc(sizeof(struct MessageStocke));
    if (Message == NULL){
        perror("erreur au niveau malloc message");
        return -1;
    } 

    Message->idAuteur = id_auteur;
    Message->idGroupe = id_groupe;
    Message->indiceReponse = 0; 
    Message->indiceMessage = (uint16_t)g->nbmessage;
    Message->longueur = len;
    
    memset(Message->texte, 0, 512);
    if (contenu != NULL && len > 0) {
        int taille_a_copier = (len < 511) ? len : 511;
        memcpy(Message->texte, contenu, taille_a_copier);
        Message->texte[taille_a_copier] = '\0'; // pr securiser au cas ou len serait plus grand que 511
    }

    g->messages[g->nbmessage] = Message;
    g->nbmessage++;

    return 0; 
}


int recuperer_Message_groupe(struct Groupe *groupetab, uint16_t idgroupe, uint16_t idmessage, uint16_t idrep, uint16_t max_envoi, struct MessageStocke **resultat) {
    
    int index_recherche = 0;
    int tmpdepart = -1;

    if (idgroupe >= 100) return 0; 
    struct Groupe *g = &groupetab[idgroupe];

    if (idmessage == 0 && idrep == 0) {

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
    for (int j=tmpdepart+1;index_recherche< max_envoi&&j<g->nbmessage;j++) {

        
        resultat[index_recherche++] = g->messages[j];
    }

    return index_recherche;  
}

int preparer_historique_reseau(struct Groupe *groupetab, uint16_t idgroupe, uint16_t num_billet, struct msgStock *dest) {
    
    if (idgroupe <0||idgroupe >= 100) return 0;
    struct Groupe *g=&groupetab[idgroupe];

    int nb_ajoutes=0;


    for (int i=0;i<g->nbmessage;i++) {
        struct MessageStocke *m=g->messages[i];

        if (num_billet== 0||m->indiceMessage>=num_billet) {
            
            dest[nb_ajoutes].idAuteur=htons(m->idAuteur);
            dest[nb_ajoutes].indiceMessage=htons(m->indiceMessage);
            dest[nb_ajoutes].indiceReponse=htons(m->indiceReponse);
            dest[nb_ajoutes].longueur=htons(m->longueur);
            
            memset(dest[nb_ajoutes].texte,0,512);
            memcpy(dest[nb_ajoutes].texte,m->texte, m->longueur);

            nb_ajoutes++;
            if (nb_ajoutes>=10) break;
        }
    }

    return nb_ajoutes; 
}


int idappartient(struct Groupe *g, uint16_t id_u) {
    for (int i = 0; i<g->nb_iduser;i++) {
        if (g->iduser[i]==id_u) return 1;
    }
    return 0;
}

int verif_admin(struct Groupe *g, uint16_t id_u) {
    return g->idadmin == id_u;
}