//
//  smm_object.h
//  SMMarble object
//
//  Created by Juyeop Kim on 2023/11/05.
//

#ifndef smm_object_h
#define smm_object_h

/* 객체 종류 : 노드, 음식카드, 축제카드, 수강 이력이 하나의 구조체를 함께 사용 */
typedef enum {
    smmObjKind_node = 0,
    smmObjKind_food,
    smmObjKind_fest,
    smmObjKind_grade
} smmObjKind_e;

/* 노드 유형 (marbleBoardConfig.txt의 번호와 동일) */
typedef enum {
    smmNode_lecture = 0,    //강의
    smmNode_restaurant,     //식당
    smmNode_laboratory,     //실험실
    smmNode_home,           //집
    smmNode_experiment,     //실험
    smmNode_foodChance,     //보충찬스
    smmNode_festival,       //축제
    smmNode_max
} smmNode_e;

/* 성적 */
typedef enum {
    smmGrade_Ap = 0,
    smmGrade_A0,
    smmGrade_Am,
    smmGrade_Bp,
    smmGrade_B0,
    smmGrade_Bm,
    smmGrade_Cp,
    smmGrade_C0,
    smmGrade_Cm,
    smmGrade_max
} smmGrade_e;


//object generation (실패하면 NULL 반환)
void* smmObj_genObject(const char* name, smmObjKind_e kind, smmNode_e type,
                       int credit, int energy, smmGrade_e grade);

//member retrieving
const char* smmObj_getName(const void* obj);
smmNode_e smmObj_getType(const void* obj);
int smmObj_getCredit(const void* obj);
int smmObj_getEnergy(const void* obj);
smmGrade_e smmObj_getGrade(const void* obj);

//element to string
const char* smmObj_getNodeName(smmNode_e type);
const char* smmObj_getGradeName(smmGrade_e grade);


#endif /* smm_object_h */
