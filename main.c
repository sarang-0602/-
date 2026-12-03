//
//  main.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include <time.h>
#include <string.h>
#include "smm_object.h"
#include "smm_database.h"
#include "smm_common.h"

#ifdef _WIN32
#include <windows.h>    //콘솔 코드페이지를 CP949로 설정하기 위함
#endif

#define BOARDFILEPATH "marbleBoardConfig.txt"
#define FOODFILEPATH "marbleFoodConfig.txt"
#define FESTFILEPATH "marbleFestivalConfig.txt"


//board configuration parameters
static int board_nr;
static int food_nr;
static int festival_nr;
static int player_nr;
static int lab_node = -1;      //실험실 노드 위치

//플레이어 객체 (구조체는 smm_object.c에 정의, smmObj_xxxPlayer 함수로만 접근)
static void* cur_player[MAX_PLAYER];



//function prototypes

int isGraduated(void); //check if any player is graduated
void generatePlayers(int n, int initEnergy); //generate a new player
void goForward(int player, int step); //make player go "step" steps on the board (check if player is graduated)
void printPlayerStatus(void); //print all player status at the beginning of each turn
float calcAverageGrade(int player); //calculate average grade of the player
smmGrade_e takeLecture(int player, char *lectureName, int credit); //take the lecture (insert a grade of the player)
void* findGrade(int player, char *lectureName); //find the grade from the player's grade history
void printGrades(int player); //print all the grade history of the player
static void tryExperiment(int player, int die);
static void freeAll(void);



//입력 버퍼에 남은 문자를 줄 끝(또는 EOF)까지 버림 (fflush(stdin) 대체)
static void clearInputBuffer(void)
{
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF)
        ;
}

//입력이 끝났을 때(EOF) 무한 루프에 빠지지 않도록 게임 종료
static void exitOnEOF(void)
{
    printf("\n[입력 종료] 게임을 종료합니다.\n");
    freeAll();
    exit(0);
}

//한 줄을 입력받아 첫 문자를 반환하고 나머지는 버림
static int readLineChar(void)
{
    int c = getchar();
    if (c == EOF)
        exitOnEOF();
    if (c != '\n')
        clearInputBuffer();
    return c;
}


int rolldie(int player)
{
    int c;
    printf(" Press any key to roll a die (press g to see grade): ");
    c = readLineChar();

    if (c == 'g')
        printGrades(player);

    return (rand()%MAX_DIE + 1);
}


int isGraduated(void)
{
    int i;
    for (i=0;i<player_nr;i++)
        if (smmObj_isPlayerGraduated(cur_player[i]))
            return 1;
    return 0;
}

void generatePlayers(int n, int initEnergy)
{
    int i;
    char name[MAX_CHARNAME];
    for (i=0;i<n;i++)
    {
        printf("Input player %i's name : ", i);
        if (scanf("%199s", name) != 1)
            exitOnEOF();
        clearInputBuffer();
        cur_player[i] = smmObj_genPlayer(name, initEnergy);
        if (cur_player[i] == NULL)
        {
            printf("[ERROR] failed to allocate memory for players\n");
            freeAll();
            exit(-1);
        }
    }
}

void printPlayerStatus(void)
{
    int i;
    void* boardObj;
    printf("\n======================== PLAYER STATUS ========================\n");
    for (i=0;i<player_nr;i++)
    {
        void* p = cur_player[i];
        boardObj = smmdb_getData(LISTNO_NODE, smmObj_getPlayerPosition(p));
        printf("%s : 위치 %i(%s), %s, 누적학점 %i, 에너지 %i\n",
               smmObj_getPlayerName(p), smmObj_getPlayerPosition(p), smmObj_getObjectName(boardObj),
               smmObj_isPlayerExperimenting(p) ? "실험중" : "실험X",
               smmObj_getPlayerCredit(p), smmObj_getPlayerEnergy(p));
    }
    printf("===============================================================\n");
}

void goForward(int player, int step)
{
    int i;
    void* boardObj;
    void* p = cur_player[player];
    printf("%s 이동 : ", smmObj_getPlayerName(p));
    for (i=0;i<step;i++)
    {
        smmObj_setPlayerPosition(p, (smmObj_getPlayerPosition(p) + 1) % board_nr);
        boardObj = smmdb_getData(LISTNO_NODE, smmObj_getPlayerPosition(p));
        printf("-> %s ", smmObj_getObjectName(boardObj));     //거치는 노드 이름 모두 출력

        if (smmObj_getNodeType(boardObj) == SMMNODE_TYPE_HOME)
        {
            smmObj_addPlayerEnergy(p, smmObj_getObjectEnergy(boardObj));
            printf("(집 통과: 에너지 +%i) ", smmObj_getObjectEnergy(boardObj));
            if (smmObj_getPlayerCredit(p) >= GRADUATE_CREDIT)
            {
                smmObj_setPlayerGraduated(p);
                printf("\n%s 졸업 학점(%i) 이수 후 집 도착 -> 졸업!!\n", smmObj_getPlayerName(p), GRADUATE_CREDIT);
                return;
            }
        }
    }
    printf("\n");
}

void* findGrade(int player, char *lectureName)
{
    int i;
    int size = smmdb_len(LISTNO_OFFSET_GRADE+player);
    void* gradeObj;
    for (i=0;i<size;i++)
    {
        gradeObj = smmdb_getData(LISTNO_OFFSET_GRADE+player, i);
        if (strcmp(smmObj_getObjectName(gradeObj), lectureName) == 0)
            return gradeObj;
    }
    return NULL;
}

smmGrade_e takeLecture(int player, char *lectureName, int credit)
{
    smmGrade_e grade = (smmGrade_e)(rand()%MAX_GRADE);
    void* gradeObj = smmObj_genObject(lectureName, SMMOBJ_TYPE_GRADE, SMMNODE_TYPE_LECTURE, credit, 0, grade);
    smmdb_addTail(LISTNO_OFFSET_GRADE+player, gradeObj);
    smmObj_addPlayerCredit(cur_player[player], credit);
    return grade;
}

float calcAverageGrade(int player)
{
    int i, credit, sumCredit = 0;
    float sum = 0.0f;
    int size = smmdb_len(LISTNO_OFFSET_GRADE+player);
    void* gradeObj;
    for (i=0;i<size;i++)
    {
        gradeObj = smmdb_getData(LISTNO_OFFSET_GRADE+player, i);
        credit = smmObj_getObjectCredit(gradeObj);
        sum += smmObj_getGradeScore(smmObj_getObjectGrade(gradeObj)) * credit;
        sumCredit += credit;
    }
    if (sumCredit == 0)
        return 0.0f;
    return sum / sumCredit;
}

void printGrades(int player)
{
    int i;
    int size = smmdb_len(LISTNO_OFFSET_GRADE+player);
    void* gradeObj;
    printf("\n------ %s의 수강 이력 ------\n", smmObj_getPlayerName(cur_player[player]));
    for (i=0;i<size;i++)
    {
        gradeObj = smmdb_getData(LISTNO_OFFSET_GRADE+player, i);
        printf("%s : 학점 %i, 성적 %s\n", smmObj_getObjectName(gradeObj),
               smmObj_getObjectCredit(gradeObj), smmObj_getGradeName(smmObj_getObjectGrade(gradeObj)));
    }
    printf("평균 평점 : %.2f\n", calcAverageGrade(player));
    printf("----------------------------\n");
}

static void tryExperiment(int player, int die)
{
    void* labObj = smmdb_getData(LISTNO_NODE, lab_node);
    int cost = smmObj_getObjectEnergy(labObj);
    void* p = cur_player[player];
    smmObj_addPlayerEnergy(p, -cost);      //실험 시도마다 소모 (음수 가능)
    printf("%s 실험 시도 : 주사위 %i (기준 %i 이상), 에너지 -%i\n",
           smmObj_getPlayerName(p), die, smmObj_getPlayerExpThreshold(p), cost);
    if (die >= smmObj_getPlayerExpThreshold(p))
    {
        smmObj_endExperiment(p);
        printf("실험 성공! 실험이 종료되었습니다.\n");
    }
    else
        printf("실험 실패... 실험실에 머무릅니다.\n");
}

//리스트의 모든 데이터 삭제 (smm_database.c의 함수만 사용)
//head를 지우면 리스트 시작 포인터가 갱신되지 않는 base code 특성 때문에 tail부터 삭제하고,
//삭제 전 getData(0)로 내부 탐색 포인터를 head로 맞춰 해제된 노드를 참조하지 않게 함
static void clearList(int list_nr)
{
    while (smmdb_len(list_nr) > 0)
    {
        smmdb_getData(list_nr, 0);
        smmdb_deleteData(list_nr, smmdb_len(list_nr)-1);
    }
}

//게임 종료 시 모든 동적 메모리 해제 (보드 노드, 카드, 수강이력, 플레이어)
static void freeAll(void)
{
    int i;
    clearList(LISTNO_NODE);
    clearList(LISTNO_FOODCARD);
    clearList(LISTNO_FESTCARD);
    for (i=0;i<player_nr;i++)
        clearList(LISTNO_OFFSET_GRADE+i);
    for (i=0;i<MAX_PLAYER;i++)
    {
        smmObj_freePlayer(cur_player[i]);   //free(NULL)은 안전
        cur_player[i] = NULL;
    }
}

//action code when a player stays at a node
void actionNode(int player)
{
    void* p = cur_player[player];
    void* boardObj = smmdb_getData(LISTNO_NODE, smmObj_getPlayerPosition(p));
    int type = smmObj_getNodeType(boardObj);
    char* name = smmObj_getObjectName(boardObj);
    int credit = smmObj_getObjectCredit(boardObj);
    int energy = smmObj_getObjectEnergy(boardObj);
    void* cardObj;
    int c;

    printf("%s 도착 : %s (%s)\n", smmObj_getPlayerName(p), name, smmObj_getNodeName(type));

    switch(type)
    {
        case SMMNODE_TYPE_LECTURE:
            if (findGrade(player, name) != NULL)
            {
                printf("이미 수강한 강의입니다.\n");
                break;
            }
            if (smmObj_getPlayerEnergy(p) < energy)
            {
                printf("에너지가 부족하여 수강할 수 없습니다. (필요 %i, 현재 %i)\n", energy, smmObj_getPlayerEnergy(p));
                break;
            }
            do
            {
                printf("%s (학점 %i, 소요 에너지 %i) 수강하시겠습니까? (y: 수강 / n: 드랍) : ", name, credit, energy);
                c = readLineChar();
            } while (c != 'y' && c != 'n');

            if (c == 'y')
            {
                smmGrade_e grade = takeLecture(player, name, credit);
                smmObj_addPlayerEnergy(p, -energy);
                printf("수강 완료! 성적 : %s (누적학점 %i, 에너지 %i)\n",
                       smmObj_getGradeName(grade), smmObj_getPlayerCredit(p), smmObj_getPlayerEnergy(p));
            }
            else
                printf("강의를 드랍했습니다.\n");
            break;

        case SMMNODE_TYPE_RESTAURANT:
            smmObj_addPlayerEnergy(p, energy);
            printf("에너지 +%i 보충 (현재 에너지 %i)\n", energy, smmObj_getPlayerEnergy(p));
            break;

        case SMMNODE_TYPE_LABORATORY:
            printf("실험중 상태가 아니므로 아무 일도 일어나지 않습니다.\n");
            break;

        case SMMNODE_TYPE_HOME:
            printf("집에 도착했습니다.\n");     //에너지 보충은 goForward에서 처리
            break;

        case SMMNODE_TYPE_EXPERIMENT:
            if (lab_node < 0)
            {
                printf("보드에 실험실이 없습니다.\n");
                break;
            }
            smmObj_startExperiment(p, rand()%MAX_DIE + 1);
            smmObj_setPlayerPosition(p, lab_node);
            printf("실험중 상태가 되어 실험실로 이동합니다. (실험 성공 기준값 : %i 이상)\n", smmObj_getPlayerExpThreshold(p));
            break;

        case SMMNODE_TYPE_FOODCHANCE:
            if (food_nr == 0)
                break;
            cardObj = smmdb_getData(LISTNO_FOODCARD, rand()%food_nr);
            smmObj_addPlayerEnergy(p, smmObj_getObjectEnergy(cardObj));
            printf("음식카드 : %s! 에너지 %+i (현재 에너지 %i)\n", smmObj_getObjectName(cardObj),
                   smmObj_getObjectEnergy(cardObj), smmObj_getPlayerEnergy(p));
            break;

        case SMMNODE_TYPE_FESTIVAL:
            if (festival_nr == 0)
                break;
            cardObj = smmdb_getData(LISTNO_FESTCARD, rand()%festival_nr);
            printf("축제 미션 : %s\n", smmObj_getObjectName(cardObj));
            printf("미션을 수행한 뒤 엔터를 누르세요...");
            readLineChar();
            break;

        default:
            break;
    }
}

int main(int argc, const char * argv[]) {
    
    FILE* fp;
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    int turn = 0;
    int i;
    void* obj;
    
    board_nr = 0;
    food_nr = 0;
    festival_nr = 0;
    
    srand(time(NULL));

#ifdef _WIN32
    //소스 코드와 설정 파일이 모두 CP949(한글 Windows 기본)이므로 콘솔 입출력도 CP949로 맞춤
    //(터미널이 UTF-8(chcp 65001)로 설정되어 있어도 한글이 깨지지 않도록)
    SetConsoleOutputCP(949);
    SetConsoleCP(949);
#endif

    
    //1. import parameters ---------------------------------------------------------------------------------
    //1-1. boardConfig 
    if ((fp = fopen(BOARDFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", BOARDFILEPATH);
        getchar();
        return -1;
    }
    
    printf("Reading board component......\n");
    while (fscanf(fp, "%199s %i %i %i", name, &type, &credit, &energy) == 4) //read a node parameter set
    {
        //store the parameter set
        obj = smmObj_genObject(name, SMMOBJ_TYPE_NODE, type, credit, energy, 0);
        if (smmdb_addTail(LISTNO_NODE, obj) < 0)
            return -1;
        if (type == SMMNODE_TYPE_LABORATORY && lab_node < 0)
            lab_node = board_nr;
        printf("=> %i. %s (%s), credit %i, energy %i\n", board_nr, name, smmObj_getNodeName(type), credit, energy);
        board_nr++;
    }
    fclose(fp);
    printf("Total number of board nodes : %i\n", board_nr);
    if (board_nr == 0)
    {
        printf("[ERROR] no board node!\n");
        return -1;
    }
    
    
    
    //2. food card config 
    if ((fp = fopen(FOODFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FOODFILEPATH);
        return -1;
    }
    
    printf("\n\nReading food card component......\n");
    while (fscanf(fp, "%199s %i", name, &energy) == 2) //read a food parameter set
    {
        //store the parameter set
        obj = smmObj_genObject(name, SMMOBJ_TYPE_FOODCARD, 0, 0, energy, 0);
        if (smmdb_addTail(LISTNO_FOODCARD, obj) < 0)
            return -1;
        printf("=> %i. %s, energy %i\n", food_nr, name, energy);
        food_nr++;
    }
    fclose(fp);
    printf("Total number of food cards : %i\n", food_nr);
    
    
    
    //3. festival card config 
    if ((fp = fopen(FESTFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FESTFILEPATH);
        return -1;
    }
    
    printf("\n\nReading festival card component......\n");
    while (fscanf(fp, "%199s", name) == 1) //read a festival card string
    {
        //store the parameter set
        obj = smmObj_genObject(name, SMMOBJ_TYPE_FESTCARD, 0, 0, 0, 0);
        if (smmdb_addTail(LISTNO_FESTCARD, obj) < 0)
            return -1;
        printf("=> %i. %s\n", festival_nr, name);
        festival_nr++;
    }
    fclose(fp);
    printf("Total number of festival cards : %i\n", festival_nr);
    
    
    
    //2. Player configuration ---------------------------------------------------------------------------------
    do
    {
        //input player number to player_nr
        int ret;
        printf("\nInput player number (1~%i) : ", MAX_PLAYER);
        ret = scanf("%d", &player_nr);
        if (ret == EOF)
        {
            player_nr = 0;
            exitOnEOF();
        }
        if (ret != 1)
            player_nr = 0;
        clearInputBuffer();     //숫자가 아닌 입력도 버퍼에서 제거
    }
    while (player_nr < 1 || player_nr > MAX_PLAYER);
    
    //초기 에너지 = 집(첫번째 노드)의 보충 에너지
    generatePlayers(player_nr, smmObj_getObjectEnergy(smmdb_getData(LISTNO_NODE, 0)));
    
    
    //3. SM Marble game starts ---------------------------------------------------------------------------------
    while (isGraduated() == 0) //is anybody graduated?
    {
        int die_result;
        
        //4-1. initial printing
        printPlayerStatus();
        printf("\n[%s의 차례]\n", smmObj_getPlayerName(cur_player[turn]));
        
        //4-2. die rolling
        die_result = rolldie(turn);
        
        if (smmObj_isPlayerExperimenting(cur_player[turn]))
        {
            //실험중이면 먼저 실험 시도 : 실패하면 이동하지 못하고 실험실에 머무름
            tryExperiment(turn, die_result);
        }

        //실험중이 아니거나, 이번 턴에 실험에 성공했으면 주사위 결과만큼 이동
        if (!smmObj_isPlayerExperimenting(cur_player[turn]))
        {
            printf("주사위 결과 : %i\n", die_result);
            
            //4-3. go forward
            goForward(turn, die_result);
            
            //4-4. take action at the destination node of the board
            if (!smmObj_isPlayerGraduated(cur_player[turn]))
                actionNode(turn);
        }
        
        //4-5. next turn
        turn = (turn + 1) % player_nr;
    }
    
    printf("\n\n============== GAME OVER ==============\n");
    for (i=0;i<player_nr;i++)
    {
        if (smmObj_isPlayerGraduated(cur_player[i]))
        {
            printf("졸업한 플레이어 : %s\n", smmObj_getPlayerName(cur_player[i]));
            printGrades(i);
        }
    }
    freeAll();

    return 0;
}