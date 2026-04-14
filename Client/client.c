#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <errno.h>
#include <pthread.h> 
#include <stdlib.h>
#include "protocole.h"

void *ecouter_notif(void *arg) {
    struct notif_config config = *(struct notif_config *) arg;
    int sock_udp = socket(AF_INET6, SOCK_DGRAM, 0);
    free(arg);

    struct sockaddr_in6 adr_udp = {0}; 
    adr_udp.sin6_family = AF_INET6;
    adr_udp.sin6_port = htons(config.port);
    adr_udp.sin6_addr = in6addr_any;

    int actif = 1;
    setsockopt(sock_udp, SOL_SOCKET, SO_REUSEADDR, &actif, sizeof(actif));
    bind(sock_udp, (struct sockaddr *)&adr_udp, sizeof(adr_udp));

    struct ipv6_mreq groupe_mcast = {0};
    memcpy(&groupe_mcast.ipv6mr_multiaddr, config.addr, 16);    
    groupe_mcast.ipv6mr_interface = 0; 
    setsockopt(sock_udp, IPPROTO_IPV6, IPV6_JOIN_GROUP, &groupe_mcast, sizeof(groupe_mcast));

    while(1) {
        uint16_t alerte_bin; 
        if (recv(sock_udp, &alerte_bin, sizeof(alerte_bin), 0) > 0) {
            uint16_t message = ntohs(alerte_bin); 
            uint16_t code = message >> 11;
            uint16_t id_g = message & 0x07FF;  
            
            if (code == REP_NOTIF_BILLET) {
                printf("\n nv billet a été posté dans le groupe %d !\n", id_g);
            }
        }
    }
    return NULL;
}

void dmd_list_msg(int fd, uint16_t id_u , uint16_t id_g){
    uint16_t entete = htons((REQ_LISTE_BILLET << 11) | (id_g & 0x07FF)); // 5 bits de code et 11 pr les bits de id_groupe
    uint16_t id_utilisateur = htons(id_u);
    uint16_t num_billet = htons(0); // 0 pour avoir tout l'historique
    uint16_t num_reponse = htons(0);

    uint8_t req[8]; 
    memcpy(req, &entete, 2);
    memcpy(req + 2, &id_utilisateur, 2);
    memcpy(req + 4, &num_billet, 2);
    memcpy(req + 6, &num_reponse, 2);
    send(fd, req, 8, 0);

    uint16_t rep_entete; // recoit code 17 
    uint16_t nb_msg_bin;// recoit le nb de msg en format binaire
    
    if (recv(fd, &rep_entete, 2, 0) <= 0) return;
    if (recv(fd, &nb_msg_bin, 2, 0) <= 0) return;
    
    int nb = ntohs(nb_msg_bin); // pr l'avoir en format lisible
    printf("\n[historique] %d  nombre msg reçus :\n", nb);

    for(int i = 0; i < nb; i++) {
        struct msgStock msg; 
        int r = recv(fd, &msg, sizeof(struct msgStock), 0); 
        if (r > 0) {
            printf("  - [#%d] utilisateur %d : %s\n", i+1, ntohs(msg.idAuteur), msg.texte);
        }
    }
    printf("[fin historique]\n\n");
}

int main() {
    struct sockaddr_in6 adr_serv = {0};
    adr_serv.sin6_family = AF_INET6;
    adr_serv.sin6_port = htons(7777);
    inet_pton(AF_INET6, "::1", &adr_serv.sin6_addr); 

    int inscr = socket(AF_INET6, SOCK_STREAM, 0);
    if (connect(inscr, (struct sockaddr *)&adr_serv, sizeof(adr_serv)) != 0) return 1;

    struct inscription ma_req;
    ma_req.CODEREQ = htons(REQ_INSCRIPTION);
    printf("entrez votre pseudo : ");
    memset(ma_req.NOM, 0, 10);
    if(fgets(ma_req.NOM, 10, stdin) != NULL) ma_req.NOM[strcspn(ma_req.NOM, "\n")] = '\0';
    memset(ma_req.CLE, 0, 113); 

    uint8_t req[125];
    ssize_t taille_req;
    req_inscription(ma_req, req, &taille_req);
    send(inscr, req, taille_req, 0);
   
    struct reponse_inscription res;
    recv(inscr, &res, sizeof(struct reponse_inscription), 0);
    uint16_t mon_id = ntohs(res.ID);
    close(inscr);

    int s_grp = socket(AF_INET6, SOCK_STREAM, 0);
    connect(s_grp, (struct sockaddr *)&adr_serv, sizeof(adr_serv));

    struct creer_groupe req_gp = { .CODEREQ = htons(REQ_CREER_GROUPE), .ID = htons(mon_id), .LEN= htons(10)};
    strncpy(req_gp.NOMG, "nom", 10); 
    send(s_grp, &req_gp, sizeof(struct creer_groupe), 0);

    struct reponse_creer_groupe res_gp;
    recv(s_grp, &res_gp, sizeof(struct reponse_creer_groupe), 0);
    uint16_t id_groupe_cree = ntohs(res_gp.TETE) & 0x07FF;

    struct notif_config *config = malloc(sizeof(struct notif_config));
    config->port = ntohs(res_gp.PORTMDIFF);
    memcpy(config->addr, res_gp.IPMDADRR, 16);
    
    pthread_t thread_id;
    pthread_create(&thread_id, NULL, ecouter_notif, config); 
    close(s_grp);

    int s_poste = socket(AF_INET6, SOCK_STREAM, 0);
    if (connect(s_poste, (struct sockaddr *)&adr_serv, sizeof(adr_serv)) != 0) return 1;

    char tampon[512];
    printf("entre ton msg ou fait ctrl+d pr quitter:\n");
    while (fgets(tampon, sizeof(tampon), stdin) != NULL) {
        tampon[strcspn(tampon, "\n")] = '\0';
        if (strlen(tampon) > 0) {
            uint8_t colis[512];
            int taille_colis = 0;
            prep_billet(id_groupe_cree, tampon, mon_id, colis, &taille_colis);
            send(s_poste, colis, taille_colis, 0);
        }
    } 

    close(s_poste);
    return 0;
}