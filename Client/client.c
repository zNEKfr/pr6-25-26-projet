#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <errno.h>
#include <pthread.h> 
#include "protocole.h"

//Méthode permettant de recevoir les notifications de groupe via la connexion udp. 
void *ecouter_notif(void *arg) {
    struct notif_config ip_port = *(struct notif_config *) arg;
    int port = ip_port.port;
    int sock_udp = socket(AF_INET6, SOCK_DGRAM, 0);
    free(arg);
    struct sockaddr_in6 adr_udp; 
    memset(&adr_udp, 0, sizeof(adr_udp));
    adr_udp.sin6_family = AF_INET6;
    adr_udp.sin6_port = htons(port);
    adr_udp.sin6_addr = in6addr_any;
    int yes = 1;
    int r = setsockopt(sock_udp, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)); //SO_REUSEADDR à utiliser pour avoir plusieurs clients depuis la même ip
    if(r < 0)
    fprintf(stderr , "échec de setsockopt() : (%d)\n", errno);

    bind(sock_udp, (struct sockaddr *)&adr_udp, sizeof(adr_udp)); // par ce qu'on ne veut pas être sur un port attribué par défaut
    //abonnement au groupe
    struct ipv6_mreq groupe;
    memcpy(&groupe.ipv6mr_multiaddr, ip_port.addr, 16);    
    groupe.ipv6mr_interface = 0; 
    if (setsockopt(sock_udp, IPPROTO_IPV6, IPV6_JOIN_GROUP, &groupe, sizeof(groupe)) < 0) {
        perror("err abonnement grp multicast");
    }

    while(1) {
        char buffer[512];
        struct sockaddr_in6 adr_emetteur;
        socklen_t len = sizeof(adr_emetteur);
        
        int n = recvfrom(sock_udp, buffer, sizeof(buffer) - 1, 0, (struct sockaddr *)&adr_emetteur, &len);
        if (n > 0) {
            buffer[n] = '\0'; 
            printf("\n[notification] : %s\n", buffer);
        }
    }
    return NULL;
}
//Comprendre pourquoi plusieurs sockets utilisés ?

int main() {
    //Connexion du client au serveur en ip6 pour le début de session
    int sock = socket(AF_INET6, SOCK_STREAM, 0);
    struct sockaddr_in6 adr_serv;
    memset(&adr_serv, 0, sizeof(adr_serv));
    adr_serv.sin6_family = AF_INET6;
    adr_serv.sin6_port = htons(7777);
    inet_pton(AF_INET6, "::1", &adr_serv.sin6_addr); 
    connect(sock, (struct sockaddr *)&adr_serv, sizeof(adr_serv));

    /*Inscription du client :
        Protocole code 1
        Préparation de la requête avec la méthode req_inscription
    */
    struct inscription ma_req;
    ma_req.CODEREQ = htons(REQ_INSCRIPTION);
    printf("entrez votre pseudo : ");
    memset(ma_req.NOM,0,10);
    if(fgets(ma_req.NOM,10,stdin)!=NULL){
        ma_req.NOM[strcspn(ma_req.NOM,"\n")]='\0';
    }
    memset(ma_req.CLE, 0, 113); 

    uint8_t buf_req[125];
    ssize_t taille_req;
    req_inscription(ma_req,buf_req,&taille_req);
    send(sock,buf_req,taille_req,0);
    /*Réponse du serveur inscription:
        Protocole code 2
        Récup de l'id et du port de notification
    */
    struct reponse_inscription res;
    recv(sock, &res, sizeof(struct reponse_inscription), 0);
    uint16_t mon_id = ntohs(res.ID);
    int port_udp_recu = ntohs(res.PORTUDP); //port
    printf("inscription reussi, id : %d\n", mon_id);

    close(sock);
    //Thread d'écoute de notification 
    pthread_t threadNotif_id;

    int sock2 = socket(AF_INET6, SOCK_STREAM, 0);
    connect(sock2, (struct sockaddr *)&adr_serv, sizeof(adr_serv));

    //creation d'un groupe
    struct creer_groupe req_gp;
    req_gp.CODEREQ = htons(REQ_CREER_GROUPE);
    req_gp.ID = htons(mon_id); 
    strncpy(req_gp.NOMG, "nom", 10);

    send(sock2, &req_gp, sizeof(struct creer_groupe), 0);

    struct reponse_creer_groupe res_gp;
    recv(sock2, &res_gp, sizeof(struct reponse_creer_groupe), 0);
    uint16_t tete_rep_groupe=ntohs(res_gp.TETE);
    uint16_t opcodegroupe=tete_rep_groupe>>11;
    uint16_t idggroupe = tete_rep_groupe & 0x07FF;
    //configuration des notifications de groupe reçu par le client
    struct notif_config *notif=malloc(sizeof(struct notif_config));
    notif->port = ntohs(res_gp.PORTMDIFF);;
    memcpy(notif->addr, res_gp.IPMDADRR, 16);
    pthread_create(&threadNotif_id, NULL, ecouter_notif, notif); 

    printf(" le groupe a ete cree + addr multicast recue\n");
    
    close(sock2);
    printf("client attend des notifications...\n");

    //Préparation de l'envoie d'un message par le client
    char tampon[512];
    printf("entrez votre message ou  faites ctrl+D pour quitter :\n");

    while (fgets(tampon, sizeof(tampon), stdin) != NULL) {
        tampon[strcspn(tampon, "\n")] = '\0';

        if (strlen(tampon) > 0) {// alors on poste un billet
            uint8_t bufferBillet[512];
            int lenBillet=0;
            prep_billet(opcodegroupe, tampon, mon_id, bufferBillet, &lenBillet);
            int sock_billet = socket(AF_INET6, SOCK_STREAM, 0);
            
            if (connect(sock_billet, (struct sockaddr *)&adr_serv, sizeof(adr_serv)) == 0) {
                send(sock_billet, bufferBillet, lenBillet, 0);
                close(sock_billet);
            } else {
                perror("err de connexion pour poster le billet");
            }
    }

    printf("fermeture du client\n"); 
    return 0;
}
}