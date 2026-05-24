CC = gcc
CFLAGS = -Wall -pthread

all: serveur client

serveur: Serveur/serveur.c protocole.c Serveur/Groupe.c Serveur/historique.c
	$(CC) $(CFLAGS) -o serveur Serveur/serveur.c protocole.c Serveur/Groupe.c Serveur/historique.c -I. -IServeur

client: Client/client.c protocole.c
	$(CC) $(CFLAGS) -o client Client/client.c protocole.c -I. -IServeur

clean:
	rm -f serveur client