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

#include "master_worker.h"


/************************************************************************
 * Données persistantes d'un worker
 ************************************************************************/
typedef struct
{
    // données internes (valeur de l'élément, cardinalité)
    float elt;
    int card;
    // communication avec le père (2 tubes) et avec le master (1 tube en écriture)
    int fdIn;
    int fdOut;
    int fdToMaster;
    // communication avec le fils gauche s'il existe (2 tubes)
    int fdToLeft;
    int fdFromLeft;
    pid_t pidLeft;
    // communication avec le fils droit s'il existe (2 tubes)
    int fdToRight;
    int fdFromRight;
    pid_t pidRight;
} Data;


/************************************************************************
 * Usage et analyse des arguments passés en ligne de commande
 ************************************************************************/
static void usage(const char *exeName, const char *message)
{
    fprintf(stderr, "usage : %s <elt> <fdIn> <fdOut> <fdToMaster>\n", exeName);
    fprintf(stderr, "   <elt> : élément géré par le worker\n");
    fprintf(stderr, "   <fdIn> : canal d'entrée (en provenance du père)\n");
    fprintf(stderr, "   <fdOut> : canal de sortie (vers le père)\n");
    fprintf(stderr, "   <fdToMaster> : canal de sortie directement vers le master\n");
    if (message != NULL)
        fprintf(stderr, "message : %s\n", message);
    exit(EXIT_FAILURE);
}

static void parseArgs(int argc, char * argv[], Data *data)
{
    myassert(data != NULL, "il faut l'environnement d'exécution");

    if (argc != 5)
        usage(argv[0], "Nombre d'arguments incorrect");

    data->elt = strtof(argv[1], NULL);
    data->card = 1;
    data->fdIn = strtol(argv[2], NULL, 10);
    data->fdOut = strtol(argv[3], NULL, 10);
    data->fdToMaster = strtol(argv[4], NULL, 10);

    data->fdToLeft = -1;
    data->fdFromLeft = -1;
    data->pidLeft = -1;
    data->fdToRight = -1;
    data->fdFromRight = -1;
    data->pidRight = -1;
}


/************************************************************************
 * Stop 
 ************************************************************************/
void stopAction(Data *data)
{
    TRACE3("    [worker (%d, %d) {%g}] : ordre stop\n", getpid(), getppid(), data->elt);
    myassert(data != NULL, "il faut l'environnement d'exécution");
    if (data->pidLeft != -1)
    {
        mwSendInt(data->fdToLeft, MW_ORDER_STOP);
        pid_t ret = waitpid(data->pidLeft, NULL, 0);
        myassert(ret != -1, "Erreur waitpid fils gauche");
        mwClose(data->fdToLeft);
        mwClose(data->fdFromLeft);
    }

    if (data->pidRight != -1)
    {
        mwSendInt(data->fdToRight, MW_ORDER_STOP);
        pid_t ret = waitpid(data->pidRight, NULL, 0);
        myassert(ret != -1, "Erreur waitpid fils droit");
        mwClose(data->fdToRight);
        mwClose(data->fdFromRight);
    }
    //TODO
    // - traiter les cas où les fils n'existent pas
    // - envoyer au worker gauche ordre de fin (cf. master_worker.h)
    // - envoyer au worker droit ordre de fin (cf. master_worker.h)
    // - attendre la fin des deux fils
    //END TODO
}


/************************************************************************
 * Combien d'éléments
 ************************************************************************/
static void howManyAction(Data *data)
{
    TRACE3("    [worker (%d, %d) {%g}] : ordre how many\n", getpid(), getppid(), data->elt);
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO
    int nbTotalG = 0, nbDistinctsG = 0;
    int nbTotalD = 0, nbDistinctsD = 0;

    // - traiter les cas où les fils n'existent pas
    // - pour chaque fils
    if (data->pidLeft != -1)
    {
        //       . envoyer ordre howmany (cf. master_worker.h)
        mwSendInt(data->fdToLeft, MW_ORDER_HOW_MANY);

        //       . recevoir accusé de réception (cf. master_worker.h)
        int adr = mwReceiveInt(data->fdFromLeft);
        myassert(adr == MW_ANSWER_HOW_MANY, "Mauvais accuse howmany fils gauche");

        //       . recevoir deux résultats (nb elts, nb elts distincts) venant du fils
        nbTotalG += mwReceiveInt(data->fdFromLeft);
        nbDistinctsG += mwReceiveInt(data->fdFromLeft);
    }

    if (data->pidRight != -1)
    {
        //       . envoyer ordre howmany (cf. master_worker.h)
        mwSendInt(data->fdToRight, MW_ORDER_HOW_MANY);

        //       . recevoir accusé de réception (cf. master_worker.h)
        int adr = mwReceiveInt(data->fdFromRight);
        myassert(adr == MW_ANSWER_HOW_MANY, "Mauvais accuse howmany fils droit");

        //       . recevoir deux résultats (nb elts, nb elts distincts) venant du fils
        nbTotalD += mwReceiveInt(data->fdFromRight);
        nbDistinctsD += mwReceiveInt(data->fdFromRight);
    }
    // - envoyer l'accusé de réception au père (cf. master_worker.h)
    mwSendInt(data->fdOut, MW_ANSWER_HOW_MANY);

    // - envoyer les résultats (les cumuls des deux quantités + la valeur locale) au père
    mwSendInt(data->fdOut, nbTotalG + nbTotalD + data->card);
    mwSendInt(data->fdOut, nbDistinctsG + nbDistinctsD + 1);

    //END TODO
}


/************************************************************************
 * Minimum
 ************************************************************************/
static void minimumAction(Data *data)
{
    TRACE3("    [worker (%d, %d) {%g}] : ordre minimum\n", getpid(), getppid(), data->elt);
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO
    // - si le fils gauche n'existe pas (on est sur le minimum)
    //       . envoyer l'accusé de réception au master (cf. master_worker.h)
    //       . envoyer l'élément du worker courant au master
    // - sinon
    //       . envoyer au worker gauche ordre minimum (cf. master_worker.h)
    //       . note : c'est un des descendants qui enverra le résultat au master
    //END TODO
    if (data->pidLeft == -1)
    {
        mwSendInt(data->fdToMaster, MW_ANSWER_MINIMUM);
        mwSendFloat(data->fdToMaster, data->elt);
    }
    else
        mwSendInt(data->fdToLeft, MW_ORDER_MINIMUM);
}


/************************************************************************
 * Maximum
 ************************************************************************/
static void maximumAction(Data *data)
{
    TRACE3("    [worker (%d, %d) {%g}] : ordre maximum\n", getpid(), getppid(), data->elt);
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO
    // cf. explications pour le minimum
    //END TODO
    if (data->pidRight == -1)
    {
        mwSendInt(data->fdToMaster, MW_ANSWER_MAXIMUM);
        mwSendFloat(data->fdToMaster, data->elt);
    }
    else
        mwSendInt(data->fdToRight, MW_ORDER_MAXIMUM);
}


/************************************************************************
 * Existence
 ************************************************************************/
static void existAction(Data *data)
{
    TRACE3("    [worker (%d, %d) {%g}] : ordre exist\n", getpid(), getppid(), data->elt);
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO
    // - recevoir l'élément à tester en provenance du père
    float elt = mwReceiveFloat(data->fdIn);
    // - si élément courant == élément à tester
    if (data->elt == elt)
    {
        //       . envoyer au master l'accusé de réception de réussite (cf. master_worker.h)
        mwSendInt(data->fdToMaster, MW_ANSWER_EXIST_YES);

        //       . envoyer cardinalité de l'élément courant au master
        mwSendInt(data->fdToMaster, data->card);
    }
    // - sinon si (elt à tester < elt courant) et (pas de fils gauche)
    else
        if ((elt < data->elt) && (data->pidLeft == -1))
        {
            //       . envoyer au master l'accusé de réception d'échec (cf. master_worker.h)
            mwSendInt(data->fdToMaster, MW_ANSWER_EXIST_NO);
        }
        // - sinon si (elt à tester > elt courant) et (pas de fils droit)
        else
            if ((elt > data->elt) && (data->pidRight == -1))
            {
                //       . envoyer au master l'accusé de réception d'échec (cf. master_worker.h)
                mwSendInt(data->fdToMaster, MW_ANSWER_EXIST_NO);
            }
            // - sinon si (elt à tester < elt courant)
            else
                if (elt < data->elt)
                {
                    //       . envoyer au worker gauche ordre exist (cf. master_worker.h)
                    mwSendInt(data->fdToLeft, MW_ORDER_EXIST);

                    //       . envoyer au worker gauche élément à tester
                    mwSendFloat(data->fdToLeft, elt);

                    //       . note : c'est un des descendants qui enverra le résultat au master
                }
                // - sinon (donc elt à tester > elt courant)
                else
                    {
                        //       . envoyer au worker droit ordre exist (cf. master_worker.h)
                        mwSendInt(data->fdToRight, MW_ORDER_EXIST);
                        //       . envoyer au worker droit élément à tester
                        mwSendFloat(data->fdToRight, elt);
                        //       . note : c'est un des descendants qui enverra le résultat au master
                    }
    //END TODO
}


/************************************************************************
 * Somme
 ************************************************************************/
static void sumAction(Data *data)
{
    TRACE3("    [worker (%d, %d) {%g}] : ordre sum\n", getpid(), getppid(), data->elt);
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO
    float sumG = 0.0f;
    float sumD = 0.0f;

    // - traiter les cas où les fils n'existent pas
    // - pour chaque fils
    if (data->pidLeft != -1)
    {
        //       . envoyer ordre sum (cf. master_worker.h)
        mwSendInt(data->fdToLeft, MW_ORDER_SUM);

        //       . recevoir accusé de réception (cf. master_worker.h)
        int adr = mwReceiveInt(data->fdFromLeft);
        myassert(adr == MW_ANSWER_SUM, "Mauvais accuse sum fils gauche");

        //       . recevoir résultat (somme du fils) venant du fils
        sumG = mwReceiveFloat(data->fdFromLeft);
    }

    if (data->pidRight != -1)
    {
        //       . envoyer ordre sum (cf. master_worker.h)
        mwSendInt(data->fdToRight, MW_ORDER_SUM);

        //       . recevoir accusé de réception (cf. master_worker.h)
        int adr = mwReceiveInt(data->fdFromRight);
        myassert(adr == MW_ANSWER_SUM, "Mauvais accuse sum fils droit");

        //       . recevoir résultat (somme du fils) venant du fils
        sumG = mwReceiveFloat(data->fdFromRight);
    }
    
    // - envoyer l'accusé de réception au père (cf. master_worker.h)
    mwSendInt(data->fdOut, MW_ANSWER_SUM);

    // - envoyer le résultat (le cumul des deux quantités + la valeur locale) au père
    mwSendFloat(data->fdOut, sumG + sumD + (data->elt * data->card));
    
    //END TODO
}


/************************************************************************
 * Insertion d'un nouvel élément
 ************************************************************************/
static void insertAction(Data *data)
{
    TRACE3("    [worker (%d, %d) {%g}] : ordre insert\n", getpid(), getppid(), data->elt);
    myassert(data != NULL, "il faut l'environnement d'exécution");

    float elt = mwReceiveFloat(data->fdIn);

    if (elt == data->elt)
    {
        data->card ++;
        mwSendInt(data->fdToMaster, MW_ANSWER_INSERT);
    }
    else if ((elt < data->elt) && (data->pidLeft == -1))
        data->pidLeft = mwLaunchWorker(elt, data->fdToMaster,
                                       &(data->fdToLeft), &(data->fdFromLeft));
    else if ((elt > data->elt) && (data->pidRight == -1))
        data->pidRight = mwLaunchWorker(elt, data->fdToMaster,
                                        &(data->fdToRight), &(data->fdFromRight));
    else if (elt < data->elt)
    {
        mwSendInt(data->fdToLeft, MW_ORDER_INSERT);
        mwSendFloat(data->fdToLeft, elt);
    }
    else
    {
        mwSendInt(data->fdToRight, MW_ORDER_INSERT);
        mwSendFloat(data->fdToRight, elt);
    }
}


/************************************************************************
 * Affichage
 ************************************************************************/
static void printAction(Data *data)
{
    TRACE3("    [worker (%d, %d) {%g}] : ordre print\n", getpid(), getppid(), data->elt);
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO
    // - si le fils gauche existe
    //       . envoyer ordre print (cf. master_worker.h)
    //       . recevoir accusé de réception (cf. master_worker.h)
    // - afficher l'élément courant avec sa cardinalité
    // - si le fils droit existe
    //       . envoyer ordre print (cf. master_worker.h)
    //       . recevoir accusé de réception (cf. master_worker.h)
    // - envoyer l'accusé de réception au père (cf. master_worker.h)
    //END TODO
    if (data->pidLeft != -1)
    {
        mwSendInt(data->fdToLeft, MW_ORDER_PRINT);
        int answer = mwReceiveInt(data->fdFromLeft);
        myassert(answer == MW_ANSWER_PRINT, "Mauvais accuse print fils gauche");
    }

    printf("[%g, %d] ", data->elt, data->card);
    fflush(stdout);

    if (data->pidRight != -1)
    {
        mwSendInt(data->fdToRight, MW_ORDER_PRINT);
        int answer = mwReceiveInt(data->fdFromRight);
        myassert(answer == MW_ANSWER_PRINT, "Mauvais accuse print fils droit");
    }

    mwSendInt(data->fdOut, MW_ANSWER_PRINT);
}


/************************************************************************
 * Boucle principale de traitement
 ************************************************************************/
void loop(Data *data)
{
    bool end = false;

    while (! end)
    {
        int order = mwReceiveInt(data->fdIn);   //TODO pour que ça ne boucle pas, mais recevoir l'ordre du père
        switch(order)
        {
          case MW_ORDER_STOP:
            stopAction(data);
            end = true;
            break;
          case MW_ORDER_HOW_MANY:
            howManyAction(data);
            break;
          case MW_ORDER_MINIMUM:
            minimumAction(data);
            break;
          case MW_ORDER_MAXIMUM:
            maximumAction(data);
            break;
          case MW_ORDER_EXIST:
            existAction(data);
            break;
          case MW_ORDER_SUM:
            sumAction(data);
            break;
          case MW_ORDER_INSERT:
            insertAction(data);
            break;
          case MW_ORDER_PRINT:
            printAction(data);
            break;
          default:
            myassert(false, "ordre inconnu");
            exit(EXIT_FAILURE);
            break;
        }

        TRACE3("    [worker (%d, %d) {%g}] : fin ordre\n", getpid(), getppid(), data->elt);
    }
}


/************************************************************************
 * Programme principal
 ************************************************************************/

int main(int argc, char * argv[])
{
    Data data;
    parseArgs(argc, argv, &data);
    TRACE3("    [worker (%d, %d) {%g}] : début worker\n", getpid(), getppid(), data.elt);

    //TODO envoyer au master l'accusé de réception d'insertion (cf. master_worker.h)
    mwSendInt(data.fdToMaster, MW_ANSWER_INSERT);
    //TODO note : en effet si je suis créé c'est qu'on vient d'insérer un élément : moi

    loop(&data);

    //TODO libérer les ressources : fermer les tubes, ...
    mwClose(data.fdIn);
    mwClose(data.fdOut);
    mwClose(data.fdToMaster);

    TRACE3("    [worker (%d, %d) {%g}] : fin worker\n", getpid(), getppid(), data.elt);
    return EXIT_SUCCESS;
}
