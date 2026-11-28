/*
 * étudiants : Marwane EL FADILY, Orell DELAVAUD
 */

#if defined HAVE_CONFIG_H
#include "config.h"
#endif

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>
#include <pthread.h>
#include <sys/types.h>
#include <unistd.h>

#include "utils.h"
#include "myassert.h"

#include "client_master.h"


/************************************************************************
 * chaines possibles pour le premier paramètre de la ligne de commande
 ************************************************************************/
#define TK_STOP        "stop"             // arrêter le master
#define TK_HOW_MANY    "howmany"          // combien d'éléments dans l'ensemble
#define TK_MINIMUM     "min"              // valeur minimale de l'ensemble
#define TK_MAXIMUM     "max"              // valeur maximale de l'ensemble
#define TK_EXIST       "exist"            // test d'existence d'un élément, et nombre d'exemplaires
#define TK_SUM         "sum"              // somme de tous les éléments
#define TK_INSERT      "insert"           // insertion d'un élément
#define TK_INSERT_MANY "insertmany"       // insertions de plusieurs éléments aléatoires
#define TK_PRINT       "print"            // debug : demande aux master/workers d'afficher les éléments
#define TK_LOCAL       "local"            // lancer un calcul local (sans master) en multi-thread


/************************************************************************
 * structure stockant les paramètres du client
 * - les infos pour communiquer avec le master
 * - les infos pour effectuer le travail (cf. ligne de commande)
 *   (note : une union permettrait d'optimiser la place mémoire)
 ************************************************************************/
typedef struct {
    // communication avec le master
    //TODO
    int fdReadFromMaster;
    int fdWriteToMaster;
    int semMutex;
    int semSync;

    // infos pour le travail à faire (récupérées sur la ligne de commande)
    int order;     // ordre de l'utilisateur (cf. CM_ORDER_* dans client_master.h)
    float elt;     // pour CM_ORDER_EXIST, CM_ORDER_INSERT, CM_ORDER_LOCAL
    int nb;        // pour CM_ORDER_INSERT_MANY, CM_ORDER_LOCAL
    float min;     // pour CM_ORDER_INSERT_MANY, CM_ORDER_LOCAL
    float max;     // pour CM_ORDER_INSERT_MANY, CM_ORDER_LOCAL
    int nbThreads; // pour CM_ORDER_LOCAL
} Data;


/************************************************************************
 * Usage
 ************************************************************************/
static void usage(const char *exeName, const char *message)
{
    fprintf(stderr, "usages : %s <ordre> [[[<param1>] [<param2>] ...]]\n", exeName);
    fprintf(stderr, "   $ %s " TK_STOP "\n", exeName);
    fprintf(stderr, "          arrêt master\n");
    fprintf(stderr, "   $ %s " TK_HOW_MANY "\n", exeName);
    fprintf(stderr, "          combien d'éléments dans l'ensemble\n");
    fprintf(stderr, "   $ %s " TK_MINIMUM "\n", exeName);
    fprintf(stderr, "          plus petite valeur de l'ensemble\n");
    fprintf(stderr, "   $ %s " TK_MAXIMUM "\n", exeName);
    fprintf(stderr, "          plus grande valeur de l'ensemble\n");
    fprintf(stderr, "   $ %s " TK_EXIST " <elt>\n", exeName);
    fprintf(stderr, "          l'élement <elt> est-il présent dans l'ensemble ?\n");
    fprintf(stderr, "   $ %s " TK_SUM "\n", exeName);
    fprintf(stderr, "           somme des éléments de l'ensemble\n");
    fprintf(stderr, "   $ %s " TK_INSERT " <elt>\n", exeName);
    fprintf(stderr, "          ajout de l'élement <elt> dans l'ensemble\n");
    fprintf(stderr, "   $ %s " TK_INSERT_MANY " <nb> <min> <max>\n", exeName);
    fprintf(stderr, "          ajout de <nb> élements (dans [<min>,<max>[) aléatoires dans l'ensemble\n");
    fprintf(stderr, "   $ %s " TK_PRINT "\n", exeName);
    fprintf(stderr, "          affichage trié (dans la console du master)\n");
    fprintf(stderr, "   $ %s " TK_LOCAL " <nbThreads> <elt> <nb> <min> <max>\n", exeName);
    fprintf(stderr, "          combien d'exemplaires de <elt> dans <nb> éléments (dans [<min>,<max>[)\n"
                    "          aléatoires avec <nbThreads> threads\n");

    if (message != NULL)
        fprintf(stderr, "message :\n    %s\n", message);

    exit(EXIT_FAILURE);
}


/************************************************************************
 * Analyse des arguments passés en ligne de commande
 ************************************************************************/
static void parseArgs(int argc, char * argv[], Data *data)
{
    data->order = CM_ORDER_NONE;

    if (argc == 1)
        usage(argv[0], "Il faut préciser une commande");

    // première vérification : la commande est-elle correcte ?
    if (strcmp(argv[1], TK_STOP) == 0)
        data->order = CM_ORDER_STOP;
    else if (strcmp(argv[1], TK_HOW_MANY) == 0)
        data->order = CM_ORDER_HOW_MANY;
    else if (strcmp(argv[1], TK_MINIMUM) == 0)
        data->order = CM_ORDER_MINIMUM;
    else if (strcmp(argv[1], TK_MAXIMUM) == 0)
        data->order = CM_ORDER_MAXIMUM;
    else if (strcmp(argv[1], TK_EXIST) == 0)
        data->order = CM_ORDER_EXIST;
    else if (strcmp(argv[1], TK_SUM) == 0)
        data->order = CM_ORDER_SUM;
    else if (strcmp(argv[1], TK_INSERT) == 0)
        data->order = CM_ORDER_INSERT;
    else if (strcmp(argv[1], TK_INSERT_MANY) == 0)
        data->order = CM_ORDER_INSERT_MANY;
    else if (strcmp(argv[1], TK_PRINT) == 0)
        data->order = CM_ORDER_PRINT;
    else if (strcmp(argv[1], TK_LOCAL) == 0)
        data->order = CM_ORDER_LOCAL;
    else
        usage(argv[0], "commande inconnue");

    // deuxième vérification : nombre de paramètres correct ?
    if ((data->order == CM_ORDER_STOP) && (argc != 2))
        usage(argv[0], TK_STOP " : il ne faut pas d'argument après la commande");
    if ((data->order == CM_ORDER_HOW_MANY) && (argc != 2))
        usage(argv[0], TK_HOW_MANY " : il ne faut pas d'argument après la commande");
    if ((data->order == CM_ORDER_MINIMUM) && (argc != 2))
        usage(argv[0], TK_MINIMUM " : il ne faut pas d'argument après la commande");
    if ((data->order == CM_ORDER_MAXIMUM) && (argc != 2))
        usage(argv[0], TK_MAXIMUM " : il ne faut pas d'argument après la commande");
    if ((data->order == CM_ORDER_EXIST) && (argc != 3))
        usage(argv[0], TK_EXIST " : il faut un et un seul argument après la commande");
    if ((data->order == CM_ORDER_SUM) && (argc != 2))
        usage(argv[0], TK_SUM " : il ne faut pas d'argument après la commande");
    if ((data->order == CM_ORDER_INSERT) && (argc != 3))
        usage(argv[0], TK_INSERT " : il faut un et un seul argument après la commande");
    if ((data->order == CM_ORDER_INSERT_MANY) && (argc != 5))
        usage(argv[0], TK_INSERT_MANY " : il faut 3 arguments après la commande");
    if ((data->order == CM_ORDER_PRINT) && (argc != 2))
        usage(argv[0], TK_PRINT " : il ne faut pas d'argument après la commande");
    if ((data->order == CM_ORDER_LOCAL) && (argc != 7))
        usage(argv[0], TK_LOCAL " : il faut 5 arguments après la commande");

    // extraction des arguments
    if (data->order == CM_ORDER_EXIST)
    {
        data->elt = strtof(argv[2], NULL);
    }
    else if (data->order == CM_ORDER_INSERT)
    {
        data->elt = strtof(argv[2], NULL);
    }
    else if (data->order == CM_ORDER_INSERT_MANY)
    {
        data->nb = strtol(argv[2], NULL, 10);
        data->min = strtof(argv[3], NULL);
        data->max = strtof(argv[4], NULL);
        if (data->nb < 1)
            usage(argv[0], TK_INSERT_MANY " : nb doit être strictement positif");
        if (data->max < data->min)
            usage(argv[0], TK_INSERT_MANY " : max ne doit pas être inférieur à min");
    }
    else if (data->order == CM_ORDER_LOCAL)
    {
        data->nbThreads = strtol(argv[2], NULL, 10);
        data->elt = strtof(argv[3], NULL);
        data->nb = strtol(argv[4], NULL, 10);
        data->min = strtof(argv[5], NULL);
        data->max = strtof(argv[6], NULL);
        if (data->nbThreads < 1)
            usage(argv[0], TK_LOCAL " : nbThreads doit être strictement positif");
        if (data->nb < 1)
            usage(argv[0], TK_LOCAL " : nb doit être strictement positif");
        if (data->max <= data->min)
            usage(argv[0], TK_LOCAL " : max ne doit être strictement supérieur à min");
    }
}


/************************************************************************
 * Partie multi-thread
 ************************************************************************/
typedef struct
{
    const float *tab;
    int debut;
    int fin;
    float elt;
    int *result;
    pthread_mutex_t *mutex;
} ThreadData;

void * codeThread(void * arg)
{
    ThreadData *td = (ThreadData *) arg;
    int compteur = 0;
    int ret;

    for (int i = td->debut; i < td->fin; i++)
    {
        if (td->tab[i] == td->elt)
            compteur ++;
    }

    ret = pthread_mutex_lock(td->mutex);
    myassert(ret == 0, "Erreur pthread_mutex_lock");
    (*(td->result)) += compteur;
    ret = pthread_mutex_unlock(td->mutex);
    myassert(ret == 0, "Erreur pthread_mutex_unlock");

    return NULL;
}

void lauchThreads(const Data *data)
{
    //TODO déclarations nécessaires : mutex, ...
    pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
    int result = 0;
    float * tab = ut_generateTab(data->nb, data->min, data->max, 0);  // cf. utils.h

    //TODO lancement des threads
    //TODO attente de la fin des threads
    pthread_t *tabId = malloc(data->nbThreads * sizeof(pthread_t));
    myassert(tabId != NULL, "Erreur malloc tabId");
    ThreadData *datas = malloc(data->nbThreads * sizeof(ThreadData));
    myassert(datas != NULL, "Erreur malloc datas");

    for (int i = 0; i < data->nbThreads; i++)
    {
        datas[i].tab = tab;
        datas[i].debut = (i * data->nb) / data->nbThreads;
        datas[i].fin = ((i + 1) * data->nb) / data->nbThreads;
        datas[i].elt = data->elt;
        datas[i].result = &result;
        datas[i].mutex = &mutex;
    }

    for (int i = 0; i < data->nbThreads; i++)
    {
        int ret = pthread_create(&(tabId[i]), NULL, codeThread, &(datas[i]));
        myassert(ret == 0, "Erreur pthread_create");
    }

    for (int i = 0; i < data->nbThreads; i++)
    {
        int ret = pthread_join(tabId[i], NULL);
        myassert(ret == 0, "Erreur pthread_join");
    }

    // résultat (result a été rempli par les threads)
    // affichage du tableau si pas trop gros
    if (data->nb <= 20)
    {
        printf("[");
        for (int i = 0; i < data->nb; i++)
        {
            if (i != 0)
                printf(" ");
            printf("%g", tab[i]);
        }
        printf("]\n");
    }
    // recherche linéaire pour vérifier
    int nbVerif = 0;
    for (int i = 0; i < data->nb; i++)
    {
        if (tab[i] == data->elt)
            nbVerif ++;
    }
    printf("[client] Elément %g présent %d fois (%d attendu)\n", data->elt, result, nbVerif);
    if (result == nbVerif)
        printf("=> ok ! le résultat calculé par les threads est correct\n");
    else
        printf("=> PB ! le résultat calculé par les threads est incorrect\n");

    //TODO libération des ressources
    int ret = pthread_mutex_destroy(&mutex);
    myassert(ret == 0, "Erreur pthread_mutex_destroy");
    free(datas);
    free(tabId);
    free(tab);   
}


/************************************************************************
 * Partie communication avec le master
 ************************************************************************/
// envoi des données au master
void sendData(const Data *data)
{

    //TODO
    int ret;
    // - envoi de l'ordre au master (cf. CM_ORDER_* dans client_master.h)
    ret = write(data->fdWriteToMaster, &(data->order), sizeof(int));
    myassert(ret != -1, "Erreur write order dans sendData");
    myassert(ret == sizeof(int), "Ecriture partielle de order dans sendData");

    // - envoi des paramètres supplémentaires au master (pour CM_ORDER_EXIST,
    //   CM_ORDER_INSERT et CM_ORDER_INSERT_MANY)
    switch (data->order)
    {
        case CM_ORDER_EXIST:
            break;
        case CM_ORDER_INSERT:
            ret = write(data->fdWriteToMaster, &(data->elt), sizeof(float));
            myassert(ret != -1, "Erreur write elt dans sendData");
            myassert(ret == sizeof(float), "Ecriture partielle de elt dans sendData");
            break;
        case CM_ORDER_INSERT_MANY:
        {
            float *tab = ut_generateTab(data->nb, data->min, data->max, 0);
            myassert(tab != NULL, "Erreur allocation tab dans sendData");

            ret = write(data->fdWriteToMaster, &(data->nb), sizeof(int));
            myassert(ret != -1, "Erreur write nb dans sendData");
            myassert(ret == sizeof(int), "Ecriture partielle de nb dans sendData");

            ret = write(data->fdWriteToMaster, tab, data->nb * sizeof(float));
            myassert(ret != -1, "Erreur write tab dans sendData");
            myassert(ret == data->nb * (int)sizeof(float), "Ecriture partielle de tab dans sendData");

            free(tab);
            break;
        }
        default:
            break;
    }


    //END TODO
}

// attente de la réponse du master
void receiveAnswer(const Data *data)
{
    //TODO
    int adr,ret;
    // - récupération de l'accusé de réception du master (cf. CM_ANSWER_* dans client_master.h)
    ret = read(data->fdReadFromMaster, &adr, sizeof(int));
    myassert(ret != -1, "Erreur read adr dans receiveAnswer");
    myassert(ret != 0, "Fermeture prematuree du tube master-client");
    myassert(ret == sizeof(int), "Lecture partielle de adr dans receiveAnswer");
    
    // - selon l'ordre et l'accusé de réception :
    //      . récupération de données supplémentaires du master si nécessaire
    // - affichage du résultat
    switch (data->order)
    {
        case CM_ORDER_STOP:
            myassert(adr == CM_ANSWER_STOP_OK, "Erreur : reponse inattendue pour stop");
            printf("[client] Master arrete avec succes.\n");
            break;

        case CM_ORDER_HOW_MANY:
            myassert(adr == CM_ANSWER_HOW_MANY_OK, "Erreur : reponse inattendue pour howmany dans receiveAnswer");
            int nbTotal, nbDistincts;

            ret = read(data->fdReadFromMaster, &nbTotal, sizeof(int));
            myassert(ret != -1, "Erreur read nbTotal dans receiveAnswer");
            myassert(ret != 0, "Fermeture prematuree du tube master-client dans receiveAnswer");
            myassert(ret == sizeof(int), "Lecture partielle de nbTotal dans receiveAnswer");

            ret = read(data->fdReadFromMaster, &nbDistincts, sizeof(int));
            myassert(ret != -1, "Erreur read nbDistincts dans receiveAnswer");
            myassert(ret != 0, "Fermeture prematuree du tube master-client dans receiveAnswer");
            myassert(ret == sizeof(int), "Lecture partielle de nbDistincts dans receiveAnswer");

            printf("[client] Nombre d'elements : %d , dont %d distincts\n", nbTotal, nbDistincts);
            break; 

        case CM_ORDER_MINIMUM:
            if (adr == CM_ANSWER_MINIMUM_EMPTY)
                printf("[client] L'ensemble est vide (pas de minimum).\n");
            else
                {
                    myassert(adr == CM_ANSWER_MINIMUM_OK, "Erreur : reponse inattendue pour min dans receiveAnswer");
                    float minVal;

                    ret = read(data->fdReadFromMaster, &minVal, sizeof(float));
                    myassert(ret != -1, "Erreur read minVal dans receiveAnswer");
                    myassert(ret != 0, "Fermeture prematuree du tube master-client dans receiveAnswer");
                    myassert(ret == sizeof(float), "Lecture partielle de minVal dans receiveAnswer");

                    printf("[client] Minimum : %g\n", minVal);
                }
            break; 

        case CM_ORDER_MAXIMUM:
            if (adr == CM_ANSWER_MAXIMUM_EMPTY)
                printf("[client] L'ensemble est vide (pas de maximum).\n");
            else
                {
                    myassert(adr == CM_ANSWER_MAXIMUM_OK, "Erreur : reponse inattendue pour max dans receiveAnswer");
                    float maxVal;

                    ret = read(data->fdReadFromMaster, &maxVal, sizeof(float));
                    myassert(ret != -1, "Erreur read minVal dans receiveAnswer");
                    myassert(ret != 0, "Fermeture prematuree du tube master-client dans receiveAnswer");
                    myassert(ret == sizeof(float), "Lecture partielle de minVal dans receiveAnswer");

                    printf("[client] Maximum : %g\n", maxVal);
                }
            break; 

        case CM_ORDER_EXIST:
            if (adr == CM_ANSWER_EXIST_NO)
                printf("L'element %g n'est pas present dans l'ensemble.\n", data->elt);
            else
            {
                myassert(adr == CM_ANSWER_EXIST_YES, "Erreur : reponse inattendue pour exist dans receiveAnswer");
                int card;

                ret = read(data->fdReadFromMaster, &card, sizeof(int));
                myassert(ret != -1, "Erreur read card dans receiveAnswer");
                myassert(ret != 0, "Fermeture prematuree du tube master-client dans receiveAnswer");
                myassert(ret == sizeof(int), "Lecture partielle de card dans receiveAnswer");

                printf("[client] L'element %g est present %d fois.\n", data->elt, card);
            }
            break; 

        case CM_ORDER_SUM:
            myassert(adr == CM_ANSWER_SUM_OK, "Erreur : reponse inattendue pour sum dans receiveAnswer");
            float sum;

            ret = read(data->fdReadFromMaster, &sum, sizeof(float));
            myassert(ret != -1, "Erreur read sum dans receiveAnswer");
            myassert(ret != 0, "Fermeture prematuree du tube master-client dans receiveAnswer");
            myassert(ret == sizeof(float), "Lecture partielle de sum dans receiveAnswer");

            printf("[client] Somme des elements = %g\n", sum);
            break;

        case CM_ORDER_INSERT:
            myassert(adr == CM_ANSWER_INSERT_OK, "Erreur : reponse inattendue pour insert dans receiveAnswer");
            printf("[client] Insertion de %g effectuee.\n", data->elt);
            break; //TODO

        case CM_ORDER_INSERT_MANY:
            myassert(adr == CM_ANSWER_INSERT_MANY_OK, "Erreur : reponse inattendue pour insertmany dans receiveAnswer");
            printf("[client] Insertion de %d elements effectuee.\n", data->nb);
            break; //TODO

        case CM_ORDER_PRINT:
            myassert(adr == CM_ANSWER_PRINT_OK, "Erreur : reponse inattendue pour print dans receiveAnswer");
            printf("[client] Affichage demande au master.\n");
            break; //TODO

        default:
            myassert(false, "Ordre inconnu dans receiveAnswer");
            break;
    }
    //END TODO
}


/************************************************************************
 * Fonction principale
 ************************************************************************/
int main(int argc, char * argv[])
{
    Data data;
    parseArgs(argc, argv, &data);

    if (data.order == CM_ORDER_LOCAL)
        lauchThreads(&data);
    else
    {
        //TODO
        data.semMutex = getSemaphoreClient(1);
        data.semSync  = getSemaphoreClient(2);

        // - entrer en section critique :
        //       . pour empêcher que 2 clients communiquent simultanément
        //       . le mutex est déjà créé par le master
        semaP(data.semMutex);

        // - ouvrir les tubes nommés (ils sont déjà créés par le master)
        //       . les ouvertures sont bloquantes, il faut s'assurer que
        //         le master ouvre les tubes dans le même ordre
        openPipesClient(&(data.fdWriteToMaster), &(data.fdReadFromMaster));

        //END TODO

        sendData(&data);
        receiveAnswer(&data);

        //TODO
        // - sortir de la section critique
        semaV(data.semMutex);

        // - libérer les ressources (fermeture des tubes, ...)
        closePipesClient(data.fdWriteToMaster, data.fdReadFromMaster);

        // - débloquer le master grâce à un second sémaphore (cf. ci-dessous)
        semaV(data.semSync);
        //
        // Une fois que le master a envoyé la réponse au client, il se bloque
        // sur un sémaphore ; le dernier point permet donc au master de continuer
        //

    }
    
    return EXIT_SUCCESS;
}
