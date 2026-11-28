/*
 * étudiants : Marwane EL FADILY, Orell DELAVAUD
 */

#if defined HAVE_CONFIG_H
#include "config.h"
#endif

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

#include "utils.h"
#include "myassert.h"

#include "client_master.h"
#include "master_worker.h"

/************************************************************************
 * Données persistantes d'un master
 ************************************************************************/
typedef struct
{
    // communication avec le client
    int fdReadFromClient;
    int fdWriteToClient;
    int semMutex;
    int semSync;

    // données internes
    bool hasRootWorker;

    // communication avec le premier worker (double tubes)
    int fdWriteToFirstWorker;
    int fdReadFromFirstWorker;

    // communication en provenance de tous les workers (un seul tube en lecture)
    int fdReadFromAllWorkers;
    //TODO
    pid_t rootPid;
} Data;


/************************************************************************
 * Usage et analyse des arguments passés en ligne de commande
 ************************************************************************/
static void usage(const char *exeName, const char *message)
{
    fprintf(stderr, "usage : %s\n", exeName);
    if (message != NULL)
        fprintf(stderr, "message : %s\n", message);
    exit(EXIT_FAILURE);
}


/************************************************************************
 * initialisation complète
 ************************************************************************/
void init(Data *data)
{
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO initialisation data
    data->fdReadFromClient = -1;
    data->fdWriteToClient = -1;
    data->hasRootWorker = false;
    data->fdWriteToFirstWorker = -1;
    data->fdReadFromFirstWorker = -1;
    data->fdReadFromAllWorkers = -1;
}


/************************************************************************
 * fin du master
 ************************************************************************/
void orderStop(Data *data)
{
    TRACE0("[master] ordre stop\n");
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO
    // - traiter le cas ensemble vide (pas de premier worker)
    if (data->hasRootWorker)
    {
        //TODO
        // - envoyer au premier worker ordre de fin (cf. master_worker.h)
        mwSendInt(data->fdWriteToFirstWorker, MW_ORDER_STOP);
        // - attendre sa fin
        pid_t retWait = waitpid(data->rootPid, NULL, 0);
        myassert(retWait != -1, "Erreur waitpid premier worker");

        mwClose(data->fdWriteToFirstWorker);
        mwClose(data->fdReadFromFirstWorker);
        mwClose(data->fdReadFromAllWorkers);
        data->hasRootWorker = false;
        
    }
    
    // - envoyer l'accusé de réception au client (cf. client_master.h)
    int adr = CM_ANSWER_STOP_OK;
    int ret = write(data->fdWriteToClient, &adr, sizeof(int));
    myassert(ret != -1, "Erreur write adr dans orderStop");
    myassert(ret == sizeof(int), "Ecriture partielle adr dans orderStop");
    //END TODO
}


/************************************************************************
 * quel est la cardinalité de l'ensemble
 ************************************************************************/
void orderHowMany(Data *data)
{
    TRACE0("[master] ordre how many\n");
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO
    int adr,ret,nbTotal,nbDistincts;

    // - traiter le cas ensemble vide (pas de premier worker)
    if (!data->hasRootWorker)
    {
        nbTotal = 0;
        nbDistincts = 0;
    }
    else
        {
            // - envoyer au premier worker ordre howmany (cf. master_worker.h)
            mwSendInt(data->fdWriteToFirstWorker, MW_ORDER_HOW_MANY);

            // - recevoir accusé de réception venant du premier worker (cf. master_worker.h)
            int adrWorker = mwReceiveInt(data->fdReadFromFirstWorker);
            myassert(adrWorker == MW_ANSWER_HOW_MANY, "Erreur : reponse inattendue du worker dans orderHowMany");

            // - recevoir résultats (deux quantités) venant du premier worker
            nbTotal = mwReceiveInt(data->fdReadFromFirstWorker);
            nbDistincts = mwReceiveInt(data->fdReadFromFirstWorker);
        }
    
    // - envoyer l'accusé de réception au client (cf. client_master.h)
    adr = CM_ANSWER_HOW_MANY_OK;
    ret = write(data->fdWriteToClient, &adr, sizeof(int));
    myassert(ret != -1, "Erreur write adr dans orderHowMany");
    myassert(ret == sizeof(int), "Ecriture partielle adr dans orderHowMany");

    // - envoyer les résultats au client
    ret = write(data->fdWriteToClient, &nbTotal, sizeof(int));
    myassert(ret != -1, "Erreur write nbTotal dans orderHowMany");
    myassert(ret == sizeof(int), "Ecriture partielle nbTotal dans orderHowMany");

    ret = write(data->fdWriteToClient, &nbDistincts, sizeof(int));
    myassert(ret != -1, "Erreur write nbDistincts dans orderHowMany");
    myassert(ret == sizeof(int), "Ecriture partielle nbDistincts dans orderHowMany");

    //END TODO
}


/************************************************************************
 * quel est la minimum de l'ensemble
 ************************************************************************/
void orderMinimum(Data *data)
{
    TRACE0("[master] ordre minimum\n");
    myassert(data != NULL, "il faut l'environnement d'exécution");

    if (! data->hasRootWorker)
        mwSendInt(data->fdWriteToClient, CM_ANSWER_MINIMUM_EMPTY);
    else
    {
        mwSendInt(data->fdWriteToFirstWorker, MW_ORDER_MINIMUM);
        int answer = mwReceiveInt(data->fdReadFromAllWorkers);
        myassert(answer == MW_ANSWER_MINIMUM, "Mauvais accuse minimum");
        float min = mwReceiveFloat(data->fdReadFromAllWorkers);
        mwSendInt(data->fdWriteToClient, CM_ANSWER_MINIMUM_OK);
        mwSendFloat(data->fdWriteToClient, min);
    }
}


/************************************************************************
 * quel est la maximum de l'ensemble
 ************************************************************************/
void orderMaximum(Data *data)
{
    TRACE0("[master] ordre maximum\n");
    myassert(data != NULL, "il faut l'environnement d'exécution");

    if (! data->hasRootWorker)
        mwSendInt(data->fdWriteToClient, CM_ANSWER_MAXIMUM_EMPTY);
    else
    {
        mwSendInt(data->fdWriteToFirstWorker, MW_ORDER_MAXIMUM);
        int answer = mwReceiveInt(data->fdReadFromAllWorkers);
        myassert(answer == MW_ANSWER_MAXIMUM, "Mauvais accuse maximum");
        float max = mwReceiveFloat(data->fdReadFromAllWorkers);
        mwSendInt(data->fdWriteToClient, CM_ANSWER_MAXIMUM_OK);
        mwSendFloat(data->fdWriteToClient, max);
    }
}


/************************************************************************
 * test d'existence
 ************************************************************************/
void orderExist(Data *data)
{
    TRACE0("[master] ordre existence\n");
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO
    int adr,ret;
    // - recevoir l'élément à tester en provenance du client
    float elt;
    ret = read(data->fdReadFromClient, &elt, sizeof(float));
    myassert(ret != -1, "Erreur read elt dans orderExist");
    myassert(ret != 0, "Fermeture prematuree du tube client-master dans orderExist");
    myassert(ret == sizeof(float), "Lecture partielle elt dans orderExist");

    // - si ensemble vide (pas de premier worker)
    if (!data->hasRootWorker)
    {
        //       . envoyer l'accusé de réception dédié au client (cf. client_master.h)
        adr = CM_ANSWER_EXIST_NO;
        ret = write(data->fdWriteToClient, &adr, sizeof(int));
        myassert(ret != -1, "Erreur write adr vide dans orderExist");
        myassert(ret == sizeof(int), "Ecriture partielle adr vide dans orderExist");
    }
    // - sinon
    else
        {
            //       . envoyer au premier worker ordre existence (cf. master_worker.h)
            mwSendInt(data->fdWriteToFirstWorker, MW_ORDER_EXIST);

            //       . envoyer au premier worker l'élément à tester
            mwSendFloat(data->fdWriteToFirstWorker, elt);
            
            //       . recevoir accusé de réception venant du worker concerné (cf. master_worker.h)
            int adrWorker = mwReceiveInt(data->fdReadFromAllWorkers);

            //       . si élément non présent
            if (adrWorker == MW_ANSWER_EXIST_NO)
            {
                //             . envoyer l'accusé de réception dédié au client (cf. client_master.h)
                adr = CM_ANSWER_EXIST_NO;
                ret = write(data->fdWriteToClient, &adr, sizeof(int));
                myassert(ret != -1, "Erreur write adr absent dans orderExist");
                myassert(ret == sizeof(int), "Ecriture partielle adr absent dans orderExist");
            }
            //       . sinon
            else
                {
                    myassert(adrWorker == MW_ANSWER_EXIST_YES, "Erreur : reponse inattendue du worker dans orderExist");
                    
                    //             . recevoir résultat (une quantité) venant du worker concerné
                    int card = mwReceiveInt(data->fdReadFromAllWorkers);

                    //             . envoyer l'accusé de réception au client (cf. client_master.h)
                    adr = CM_ANSWER_EXIST_YES;
                    ret = write(data->fdWriteToClient, &adr, sizeof(int));
                    myassert(ret != -1, "Erreur write adr present dans orderExist");
                    myassert(ret == sizeof(int), "Ecriture partielle adr present dans orderExist");

                    //             . envoyer le résultat au client
                    ret = write(data->fdWriteToClient, &card, sizeof(int));
                    myassert(ret != -1, "Erreur write card dans orderExist");
                    myassert(ret == sizeof(int), "Ecriture partielle card dans orderExist");
                }
        }
    //END TODO
}

/************************************************************************
 * somme
 ************************************************************************/
void orderSum(Data *data)
{
    TRACE0("[master] ordre somme\n");
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO
    int adr,ret;
    float sum;

    // - traiter le cas ensemble vide (pas de premier worker) : la somme est alors 0
    if (!data->hasRootWorker)
    {
        sum = 0.0f;
    }
    else
        {
            // - envoyer au premier worker ordre sum (cf. master_worker.h)
            mwSendInt(data->fdWriteToFirstWorker, MW_ORDER_SUM);

            // - recevoir accusé de réception venant du premier worker (cf. master_worker.h)
            int adrWorker = mwReceiveInt(data->fdReadFromFirstWorker);
            myassert(adrWorker == MW_ANSWER_SUM, "Erreur : reponse inattendue du worker dans orderSum");

            // - recevoir résultat (la somme) venant du premier worker
            sum = mwReceiveFloat(data->fdReadFromFirstWorker);
        }
    
    // - envoyer l'accusé de réception au client (cf. client_master.h)
    adr = CM_ANSWER_SUM_OK;
    ret = write(data->fdWriteToClient, &adr, sizeof(int));
    myassert(ret != -1, "Erreur write adr dans orderSum");
    myassert(ret == sizeof(int), "Ecriture partielle adr dans orderSum");

    // - envoyer le résultat au client
    ret = write(data->fdWriteToClient, &sum, sizeof(float));
    myassert(ret != -1, "Erreur write sum dans orderSum");
    myassert(ret == sizeof(float), "Ecriture partielle sum dans orderSum");

    //END TODO
}

/************************************************************************
 * insertion d'un élément
 ************************************************************************/

//TODO voir si une fonction annexe commune à orderInsert et orderInsertMany est justifiée
static void insertOne(Data *data, float elt)
{
    if (! data->hasRootWorker)
    {
        int workersToMaster[2];
        mwCreatePipe(workersToMaster);
        data->fdReadFromAllWorkers = workersToMaster[0];

        data->rootPid = mwLaunchWorker(elt, workersToMaster[1],
                                       &(data->fdWriteToFirstWorker),
                                       &(data->fdReadFromFirstWorker));
        mwClose(workersToMaster[1]);
        data->hasRootWorker = true;
    }
    else
    {
        mwSendInt(data->fdWriteToFirstWorker, MW_ORDER_INSERT);
        mwSendFloat(data->fdWriteToFirstWorker, elt);
    }

    int answer = mwReceiveInt(data->fdReadFromAllWorkers);
    myassert(answer == MW_ANSWER_INSERT, "Mauvais accuse insertion");
}

void orderInsert(Data *data)
{
    TRACE0("[master] ordre insertion\n");
    myassert(data != NULL, "il faut l'environnement d'exécution");

    float elt = mwReceiveFloat(data->fdReadFromClient);
    insertOne(data, elt);
    mwSendInt(data->fdWriteToClient, CM_ANSWER_INSERT_OK);

}


/************************************************************************
 * insertion d'un tableau d'éléments
 ************************************************************************/
void orderInsertMany(Data *data)
{
    TRACE0("[master] ordre insertion tableau\n");
    myassert(data != NULL, "il faut l'environnement d'exécution");

    int nb = mwReceiveInt(data->fdReadFromClient);
    for (int i = 0; i < nb; i++)
    {
        float elt = mwReceiveFloat(data->fdReadFromClient);
        insertOne(data, elt);
    }
    mwSendInt(data->fdWriteToClient, CM_ANSWER_INSERT_MANY_OK);
}


/************************************************************************
 * affichage ordonné
 ************************************************************************/
void orderPrint(Data *data)
{
    TRACE0("[master] ordre affichage\n");
    myassert(data != NULL, "il faut l'environnement d'exécution");

    if (! data->hasRootWorker)
        printf("ensemble vide\n");
    else
    {
        mwSendInt(data->fdWriteToFirstWorker, MW_ORDER_PRINT);
        int answer = mwReceiveInt(data->fdReadFromFirstWorker);
        myassert(answer == MW_ANSWER_PRINT, "Mauvais accuse print");
        printf("\n");
    }
    mwSendInt(data->fdWriteToClient, CM_ANSWER_PRINT_OK);
}


/************************************************************************
 * boucle principale de communication avec le client
 ************************************************************************/
void loop(Data *data)
{
    bool end = false;

    init(data);

    while (! end)
    {
        //TODO ouverture des tubes avec le client (cf. explications dans client.c)
        openPipesMaster(&(data->fdReadFromClient), &(data->fdWriteToClient));

        int order;   //TODO pour que ça ne boucle pas, mais recevoir l'ordre du client
        int ret = read(data->fdReadFromClient, &order, sizeof(int));
        myassert(ret == sizeof(int), "Lecture partielle de order dans loop master");

        switch(order)
        {
          case CM_ORDER_STOP:
            orderStop(data);
            end = true;
            break;
          case CM_ORDER_HOW_MANY:
            orderHowMany(data);
            break;
          case CM_ORDER_MINIMUM:
            orderMinimum(data);
            break;
          case CM_ORDER_MAXIMUM:
            orderMaximum(data);
            break;
          case CM_ORDER_EXIST:
            orderExist(data);
            break;
          case CM_ORDER_SUM:
            orderSum(data);
            break;
          case CM_ORDER_INSERT:
            orderInsert(data);
            break;
          case CM_ORDER_INSERT_MANY:
            orderInsertMany(data);
            break;
          case CM_ORDER_PRINT:
            orderPrint(data);
            break;
          default:
            myassert(false, "ordre inconnu");
            exit(EXIT_FAILURE);
            break;
        }

        //TODO fermer les tubes nommés
        closePipesMaster(data->fdReadFromClient, data->fdWriteToClient);

        //TODO attendre ordre du client avant de continuer (sémaphore pour une précédence)
        semaP(data->semSync);

        TRACE0("[master] fin ordre\n");
    }
}


/************************************************************************
 * Fonction principale
 ************************************************************************/

//TODO N'hésitez pas à faire des fonctions annexes ; si les fonctions main
//TODO et loop pouvaient être "courtes", ce serait bien

int main(int argc, char * argv[])
{
    if (argc != 1)
        usage(argv[0], NULL);

    TRACE0("[master] début\n");

    Data data;

    //TODO
    // - création des sémaphores
    data.semMutex = createSemaphoreMaster(1, 1);
    data.semSync  = createSemaphoreMaster(2, 0);

    // - création des tubes nommés
    createPipes();

    //END TODO

    loop(&data);

    //TODO destruction des tubes nommés, des sémaphores, ...
    destroyPipes();
    destroySemaphore(data.semMutex);
    destroySemaphore(data.semSync);

    TRACE0("[master] terminaison\n");
    return EXIT_SUCCESS;
}
