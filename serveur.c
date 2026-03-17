#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include "protocole.h"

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

        uint16_t code;
        recv(sock_client, &code, sizeof(uint16_t), MSG_PEEK); 
        code = ntohs(code);

        if (code == REQ_INSCRIPTION) {
            struct inscription req;
            recv(sock_client, &req, sizeof(struct inscription), 0);
            req.nom[9] = '\0';
            printf("nvelle inscription : %s\n", req.nom);

            struct reponse_inscription res;
            res.codereq = htons(REP_INSCRIPTION);
            res.idClient = htons(123); 
            res.port_udp = htons(8888); // port udp de test
            memset(res.cle, 0, 113);
            send(sock_client, &res, sizeof(struct reponse_inscription), 0);
        } 
        else if (code == REQ_CREER_GROUPE) {
            struct creer_groupe req_gp;
            recv(sock_client, &req_gp, sizeof(struct creer_groupe), 0);
            req_gp.nom_groupe[9] = '\0';
            printf("creation du groupe : %s par l'id %d\n", req_gp.nom_groupe, ntohs(req_gp.idClient));

            struct reponse_groupe res_gp;
            res_gp.codereq = htons(REP_CREER_GROUPE);
            res_gp.idClient = req_gp.idClient;
            inet_pton(AF_INET6, "ff12::1", res_gp.adr_multicast);
            send(sock_client, &res_gp, sizeof(struct reponse_groupe), 0);

            int s_udp = socket(AF_INET6, SOCK_DGRAM, 0);
            struct sockaddr_in6 dest_udp;
            memset(&dest_udp, 0, sizeof(dest_udp));
            dest_udp.sin6_family = AF_INET6;
            dest_udp.sin6_port = htons(8888); // mm port que dans la reponse
            inet_pton(AF_INET6, "::1", &dest_udp.sin6_addr);

            char msg[] = "grp enregistre sur le serveur";
            sendto(s_udp, msg, strlen(msg), 0, (struct sockaddr *)&dest_udp, sizeof(dest_udp));
            close(s_udp);
        }

        close(sock_client);
    }
    return 0;
}