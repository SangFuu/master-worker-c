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

    ret = unlink("pipe_client_to_master");
    myassert(ret == 0, "Erreur unlink du tube master-client");
}