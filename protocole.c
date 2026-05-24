#include <string.h>
#include <arpa/inet.h>
#include <stdint.h>
#include <sys/types.h>
#include "protocole.h"
#include "historique.h"


void req_inscription(struct inscription req, uint8_t *buf, ssize_t *taille){
    *taille = 0;

    uint16_t entete = req.CODEREQ5_011;
    memcpy(buf + *taille, &entete, 2);
    *taille+=2;

    memcpy(buf + *taille, req.NOM, 10);
    *taille += 10;

    memcpy(buf + *taille, req.CLE, 113);
    *taille += 113; 
}

void prep_billet(uint16_t id_groupe, char *msg, uint16_t id_utilisateur, uint8_t *buffer, int *lenTotal) {
    uint16_t entete = htons((REQ_POSTER_BILLET << 11) | (id_utilisateur & 0x07FF));
    uint16_t id_g_z = htons((id_groupe&0x07FF)<<5);
    uint16_t len = htons((uint16_t)strlen(msg));

    int i = 0;

    memcpy(buffer + i, &entete, sizeof(uint16_t));
    i += sizeof(uint16_t);

    memcpy(buffer + i, &id_g_z, sizeof(uint16_t));
    i += sizeof(uint16_t);


    memcpy(buffer + i, &len, sizeof(uint16_t));
    i += sizeof(uint16_t);

    memcpy(buffer + i, msg, strlen(msg));
    i += strlen(msg);

    *lenTotal = i; 
}
/*
void extraire_demande_liste(uint16_t entete, uint8_t *reststruct, uint16_t *id_u, uint16_t *id_g, uint16_t *numb, uint16_t *numr) {

    uint16_t ligne2;
    uint16_t ligne3;

    *id_u = entete & 0x07FF; // les 5 premiers bits ont dehja été absorbé
    memcpy(&ligne2, reststruct, 2);
    memcpy(&ligne3, reststruct + 2, 2);
    *id_g = ntohs(ligne2) & 0x07FF; 
    uint16_t tmp = ntohs(ligne3);
    //tiki taka
    *numb = tmp >> 8;      
    *numr = tmp & 0x00FF;  
}*/
void extraire_demande_liste(uint16_t entete, uint8_t *reststruct,uint16_t *id_u, uint16_t *id_g, uint16_t *numb, uint16_t *numr) {
    uint16_t ligne2;
    uint16_t ligne3;

    *id_u = entete & 0x07FF;

    memcpy(&ligne2, reststruct, 2);
    memcpy(&ligne3, reststruct + 2, 2);

    ligne2 = ntohs(ligne2);
    ligne3 = ntohs(ligne3);

    *id_g = ligne2 >> 5;
    *numb = ligne3 >> 5;
    *numr = ligne3 & 0x1F;
}

void prep_envoie_invitation_user(int id, int idg, uint16_t tab[], int nbid, char *buff, int *taille_total){    
    int tete_ecriture=0;
    uint16_t entete1=htons((REQ_INVITER_UTILISATEUR & 0x1F)<<11|(id & 0x7FF));
    memcpy(buff, &entete1, sizeof(entete1));
    tete_ecriture+=2;
    uint16_t entete2=htons(((idg & 0x7FF)<<5) | ((nbid & 0x1F)));
    memcpy(buff+tete_ecriture,&entete2, sizeof(entete2));
    tete_ecriture+=2;

    for (int i=0; i<nbid ; i++) {
        uint16_t ligne = htons((tab[i]& 0x7FF)<<5);
        memcpy(buff+tete_ecriture, &ligne, sizeof(ligne));
        tete_ecriture+=2; 
    }

    *taille_total = tete_ecriture;
}

void prep_envoie_listebillet(uint16_t id_groupe, uint16_t nb_billets, struct MessageStocke **messages, uint8_t *buf, int *lenTotal) { //len total à 1000 mais à voir en fonction des differents paramètres à prendre en compte 
    int tete_ecriture = 0;
    uint16_t entete = htons((REP_LISTE_BILLET << 11) | (id_groupe & 0x07FF));
    memcpy(buf + tete_ecriture, &entete, 2);
    tete_ecriture += 2;
    uint16_t nb_be = htons(nb_billets);
    memcpy(buf + tete_ecriture, &nb_be, 2);
    tete_ecriture += 2;
    for (int j = 0; j < nb_billets; j++) {
        struct MessageStocke *m = messages[j];
        uint16_t id_auteur_zeros = htons((m->idAuteur & 0x07FF) << 5);
        memcpy(buf + tete_ecriture, &id_auteur_zeros, 2);
        tete_ecriture += 2;
        uint16_t numb_numr = htons(((m->indiceMessage & (0x07FF)) << 5) | (m->indiceReponse & 0x1F));
        memcpy(buf + tete_ecriture, &numb_numr, 2);
        tete_ecriture += 2;
        uint16_t len_msg = htons(m->longueur);
        memcpy(buf + tete_ecriture, &len_msg, 2);
        tete_ecriture += 2;
        memcpy(buf + tete_ecriture, m->texte, m->longueur);
        tete_ecriture += m->longueur;
    }

    *lenTotal = tete_ecriture;
}

void prep_authentification(struct auth *paquet , uint16_t id){ // pr dire au serveur que je suis authentifier 
    paquet->entete = htons((0 << 11) | (id & 0x07FF));
}


void prep_creer_groupe(uint16_t id, char *nom_grp, uint8_t *buf, int*taille_total){
    uint16_t entete=htons((REQ_CREER_GROUPE<<11)|(id&0x07FF));
    uint16_t len_nom=(uint16_t)strlen(nom_grp);
    uint16_t len=htons(len_nom);

    int i=0;
    memcpy(buf+i,&entete,2);
    i+=2;
    memcpy(buf+i,&len,2);
    i+=2;
    memcpy(buf+i,nom_grp,len_nom);
    i+=len_nom;
    *taille_total=i;
}

void prep_demande_invitations(uint16_t id_user, uint8_t *buf, int *taille_total) {
    uint16_t entete = htons((REQ_LISTE_INVITATIONS << 11) | (id_user & 0x07FF));
    memcpy(buf, &entete, 2);
    *taille_total = 2;
}
void prep_reponse_invitation(uint16_t id_user, uint16_t id_groupe, uint16_t an, uint8_t *buf, int *taille_total) {
    uint16_t entete = htons((REQ_REPONDRE_INVITATION << 11) | (id_user & 0x07FF));
    uint16_t ligne2 = htons(((id_groupe & 0x07FF) << 5) | ((an & 0x03) << 3));

    memcpy(buf, &entete, 2);
    memcpy(buf + 2, &ligne2, 2);

    *taille_total = 4;
}
void prep_demande_membres(uint16_t id_user, uint16_t id_groupe, uint8_t *buf, int *taille_total) {
    uint16_t entete = htons((REQ_LISTE_MEMBRES << 11) | (id_user & 0x07FF));
    uint16_t ligne2 = htons((id_groupe & 0x07FF) << 5);

    memcpy(buf, &entete, 2);
    memcpy(buf + 2, &ligne2, 2);

    *taille_total = 4;
}



static ssize_t recv_securise(int fd,void *buf,size_t n) {
    size_t recu=0;
    while (recu< n) {
        ssize_t r =recv(fd,(char*)buf+recu, n-recu,0);
        if (r<=0) return r;
        recu+=r;
    }
    return recu;
}

static ssize_t send_securise(int fd,void *buf,size_t n) {
    size_t envoye=0;
    while (envoye< n) {
        ssize_t r =send(fd,(char*)buf+envoye, n-envoye,0);
        if (r<=0) return r;
        envoye+=r;
    }
    return envoye;
}