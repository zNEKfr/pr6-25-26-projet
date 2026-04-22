#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <errno.h>
#include "protocole.h"
#include "historique.h"
#include "Groupe.h"


struct Groupe grouptab[100];
uint16_t cmpte_billets = 0;
int idgroupe = 0;
int idFourni = 1000;
// des plages id different pr eviter les conflits 

pthread_mutex_t verrou = PTHREAD_MUTEX_INITIALIZER;

void envoyer_notif_billet(uint16_t id_groupe) {
    int s_udp = socket(AF_INET6, SOCK_DGRAM, 0);
    char ipmadr[40];
    sprintf(ipmadr, "ff02::%x", id_groupe);
    
    struct sockaddr_in6 dest;
    memset(&dest, 0, sizeof(dest));
    dest.sin6_family = AF_INET6;
    dest.sin6_port = htons(555);
    inet_pton(AF_INET6, ipmadr, &dest.sin6_addr);

    uint16_t paquet = htons((REP_NOTIF_BILLET << 11) | (id_groupe & 0x07FF));
    sendto(s_udp, &paquet, sizeof(paquet), 0, (struct sockaddr *)&dest, sizeof(dest));
    close(s_udp);
}

void *gestionClient(void *arg) {
    int sock_client = *(int *)arg;
    free(arg); 

    uint16_t entete;
    if (recv(sock_client, &entete, sizeof(uint16_t), 0) <= 0) {
        close(sock_client);
        return NULL;
    }
    entete = ntohs(entete);
    uint16_t code = entete >> 11;

    if (code == REQ_INSCRIPTION) {
        struct inscription req;
        recv(sock_client, &req, sizeof(struct inscription), 0);
        
        struct reponse_inscription res;
        
        pthread_mutex_lock(&verrou);
        uint16_t id =idFourni++;
        pthread_mutex_unlock(&verrou);
        res.entete=htons((REP_INSCRIPTION<<11)|(id&0x07FF));
        res.PORTUDP = htons(8888);
        memset(res.CLE, 0, 113);
        send(sock_client, &res, sizeof(struct reponse_inscription), 0);

    } else if (code == REQ_CREER_GROUPE) {
    struct reponse_creer_groupe res;
    char nom_temp[50]; // Pour stocker le nom reçu

    // 1. Extraction rapide du nom (1 octet de longueur + le texte)
    uint8_t len;
    recv(sock_client, &len, 1, 0);
    recv(sock_client, nom_temp, len, 0);
    nom_temp[len] = '\0';

    pthread_mutex_lock(&verrou);
    if (idgroupe < 100) {
        struct Groupe *g = &grouptab[idgroupe]; // On pointe direct sur la case
        
        // 2. Remplissage direct de la structure Groupe
        g->id = idgroupe;
        g->idadmin = entete & 0x7FF; // Ton ID est dans l'entête déjà reçue
        g->iduser[0] = g->idadmin;
        g->nb_iduser = 1;
        strncpy(g->name, nom_temp, 99);

        // 3. Préparation de la réponse réseau
        res.TETE = htons((REP_CREER_GROUPE << 11) | (idgroupe & 0x7FF));
        res.PORTMDIFF = htons(555);
        sprintf(nom_temp, "ff02::%x", idgroupe); // Réutilisation de nom_temp pour l'IP
        inet_pton(AF_INET6, nom_temp, res.IPMDADRR);
        memcpy(g->addrmulti, res.IPMDADRR, 16);

        send(sock_client, &res, sizeof(res), 0);
        idgroupe++; // On passe au suivant
    }
    pthread_mutex_unlock(&verrou);
} else if (code == REQ_POSTER_BILLET) {
        uint16_t id_u_be, id_g_be, z_be, len_be;
        recv(sock_client, &id_u_be, sizeof(uint16_t), 0);
        recv(sock_client, &id_g_be, sizeof(uint16_t), 0);
        recv(sock_client, &z_be, sizeof(uint16_t), 0);
        recv(sock_client, &len_be, sizeof(uint16_t), 0);

        uint16_t len = ntohs(len_be);
        char msg[512];
        memset(msg, 0, sizeof(msg));
        recv(sock_client, msg, (len < 511) ? len : 511, 0);

        pthread_mutex_lock(&verrou);
        uint16_t id_u = ntohs(id_u_be);
        uint16_t id_g = ntohs(id_g_be);
        if(enregistrer_message_groupe(grouptab, id_g, id_u, msg, len)==0){
            envoyer_notif_billet(ntohs(id_g_be));
            uint16_t rep_code = htons(REP_POSTER_BILLET);
            uint16_t rep_idg = id_g_be;
                    
            int16_t num_billet = grouptab[id_g].nbmessage - 1;
                    
            uint16_t rep_numb = htons(num_billet);
            uint16_t rep_zeros = 0;
                    
             uint8_t buf_rep[8];

            memcpy(buf_rep, &rep_code, 2);
            memcpy(buf_rep + 2, &rep_idg, 2);
            memcpy(buf_rep + 4, &rep_numb, 2);
            memcpy(buf_rep + 6, &rep_zeros, 2);

            int envoi = 0;
            while (envoi < 8) {
                int r = send(sock_client, (char *)buf_rep + envoi, 8 - envoi, 0);
                if (r <= 0) break;
                envoi += r;
                }
        }     
        pthread_mutex_unlock(&verrou);

    }else if (code == REQ_LISTE_BILLET) {
        uint16_t id_u, id_g, numb, numr;
        struct MessageStocke *resultats[1000]; 
        uint8_t reste_requete[4];
        uint8_t buffer_rep[10000]; //normalement suffisant si le nb de caractère n'atteint pas tout le temps son maximum
        int total_envoye = 0;

        if (recv(sock_client, reste_requete, 4, 0) < 4) {
            perror("erreur lors de l'envoie du reste de la structure");
            close(sock_client);
            return NULL;
        }
        extraire_demande_liste(entete, reste_requete, &id_u, &id_g, &numb, &numr); 
        pthread_mutex_lock(&verrou);
        int nb_reels_de_caractère = recuperer_Message_groupe(grouptab, id_g, numb, numr, 1000, resultats); // faudra voir si on autorise + ou - 1000 messages en fonction de la taille max de chaque message, 1000 le nombre maximal de message dans un groupe semble être raisonnalble à voir
        int taille_paquet = 0; 
        prep_envoie_listebillet(id_g, (uint16_t)nb_reels_de_caractère, resultats, buffer_rep, &taille_paquet);
        pthread_mutex_unlock(&verrou);
        while (total_envoye < taille_paquet) {
            int r = send(sock_client, buffer_rep + total_envoye, taille_paquet - total_envoye, 0);
            if (r <= 0) break;
            total_envoye += r;
        }
    }else if (code == REQ_INVITER_UTILISATEUR) {
    uint16_t id_admin = entete & 0x7FF; 
    uint16_t ligne2, id_g, nbid;
    int verif=0;
    if (recv(sock_client, &ligne2, 2, 0) < 2) return NULL;
    ligne2 = ntohs(ligne2);
    id_g = (ligne2 >> 5) & 0x7FF;
    nbid = ligne2 & 0x1F;
    pthread_mutex_lock(&verrou);
    struct Groupe *g;
    for(int i=0; i<sizeof(grouptab )/sizeof(grouptab[0]); i++){
        if(grouptab[i].id==id_g){
            verif=1;
            g = &grouptab[i];
            break;
        }
    }
    if(verif==0){
        perror("l'id de groupe n'existe pas ");
        
    }else{
        for (int j = 0; j<nbid; j++) {
        uint16_t val_invit;
        recv(sock_client, &val_invit, 2, 0);
        if (g->id == id_g && g->idadmin == id_admin) {
            uint16_t id_invite = ntohs(val_invit) >> 5;
            g->idattente[g->nb_idattente] = id_invite; //attention à la limite des 100 à clarifier
        }
    }

    }
    pthread_mutex_unlock(&verrou);
    uint16_t entete= htons((REP_INVITER_UTILISATEUR & 0x1F)<<11);
    send(sock_client, &entete, sizeof(entete), 0);
    
}
    
     else {
        uint16_t msg_err=htons(REP_ERREUR<<11);
        send(sock_client,&msg_err,sizeof(msg_err),0);
        printf("requête invalide, code erreur 31!\n");
    }
    

    close(sock_client);
    return NULL;
}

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

        if (sock_client >= 0) {
            pthread_t thread_id;
            int *nvsock = malloc(sizeof(int));
            if(nvsock == NULL) {
                close(sock_client);
                continue;
            }
            *nvsock = sock_client;

            if (pthread_create(&thread_id, NULL, gestionClient, nvsock) != 0) {
                close(sock_client);
                free(nvsock);
            } else {
                pthread_detach(thread_id);
            }
        }
    }
    pthread_mutex_destroy(&verrou); 
    return 0;
}