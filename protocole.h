#include <stdint.h>
#define REQ_INSCRIPTION 1
#define REP_INSCRIPTION 2
#define REQ_CREER_GROUPE 3
#define REP_CREER_GROUPE 4
#define REQ_POSTER_BILLET 12
#define REP_POSTER_BILLET 13


struct inscription {
    uint16_t codereq;
    char NOM[10];
    char CLE[113]; //cle publique 
    //uint16_t portudp;
};

struct reponse_inscription {
    uint16_t CODEREQ;
    uint16_t ID;
    uint16_t PORTUDP;
    char CLE[113];
};

struct creer_groupe {
    uint16_t CODEREQ;
    uint16_t ID;
    uint16_t LEN;
    char NOMG[10];
};

struct reponse_creer_groupe {
    uint16_t CODEREQ;
    uint16_t IDG;
};
struct notification {
    uint16_t CODEREQ;  
    uint16_t IDG;
};

void prep_billet(uint16_t id_groupe, char *msg, uint16_t id_user, uint8_t *buffer, int *lenTotal) {
    uint16_t CODEREQ = htons(REQ_POSTER_BILLET); 
    uint16_t ID = htons(id_user);                
    uint16_t IDG = htons(id_groupe);            
    uint16_t ZEROS = 0;                        
    uint16_t LEN = htons((uint16_t)strlen(msg)); 

    int offset = 0;

    memcpy(buffer + offset, &CODEREQ, sizeof(uint16_t));
    offset += sizeof(uint16_t);

    memcpy(buffer + offset, &ID, sizeof(uint16_t));
    offset += sizeof(uint16_t);

    memcpy(buffer + offset, &IDG, sizeof(uint16_t));
    offset += sizeof(uint16_t);
    memcpy(buffer + offset, &ZEROS, sizeof(uint16_t));
    offset += sizeof(uint16_t);

    memcpy(buffer + offset, &LEN, sizeof(uint16_t));
    offset += sizeof(uint16_t);

    memcpy(buffer + offset, msg, strlen(msg));
    offset += strlen(msg);

    *lenTotal = offset; 
}