#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h> 
#include "protocole.h"

void *ecouter_notif(void *arg) {
    int port = *(int *)arg;
    int sock_udp = socket(AF_INET6, SOCK_DGRAM, 0);

    struct sockaddr_in6 adr_udp; 
    memset(&adr_udp, 0, sizeof(adr_udp));
    adr_udp.sin6_family = AF_INET6;
    adr_udp.sin6_port = htons(port);
    adr_udp.sin6_addr = in6addr_any;

    bind(sock_udp, (struct sockaddr *)&adr_udp, sizeof(adr_udp));

    struct ipv6_mreq groupe;
    inet_pton(AF_INET6, "ff12::1", &groupe.ipv6mr_multiaddr);
    groupe.ipv6mr_interface = 0; // os chosi interface reseau
    if (setsockopt(sock_udp, IPPROTO_IPV6, IPV6_JOIN_GROUP, &groupe, sizeof(groupe)) < 0) {
        perror("err abonnement grp multicast");
    }


    while(1) {
        char buffer[512];
        struct sockaddr_in6 adr_emetteur;
        socklen_t len = sizeof(adr_emetteur);
        
        int n = recvfrom(sock_udp, buffer, sizeof(buffer) - 1, 0, (struct sockaddr *)&adr_emetteur, &len);
        buffer[n] = '\0'; 
        printf("\n[notification] : %s\n", buffer);
    }
    return NULL;
}

int main() {
    int sock = socket(AF_INET6, SOCK_STREAM, 0);

    struct sockaddr_in6 adr_serv;
    memset(&adr_serv, 0, sizeof(adr_serv));
    adr_serv.sin6_family = AF_INET6;
    adr_serv.sin6_port = htons(7777);
    inet_pton(AF_INET6, "::1", &adr_serv.sin6_addr); 

    connect(sock, (struct sockaddr *)&adr_serv, sizeof(adr_serv));

    struct inscription ma_req;
    ma_req.codereq = htons(REQ_INSCRIPTION);
    strncpy(ma_req.nom, "mkn", 10);
    memset(ma_req.cle, 0, 113); 
    send(sock, &ma_req, sizeof(ma_req), 0);

    struct reponse_inscription res;
    recv(sock, &res, sizeof(struct reponse_inscription), 0);

    uint16_t mon_id = ntohs(res.idClient);
    int port_udp_recu = ntohs(res.port_udp); // on recupere le port udp
    printf("inscription reussi, id : %d\n", mon_id);

    close(sock);

    pthread_t thread_id;
    pthread_create(&thread_id, NULL, ecouter_notif, &port_udp_recu);

    int sock2 = socket(AF_INET6, SOCK_STREAM, 0);
    connect(sock2, (struct sockaddr *)&adr_serv, sizeof(adr_serv));

    struct creer_groupe req_gp;
    req_gp.codereq = htons(REQ_CREER_GROUPE);
    req_gp.idClient = htons(mon_id); 
    strncpy(req_gp.nom_groupe, "nom", 10);

    send(sock2, &req_gp, sizeof(struct creer_groupe), 0);

    struct reponse_groupe res_gp;
    recv(sock2, &res_gp, sizeof(struct reponse_groupe), 0);

    printf(" le groupe a ete cree + addr multicast recue\n");
    
    close(sock2);
    printf("client attend  des notifications...\n");

    while (1) {
        sleep(1); // garde client actif pr les notifs 
    } // peut changer par pthread_join 
    return 0;
}