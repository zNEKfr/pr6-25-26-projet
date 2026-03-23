#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include "protocole.h"

uint16_t cmpte_billets=0;//ptet pas la meilleure solution pr compteur billet (id)

int main() {
    int sock_ecoute = socket(AF_INET6, SOCK_STREAM, 0);
    
    struct sockaddr_in6 adr_serv;
    memset(&adr_serv, 0, sizeof(adr_serv));
    adr_serv.sin6_family = AF_INET6;
    adr_serv.sin6_port = htons(7777); 
    adr_serv.sin6_addr = in6addr_any; 

    bind(sock_ecoute, (struct sockaddr *)&adr_serv, sizeof(adr_serv));
    listen(sock_ecoute, 5);

    while(1) {
        struct sockaddr_in6 adr_client;
        socklen_t len = sizeof(adr_client);
        int sock_client = accept(sock_ecoute, (struct sockaddr *)&adr_client, &len);

        uint16_t entete;
        recv(sock_client, &entete, sizeof(uint16_t), MSG_PEEK); 
        entete = ntohs(entete);

        uint16_t code=entete>>11;
        uint16_t idg_recu=entete & 0x07FF;

        if (code == REQ_INSCRIPTION) {
            struct inscription req;
            recv(sock_client, &req, sizeof(struct inscription), 0);
            req.NOM[9] = '\0';
            printf("nvelle inscription : %s\n", req.NOM);

            struct reponse_inscription res;
            res.CODEREQ = htons(REP_INSCRIPTION);
            res.ID = htons(123); 
            res.PORTUDP = htons(8888); 
            memset(res.CLE, 0, 113);
            send(sock_client, &res, sizeof(struct reponse_inscription), 0);
        } 
        else if (code == REQ_CREER_GROUPE) {
            struct creer_groupe req_gp;
            recv(sock_client, &req_gp, sizeof(struct creer_groupe), 0);
            req_gp.NOMG[9] = '\0';
            printf("creation du groupe : %s par l'id %d\n", req_gp.NOMG, ntohs(req_gp.ID));

            struct reponse_creer_groupe res_gp;
            res_gp.CODEREQ = htons(REP_CREER_GROUPE);
            res_gp.IDG = htons(456); 
            send(sock_client, &res_gp, sizeof(struct reponse_creer_groupe), 0);

            int s_udp = socket(AF_INET6, SOCK_DGRAM, 0);
            struct sockaddr_in6 dest_udp;
            memset(&dest_udp, 0, sizeof(dest_udp));
            dest_udp.sin6_family = AF_INET6;
            dest_udp.sin6_port = htons(8888); 
            inet_pton(AF_INET6, "::1", &dest_udp.sin6_addr);

            char msg[] = "grp enregistre sur le serveur";
            sendto(s_udp, msg, strlen(msg), 0, (struct sockaddr *)&dest_udp, sizeof(dest_udp));
            close(s_udp);
        } else if (code== REQ_POSTER_BILLET){
            uint16_t entete, idg_be, len_be;
            uint16_t idu, idg, len;

            recv(sock_client,&entete,sizeof(entete),0);
            entete=ntohs(entete);
            idu=entete & 0x07FF;

            recv(sock_client,&idg_be,sizeof(idg_be),0);
            idg_be=ntohs(idg_be);
            idg=idg_be>>5;

            recv(sock_client,&len_be,sizeof(len_be),0);
            len=ntohs(len_be);

            char msg[512];
            memset(msg,0,sizeof(msg));
            int taille=(len <sizeof(msg)-1) ? len:sizeof(msg)-1;
            recv(sock_client,msg,taille,0);

            printf("réception billet de l'id %u du groupe %u.\n message : %s\n",idu,idg,msg);

            uint16_t numb=cmpte_billets;
            cmpte_billets++;
            uint16_t rep_ligne1=htons((13<<11)| (idg & 0x07FF));
            uint16_t rep_numb=htons(numb);

            uint8_t buf_rep[4];
            memcpy(buf_rep,&rep_ligne1,sizeof(rep_ligne1));
            memcpy(buf_rep+2,&rep_numb,sizeof(rep_numb));
            send(sock_client,buf_rep,4,0);
        }

        close(sock_client);
    }
    return 0;
}