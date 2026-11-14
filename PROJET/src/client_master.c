/*
 * étudiants : Marwane EL FADILY, Orell DELAVAUD
 */

#if defined HAVE_CONFIG_H
#include "config.h"
#endif

#define _XOPEN_SOURCE

//TODO include selon ce qu'il y a dans le .h changement
#include <fcntl.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/ipc.h>
#include <sys/sem.h>

#include "utils.h"
#include "myassert.h"

#include "client_master.h"

//TODO fonctions selon ce qu'il y a dans le .h

void createPipes() // créé les tubes
{
    int ret;

    ret = mkfifo("pipe_client_to_master", 0644);
    myassert(ret == 0, "Erreur mkfifo du tube client vers master");

    ret = mkfifo("pipe_master_to_client", 0644);
    myassert(ret == 0, "Erreur mkfifo du tube master vers client");
}

void destroyPipes() // détruit les tubes
{
    int ret;

    ret = unlink("pipe_client_to_master");
    myassert(ret == 0, "Erreur unlink du tube client-master");

    ret = unlink("pipe_master_to_client");
    myassert(ret == 0, "Erreur unlink du tube master-client");
}

void openPipesClient(int *fdReadFromClient, int *fdWriteToClient) // ouvre les tubes du coté client
{
    *fdReadFromClient = open("pipe_client_to_master", O_WRONLY);
    myassert(*fdReadFromClient != -1, "Erreur open ecriture du tube client-master");

    *fdWriteToClient = open("pipe_master_to_client", O_RDONLY);
    myassert(*fdWriteToClient != -1, "Erreur open lecture du tube master-client");
}

void closePipesClient(int fdReadFromClient, int fdWriteToClient) // ferme les tubes du coté client
{
    int ret;

    ret = close(fdReadFromClient);
    myassert(ret == 0, "Erreur close du tube client-master");

    ret = close(fdWriteToClient);
    myassert(ret == 0, "Erreur close du tube master-client");
}

void openPipesMaster(int *fdFromClient, int *fdToClient) // ouvre les tubes du coté master
{
    *fdFromClient = open("pipe_client_to_master", O_RDONLY);
    myassert(*fdFromClient != -1, "Erreur open lecture du tube client-master");

    *fdToClient = open("pipe_master_to_client", O_WRONLY);
    myassert(*fdToClient != -1, "Erreur open ecriture du tube master-client");
}

void closePipesMaster(int fdFromClient, int fdToClient) // ferme les tubes du coté master
{
    int ret;

    ret = close(fdFromClient);
    myassert(ret == 0, "Erreur close du tube client-master");

    ret = close(fdToClient);
    myassert(ret == 0, "Erreur close du tube master-client");
}

int getSemaphoreClient(int numKey) // récupère le sémaphore en fonction de son numéro
{
    key_t key;
    int semId;

    key = ftok("client_master.h", numKey);
    myassert(key != -1, "Erreur ftok client");

    semId = semget(key, 1, 0);
    myassert(semId != -1, "Erreur semget client");

    return semId;
}

void semaP(int semId) // prend le sémaphore (-1)
{
    struct sembuf operation = {0, -1, 0};
    int ret;

    ret = semop(semId, &operation, 1);
    myassert(ret != -1, "Erreur semop -1");
}

void semaV(int semId) // vend le sémaphore (+1)
{
    struct sembuf operation = {0, +1, 0};
    int ret;

    ret = semop(semId, &operation, 1);
    myassert(ret != -1, "Erreur semop +1");
}

int createSemaphoreMaster(int numKey, int initVal) // créé un sémaphore
{
    key_t key;
    int semId,ret;

    key = ftok("client_master.h", numKey);
    myassert(key != -1, "Erreur ftok creation master");

    semId = semget(key, 1, IPC_CREAT | IPC_EXCL | 0641);
    myassert(semId != -1, "Erreur semget creation master");

    ret = semctl(semId, 0, SETVAL, initVal);
    myassert(ret != -1, "Erreur semctl initialisation master");

    return semId;
}

void destroySemaphore(int semId) // détruit le sémaphore
{
    int ret;

    ret = semctl(semId, -1, IPC_RMID);
    myassert(ret != -1, "Erreur semctl destruction master");
}