#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include "protocole.h"
#include "protocole.h"
#include "historique.h" 

uint16_t cmpte_billets=0;//ptet pas la meilleure solution pr compteur billet (id)

void envoyer_notif_billet(uint16_t id_groupe) {
    int s_udp = socket(AF_INET6, SOCK_DGRAM, 0); 
    char ipmadr[40];
    sprintf(ipmadr, "ff02::%x", id_groupe);
    struct sockaddr_in6 dest;
    memset(&dest, 0, sizeof(dest));
    dest.sin6_family = AF_INET6;
    dest.sin6_port = htons(555); 
    inet_pton(AF_INET6, ipmadr, &dest.sin6_addr); 
    uint16_t paquet=htons((REP_NOTIF_BILLET <<11)| id_groupe); 
    sendto(s_udp, &paquet, sizeof(paquet), 0, (struct sockaddr *)&dest, sizeof(dest));
    close(s_udp);
}

//pr l'instant un seul client -> il faudra mettre en place des threads pour pouvoir gerer plusieurs clients en simultané

int main() {
    int idgroupe=0;
    int id=0;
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
        recv(sock_client, &entete, sizeof(uint16_t),0); 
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
            res.ID = htons(id); 
            res.PORTUDP = htons(8888); //port udp pour notification 
            memset(res.CLE, 0, 113);
            send(sock_client, &res, sizeof(struct reponse_inscription), 0);
        } 
        else if (code == REQ_CREER_GROUPE) {
            struct creer_groupe req_gp;
            recv(sock_client, &req_gp, sizeof(struct creer_groupe), 0);
            req_gp.NOMG[9] = '\0';
            printf("creation du groupe : %s par l'id %d\n", req_gp.NOMG, ntohs(req_gp.ID));
            struct reponse_creer_groupe res_gp;
            idgroupe++;
            res_gp.TETE=htons(REP_CREER_GROUPE<<11|idgroupe);
            res_gp.PORTMDIFF=htons(555);
            char ipmadr[40];
            sprintf(ipmadr, "ff02::%x", idgroupe); //création d'une nouvelle ip de multi-adressage pour le nouveau groupe crée
            inet_pton(AF_INET6,ipmadr,res_gp.IPMDADRR);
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
            
        } else if (code == REQ_POSTER_BILLET) {
            uint16_t id_user_be, id_groupe_be, zeros_be, len_be;
            uint16_t id_user, id_groupe, len;

            uint16_t code_poubelle;
            recv(sock_client, &code_poubelle, sizeof(uint16_t), 0); 

            recv(sock_client, &id_user_be, sizeof(uint16_t), 0);
            id_user = ntohs(id_user_be);

            recv(sock_client, &id_groupe_be, sizeof(uint16_t), 0);
            id_groupe = ntohs(id_groupe_be);

            recv(sock_client, &zeros_be, sizeof(uint16_t), 0);
            recv(sock_client, &len_be, sizeof(uint16_t), 0);
            len = ntohs(len_be);

            char msg[512];
            memset(msg, 0, sizeof(msg));
            int taille_a_lire = (len < sizeof(msg) - 1) ? len : sizeof(msg) - 1;
            recv(sock_client, msg, taille_a_lire, 0);

            printf("reception billet de l'id %u pour le grp %u : %s\n", id_user, id_groupe, msg);
            envoyer_notif_billet(id_groupe);
            enregistrerMessage(id_user, id_groupe, msg, len);
            uint16_t rep_code = htons(REP_POSTER_BILLET);
            uint16_t rep_idg = htons(id_groupe);
            uint16_t rep_numb = htons(cmpte_billets++);
            uint16_t rep_zeros = 0;

            uint8_t buf_rep[8]; 
            memcpy(buf_rep, &rep_code, 2);
            memcpy(buf_rep + 2, &rep_idg, 2);
            memcpy(buf_rep + 4, &rep_numb, 2);
            memcpy(buf_rep + 6, &rep_zeros, 2);
            int envoi = 0;
            int rep_len = 8;
            while (envoi < rep_len) {
                int r = send(sock_client, (char *)buf_rep + envoi, rep_len - envoi, 0);
                if (r <= 0) {
                    perror("erreur send");
                    break;
                }
                envoi += r;
            }
        }

        close(sock_client); //si on change implementation du client avec plusieurs sockets il ne faut pas fermer.
    }
    return 0;
}