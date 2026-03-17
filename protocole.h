#include <stdint.h>
#define REQ_INSCRIPTION 1
#define REP_INSCRIPTION 2
#define REQ_CREER_GROUPE 3
#define REP_CREER_GROUPE 4
#define NOTIF_MESSAGE 1

struct inscription {
    uint16_t codereq;
    char nom[10];//pseudo
    char cle[113]; //cle publique
};__attribute__((packed));//pr pas avoir d octet entre les champs

struct reponse_inscription {
    uint16_t codereq;
    uint16_t idClient;
    char cle[113]; 
    uint16_t port_udp; 
};__attribute__((packed)); 

struct creer_groupe {
    uint16_t codereq;
    uint16_t idClient;
    char nomGroupe[10];
};__attribute__((packed));

struct reponse_creer_groupe {
    uint16_t codereq;
    uint16_t idGroupe;
};__attribute__((packed));
struct notification {
    uint16_t codereq;  
    uint16_t id_groupe;
    char pseudo_expediteur[10];
    char contenu[100]; 
} __attribute__((packed));