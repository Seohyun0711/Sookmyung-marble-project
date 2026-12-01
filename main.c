//
//  main.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#define _CRT_SECURE_NO_WARNINGS

#include <time.h>
#include <string.h>
#include "smm_object.h"
#include "smm_database.h"
#include "smm_common.h"

#define BOARDFILEPATH "marbleBoardConfig.txt"
#define FOODFILEPATH "marbleFoodConfig.txt"
#define FESTFILEPATH "marbleFestivalConfig.txt"

#define MAX_INPUT   MAX_CHARNAME

//player information
typedef struct {
    char name[MAX_CHARNAME];
    int position;           //현재 노드 번호
    int credit;             //누적 학점
    int energy;             //현재 에너지
    int inExperiment;       //실험중이면 1
    int successValue;       //실험 성공 기준값
} player_t;


//board configuration parameters
static int board_nr;
static int food_nr;
static int festival_nr;

static player_t players[MAX_PLAYER];
static int player_nr;


//function prototypes
static void readLine(char* buf, int size);
static void waitKey(const char* message);
static int loadBoard(void);
static int loadFoodCards(void);
static int loadFestCards(void);
static void generatePlayers(int n, int initEnergy);
static void printPlayerStatus(void);
static void printGrades(int player);
static void* findGrade(int player, const char* lectureName);
static void takeLecture(int player, void* node);
static int rolldie(int player);
static int goForward(int player, int step);
static int tryExperiment(int player);
static void goToLaboratory(int player);
static void actionNode(int player);


//키보드에서 한 줄 읽기 (fflush(stdin) 대신 사용)
static void readLine(char* buf, int size)
{
    size_t len;
    int c;

    if (fgets(buf, size, stdin) == NULL)
    {
        printf("\n[ERROR] input stream is closed. Terminate the game.\n");
        exit(-1);
    }

    len = strlen(buf);
    if (len > 0 && buf[len-1] == '\n')
        buf[len-1] = '\0';
    else
        while ((c = getchar()) != '\n' && c != EOF); //남은 입력 버리기
}


//안내문을 출력하고 Enter 입력을 기다림
static void waitKey(const char* message)
{
    char input[MAX_INPUT];

    printf("%s", message);
    readLine(input, MAX_INPUT);
}


//1-1. board config : (name) (type) (credit) (energy)
static int loadBoard(void)
{
    FILE* fp;
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    void* obj;

    if ((fp = fopen(BOARDFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", BOARDFILEPATH);
        return -1;
    }

    printf("Reading board component......\n");
    while (fscanf(fp, "%199s %d %d %d", name, &type, &credit, &energy) == 4) //read a node parameter set
    {
        if (type < 0 || type >= smmNode_max)
        {
            printf("[ERROR] wrong node type %i (node : %s)\n", type, name);
            fclose(fp);
            return -1;
        }

        //store the parameter set
        obj = smmObj_genObject(name, smmObjKind_node, (smmNode_e)type, credit, energy, smmGrade_Ap);
        if (smmdb_addTail(LISTNO_NODE, obj) != 0)
        {
            fclose(fp);
            return -1;
        }
        printf(" [%2i] %s (%s), credit %i, energy %i\n", board_nr, name,
               smmObj_getNodeName((smmNode_e)type), credit, energy);
        board_nr++;
    }
    fclose(fp);
    printf("Total number of board nodes : %i\n", board_nr);

    if (board_nr == 0 || smmObj_getType(smmdb_getData(LISTNO_NODE, 0)) != smmNode_home)
    {
        printf("[ERROR] the first node of the board must be home.\n");
        return -1;
    }

    return 0;
}


//1-2. food card config : (name) (energy)
static int loadFoodCards(void)
{
    FILE* fp;
    char name[MAX_CHARNAME];
    int energy;
    void* obj;

    if ((fp = fopen(FOODFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FOODFILEPATH);
        return -1;
    }

    printf("\n\nReading food card component......\n");
    while (fscanf(fp, "%199s %d", name, &energy) == 2) //read a food parameter set
    {
        //store the parameter set
        obj = smmObj_genObject(name, smmObjKind_food, smmNode_foodChance, 0, energy, smmGrade_Ap);
        if (smmdb_addTail(LISTNO_FOODCARD, obj) != 0)
        {
            fclose(fp);
            return -1;
        }
        printf(" %s, energy %i\n", name, energy);
        food_nr++;
    }
    fclose(fp);
    printf("Total number of food cards : %i\n", food_nr);

    return (food_nr > 0) ? 0 : -1;
}


//1-3. festival card config : (mission string without space)
static int loadFestCards(void)
{
    FILE* fp;
    char mission[MAX_CHARNAME];
    void* obj;

    if ((fp = fopen(FESTFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FESTFILEPATH);
        return -1;
    }

    printf("\n\nReading festival card component......\n");
    while (fscanf(fp, "%199s", mission) == 1) //read a festival card string
    {
        //store the parameter set
        obj = smmObj_genObject(mission, smmObjKind_fest, smmNode_festival, 0, 0, smmGrade_Ap);
        if (smmdb_addTail(LISTNO_FESTCARD, obj) != 0)
        {
            fclose(fp);
            return -1;
        }
        printf(" %s\n", mission);
        festival_nr++;
    }
    fclose(fp);
    printf("Total number of festival cards : %i\n", festival_nr);

    return (festival_nr > 0) ? 0 : -1;
}


//generate new players
static void generatePlayers(int n, int initEnergy)
{
    int i;

    for (i=0;i<n;i++)
    {
        do
        {
            printf(" Input player %i's name : ", i+1);
            readLine(players[i].name, MAX_CHARNAME);
        }
        while (players[i].name[0] == '\0');

        players[i].position = 0;
        players[i].credit = 0;
        players[i].energy = initEnergy;
        players[i].inExperiment = 0;
        players[i].successValue = 0;
    }
}


//print all player status at the beginning of each turn
static void printPlayerStatus(void)
{
    int i;

    printf("\n================ PLAYER STATUS ================\n");
    for (i=0;i<player_nr;i++)
    {
        void* node = smmdb_getData(LISTNO_NODE, players[i].position);

        printf(" %s : position %s, experiment %s, credit %i, energy %i\n",
               players[i].name, smmObj_getName(node),
               players[i].inExperiment ? "YES" : "NO",
               players[i].credit, players[i].energy);
    }
    printf("===============================================\n");
}


//print all the grade history of the player
static void printGrades(int player)
{
    int i;
    int list_nr = LISTNO_OFFSET_GRADE + player;

    printf("\n ---- %s's lecture history ----\n", players[player].name);
    if (smmdb_len(list_nr) == 0)
        printf("  (no lecture yet)\n");

    for (i=0;i<smmdb_len(list_nr);i++)
    {
        void* record = smmdb_getData(list_nr, i);

        printf("  %s : credit %i, grade %s\n", smmObj_getName(record),
               smmObj_getCredit(record), smmObj_getGradeName(smmObj_getGrade(record)));
    }
    printf("\n");
}


//find the grade from the player's grade history (없으면 NULL)
static void* findGrade(int player, const char* lectureName)
{
    int i;
    int list_nr = LISTNO_OFFSET_GRADE + player;

    for (i=0;i<smmdb_len(list_nr);i++)
    {
        void* record = smmdb_getData(list_nr, i);

        if (strcmp(smmObj_getName(record), lectureName) == 0)
            return record;
    }

    return NULL;
}


//take the lecture (insert a grade of the player)
static void takeLecture(int player, void* node)
{
    player_t* p = &players[player];
    const char* name = smmObj_getName(node);
    int credit = smmObj_getCredit(node);
    int energy = smmObj_getEnergy(node);
    char input[MAX_INPUT];
    smmGrade_e grade;
    void* record;

    if (findGrade(player, name) != NULL)
    {
        printf(" -> %s already took %s.\n", p->name, name);
        return;
    }
    if (p->energy < energy)
    {
        printf(" -> Not enough energy to take %s (need %i, have %i).\n", name, energy, p->energy);
        return;
    }

    do
    {
        printf(" -> Lecture %s (credit %i, energy %i). Join or drop? (input join / drop) : ", name, credit, energy);
        readLine(input, MAX_INPUT);
    }
    while (strcmp(input, "join") != 0 && strcmp(input, "drop") != 0);

    if (strcmp(input, "drop") == 0)
    {
        printf(" -> %s dropped %s.\n", p->name, name);
        return;
    }

    grade = (smmGrade_e)(rand() % smmGrade_max);
    record = smmObj_genObject(name, smmObjKind_grade, smmNode_lecture, credit, energy, grade);
    if (smmdb_addTail(LISTNO_OFFSET_GRADE + player, record) != 0)
        return;

    p->credit += credit;
    p->energy -= energy;
    printf(" -> %s took %s and got %s. (credit %i, energy %i)\n",
           p->name, name, smmObj_getGradeName(grade), p->credit, p->energy);
}


static int rolldie(int player)
{
    char input[MAX_INPUT];
    int result;

    while (1)
    {
        printf(" %s, press Enter to roll a die (input g to see grade) : ", players[player].name);
        readLine(input, MAX_INPUT);

        if (strcmp(input, "g") != 0)
            break;
        printGrades(player);
    }

    result = rand()%MAX_DIE + 1;
    printf(" -> die : %i\n", result);

    return result;
}


//make player go "step" steps on the board
//return value : 졸업하면 1, 아니면 0
static int goForward(int player, int step)
{
    player_t* p = &players[player];
    int i;

    for (i=0;i<step;i++)
    {
        void* node;

        p->position = (p->position + 1) % board_nr; //마지막 노드 다음은 첫 노드
        node = smmdb_getData(LISTNO_NODE, p->position);
        printf("   => %s\n", smmObj_getName(node));

        if (smmObj_getType(node) == smmNode_home)
        {
            p->energy += smmObj_getEnergy(node);
            printf("      home : +%i energy (energy %i)\n", smmObj_getEnergy(node), p->energy);

            //졸업 학점을 채우고 집에 도착하거나 지나가면 즉시 종료
            if (p->credit >= GRADUATE_CREDIT)
                return 1;
        }
    }

    return 0;
}


//실험중인 플레이어의 실험 시도 (성공하면 1)
static int tryExperiment(int player)
{
    player_t* p = &players[player];
    void* lab = smmdb_getData(LISTNO_NODE, p->position);
    int die_result;

    printf(" %s is in experiment. (success value : %i or higher)\n", p->name, p->successValue);
    die_result = rolldie(player);
    p->energy -= smmObj_getEnergy(lab); //성공 여부와 관계없이 소모, 음수 가능

    if (die_result >= p->successValue)
    {
        p->inExperiment = 0;
        printf(" -> Experiment succeeded! (energy %i)\n", p->energy);
        return 1;
    }

    printf(" -> Experiment failed. Stay in the laboratory. (energy %i)\n", p->energy);
    return 0;
}


//실험중 상태로 전환하고 실험실로 이동
static void goToLaboratory(int player)
{
    player_t* p = &players[player];
    int i;

    //현재 위치에서 앞쪽으로 가장 가까운 실험실 찾기
    for (i=1;i<board_nr;i++)
    {
        int index = (p->position + i) % board_nr;
        void* node = smmdb_getData(LISTNO_NODE, index);

        if (smmObj_getType(node) == smmNode_laboratory)
        {
            p->position = index;
            p->inExperiment = 1;
            p->successValue = rand()%MAX_DIE + 1;
            printf(" -> Experiment time! Move to %s. (success value : %i)\n",
                   smmObj_getName(node), p->successValue);
            return;
        }
    }

    printf("[ERROR] there is no laboratory on the board.\n");
}


//action code when a player stays at a node
static void actionNode(int player)
{
    player_t* p = &players[player];
    void* node = smmdb_getData(LISTNO_NODE, p->position);
    void* card;

    switch (smmObj_getType(node))
    {
        case smmNode_lecture:
            takeLecture(player, node);
            break;

        case smmNode_restaurant:
            p->energy += smmObj_getEnergy(node);
            printf(" -> Eat at %s : +%i energy (energy %i)\n",
                   smmObj_getName(node), smmObj_getEnergy(node), p->energy);
            break;

        case smmNode_experiment:
            goToLaboratory(player);
            break;

        case smmNode_foodChance:
            waitKey(" -> Food chance! Press Enter to pick a food card : ");
            card = smmdb_getData(LISTNO_FOODCARD, rand() % food_nr);
            p->energy += smmObj_getEnergy(card);
            printf(" -> %s : %+i energy (energy %i)\n",
                   smmObj_getName(card), smmObj_getEnergy(card), p->energy);
            break;

        case smmNode_festival:
            waitKey(" -> Festival! Press Enter to pick a festival card : ");
            card = smmdb_getData(LISTNO_FESTCARD, rand() % festival_nr);
            printf(" -> Festival mission : %s\n", smmObj_getName(card));
            break;

        case smmNode_laboratory:
            //실험중 상태가 아니면 그냥 머무름
            if (!p->inExperiment)
                printf(" -> This is not experiment time.\n");
            break;

        //home : 에너지는 goForward()에서 지급
        default:
            break;
    }
}



int main(void)
{
    char input[MAX_INPUT];
    int turn = 0;
    int graduated = 0;

    board_nr = 0;
    food_nr = 0;
    festival_nr = 0;

    srand((unsigned int)time(NULL));


    //1. import parameters ---------------------------------------------------------------------------------
    if (loadBoard() != 0 || loadFoodCards() != 0 || loadFestCards() != 0)
    {
        printf("[ERROR] failed to load the game configuration.\n");
        return -1;
    }


    //2. Player configuration ---------------------------------------------------------------------------------
    do
    {
        char extra;

        printf("\n\nInput the number of players (1~%i) : ", MAX_PLAYER);
        readLine(input, MAX_INPUT);
        if (sscanf(input, "%d %c", &player_nr, &extra) != 1)
            player_nr = 0;
    }
    while (player_nr < 1 || player_nr > MAX_PLAYER);

    generatePlayers(player_nr, smmObj_getEnergy(smmdb_getData(LISTNO_NODE, 0)));


    //3. SM Marble game starts ---------------------------------------------------------------------------------
    while (!graduated) //is anybody graduated?
    {
        int canMove = 1;

        //3-1. initial printing
        printPlayerStatus();
        printf("\n[%s's turn]\n", players[turn].name);

        //3-2. experiment (if in experiment)
        if (players[turn].inExperiment)
            canMove = tryExperiment(turn);

        if (canMove)
        {
            //3-3. die rolling and go forward
            graduated = goForward(turn, rolldie(turn));

            //3-4. take action at the destination node of the board
            if (!graduated)
                actionNode(turn);
        }

        //3-5. next turn
        if (!graduated)
            turn = (turn + 1) % player_nr;
    }


    //4. game end ---------------------------------------------------------------------------------------------
    printf("\n\n*** %s graduated! Game over. ***\n", players[turn].name);
    printGrades(turn);

    return 0;
}
