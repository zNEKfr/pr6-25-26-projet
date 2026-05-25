#include <stdint.h>
#include <string.h>
#include "protocole.h"

struct Groupe {
    char name[100];
    uint16_t id;
    uint16_t port;
    uint8_t addrmulti[16]; // ipv6 sur 16 octets
    uint16_t iduser[100];
    uint16_t idattente[100];
    uint16_t idadmin;
    struct MessageStocke *messages[1000]; //tableau vers un tableau de pointeur de message à mettre en place proprement ...
    int nbmessage;
    int nb_iduser;
    int nb_idattente;
}; 

// getter setter
uint16_t getid(const struct Groupe *a);
void setid(struct Groupe *a, uint16_t id);
int idappartient(struct Groupe *a, uint16_t idu);
void initialiser_groupe(struct Groupe *g, uint16_t id, uint8_t *ip_bin, char *nom, uint16_t len_nom, uint16_t admin_id);
int verif_admin(struct Groupe *g, uint16_t id_u);
uint16_t getport(const struct Groupe *a);
void setport(struct Groupe *a, uint16_t port);

const char* getname(const struct Groupe *a);
void setname(struct Groupe *a, const char *new_name);

int enregistrer_message_groupe(struct Groupe *grouptab, uint16_t id_groupe, uint16_t id_auteur, char *contenu, uint16_t len);
int recuperer_Message_groupe(struct Groupe *groupetab, uint16_t idgroupe, uint16_t idmessage, uint16_t idrep, uint16_t max_envoi, struct MessageStocke **resultat);
