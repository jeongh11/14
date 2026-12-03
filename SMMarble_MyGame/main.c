#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include "smm_object.h"
#include "smm_database.h"
#include "smm_common.h"

#define BOARDFILEPATH "marbleBoardConfig.txt"
#define FOODFILEPATH  "marbleFoodConfig.txt"
#define FESTFILEPATH  "marbleFestConfig.txt"

#define SMMNODE_TYPE_LECTURE    0
#define SMMNODE_TYPE_RESTAURANT 1
#define SMMNODE_TYPE_LABORATORY 2
#define SMMNODE_TYPE_HOME       3
#define SMMNODE_TYPE_GOTOLAB    4
#define SMMNODE_TYPE_FOODCHANCE 5
#define SMMNODE_TYPE_FESTIVAL   6

#define SMMNODE_OBJTYPE_BOARD    0
#define SMMNODE_OBJTYPE_FOOD     1
#define SMMNODE_OBJTYPE_FESTIVAL 2
#define SMMNODE_OBJTYPE_GRADE    3

#define LISTNO_BOARD 0
#define LISTNO_FOOD  1
#define LISTNO_FEST  2
#define LISTNO_GRADE 3

#ifndef GRADUATE_CREDIT
#define GRADUATE_CREDIT 15
#endif

#ifndef MAX_DIE
#define MAX_DIE 6
#endif

#ifndef MAX_PLAYER
#define MAX_PLAYER 4
#endif

typedef struct playerInfo {
    char name[MAX_CHARNAME];
    int pos;
    int energy;
    int credit;
    int isExp;
    int expThreshold;
    int graduated;
} player_t;

static int board_nr = 0;
static int food_nr = 0;
static int festival_nr = 0;
static int player_nr = 0;
static int lab_node_index = -1;
static int home_charge_energy = 18;
static player_t* players = NULL;

static void clearInputBuffer(void)
{
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {}
}

int isGraduated(void)
{
    int i;
    for (i = 0; i < player_nr; i++)
    {
        if (players[i].graduated)
        {
            return 1;
        }
    }
    return 0;
}

void generatePlayers(int n, int initEnergy)
{
    int i;
    players = (player_t*)malloc(sizeof(player_t) * n);
    if (players == NULL)
    {
        printf("[ERROR] Failed to allocate memory for players.\n");
        exit(1);
    }

    for (i = 0; i < n; i++)
    {
        printf("Input player %d name : ", i + 1);
        scanf("%99s", players[i].name);
        clearInputBuffer();

        players[i].pos = 0;
        players[i].energy = initEnergy;
        players[i].credit = 0;
        players[i].isExp = 0;
        players[i].expThreshold = 0;
        players[i].graduated = 0;
    }
}

void* findGrade(int player, char* lectureName)
{
    int listIdx = LISTNO_GRADE + player;
    int len = smmdb_len(listIdx);
    int i;

    for (i = 0; i < len; i++)
    {
        void* gradeObj = smmdb_getData(listIdx, i);
        char* savedName = smmObj_getObjectName(gradeObj);
        if (savedName != NULL && strcmp(savedName, lectureName) == 0)
        {
            return gradeObj;
        }
    }
    return NULL;
}

float calcAverageGrade(int player)
{
    int listIdx = LISTNO_GRADE + player;
    int len = smmdb_len(listIdx);
    int i;
    int totalCredits = 0;
    float weightedSum = 0.0f;

    if (len <= 0) return 0.0f;

    for (i = 0; i < len; i++)
    {
        void* gradeObj = smmdb_getData(listIdx, i);
        int cred = smmObj_getObjectCredit(gradeObj);
        int grd = smmObj_getObjectGrade(gradeObj);
        weightedSum += smmObj_getGradeScore(grd) * (float)cred;
        totalCredits += cred;
    }

    if (totalCredits <= 0) return 0.0f;
    return weightedSum / (float)totalCredits;
}

void printGrades(int player)
{
    int listIdx = LISTNO_GRADE + player;
    int len = smmdb_len(listIdx);
    int i;

    printf("\n   --> Printing player %s's grade (average %.2f) ::\n",
           players[player].name, calcAverageGrade(player));

    if (len <= 0)
    {
        printf("       (No completed lectures yet.)\n");
        return;
    }

    for (i = 0; i < len; i++)
    {
        void* gradeObj = smmdb_getData(listIdx, i);
        printf("       => %s (credit:%d) : %s\n",
               smmObj_getObjectName(gradeObj),
               smmObj_getObjectCredit(gradeObj),
               smmObj_getGradeName(smmObj_getObjectGrade(gradeObj)));
    }
}

void printPlayerStatus(void)
{
    int i;
    printf("\n========================== PLAYER STATUS ==========================\n");
    for (i = 0; i < player_nr; i++)
    {
        void* nodeObj = smmdb_getData(LISTNO_BOARD, players[i].pos);
        char* nodeName = smmObj_getObjectName(nodeObj);
        printf("   %s at %d.%s%s, credit: %d, energy: %d\n",
               players[i].name,
               players[i].pos,
               nodeName,
               players[i].isExp ? "(exp.)" : "",
               players[i].credit,
               players[i].energy);
    }
    printf("===================================================================\n");
}

int rolldie(int player)
{
    char c;
    printf(" Press any key to roll a die (press g to see grade): ");
    c = getchar();
    if (c != '\n')
    {
        clearInputBuffer();
    }

    if (c == 'g' || c == 'G')
    {
        printGrades(player);
        printf(" Press any key to roll a die: ");
        c = getchar();
        if (c != '\n')
        {
            clearInputBuffer();
        }
    }

    return (rand() % MAX_DIE) + 1;
}

void goForward(int player, int step)
{
    int i;
    for (i = 0; i < step; i++)
    {
        players[player].pos = (players[player].pos + 1) % board_nr;
        void* nodeObj = smmdb_getData(LISTNO_BOARD, players[player].pos);
        printf("  -> step %d: %s\n", i + 1, smmObj_getObjectName(nodeObj));

        if (players[player].pos == 0)
        {
            players[player].energy += home_charge_energy;
            printf("     -> Passed HOME! Energy charged by %d (total : %d)\n",
                   home_charge_energy, players[player].energy);

            if (players[player].credit >= GRADUATE_CREDIT)
            {
                players[player].graduated = 1;
                return;
            }
        }
    }
}

void actionNode(int player)
{
    void* nodeObj = smmdb_getData(LISTNO_BOARD, players[player].pos);
    int type = smmObj_getObjectType(nodeObj);
    char* nodeName = smmObj_getObjectName(nodeObj);
    int credit = smmObj_getObjectCredit(nodeObj);
    int energy = smmObj_getObjectEnergy(nodeObj);

    if (players[player].graduated)
    {
        return;
    }

    switch (type)
    {
        case SMMNODE_TYPE_LECTURE:
        {
            char choice[32];
            if (findGrade(player, nodeName) != NULL)
            {
                printf("     -> %s has already taken the lecture %s!!\n",
                       players[player].name, nodeName);
                break;
            }
            if (players[player].energy < energy)
            {
                printf("     -> %s does not have enough energy to take %s (remained:%d, required:%d)\n",
                       players[player].name, nodeName, players[player].energy, energy);
                break;
            }

            while (1)
            {
                printf("     -> Lecture %s (credit:%d, energy:%d) starts! join or drop? : ",
                       nodeName, credit, energy);
                if (scanf("%31s", choice) != 1)
                {
                    clearInputBuffer();
                    continue;
                }
                clearInputBuffer();

                if (strcmp(choice, "join") == 0)
                {
                    int randGrade = rand() % 9;
                    void* gradeObj = smmObj_genObject(nodeName, SMMNODE_OBJTYPE_GRADE,
                                                       type, credit, energy, randGrade);
                    smmdb_addTail(LISTNO_GRADE + player, gradeObj);
                    players[player].credit += credit;
                    players[player].energy -= energy;

                    printf("     -> %s successfully takes %s with grade %s (avg : %.2f), remained energy : %d\n",
                           players[player].name, nodeName,
                           smmObj_getGradeName(randGrade),
                           calcAverageGrade(player),
                           players[player].energy);
                    break;
                }
                else if (strcmp(choice, "drop") == 0)
                {
                    printf("     -> Player %s drops the lecture %s!\n",
                           players[player].name, nodeName);
                    break;
                }
                else
                {
                    printf("     -> Invalid input! Type \"join\" or \"drop\".\n");
                }
            }
            break;
        }

        case SMMNODE_TYPE_RESTAURANT:
        {
            players[player].energy += energy;
            printf("     -> Let's eat in %s and charge %d energies (remained energy : %d)\n",
                   nodeName, energy, players[player].energy);
            break;
        }

        case SMMNODE_TYPE_HOME:
        {
            if (players[player].credit >= GRADUATE_CREDIT)
            {
                players[player].graduated = 1;
            }
            break;
        }

        case SMMNODE_TYPE_GOTOLAB:
        {
            players[player].isExp = 1;
            players[player].expThreshold = (rand() % MAX_DIE) + 1;
            if (lab_node_index >= 0)
            {
                players[player].pos = lab_node_index;
            }
            printf("     -> Experiment time! %s enters experiment mode and moves to LAB (success threshold: %d)\n",
                   players[player].name, players[player].expThreshold);
            break;
        }

        case SMMNODE_TYPE_LABORATORY:
        {
            if (players[player].isExp)
            {
                int die = rolldie(player);
                players[player].energy -= energy;
                printf("     -> Experiment attempt (%s): rolled %d vs threshold %d (energy spent: %d, remained: %d)\n",
                       nodeName, die, players[player].expThreshold, energy, players[player].energy);

                if (die >= players[player].expThreshold)
                {
                    players[player].isExp = 0;
                    players[player].expThreshold = 0;
                    printf("     -> Experiment success! %s exits experiment mode.\n",
                           players[player].name);
                }
                else
                {
                    printf("     -> Experiment failed! %s stays in experiment mode at %s.\n",
                           players[player].name, nodeName);
                }
            }
            else
            {
                printf("     -> Passing through %s (not in experiment mode).\n", nodeName);
            }
            break;
        }

        case SMMNODE_TYPE_FOODCHANCE:
        {
            if (food_nr > 0)
            {
                int idx = rand() % food_nr;
                void* foodObj = smmdb_getData(LISTNO_FOOD, idx);
                int charge = smmObj_getObjectEnergy(foodObj);
                players[player].energy += charge;
                printf("     -> %s gets a food chance at %s! Picked [%s] -> energy %+d (remained energy : %d)\n",
                       players[player].name, nodeName,
                       smmObj_getObjectName(foodObj), charge, players[player].energy);
            }
            break;
        }

        case SMMNODE_TYPE_FESTIVAL:
        {
            if (festival_nr > 0)
            {
                int idx = rand() % festival_nr;
                void* festObj = smmdb_getData(LISTNO_FEST, idx);
                printf("     -> %s joins %s! MISSION : %s\n",
                       players[player].name, nodeName, smmObj_getObjectName(festObj));
                printf("     -> Press Enter after completing the mission...");
                getchar();
            }
            break;
        }

        default:
            break;
    }
}

int main(int argc, const char* argv[])
{
    FILE* fp = NULL;
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    int turn = 0;

    board_nr = 0;
    food_nr = 0;
    festival_nr = 0;
    player_nr = 0;

    srand((unsigned int)time(NULL));

    // 1. Board config
    if ((fp = fopen(BOARDFILEPATH, "r")) == NULL)
    {
        printf("[ERROR] failed to open %s.\n", BOARDFILEPATH);
        return -1;
    }
    printf("Reading board component......\n");
    while (fscanf(fp, "%99s %d %d %d", name, &type, &credit, &energy) == 4)
    {
        void* obj = smmObj_genObject(name, SMMNODE_OBJTYPE_BOARD, type, credit, energy, -1);
        smmdb_addTail(LISTNO_BOARD, obj);

        if (board_nr == 0 && type == SMMNODE_TYPE_HOME)
        {
            home_charge_energy = energy;
        }
        if (type == SMMNODE_TYPE_LABORATORY && lab_node_index == -1)
        {
            lab_node_index = board_nr;
        }
        printf("  => %d. %s (%s), credit:%d, energy:%d\n",
               board_nr, name, smmObj_getNodeName(type), credit, energy);
        board_nr++;
    }
    fclose(fp);
    printf("Total number of board nodes : %d\n\n", board_nr);

    if (board_nr == 0)
    {
        printf("[ERROR] Board is empty.\n");
        return -1;
    }

    // 2. Food config
    if ((fp = fopen(FOODFILEPATH, "r")) == NULL)
    {
        printf("[ERROR] failed to open %s.\n", FOODFILEPATH);
        return -1;
    }
    printf("Reading food card component......\n");
    while (fscanf(fp, "%99s %d", name, &energy) == 2)
    {
        void* obj = smmObj_genObject(name, SMMNODE_OBJTYPE_FOOD, 0, 0, energy, -1);
        smmdb_addTail(LISTNO_FOOD, obj);
        printf("  => %d. %s, charge:%d\n", food_nr, name, energy);
        food_nr++;
    }
    fclose(fp);
    printf("Total number of food cards : %d\n\n", food_nr);

    // 3. Festival config
    if ((fp = fopen(FESTFILEPATH, "r")) == NULL)
    {
        printf("[ERROR] failed to open %s.\n", FESTFILEPATH);
        return -1;
    }
    printf("Reading festival card component......\n");
    while (fscanf(fp, "%99s", name) == 1)
    {
        void* obj = smmObj_genObject(name, SMMNODE_OBJTYPE_FESTIVAL, 0, 0, 0, -1);
        smmdb_addTail(LISTNO_FEST, obj);
        printf("  => %d. %s\n", festival_nr, name);
        festival_nr++;
    }
    fclose(fp);
    printf("Total number of festival cards : %d\n\n", festival_nr);

    // 4. Player setup
    printf("=======================================================================\n");
    printf("              Sookmyung Marble !! Let's Graduate (target : %d)!!\n", GRADUATE_CREDIT);
    printf("=======================================================================\n");

    do
    {
        printf("Input No. of players (1 ~ %d) : ", MAX_PLAYER);
        if (scanf("%d", &player_nr) != 1)
        {
            clearInputBuffer();
            player_nr = 0;
            continue;
        }
        clearInputBuffer();
    } while (player_nr < 1 || player_nr > MAX_PLAYER);

    generatePlayers(player_nr, home_charge_energy);

    // 5. Game loop
    while (!isGraduated())
    {
        int current = turn % player_nr;
        int die_result;

        printPlayerStatus();
        printf("\nThis is %s's turn ::::\n", players[current].name);

        if (players[current].isExp)
        {
            actionNode(current);
        }
        else
        {
            die_result = rolldie(current);
            printf("  --> die result : %d\n", die_result);
            goForward(current, die_result);
            if (!players[current].graduated)
            {
                actionNode(current);
            }
        }

        turn++;
    }

    // 6. Graduation summary
    for (int i = 0; i < player_nr; i++)
    {
        if (players[i].graduated)
        {
            printf("\n=======================================================================\n");
            printf(" Congraturation!!!! %s graduates with credits %d (avg grade:%.2f)!\n",
                   players[i].name, players[i].credit, calcAverageGrade(i));
            printf("=======================================================================\n");
            printGrades(i);
            break;
        }
    }

    free(players);
    return 0;
}