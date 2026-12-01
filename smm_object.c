//
//  smm_object.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#define _CRT_SECURE_NO_WARNINGS

#include "smm_common.h"
#include "smm_object.h"
#include <string.h>

//구조체는 이 파일 안에서만 사용 (data encapsulation)
typedef struct {
    char name[MAX_CHARNAME];
    smmObjKind_e kind;
    smmNode_e type;         //노드에서만 의미 있음
    int credit;             //강의 노드, 수강 이력
    int energy;             //노드, 음식카드, 수강 이력
    smmGrade_e grade;       //수강 이력에서만 의미 있음
} smmObject_t;

static const char* smmNodeName[smmNode_max] = {
    "lecture", "restaurant", "laboratory", "home",
    "experiment", "foodChance", "festival"
};

static const char* smmGradeName[smmGrade_max] = {
    "A+", "A0", "A-", "B+", "B0", "B-", "C+", "C0", "C-"
};


//object generation
void* smmObj_genObject(const char* name, smmObjKind_e kind, smmNode_e type,
                       int credit, int energy, smmGrade_e grade)
{
    //database의 deleteData()가 free() 한 번으로 해제할 수 있도록 한 덩어리로 할당
    smmObject_t* ptr = (smmObject_t*)malloc(sizeof(smmObject_t));
    if (ptr == NULL)
        return NULL;

    strncpy(ptr->name, name, MAX_CHARNAME-1);
    ptr->name[MAX_CHARNAME-1] = '\0';
    ptr->kind = kind;
    ptr->type = type;
    ptr->credit = credit;
    ptr->energy = energy;
    ptr->grade = grade;

    return ptr;
}


//member retrieving
const char* smmObj_getName(const void* obj)
{
    return ((const smmObject_t*)obj)->name;
}

smmNode_e smmObj_getType(const void* obj)
{
    return ((const smmObject_t*)obj)->type;
}

int smmObj_getCredit(const void* obj)
{
    return ((const smmObject_t*)obj)->credit;
}

int smmObj_getEnergy(const void* obj)
{
    return ((const smmObject_t*)obj)->energy;
}

smmGrade_e smmObj_getGrade(const void* obj)
{
    return ((const smmObject_t*)obj)->grade;
}


//element to string
const char* smmObj_getNodeName(smmNode_e type)
{
    if ((int)type < 0 || type >= smmNode_max)
        return "unknown";
    return smmNodeName[type];
}

const char* smmObj_getGradeName(smmGrade_e grade)
{
    if ((int)grade < 0 || grade >= smmGrade_max)
        return "unknown";
    return smmGradeName[grade];
}
