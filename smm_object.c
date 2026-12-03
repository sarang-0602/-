//
//  smm_object.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include "smm_common.h"
#include "smm_object.h"
#include <string.h>

static char smmNodeName[MAX_NODETYPE][MAX_CHARNAME] = {
    "강의", "식당", "실험실", "집", "실험", "보충찬스", "축제"
};

static char smmGradeName[MAX_GRADE][MAX_CHARNAME] = {
    "A+", "A0", "A-", "B+", "B0", "B-", "C+", "C0", "C-"
};

static float smmGradeScore[MAX_GRADE] = {
    4.3f, 4.0f, 3.7f, 3.3f, 3.0f, 2.7f, 2.3f, 2.0f, 1.7f
};

//노드, 음식카드, 축제카드, 수강이력을 모두 이 구조체 하나로 표현
typedef struct smmObject {
    char name[MAX_CHARNAME];
    smmObjType_e objType;
    int type;
    int credit;
    int energy;
    smmGrade_e grade;
} smmObject_t;


//object generation
void* smmObj_genObject(char* name, smmObjType_e objType, int type, int credit, int energy, smmGrade_e grade)
{
    smmObject_t* ptr = (smmObject_t*)malloc(sizeof(smmObject_t));
    if (ptr == NULL)
        return NULL;

    strncpy(ptr->name, name, MAX_CHARNAME-1);
    ptr->name[MAX_CHARNAME-1] = '\0';
    ptr->objType = objType;
    ptr->type = type;
    ptr->credit = credit;
    ptr->energy = energy;
    ptr->grade = grade;

    return (void*)ptr;
}


//member retrieving
char* smmObj_getObjectName(void* obj)          { return ((smmObject_t*)obj)->name; }
smmObjType_e smmObj_getObjectType(void* obj)   { return ((smmObject_t*)obj)->objType; }
int smmObj_getNodeType(void* obj)              { return ((smmObject_t*)obj)->type; }
int smmObj_getObjectCredit(void* obj)          { return ((smmObject_t*)obj)->credit; }
int smmObj_getObjectEnergy(void* obj)          { return ((smmObject_t*)obj)->energy; }
smmGrade_e smmObj_getObjectGrade(void* obj)    { return ((smmObject_t*)obj)->grade; }


//element to string
char* smmObj_getNodeName(smmNode_e type)
{
    if (type < 0 || type >= MAX_NODETYPE)
        return "알수없음";
    return smmNodeName[type];
}

char* smmObj_getGradeName(smmGrade_e grade)
{
    if (grade < 0 || grade >= MAX_GRADE)
        return "??";
    return smmGradeName[grade];
}

float smmObj_getGradeScore(smmGrade_e grade)
{
    if (grade < 0 || grade >= MAX_GRADE)
        return 0.0f;
    return smmGradeScore[grade];
}



//플레이어 정보 구조체
typedef struct smmPlayer {
    char name[MAX_CHARNAME];
    int position;
    int energy;
    int accumCredit;
    int flag_experiment;
    int exp_threshold;
    int flag_graduated;
} smmPlayer_t;


//player generation
void* smmObj_genPlayer(char* name, int initEnergy)
{
    smmPlayer_t* ptr = (smmPlayer_t*)malloc(sizeof(smmPlayer_t));
    if (ptr == NULL)
        return NULL;

    strncpy(ptr->name, name, MAX_CHARNAME-1);
    ptr->name[MAX_CHARNAME-1] = '\0';
    ptr->position = 0;
    ptr->energy = initEnergy;
    ptr->accumCredit = 0;
    ptr->flag_experiment = 0;
    ptr->exp_threshold = 0;
    ptr->flag_graduated = 0;

    return (void*)ptr;
}

void smmObj_freePlayer(void* player)
{
    free(player);
}


//player member retrieving / updating
char* smmObj_getPlayerName(void* player)                    { return ((smmPlayer_t*)player)->name; }
int smmObj_getPlayerPosition(void* player)                  { return ((smmPlayer_t*)player)->position; }
void smmObj_setPlayerPosition(void* player, int position)   { ((smmPlayer_t*)player)->position = position; }
int smmObj_getPlayerEnergy(void* player)                    { return ((smmPlayer_t*)player)->energy; }
void smmObj_addPlayerEnergy(void* player, int energy)       { ((smmPlayer_t*)player)->energy += energy; }
int smmObj_getPlayerCredit(void* player)                    { return ((smmPlayer_t*)player)->accumCredit; }
void smmObj_addPlayerCredit(void* player, int credit)       { ((smmPlayer_t*)player)->accumCredit += credit; }
int smmObj_isPlayerExperimenting(void* player)              { return ((smmPlayer_t*)player)->flag_experiment; }
int smmObj_getPlayerExpThreshold(void* player)              { return ((smmPlayer_t*)player)->exp_threshold; }
int smmObj_isPlayerGraduated(void* player)                  { return ((smmPlayer_t*)player)->flag_graduated; }
void smmObj_setPlayerGraduated(void* player)                { ((smmPlayer_t*)player)->flag_graduated = 1; }

void smmObj_startExperiment(void* player, int threshold)
{
    ((smmPlayer_t*)player)->flag_experiment = 1;
    ((smmPlayer_t*)player)->exp_threshold = threshold;
}

void smmObj_endExperiment(void* player)
{
    ((smmPlayer_t*)player)->flag_experiment = 0;
}