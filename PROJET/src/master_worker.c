/*
 * étudiants : Marwane EL FADILY, Orell DELAVAUD
 */

#if defined HAVE_CONFIG_H
#include "config.h"
#endif

//TODO include selon ce qu'il y a dans le .h
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <unistd.h>
#include <sys/types.h>

#include "utils.h"
#include "myassert.h"

#include "master_worker.h"


//TODO fonctions selon ce qu'il y a dans le .h

void mwCreatePipe(int fds[2])
{
    int ret = pipe(fds);
    myassert(ret == 0, "Erreur pipe");
}

void mwClose(int fd)
{
    int ret = close(fd);
    myassert(ret == 0, "Erreur close");
}

void mwSendInt(int fd, int val)
{
    int ret = write(fd, &val, sizeof(int));
    myassert(ret != -1, "Erreur write int");
    myassert(ret == sizeof(int), "Ecriture partielle int");
}

int mwReceiveInt(int fd)
{
    int val;
    int ret = read(fd, &val, sizeof(int));
    myassert(ret != -1, "Erreur read int");
    myassert(ret == sizeof(int), "Lecture partielle int");
    return val;
}

void mwSendFloat(int fd, float val)
{
    int ret = write(fd, &val, sizeof(float));
    myassert(ret != -1, "Erreur write float");
    myassert(ret == sizeof(float), "Ecriture partielle float");
}

float mwReceiveFloat(int fd)
{
    float val;
    int ret = read(fd, &val, sizeof(float));
    myassert(ret != -1, "Erreur read float");
    myassert(ret == sizeof(float), "Lecture partielle float");
    return val;
}

pid_t mwLaunchWorker(float elt, int fdToMaster, int *fdWriteToChild, int *fdReadFromChild)
{
    int pereToFils[2];
    int filsToPere[2];

    mwCreatePipe(pereToFils);
    mwCreatePipe(filsToPere);

    pid_t retFork = fork();
    myassert(retFork != -1, "Erreur fork");

    if (retFork == 0)
    {
        mwClose(pereToFils[1]);
        mwClose(filsToPere[0]);
        
        // on ferme tous les descripteurs herites du pere sauf les 3 utiles au worker
        for (int fd = 3; fd < 256; fd++)
            if (fd != pereToFils[0] && fd != filsToPere[1] && fd != fdToMaster)
                close(fd);

        char sElt[64], sIn[16], sOut[16], sMaster[16];
        sprintf(sElt, "%g", elt);
        sprintf(sIn, "%d", pereToFils[0]);
        sprintf(sOut, "%d", filsToPere[1]);
        sprintf(sMaster, "%d", fdToMaster);

        char *argv[6];
        argv[0] = "./worker";
        argv[1] = sElt;
        argv[2] = sIn;
        argv[3] = sOut;
        argv[4] = sMaster;
        argv[5] = NULL;

        execv(argv[0], argv);
        perror("Erreur execv worker");
        myassert(false, "execv a echoue");
        exit(EXIT_FAILURE);
    }

    mwClose(pereToFils[0]);
    mwClose(filsToPere[1]);

    *fdWriteToChild = pereToFils[1];
    *fdReadFromChild = filsToPere[0];

    return retFork;
}

