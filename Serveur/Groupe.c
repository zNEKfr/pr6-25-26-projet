

struct Groupe creationgroupe(struct Groupe groupe, ){


        groupe.id=idgroupe;
        memcpy(groupe.addrmulti, res_gp.IPMDADRR, sizeof(groupe.addrmulti));
        groupe.nbmessage=0;
        memcpy(groupe.name,req_gp.NOMG,req_gp.LEN);
        grouptab[100-idgroupe]=groupe;
        groupe.adminid[0]=req_gp.ID;
        groupe.nbadminind++;




}