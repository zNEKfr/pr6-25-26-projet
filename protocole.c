#include <string.h>
#include <arpa/inet.h>
#include <stdint.h>
#include <sys/types.h>
#include "protocole.h"

void req_inscription(struct inscription req,uint8_t *buf,ssize_t *taille){
    *taille=0;

    uint16_t codereq=htons(req.codereq);
    memcpy(buf+*taille,&codereq,sizeof(codereq));//copie pcq on peut pas envoyer une structure directement
    *taille+=sizeof(codereq);

    memcpy(buf+*taille,req.nom,10);
    *taille+=sizeof(req.nom);
    memcpy(buf+*taille,req.cle,113);
    *taille+=sizeof(req.cle);

    uint16_t portudp=htons(req.port_udp);
    memcpy(*buf+*taille,&portudp,sizeof(portudp));
    *taille+=sizeof(portudp);
}