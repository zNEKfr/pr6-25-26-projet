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

struct Utilisateur{
    uint16_t idu;
    char nom[10];
    uint16_t udp;
    struct sockaddr_in6 ip;
};

struct infoCli{
    int sock;
    struct sockaddr_in6 adr;
};

struct Utilisateur usertab[100];
struct Groupe grouptab[100];
uint16_t cmpte_billets = 0;
int idgroupe = 1;
int idFourni = 1000;
// des plages id different pr eviter les conflits 

pthread_mutex_t verrou = PTHREAD_MUTEX_INITIALIZER;

void envoyer_notif_billet(uint16_t id_groupe) {
    int s_udp = socket(PF_INET6, SOCK_DGRAM, 0);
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
void envoyer_notif_accept(uint16_t id_groupe, uint16_t id_user) {
    int s_udp = socket(AF_INET6, SOCK_DGRAM, 0);

    char ipmadr[40];
    sprintf(ipmadr, "ff02::%x", id_groupe);

    struct sockaddr_in6 dest;
    memset(&dest, 0, sizeof(dest));
    dest.sin6_family = AF_INET6;
    dest.sin6_port = htons(555);
    inet_pton(AF_INET6, ipmadr, &dest.sin6_addr);

    uint16_t paquet[2];
    paquet[0] = htons((REP_NOTIF_ACCEPT_INVIT << 11) | (id_groupe & 0x07FF));
    paquet[1] = htons((id_user & 0x07FF) << 5);

    sendto(s_udp, paquet, sizeof(paquet), 0,
           (struct sockaddr *)&dest, sizeof(dest));

    close(s_udp);
}

    void envoyer_notif_quit(uint16_t id_groupe, uint16_t id_user) {
    int s_udp = socket(AF_INET6, SOCK_DGRAM, 0);

    char ipmadr[40];
    sprintf(ipmadr, "ff02::%x", id_groupe);

    struct sockaddr_in6 dest;
    memset(&dest, 0, sizeof(dest));
    dest.sin6_family = AF_INET6;
    dest.sin6_port = htons(555);

    inet_pton(AF_INET6, ipmadr, &dest.sin6_addr);

    uint16_t paquet[2];

    paquet[0] = htons((20 << 11) | (id_groupe & 0x07FF)); 
    paquet[1] = htons((id_user & 0x07FF) << 5); 

    sendto(s_udp, paquet, sizeof(paquet), 0,
           (struct sockaddr *)&dest, sizeof(dest));

    close(s_udp);
}
void envoie_notif_fermeture(uint16_t id_groupe) {
    int s_udp = socket(AF_INET6, SOCK_DGRAM, 0);

    char ipmadr[40];
    sprintf(ipmadr, "ff02::%x", id_groupe);

    struct sockaddr_in6 dest;
    memset(&dest, 0, sizeof(dest));
    dest.sin6_family = AF_INET6;
    dest.sin6_port = htons(555);
    inet_pton(AF_INET6, ipmadr, &dest.sin6_addr);

    uint16_t paquet = htons((REP_NOTIF_FERMETURE << 11) | (id_groupe & 0x07FF));

    sendto(s_udp, &paquet, sizeof(paquet), 0,
           (struct sockaddr *)&dest, sizeof(dest));

    close(s_udp);
}

void envoie_notif_invit(uint16_t idu,uint16_t idg){
    int sock=socket(PF_INET6,SOCK_DGRAM,0);
    if(sock<0){
        perror("erreur socket udp");
        return;
    }
    int idx=idu-1000;
    struct sockaddr_in6 adr=usertab[idx].ip;
    adr.sin6_port=htons(usertab[idx].udp);
    uint16_t notif=htons((22<<11)|(idg &0x07FF));
    sendto(sock,&notif,sizeof(notif),0,(struct sockaddr *)&adr,sizeof(adr));
    close(sock);
}

void notif_recup(uint16_t idu,uint16_t idg){
    int sock=socket(PF_INET6,SOCK_DGRAM,0);
    if(sock<0){
        perror("erreur socket");
        return;
    }
    int idx=idu-1000;
    struct sockaddr_in6 adr=usertab[idx].ip;
    adr.sin6_port=htons(usertab[idx].udp);
    uint16_t notif=htons((REP_NOTIF_RECUP<<11)|(idg &0x07FF));
    sendto(sock,&notif,sizeof(notif),0,(struct sockaddr *)&adr,sizeof(adr));
    close(sock);
}

void *gestionClient(void *arg) {
    struct infoCli *inf=(struct infoCli *)arg;
    int sock_client=inf->sock;
    struct sockaddr_in6 adrCli=inf->adr;
    free(inf);

    uint16_t entete;
    if (recv(sock_client, &entete, sizeof(uint16_t), 0) <= 0) {
        close(sock_client);
        return NULL;
    }
    entete = ntohs(entete);
    uint16_t code = entete >> 11;

    if (code == REQ_INSCRIPTION) {
        char nom[10];
        char cle[113];

        if (recv(sock_client, nom, 10, 0) <= 0) {
            close(sock_client);
            return NULL;
        }

        if (recv(sock_client, cle, 113, 0) <= 0) {
            close(sock_client);
            return NULL;
        }
        
        struct reponse_inscription res;
        
        pthread_mutex_lock(&verrou);
        uint16_t id =idFourni++;
        int idx=id-1000;
        uint16_t portCli=8000+idx;
        usertab[idx].idu=id;
        memcpy(usertab[idx].nom,nom,10);
        usertab[idx].udp=portCli;
        usertab[idx].ip=adrCli;
        pthread_mutex_unlock(&verrou);
        res.entete=htons((REP_INSCRIPTION<<11)|(id&0x07FF));
        res.PORTUDP = htons(portCli);
        memset(res.CLE, 0, 113);
        send(sock_client, &res, sizeof(struct reponse_inscription), 0);

    } else if (code == REQ_CREER_GROUPE) {
    struct reponse_creer_groupe res_gp;
    char ip_tmp[40];

    uint16_t len_be;
    if (recv(sock_client, &len_be, 2, 0) <= 0) {
        close(sock_client);
        return NULL;
    }

    uint16_t len_nom = ntohs(len_be);

    if (len_nom >= 100) {
        len_nom = 99;
    }

    char nom_groupe[100];
    memset(nom_groupe, 0, sizeof(nom_groupe));

    if (recv(sock_client, nom_groupe, len_nom, 0) <= 0) {
        close(sock_client);
        return NULL;
    }

    nom_groupe[len_nom] = '\0';

    pthread_mutex_lock(&verrou);

    if (idgroupe < 100) {
        struct Groupe *groupe = &grouptab[idgroupe];

        res_gp.TETE = htons((REP_CREER_GROUPE << 11) | (idgroupe & 0x07FF));
        res_gp.PORTMDIFF = htons(555);

        sprintf(ip_tmp, "ff02::%x", idgroupe);
        inet_pton(AF_INET6, ip_tmp, res_gp.IPMDADRR);

        groupe->id = idgroupe;
        memcpy(groupe->addrmulti, res_gp.IPMDADRR, 16);

        groupe->nbmessage = 0;
        groupe->nb_iduser = 1;
        groupe->nb_idattente = 0;

        uint16_t id_admin = entete & 0x07FF;
        groupe->idadmin = id_admin;
        groupe->iduser[0] = id_admin;

        memcpy(groupe->name, nom_groupe, len_nom);
        groupe->name[len_nom] = '\0';

        send(sock_client, &res_gp, sizeof(res_gp), 0);
        idgroupe++;
    }
        pthread_mutex_unlock(&verrou);

    } else if (code == REQ_POSTER_BILLET) {
        uint16_t id_u = entete & 0x07FF;
        uint16_t ligne_idg;
        uint16_t len_be;

        if (recv(sock_client, &ligne_idg, sizeof(uint16_t), 0) <= 0) return NULL;
        if (recv(sock_client, &len_be, sizeof(uint16_t), 0) <= 0) return NULL;

        ligne_idg = ntohs(ligne_idg);
        uint16_t id_g = ligne_idg >> 5;
        uint16_t len = ntohs(len_be);
        

        char msg[512];
        memset(msg, 0, sizeof(msg));
        
        int total_recu = 0;
        int a_recevoir = (len < 511) ? len : 511; 
            if (idappartient(&grouptab[id_g], id_u)) {
        while (total_recu<a_recevoir) {
            int r = recv(sock_client,msg+total_recu,a_recevoir-total_recu,0);
            if (r <= 0) {
                break; 
            }
            total_recu += r;
        }

        pthread_mutex_lock(&verrou);
        
        if(enregistrer_message_groupe(grouptab, id_g, id_u, msg, (uint16_t)total_recu) == 0){
            envoyer_notif_billet(id_g);

            uint16_t num_billet = grouptab[id_g].nbmessage - 1;

            uint16_t rep_entete = htons((REP_POSTER_BILLET << 11) | (id_g & 0x07FF));
            uint16_t rep_numb = htons(num_billet<<5); 
            uint8_t buf_rep[4];
            memcpy(buf_rep, &rep_entete, 2);
            memcpy(buf_rep + 2, &rep_numb, 2);

            send_securise(sock_client, buf_rep, 4);
        }

        pthread_mutex_unlock(&verrou); 
        
       }else{
        printf("vous n'avez pas accès à ce groupe");
       } }
       
        else if (code == REQ_REPONDRE_BILLET) {

        uint16_t id_u = entete & 0x07FF;

        uint16_t ligne_g;
        uint16_t ligne_b;
        uint16_t len_be;

        if (recv(sock_client, &ligne_g, 2, 0) <= 0) return NULL;
        if (recv(sock_client, &ligne_b, 2, 0) <= 0) return NULL;
        if (recv(sock_client, &len_be, 2, 0) <= 0) return NULL;

        ligne_g = ntohs(ligne_g);
        ligne_b = ntohs(ligne_b);

        uint16_t id_g = ligne_g >> 5;
        uint16_t num_billet = ligne_b >> 5;

        uint16_t len = ntohs(len_be);

        char texte[512];
        memset(texte, 0, sizeof(texte));

        int total = 0;

        while (total < len && total < 511) {
            int r = recv(sock_client, texte + total, len - total, 0);

            if (r <= 0) {
                break;
            }

            total += r;
        }

        pthread_mutex_lock(&verrou);

        struct Groupe *g = &grouptab[id_g];

        int num_rep = 0;

        for (int i = 0; i < g->nbmessage; i++) {
            if (g->messages[i]->indiceMessage == num_billet) {
                num_rep++;
            }
        }

        struct MessageStocke *m = malloc(sizeof(struct MessageStocke));

        m->idAuteur = id_u;
        m->idGroupe = id_g;
        m->indiceMessage = num_billet;
        m->indiceReponse = num_rep;
        m->longueur = total;

        memcpy(m->texte, texte, total);
        m->texte[total] = '\0';

        g->messages[g->nbmessage] = m;
        g->nbmessage++;

        envoyer_notif_billet(id_g);

        uint16_t rep1 = htons((REP_REPONDRE_BILLET << 11) | (id_g & 0x07FF));
        uint16_t rep2 = htons((num_billet << 5) | (num_rep & 0x1F));

        uint8_t rep[4];

        memcpy(rep, &rep1, 2);
        memcpy(rep + 2, &rep2, 2);

        send_securise(sock_client, rep, 4);

        pthread_mutex_unlock(&verrou);
       }
       
       
       else if (code == REQ_LISTE_BILLET) {
        uint16_t id_u, id_g, numb, numr;
        struct MessageStocke *resultats[1000]; 
        uint8_t reste_requete[4];
        uint8_t buffer_rep[65535]; // taille max d'un paquet, à voir si on veut limiter à une taille plus petite pour éviter les problèmes de fragmentation
        int total_envoye = 0;

        if (recv_securise(sock_client, reste_requete, 4) <=0) {
            perror("err lors de l'envoie du reste de la structure");
            close(sock_client);
            return NULL;
        }
        
        extraire_demande_liste(entete, reste_requete, &id_u, &id_g, &numb, &numr);
       if (!idappartient(&grouptab[id_g], id_u)) {
            uint16_t err = htons(REP_ERREUR << 11);
            send(sock_client, &err, 2, 0);
        }
        else{
        pthread_mutex_lock(&verrou);
        int nb_reels_de_caractère = recuperer_Message_groupe(grouptab, id_g, numb, numr, 1000, resultats); // faudra voir si on autorise + ou - 1000 messages en fonction de la taille max de chaque message, 1000 le nombre maximal de message dans un groupe semble être raisonnalble à voir
        for(int i=0;i<nb_reels_de_caractère;i++){
            uint16_t auteur=resultats[i]->idAuteur;
            if(auteur!=id_u){
                notif_recup(auteur,id_g);
            }
        }
        int taille_paquet = 0; 
        prep_envoie_listebillet(id_g, (uint16_t)nb_reels_de_caractère, resultats, buffer_rep, &taille_paquet);
        pthread_mutex_unlock(&verrou);
        while (total_envoye < taille_paquet) {
            int r = send(sock_client, buffer_rep + total_envoye, taille_paquet - total_envoye, 0);
            if (r <= 0) break;
            total_envoye += r;
        }}
        
    } 
    else if (code == REQ_LISTE_INVITATIONS) {
    uint16_t id_user = entete & 0x07FF;

    uint8_t buffer_rep[4096];
    int pos = 2;
    uint16_t nb = 0;
    

    pthread_mutex_lock(&verrou);
    

    for (int i = 0; i < idgroupe; i++) {
        struct Groupe *g = &grouptab[i];

        for (int j = 0; j < g->nb_idattente; j++) {
            if (g->idattente[j] == id_user) {
                uint16_t len_nom = strlen(g->name);
                if (len_nom > 31) len_nom = 31;

                uint16_t ligne = htons(((g->id & 0x07FF) << 5) | (len_nom & 0x1F));
                memcpy(buffer_rep + pos, &ligne, 2);
                pos += 2;

                memcpy(buffer_rep + pos, g->name, len_nom);
                pos += len_nom;

                char nom_admin[10];
                memset(nom_admin, 0, 10);
                snprintf(nom_admin, 10, "admin%u", g->idadmin);

                memcpy(buffer_rep + pos, nom_admin, 10);
                pos += 10;

                nb++;
            }
        }
    }

    pthread_mutex_unlock(&verrou);

    uint16_t entete_rep = htons((REP_LISTE_INVITATIONS << 11) | (nb & 0x07FF));
    memcpy(buffer_rep, &entete_rep, 2);

    send(sock_client, buffer_rep, pos, 0);
    }
     else if (code == REQ_REPONDRE_BILLET) {

        uint16_t id_u = entete & 0x07FF;

        uint16_t ligne_g;
        uint16_t ligne_b;
        uint16_t len_be;

        if (recv(sock_client, &ligne_g, 2, 0) <= 0) return NULL;
        if (recv(sock_client, &ligne_b, 2, 0) <= 0) return NULL;
        if (recv(sock_client, &len_be, 2, 0) <= 0) return NULL;

        ligne_g = ntohs(ligne_g);
        ligne_b = ntohs(ligne_b);

        uint16_t id_g = ligne_g >> 5;
        uint16_t num_billet = ligne_b >> 5;

        uint16_t len = ntohs(len_be);

        char texte[512];
        memset(texte, 0, sizeof(texte));

        int total = 0;

        while (total < len && total < 511) {
            int r = recv(sock_client, texte + total, len - total, 0);

            if (r <= 0) {
                break;
            }

            total += r;
        }

        pthread_mutex_lock(&verrou);

        struct Groupe *g = &grouptab[id_g];

        int num_rep = 0;

        for (int i = 0; i < g->nbmessage; i++) {
            if (g->messages[i]->indiceMessage == num_billet) {
                num_rep++;
            }
        }

        struct MessageStocke *m = malloc(sizeof(struct MessageStocke));

        m->idAuteur = id_u;
        m->idGroupe = id_g;
        m->indiceMessage = num_billet;
        m->indiceReponse = num_rep;
        m->longueur = total;

        memcpy(m->texte, texte, total);
        m->texte[total] = '\0';

        g->messages[g->nbmessage] = m;
        g->nbmessage++;

        envoyer_notif_billet(id_g);

        uint16_t rep1 = htons((REP_REPONDRE_BILLET << 11) | (id_g & 0x07FF));
        uint16_t rep2 = htons((num_billet << 5) | (num_rep & 0x1F));

        uint8_t rep[4];

        memcpy(rep, &rep1, 2);
        memcpy(rep + 2, &rep2, 2);

        send_securise(sock_client, rep, 4);

        pthread_mutex_unlock(&verrou);
       }
    else if (code == (REQ_INVITER_UTILISATEUR)) {
    uint16_t id_admin = entete & 0x7FF; 
    uint16_t ligne2, id_g, nbid;
    int verif = 0;

    if (recv(sock_client, &ligne2, 2, 0) < 2) return NULL;

    ligne2 = ntohs(ligne2);
    id_g = (ligne2 >> 5) & 0x7FF;
    nbid = ligne2 & 0x1F;

    printf("invitation: admin=%d groupe=%d nbid=%d\n", id_admin, id_g, nbid);

    pthread_mutex_lock(&verrou);

    struct Groupe *g = NULL;
    
    for (int i = 0; i < idgroupe; i++) {
        if (grouptab[i].id == id_g) {
            verif = 1;
            g = &grouptab[i];
            break;
        }
    }

    

    if (verif == 0) {
        printf("groupe %d inexistant\n", id_g);
    }else if(!verif_admin(g, id_admin)){
        
        uint16_t err=htons(REP_ERREUR << 11);
        send(sock_client,&err,2, 0);
        pthread_mutex_unlock(&verrou);
        close(sock_client);
        return NULL;} 
    else {
        for (int j = 0; j < nbid; j++) {
            uint16_t val_invit;
            recv(sock_client, &val_invit, 2, 0);
            uint16_t id_invite = ntohs(val_invit) >> 5;
            if (g->id == id_g && g->idadmin == id_admin) {
                if (g->nb_idattente < 100) {
                    g->idattente[g->nb_idattente] = id_invite;

                    printf("invitation: ajout user %d au groupe %d\n", id_invite, id_g);
                    envoie_notif_invit(id_invite,id_g);
                    g->nb_idattente++;
                }
            }
        }
    }

    pthread_mutex_unlock(&verrou);

    uint16_t entete_rep = htons((REP_INVITER_UTILISATEUR << 11));
    send(sock_client, &entete_rep, 2, 0);
        }else if (code == REQ_REPONDRE_INVITATION) {
            uint16_t id_user = entete & 0x07FF;
            uint16_t ligne2;

            if (recv(sock_client, &ligne2, 2, 0) < 2) {
                close(sock_client);
                return NULL;
            }

            ligne2 = ntohs(ligne2);

            uint16_t id_g = (ligne2 >> 5) & 0x07FF;
            uint16_t an = (ligne2 >> 3) & 0x03;

            pthread_mutex_lock(&verrou);

            int trouve=0;

            for (int i=0; i <idgroupe; i++) {
                if (grouptab[i].id==id_g) {
                    struct Groupe *g=&grouptab[i];
                    trouve = 1;

                    // chercher dans idattente
                    int pos = -1;
                    for (int j = 0; j <g->nb_idattente;j++) {
                        if (g->idattente[j] == id_user) {
                            pos = j;
                            break;
                        }
                    }
                    if (an == 1) {
                        if (pos != -1 && g->nb_iduser < 100) {
                            g->iduser[g->nb_iduser] = id_user;
                            g->nb_iduser++;
                            envoyer_notif_accept(id_g, id_user);
                                for (int k = pos; k < g->nb_idattente - 1; k++) {
                                    g->idattente[k] = g->idattente[k + 1];
                                }
                            g->nb_idattente--;

                            uint8_t buf_rep[2+2+16+2+(g->nb_iduser)*(2+10)];
                            int pointeur=0;

                            uint16_t l1 = htons((REP_REPONDRE_INVITATION << 11) | (id_g & 0x07FF));
                            memcpy(buf_rep +pointeur, &l1, 2);
                            pointeur+= 2;
                            uint16_t port_md=htons(555);
                            memcpy(buf_rep+pointeur, &port_md, 2);
                            pointeur+= 2;
                            memcpy(buf_rep+ pointeur,g->addrmulti, 16);
                            pointeur+= 16;
                            uint16_t nb_membres = htons(g->nb_iduser);
                            memcpy(buf_rep + pointeur, &nb_membres, 2);
                            pointeur += 2;
                            for (int k = 0; k < g->nb_iduser; k++) {
                                uint16_t id_mem = htons((g->iduser[k] & 0x07FF) << 5);
                                memcpy(buf_rep +pointeur, &id_mem, 2);
                                pointeur += 2;
                                char nom_mem[10];
                                memset(nom_mem, 0, 10);
                                int tmp= g->iduser[k] -1000;
                                if (tmp>=0&&tmp < 100){
                                    memcpy(nom_mem,usertab[tmp].nom,10);
                                }
                                memcpy(buf_rep + pointeur, nom_mem,10);
                                pointeur += 10;
                            }
                            send_securise(sock_client, buf_rep, pointeur);
                        }
                    }
                    else if (an == 0) { // refuser
                        if (pos != -1) {
                            for (int k = pos; k < g->nb_idattente - 1; k++) {
                                g->idattente[k] = g->idattente[k + 1];
                            }
                            g->nb_idattente--;
                        }
                    }
                    else if (an == 2){ // quit

                        if (id_user == g->idadmin) {
                            envoie_notif_fermeture(id_g);
                            g->id = 0;
                            g->nb_iduser = 0;
                            g->nb_idattente = 0;
                            g->nbmessage = 0;
                        }
                        if (!idappartient(&grouptab[id_g], id_user)) {
                            uint16_t err = htons(REP_ERREUR << 11);
                            send(sock_client, &err, 2, 0);
                        } 
                        else{
                            int pos2 =-1;

                            for (int j=0; j< g->nb_iduser;j++){
                                if (g->iduser[j] ==id_user) {
                                    pos2 = j;
                                    break;
                                }
                            }
                            if (pos2 != -1){
                                for (int k = pos2; k <g->nb_iduser-1; k++) {
                                    g->iduser[k]= g->iduser[k+1];
                                }
                                g->nb_iduser--;
                                envoyer_notif_quit(id_g, id_user);
                            }
                        }
                    }

                    break;
                }
                
            }
            pthread_mutex_unlock(&verrou);

                if (an == 0 || an == 2) {
                        uint16_t rep = htons(REP_INVITER_UTILISATEUR << 11);
                        send_securise(sock_client, &rep, 2);
                }

        } else if (code == REQ_LISTE_MEMBRES) {
        uint16_t id_u = entete&0x07FF;
        uint16_t ligne_idg;
        
        if (recv_securise(sock_client,&ligne_idg, 2) <= 0) return NULL;
        ligne_idg=ntohs(ligne_idg);
        uint16_t id_g=ligne_idg >>5;

        pthread_mutex_lock(&verrou);
        
        if (id_g >=idgroupe) {
            uint16_t err =htons(REP_ERREUR << 11);
            send(sock_client,&err,2,0);
        } else {
            struct Groupe *g = &grouptab[id_g];
            if (!idappartient(&grouptab[id_g], id_u)) {
                uint16_t err = htons(REP_ERREUR << 11);
                send(sock_client, &err, 2, 0);
            } 
            else{
                 uint16_t entete_rep =htons((REP_LISTE_MEMBRES<<11)|(id_g&0x07FF));
            int taille_rep=(g->nb_iduser*(12))+4;
            uint8_t *buf_mem = malloc(taille_rep);
            int pos=0;
            memcpy(buf_mem,&entete_rep, 2);
            pos+= 2;
            uint16_t nb_enbe = htons(g->nb_iduser); 
            memcpy(buf_mem +pos, &nb_enbe, 2);
            pos+= 2;
            for(int i=0;i<g->nb_iduser;i++) {
                uint16_t id_mem_be=htons((g->iduser[i] & 0x07FF) << 5);
                memcpy(buf_mem+pos,&id_mem_be,2);
                pos+= 2;
                char nom_tmp[10];
                memset(nom_tmp,0,10);
                memcpy(nom_tmp,usertab[g->iduser[i]-1000].nom, 10);
                memcpy(buf_mem+pos, nom_tmp, 10);
                pos+=10;
            }
            send(sock_client, buf_mem, taille_rep, 0);
            free(buf_mem);

            }
        }
        pthread_mutex_unlock(&verrou);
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
            struct infoCli *arg = malloc(sizeof(struct infoCli));
            arg->sock = sock_client;
            arg->adr = adr_client;

            if (pthread_create(&thread_id, NULL, gestionClient, arg) != 0) {
                close(sock_client);
                free(arg);
            } else {
                pthread_detach(thread_id);
            }
        }
    }
    pthread_mutex_destroy(&verrou); 
    return 0;
}