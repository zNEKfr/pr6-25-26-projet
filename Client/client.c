#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <errno.h>
#include <pthread.h> 
#include <stdlib.h>
#include "protocole.h"
#include "historique.h"

void *ecouter_notif(void *arg) {
        struct notif_config config = *(struct notif_config *) arg;
        int sock_udp = socket(AF_INET6, SOCK_DGRAM, 0);
        free(arg);

        struct sockaddr_in6 adr_udp;
        memset(&adr_udp,0,sizeof(adr_udp));
        adr_udp.sin6_family = AF_INET6;
        adr_udp.sin6_port = htons(config.port);
        adr_udp.sin6_addr = in6addr_any;

        int actif = 1;
        setsockopt(sock_udp, SOL_SOCKET, SO_REUSEADDR, &actif, sizeof(actif));
        if (bind(sock_udp, (struct sockaddr *)&adr_udp, sizeof(adr_udp)) < 0) {
            perror("bind multicast");
        }
        struct ipv6_mreq groupe_mcast;
        memset(&groupe_mcast,0,sizeof(groupe_mcast));
        memcpy(&groupe_mcast.ipv6mr_multiaddr, config.addr, 16);    
        groupe_mcast.ipv6mr_interface = 0; 
        if (setsockopt(sock_udp, IPPROTO_IPV6, IPV6_JOIN_GROUP, &groupe_mcast, sizeof(groupe_mcast)) < 0) {
            perror("IPV6_JOIN_GROUP");
        }
        while (1) {
            uint16_t paquet[2] = {0};

            int r = recvfrom(sock_udp, paquet, sizeof(paquet), 0,NULL,NULL);

            if (r >= 2) {
                uint16_t message = ntohs(paquet[0]);
                uint16_t code = message >> 11;
                uint16_t id_g = message & 0x07FF;

                if (code == REP_NOTIF_BILLET) {
                    printf("\n nv billet a été posté dans le groupe %d !\n", id_g);
                } 
                else if (code == REP_NOTIF_FERMETURE) {
                    printf("\n le groupe %d a été fermé par son admin !\n", id_g);
            }
                else if (code == REP_NOTIF_ACCEPT_INVIT) {
                printf("\n un  utilisateur rejoint ce groupe %d !\n", id_g);
                }
                else if (code == REP_NOTIF_QUIT) {
                    printf("\nun utilisateur a quitte ce groupe %d !\n", id_g);
                }
        }  
    }
    return NULL;
}

void *notif_recep(void *arg){
    uint16_t port=*(uint16_t *)arg;
    free(arg);
    int sock=socket(PF_INET6,SOCK_DGRAM,0);
    if(sock<0) return NULL;
    struct sockaddr_in6 adr;
    memset(&adr,0,sizeof(adr));
    adr.sin6_family=AF_INET6;
    adr.sin6_port=htons(port);
    adr.sin6_addr=in6addr_any;
    if(bind(sock,(struct sockaddr *)&adr,sizeof(adr))){
        close(sock);
        return NULL;
    }

    while(1){
        uint16_t notif;
        int r=recvfrom(sock,&notif,sizeof(notif),0,NULL,NULL);
        if(r<0) return NULL;
        uint16_t msg=ntohs(notif);
        uint16_t code=msg>>11;
        uint16_t idg=msg&0x07FF;
        if(code==REP_NOTIF_INVIT){
            printf("\n (******* notification *******) invitation à rejoindre le groupe %d\n",idg);
        }else if(code==REP_NOTIF_RECUP){
            printf("\n(******* notification *******) utilisateur a récupéré votre billet dans le groupe %d\n",idg);
        }
    }    
    return NULL;
}

void dmd_list_msg(int fd, uint16_t id_u, uint16_t id_g, uint16_t numb, uint16_t numr){
    uint16_t entete = htons((REQ_LISTE_BILLET << 11) | (id_u & 0x07FF)); // 5 bits de code et 11 pr les bits de id_utilisateur
    uint16_t id_utilisateur = htons((id_g&0x07FF)<<5);
    uint16_t num_bil_num_reponse = htons((numb<<5) | (numr & 0x1F));   // à partir de (n,r) avec  r dans 0 1


 

    uint8_t req[6]; 
    memcpy(req, &entete, 2);
    memcpy(req + 2, &id_utilisateur, 2);
    memcpy(req + 4, &num_bil_num_reponse, 2);
    send_securise(fd, req, 6);

    uint16_t rep_entete; // recoit code 17 
    uint16_t nb_msg_bin;// recoit le nb de msg en format binaire
    
    if (recv_securise(fd, &rep_entete, 2) <= 0) return;
    if (recv_securise(fd, &nb_msg_bin, 2) <= 0) return;
    
    int nb = ntohs(nb_msg_bin); // pr l'avoir en format lisible
    printf("\n[historique] %d  nombre msg reçus :\n", nb);

    for (int i = 0; i < nb; i++) {
        uint16_t id_ecrivian_mess;
        uint16_t numb_numr_mess;
        uint16_t len_mess;
        if (recv_securise(fd,&id_ecrivian_mess,2) <= 0) break;
        uint16_t id_auteur = ntohs(id_ecrivian_mess) >> 5;
        if (recv_securise(fd, &numb_numr_mess,2) <= 0) break;
        uint16_t numb = ntohs(numb_numr_mess) >> 5;
        uint16_t numr = ntohs(numb_numr_mess) & 0x1F;
         if (recv_securise(fd,&len_mess,2)<= 0) break;
        uint16_t len = ntohs(len_mess);
        char data[512];
        memset(data, 0, sizeof(data));
        if (recv_securise(fd, data, len) <= 0) break;

        printf("  [#%d r%d] user %d : %s\n", numb, numr, id_auteur, data);
    }
    printf("[fin historique]\n\n");
}

int main() {
    struct sockaddr_in6 adr_serv = {0};
    adr_serv.sin6_family = AF_INET6;
    adr_serv.sin6_port = htons(7777);
    inet_pton(AF_INET6, "::1", &adr_serv.sin6_addr); 

    int inscr = socket(AF_INET6, SOCK_STREAM, 0);
    if (connect(inscr, (struct sockaddr *)&adr_serv, sizeof(adr_serv)) != 0) {
        perror("connect inscription");
        return 1;
    }
    struct inscription ma_req;
    ma_req.CODEREQ5_011 = htons(REQ_INSCRIPTION<<11);
    printf("entrez votre pseudo : ");
    memset(ma_req.NOM, 0, 10);
    if(fgets(ma_req.NOM, 10, stdin) != NULL) ma_req.NOM[strcspn(ma_req.NOM, "\n")] = '\0';
    memset(ma_req.CLE, 0, 113); 

    uint8_t req[125];
    ssize_t taille_req;
    req_inscription(ma_req, req, &taille_req);
    send_securise(inscr, req, taille_req);
   
    struct reponse_inscription resrep;
    memset(&resrep, 0, sizeof(resrep));
    if (recv_securise(inscr, &resrep.entete, 2)<= 0) {close(inscr); return 1; }
    if (recv_securise(inscr, &resrep.PORTUDP, 2)<= 0)  {close(inscr); return 1; }
    if (recv_securise(inscr, resrep.CLE, 113)<= 0) {close(inscr); return 1; }
    uint16_t entete_rep=ntohs(resrep.entete);
    uint16_t code_ins=entete_rep>>11;
    uint16_t mon_id=entete_rep&0x07FF;
    if(code_ins==REP_ERREUR){
        printf("erreur la requête est invalide, vérifiez si bien construite!");
        close(inscr);
        return 1;
    }
    else if (code_ins != REP_INSCRIPTION) {
        printf("erreur d'inscription : code %d reçu au lieu de 2...\n", code_ins);
        return 1;
    }
    
    close(inscr);

    uint16_t *prt=malloc(sizeof(uint16_t));
    *prt=ntohs(resrep.PORTUDP);
    pthread_t th_notif;
    if(pthread_create(&th_notif,NULL,notif_recep,prt)!=0){
        perror("erreur thread notification");
        free(prt);
    }

    int s_grp = socket(AF_INET6, SOCK_STREAM, 0);
    if (connect(s_grp, (struct sockaddr *)&adr_serv, sizeof(adr_serv)) != 0) {
        perror("connect creer groupe");
        close(s_grp);
        return 1;
    }

    char nom_grp[256];
    printf("entrez le nom de votre groupe : ");
    if(fgets(nom_grp,sizeof(nom_grp),stdin)!=NULL){
        nom_grp[strcspn(nom_grp,"\n")]='\0';
    }
    uint8_t buf_reqgrp[512];
    int taille_reqgrp;
    prep_creer_groupe(mon_id,nom_grp,buf_reqgrp,&taille_reqgrp);
    send_securise(s_grp,buf_reqgrp,taille_reqgrp);

    struct reponse_creer_groupe res_gp;
    memset(&res_gp,0,sizeof(res_gp));
    recv_securise(s_grp, &res_gp.TETE, 2);
    recv_securise(s_grp, &res_gp.PORTMDIFF, 2);
    recv_securise(s_grp, res_gp.IPMDADRR, 16);
    uint16_t entete_recue = ntohs(res_gp.TETE);
    uint16_t code_grp=entete_recue>>11;
    uint16_t id_groupe_cree=entete_recue & 0x07FF;
    uint16_t id_groupe_actif = id_groupe_cree;
    printf("mon id = %d, groupe  = %d\n", mon_id, id_groupe_cree);
    if (code_grp != REP_CREER_GROUPE) {
        printf("erreur ,le serveur a refusé creation grp ( nom invalide ou req mal formé) \n");
        return 1;
    }

    struct notif_config *config = malloc(sizeof(struct notif_config));
    config->port = ntohs(res_gp.PORTMDIFF);
    memcpy(config->addr, res_gp.IPMDADRR, 16);
    
    pthread_t thread_id;
    pthread_create(&thread_id, NULL, ecouter_notif, config); 
    close(s_grp);

    

    char tampon[512];
    printf("entre ton msg ou fait ctrl+d pr quitter:\n");
    
    while (1) {
        printf(">");
        if (fgets(tampon, sizeof(tampon), stdin) == NULL) break;
        tampon[strcspn(tampon, "\n")] = '\0';

        if (strcmp(tampon, "/quit") == 0) {
            break;
        } 
        else if (strncmp(tampon, "/hist ",6) == 0) {
            uint16_t id_grp_dmd;
            uint16_t numb = 0;
            uint16_t numr = 0;
            int lus = sscanf(tampon+6,"%hu %hu %hu", &id_grp_dmd, &numb, &numr);
            if(lus < 1){
                printf("/hist doit suivrre la struicture suivante <id_groupe> [numb] [numr]\n");
                continue;
            }
            int s_hist=socket(AF_INET6,SOCK_STREAM,0);
            if(connect(s_hist,(struct sockaddr *)&adr_serv,sizeof(adr_serv))!=0){ 
                close(s_hist);
                continue;
            } 
            dmd_list_msg(s_hist, mon_id, id_grp_dmd, numb, numr);
            close(s_hist);
        }
        else if (strncmp(tampon, "/post ", 6) == 0) { 
            uint16_t idg;
            int socks_post=socket(AF_INET6,SOCK_STREAM,0);
            if (connect(socks_post,(struct sockaddr *) &adr_serv , sizeof(adr_serv)) != 0) {
                perror("connect post disfonctionnel");
                close(socks_post);
                continue;
            }
            char msg_a_envoyer[512];
            if(sscanf(tampon+6, "%hu %511[^\n]", &idg, msg_a_envoyer)!=2){
                close(socks_post);
                printf("mauvaise commende/post <id_groupe> <message>\n");
                continue;
                
            }
            //struct auth badge;
            //prep_authentification(&badge, mon_id); 
            //send_securisee(s_poste, &badge, sizeof(struct auth), 0);
                        
            uint8_t buffer_billet[1000];
            int taille_totale;

            prep_billet(idg, msg_a_envoyer, mon_id, buffer_billet, &taille_totale);
            send_securise(socks_post, buffer_billet, taille_totale);

            uint16_t rep_entete;
            uint16_t rep_numb;

            if (recv_securise(socks_post, &rep_entete, 2) > 0 ) {
                if(recv_securise(socks_post, &rep_numb, 2) > 0){

                
                uint16_t entete = ntohs(rep_entete);
                uint16_t code = entete >> 11;
                uint16_t idg_verif = entete & 0x07FF;
                

                uint16_t numb = ntohs(rep_numb) >> 5;

                if (code == REP_POSTER_BILLET) {
                    printf("message envoyé dans le groupe %d, numéro %d\n", idg, numb);
                } 
                else if(idg!=idg_verif) {
                    printf("réponse inattendue  code %d\n", code);
                }
                else{
                    printf("réponse inattendue  code %d\n", code);
                }
            }
            }

            close(socks_post);
            }
            else if (strncmp(tampon, "/rep ", 5) == 0) {
            uint16_t id_g;
            uint16_t numb;
            char texte[512];

            if (sscanf(tampon + 5, "%hu %hu %[^\n]", &id_g, &numb, texte) != 3) { 
                continue;
            }

            int s_rep = socket(AF_INET6, SOCK_STREAM, 0);
            if (connect(s_rep, (struct sockaddr *)&adr_serv, sizeof(adr_serv)) != 0) {
                perror("erreur du connect pour rep billet");
                continue;
            }

            uint8_t buf[1000]; // 1000 pr assez de places dans entete 
            int taille = 0;

            prep_reponse_billet(mon_id, id_g, numb, texte, buf, &taille);       
            send_securise(s_rep, buf, taille);

            uint16_t rep1;
            uint16_t rep2;

            if (recv_securise(s_rep, &rep1, 2) > 0 ) { 
                if(recv_securise(s_rep, &rep2, 2) > 0){

                uint16_t tete = ntohs(rep1);
                uint16_t code_rep = tete >> 11;
                uint16_t id_grp = tete & 0x07FF;
                uint16_t val = ntohs(rep2);
                uint16_t num_b = val >> 5;
                uint16_t num_r = val & 0x1F;

                if(id_grp!=id_g){
                        printf("err serveur\n");
                }
                else if (code_rep == REP_REPONDRE_BILLET) {
                    printf("reponse a ete ajouter dans groupe %d billet %d réponse %d\n", id_grp, num_b, num_r);
                } else {
                    printf("err serveur\n");
                }
                }
                
            }

            close(s_rep);
        
        }
        else if (strcmp(tampon, "/invit") == 0) { // dmd invit
            int s_inv = socket(AF_INET6, SOCK_STREAM, 0);
            if (connect(s_inv, (struct sockaddr *)&adr_serv, sizeof(adr_serv)) != 0) {
                perror("connect invitations dysfonctionels");
                continue;
            }

            uint8_t buf[16];
            int taille = 0;

            prep_demande_invitations(mon_id, buf, &taille); // dmd des invitations
            send_securise(s_inv, buf, taille);

            uint16_t entete_rep;
            if (recv_securise(s_inv, &entete_rep, 2) <= 0) {
                perror("erreur de -> recv_securise invitations");
                close(s_inv);
                continue;
            }

            entete_rep = ntohs(entete_rep);
            uint16_t code_rep = entete_rep >> 11;
            uint16_t nb = entete_rep & 0x07FF;

            if (code_rep != REP_LISTE_INVITATIONS) {
                printf("erreur réponse invitations\n");
                close(s_inv);
                continue;
            }

            printf("invit reçues : %d\n", nb);

            for (int i = 0; i < nb; i++) {
                uint16_t ligne;
                recv_securise(s_inv, &ligne, 2);
                ligne = ntohs(ligne);

                uint16_t id_g = ligne >> 5;
                uint16_t len = ligne & 0x1F;

                char nom_groupe[256];
                memset(nom_groupe, 0, sizeof(nom_groupe));
                recv_securise(s_inv, nom_groupe, len);

                char nom_admin[11];
                memset(nom_admin, 0, sizeof(nom_admin));
                recv_securise(s_inv, nom_admin, 10);

                printf("- groupe %d : %s, admin : %s\n", id_g, nom_groupe, nom_admin);
            }

            close(s_inv);
        }
        else if (strncmp(tampon , "/invit ", 7)==0){ 
        uint16_t id_g;
        uint16_t *ids=malloc(sizeof(uint16_t)*20);
        int nb_ids=0;
        int lus=0; 
        char *tete=tampon+7; 

        if (sscanf(tete, "%hu%n", &id_g, &lus) > 0) {
            tete += lus;
            while (sscanf(tete, "%hu%n", &ids[nb_ids], &lus) > 0) {
                nb_ids++;
                tete += lus; 
                if (nb_ids >= 20) break;
            }
        }

        int sock_invite = socket(AF_INET6, SOCK_STREAM, 0);
        if (connect(sock_invite, (struct sockaddr *)&adr_serv, sizeof(adr_serv)) != 0) {
            close(sock_invite);
            perror("connect envoyer invitation");
            free(ids);
            continue;
        }

        char *buff=malloc(500);
        int taille_totale=0;
        prep_envoie_invitation_user(mon_id, id_g, ids, nb_ids, buff, &taille_totale);

        int envoye=0;
        while(envoye< taille_totale){
            int r = send_securise(sock_invite, buff+envoye, taille_totale-envoye);
            if (r <= 0) break;
            envoye += r;
        }

        uint16_t rep;
        recv_securise(sock_invite, &rep, 2);

        free(ids);
        free(buff);
        close(sock_invite);
        }else if (strncmp(tampon,"/repinvitation ",15)== 0) {
            
            uint16_t id_g;
            uint16_t an;

            if (sscanf(tampon+15,"%hu %hu", &id_g,&an)!= 2) {
                printf("usage: /repinvitation <id_groupe> <0 pour refuser-1 pouraccepter-2 pour quitter>\n");
                continue;
            }
            int s_rep = socket(AF_INET6, SOCK_STREAM, 0);
            if (connect(s_rep, (struct sockaddr *)&adr_serv, sizeof(adr_serv)) != 0) {
                perror("connect reponse invitation");
                continue;
            }
            uint8_t buf[16];
            int taille=0;
            prep_reponse_invitation(mon_id, id_g, an, buf, &taille);
            send_securise(s_rep, buf, taille);
            uint16_t rep;
            if (recv_securise(s_rep, &rep, 2) <= 0) { close(s_rep); continue; }
            uint16_t code_rep = ntohs(rep) >> 11;
            if (code_rep == REP_REPONDRE_INVITATION && an == 1) {
                uint16_t port_multi;

                uint8_t ip_multi[16];


                uint16_t nb_bin;
                recv_securise(s_rep,&port_multi,2);
                recv_securise(s_rep,ip_multi,16);
                recv_securise(s_rep,&nb_bin,2);

                uint16_t nb_membres = ntohs(nb_bin);
                printf("rejoint le groupe %d, %d membres :\n", id_g, nb_membres);

                for (int k = 0; k < nb_membres; k++) {
                    uint16_t id_bin;
                    char nom[11];
                    memset(nom, 0, 11);
                    recv_securise(s_rep, &id_bin, 2);
                    recv_securise(s_rep, nom, 10);
                    printf("  -user %d :%s\n",ntohs(id_bin)>>5,nom);
                }
                struct notif_config *confignotification = malloc(sizeof(struct notif_config));
                memset(confignotification, 0, sizeof(struct notif_config ));
                confignotification->port = ntohs(port_multi);
                memcpy(confignotification->addr, ip_multi, 16);
                pthread_t thread_notif;
                pthread_create(&thread_notif, NULL, ecouter_notif, confignotification);
            } else if (code_rep == REP_INVITER_UTILISATEUR) {
                printf("réponse enregistree\n");
            } else {
                printf("erreur code %d\n", code_rep);
            }

            close(s_rep);
        }
        else if (strncmp(tampon, "/membres ", 9) == 0) {
        uint16_t id_g;

        if (sscanf(tampon + 9, "%hu", &id_g) != 1) {
            printf("usage : /membres <id_groupe>\n");
            continue;
        }

        int sock = socket(AF_INET6, SOCK_STREAM, 0);
        if (connect(sock, (struct sockaddr *)&adr_serv, sizeof(adr_serv)) != 0) {
            perror("err au niveau connect membres");
            continue;
        }

        uint8_t buf[16];
        int taille = 0;

        prep_demande_membres(mon_id, id_g, buf, &taille);
        send_securise(sock, buf, taille);

        uint16_t entete_rep;
        if (recv_securise(sock, &entete_rep, 2) <= 0) {
            perror("recv_securise membres");
            close(sock);
            continue;
        }

        entete_rep = ntohs(entete_rep);
        uint16_t code_rep = entete_rep >> 11;

        if (code_rep == REP_ERREUR) {
            printf("erreur liste membres refusée\n");
            close(sock);
            continue;
        }

        if (code_rep != REP_LISTE_MEMBRES) {
            printf("réponse inattendue membres : code %d\n", code_rep);
            close(sock);
            continue;
        }


        uint16_t nb_bin;
        recv_securise(sock, &nb_bin, 2);
        uint16_t nb = ntohs(nb_bin);

        printf("membres du groupe %d :\n", id_g);
        for(int i=0; i<nb; i++) {
            uint16_t idlignz;
            char nom_tmp[11];
            memset(nom_tmp, 0, 11);
            recv_securise(sock, &idlignz,2);
            recv_securise(sock,nom_tmp,10);
            printf("- user %d : %s\n", ntohs(idlignz)>>5, nom_tmp);
        }


        close(sock);
    }
        else if (strlen(tampon) > 0) { 
            printf("commande invalide il faut taper /post <msg> ou /hist\n");
        }
    }

    return 0;
}