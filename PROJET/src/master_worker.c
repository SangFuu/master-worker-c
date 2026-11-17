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