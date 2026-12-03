//
//  smm_object.h
//  SMMarble object
//
//  Created by Juyeop Kim on 2023/11/05.
//

#ifndef smm_object_h
#define smm_object_h

#define MAX_NODETYPE    7
#define MAX_GRADE       9

/* node type :
    lecture,
    restaurant,
    laboratory,
    home,
    experiment,
    foodChance,
    festival
*/

typedef enum {
    SMMNODE_TYPE_LECTURE = 0,
    SMMNODE_TYPE_RESTAURANT,
    SMMNODE_TYPE_LABORATORY,
    SMMNODE_TYPE_HOME,
    SMMNODE_TYPE_EXPERIMENT,
    SMMNODE_TYPE_FOODCHANCE,
    SMMNODE_TYPE_FESTIVAL
} smmNode_e;


/* grade :
    A+,
    A0,
    A-,
    B+,
    B0,
    B-,
    C+,
    C0,
    C-
*/

typedef enum {
    SMMGRADE_AP = 0, SMMGRADE_A0, SMMGRADE_AM,
    SMMGRADE_BP, SMMGRADE_B0, SMMGRADE_BM,
    SMMGRADE_CP, SMMGRADE_C0, SMMGRADE_CM
} smmGrade_e;

typedef enum {
    SMMOBJ_TYPE_NODE = 0,
    SMMOBJ_TYPE_FOODCARD,
    SMMOBJ_TYPE_FESTCARD,
    SMMOBJ_TYPE_GRADE
} smmObjType_e;

//object generation
void* smmObj_genObject(char* name, smmObjType_e objType, int type, int credit, int energy, smmGrade_e grade);

//member retrieving
char* smmObj_getObjectName(void* obj);
smmObjType_e smmObj_getObjectType(void* obj);
int smmObj_getNodeType(void* obj);
int smmObj_getObjectCredit(void* obj);
int smmObj_getObjectEnergy(void* obj);
smmGrade_e smmObj_getObjectGrade(void* obj);

//element to string
char* smmObj_getNodeName(smmNode_e type);
char* smmObj_getGradeName(smmGrade_e grade);
float smmObj_getGradeScore(smmGrade_e grade);

//player object (구조체는 smm_object.c 내부에만 정의, 외부에서는 아래 함수로만 접근)
void* smmObj_genPlayer(char* name, int initEnergy);
void smmObj_freePlayer(void* player);

char* smmObj_getPlayerName(void* player);
int smmObj_getPlayerPosition(void* player);
void smmObj_setPlayerPosition(void* player, int position);
int smmObj_getPlayerEnergy(void* player);
void smmObj_addPlayerEnergy(void* player, int energy);      //음수를 넣으면 소모
int smmObj_getPlayerCredit(void* player);
void smmObj_addPlayerCredit(void* player, int credit);
int smmObj_isPlayerExperimenting(void* player);
int smmObj_getPlayerExpThreshold(void* player);
void smmObj_startExperiment(void* player, int threshold);
void smmObj_endExperiment(void* player);
int smmObj_isPlayerGraduated(void* player);
void smmObj_setPlayerGraduated(void* player);

#endif /* smm_object_h */
