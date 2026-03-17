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
    //uint16_t portudp; voir si on garde ça (voir msg prof matrix)
};

struct reponse_inscription {
    uint16_t codereq;
    uint16_t idClient;
    char cle[113]; 
    uint16_t port_udp; 
};

struct creer_groupe {
    uint16_t codereq;
    uint16_t idClient;
    char nomGroupe[10];
};

struct reponse_creer_groupe {
    uint16_t codereq;
    uint16_t idGroupe;
};
struct notification {
    uint16_t codereq;  
    uint16_t id_groupe;
    char pseudo_expediteur[10];
    char contenu[100]; 
};