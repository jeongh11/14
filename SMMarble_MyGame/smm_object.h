#ifndef smm_object_h
#define smm_object_h

#define MAX_NODETYPE 7
#define MAX_GRADE    9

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

void* smmObj_genObject(char* name, int objType, int type, int credit, int energy, int grade);
char* smmObj_getObjectName(void* obj);
int smmObj_getObjectType(void* obj);
int smmObj_getObjectCredit(void* obj);
int smmObj_getObjectEnergy(void* obj);
int smmObj_getObjectGrade(void* obj);

char* smmObj_getNodeName(int type);
char* smmObj_getGradeName(int grade);
float smmObj_getGradeScore(int grade);

#endif /* smm_object_h */