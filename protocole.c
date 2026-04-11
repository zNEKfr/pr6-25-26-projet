#include <string.h>
#include <arpa/inet.h>
#include <stdint.h>
#include <sys/types.h>
#include "protocole.h"

void req_inscription(struct inscription req,uint8_t *buf,ssize_t *taille){
    *taille=0;

    uint16_t codereq=htons(req.CODEREQ<<11);//bits suivants seront 0 par defaut
    memcpy(buf+*taille,&codereq,sizeof(codereq));//copie pcq on peut pas envoyer une structure directement
    *taille+=sizeof(codereq);

    memcpy(buf+*taille,req.NOM,sizeof(req.NOM));
    *taille+=sizeof(req.NOM);
    memcpy(buf+*taille,req.CLE,sizeof(req.CLE));
    *taille+=sizeof(req.CLE);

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

    *lenTotal = i; 
}

void extraire_demande_liste(uint16_t entete, uint8_t *reststruct, uint16_t *id_u, uint16_t *id_g, uint16_t *numb, uint16_t *numr) {

    uint16_t ligne2;
    uint16_t ligne3;

    *id_u = entete & 0x07FF; // les 5 premiers bits ont dehja été absorbé
    memcpy(&ligne2, reststruct, 2);
    memcpy(&ligne3, reststruct + 2, 2);
    *id_g = ntohs(ligne2) >> 5; 
    uint16_t tmp = ntohs(ligne3);
    //tiki taka
    *numb = tmp >> 8;      
    *numr = tmp & 0x00FF;  
}