#include <string.h>
#include <arpa/inet.h>
#include <stdint.h>
#include <sys/types.h>
#include "protocole.h"

void req_inscription(struct inscription req,uint8_t *buf,ssize_t *taille){
    *taille=0;

    uint16_t codereq=htons(req.codereq<<11);//bits suivants seront 0 par defaut
    memcpy(buf+*taille,&codereq,sizeof(codereq));//copie pcq on peut pas envoyer une structure directement
    *taille+=sizeof(codereq);

    memcpy(buf+*taille,req.nom,sizeof(req.nom));
    *taille+=sizeof(req.nom);
    memcpy(buf+*taille,req.cle,sizeof(req.cle));
    *taille+=sizeof(req.cle);

    //uint16_t portudp=htons(req.port_udp);
    //memcpy(buf+*taille,&portudp,sizeof(portudp));
    //*taille+=sizeof(portudp);
}

void prep_billet(uint16_t id_groupe, char *msg, uint16_t id_user, uint8_t *buffer, int *lenTotal) {
    uint16_t CODEREQ = htons(REQ_POSTER_BILLET); 
    uint16_t ID = htons(id_user);                
    uint16_t IDG = htons(id_groupe);            
    uint16_t ZEROS = 0;                        
    uint16_t LEN = htons((uint16_t)strlen(msg)); 

    int i = 0;

    memcpy(buffer + i, &CODEREQ, sizeof(uint16_t));
    i += sizeof(uint16_t);

    memcpy(buffer + i, &ID, sizeof(uint16_t));
    i += sizeof(uint16_t);

    memcpy(buffer + i, &IDG, sizeof(uint16_t));
    i += sizeof(uint16_t);

    memcpy(buffer + i, &ZEROS, sizeof(uint16_t));
    i += sizeof(uint16_t);

    memcpy(buffer + i, &LEN, sizeof(uint16_t));
    i += sizeof(uint16_t);

    memcpy(buffer + i, msg, strlen(msg));
    i += strlen(msg);

    *lenTotal = offset; 
}