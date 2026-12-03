#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "smm_object.h"

#define MAX_NODETYPE 7
#define MAX_GRADE    9
#define MAX_CHARNAME 100

#define SMMNODE_OBJTYPE_BOARD    0
#define SMMNODE_OBJTYPE_FOOD     1
#define SMMNODE_OBJTYPE_FESTIVAL 2
#define SMMNODE_OBJTYPE_GRADE    3

static char smmNodeName[MAX_NODETYPE][MAX_CHARNAME] = {
    "lecture",
    "restaurant",
    "laboratory",
    "home",
    "gotoLab",
    "foodChance",
    "festival"
};

static char smmGradeName[MAX_GRADE][MAX_CHARNAME] = {
    "A+", "A0", "A-",
    "B+", "B0", "B-",
    "C+", "C0", "C-"
};

static float smmGradeScore[MAX_GRADE] = {
    4.3f, 4.0f, 3.7f,
    3.3f, 3.0f, 2.7f,
    2.3f, 2.0f, 1.7f
};

typedef struct smmObject {
    char name[MAX_CHARNAME];
    int objType;
    int type;
    int credit;
    int energy;
    int grade;
} smmObject_t;

void* smmObj_genObject(char* name, int objType, int type, int credit, int energy, int grade)
{
    smmObject_t* ptr = (smmObject_t*)malloc(sizeof(smmObject_t));
    if (ptr == NULL)
    {
        return NULL;
    }

    if (name != NULL)
    {
        strncpy(ptr->name, name, MAX_CHARNAME - 1);
        ptr->name[MAX_CHARNAME - 1] = '\0';
    }
    else
    {
        ptr->name[0] = '\0';
    }

    ptr->objType = objType;
    ptr->type = type;
    ptr->credit = credit;
    ptr->energy = energy;
    ptr->grade = grade;

    return (void*)ptr;
}

char* smmObj_getObjectName(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    if (ptr == NULL) return NULL;
    return ptr->name;
}

int smmObj_getObjectType(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    if (ptr == NULL) return -1;
    return ptr->type;
}

int smmObj_getObjectCredit(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    if (ptr == NULL) return 0;
    return ptr->credit;
}

int smmObj_getObjectEnergy(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    if (ptr == NULL) return 0;
    return ptr->energy;
}

int smmObj_getObjectGrade(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    if (ptr == NULL) return -1;
    return ptr->grade;
}

char* smmObj_getNodeName(int type)
{
    if (type < 0 || type >= MAX_NODETYPE) return "unknown";
    return smmNodeName[type];
}

char* smmObj_getGradeName(int grade)
{
    if (grade < 0 || grade >= MAX_GRADE) return "N/A";
    return smmGradeName[grade];
}

float smmObj_getGradeScore(int grade)
{
    if (grade < 0 || grade >= MAX_GRADE) return 0.0f;
    return smmGradeScore[grade];
}