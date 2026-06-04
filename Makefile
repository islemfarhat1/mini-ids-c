CC = gcc
FLAGS = -Wall -Wextra -pthread

all: serveur agent

serveur: main.c socket.c recepteur.c analyseur.c scoring.c logger.c affichage.c synchronisation.c http.c
	$(CC) $(FLAGS) -o serveur main.c socket.c recepteur.c analyseur.c scoring.c logger.c affichage.c synchronisation.c http.c -lm

agent: agent.c
	$(CC) -Wall -Wextra -o agent agent.c

clean:
	rm -f serveur agent
