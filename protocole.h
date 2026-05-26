#ifndef PROTOCOLE_H// pour éviter les inclusions multiples
#define PROTOCOLE_H
#include <stdint.h>
#include <sys/types.h> // pour ssize_t 
#include "historique.h"




#define REQ_INSCRIPTION 1
#define REP_INSCRIPTION 2
#define REQ_CREER_GROUPE 3
#define REP_CREER_GROUPE 4
#define REQ_INVITER_UTILISATEUR 5
#define REP_INVITER_UTILISATEUR 24
#define REQ_POSTER_BILLET 12
#define REP_POSTER_BILLET 13
#define REQ_LISTE_BILLET 16
#define REP_LISTE_BILLET 17
#define REP_NOTIF_BILLET 18
#define REP_ERREUR 31
#define REQ_LISTE_INVITATIONS 6
#define REP_LISTE_INVITATIONS 7
#define REQ_REPONDRE_INVITATION 8
#define REP_REPONDRE_INVITATION 9
#define REQ_LISTE_MEMBRES 10
#define REP_LISTE_MEMBRES 11
#define REP_NOTIF_ACCEPT_INVIT 19
#define REP_NOTIF_QUIT 20
#define REP_NOTIF_FERMETURE 21
#define REP_NOTIF_INVIT 22
#define REP_NOTIF_RECUP 23
#define REQ_REPONDRE_BILLET 14
#define REP_REPONDRE_BILLET 15

//certain protocoles pas respecter


struct inscription {
    uint16_t CODEREQ5_011;
    char NOM[10];
    char CLE[113];
    //uint16_t portudp;
};


struct req_invit{
    uint16_t CODEREQ5_ID11;
    uint16_t IDG11_NB5;
};

struct reponse_inscription {
    uint16_t entete;
    uint16_t PORTUDP;
    char CLE[113];
};

struct creer_groupe {
    uint16_t entete;
    uint16_t LEN;
    char NOMG[];
};

struct reponse_creer_groupe {
    uint16_t TETE;
    uint16_t PORTMDIFF;
    uint8_t IPMDADRR[16];  
    
};
struct notification {
    uint16_t entete;
};
struct notif_config{
    uint16_t port;
    uint8_t addr[16];
};

struct req_liste_mess{
    uint16_t entete;
    uint16_t idg;
    uint16_t numb_r;
};

struct auth {
    uint16_t entete; 
};
void prep_authentification(struct auth *paquet, uint16_t id);

void prep_billet(uint16_t id_groupe, char *msg, uint16_t id_user, uint8_t *buffer, int *lenTotal);

void req_inscription(struct inscription req,uint8_t *buf,ssize_t *taille);
void prep_creer_groupe(uint16_t id, char *nom_grp, uint8_t *buf, int*taille_total);
void prep_demande_invitations(uint16_t id_user, uint8_t *buf, int *taille_total);
void prep_reponse_invitation(uint16_t id_user, uint16_t id_groupe, uint16_t an, uint8_t *buf, int *taille_total);
void prep_demande_membres(uint16_t id_user, uint16_t id_groupe, uint8_t *buf, int *taille_total);
void extraire_demande_liste(uint16_t entete, uint8_t *reststruct,uint16_t *id_u, uint16_t *id_g, uint16_t *numb, uint16_t *numr);
void prep_envoie_listebillet(uint16_t id_groupe, uint16_t nb_billets,struct MessageStocke **messages, uint8_t *buf, int *lenTotal);
void prep_envoie_invitation_user(int id, int idg, uint16_t tab[], int nbid, char *buff, int *taille_total);
void prep_reponse_billet(uint16_t id_user, uint16_t id_groupe, uint16_t numb, char *msg, uint8_t *buf, int *taille_total);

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
#endif