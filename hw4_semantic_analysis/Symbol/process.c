#include<stdlib.h>
#include<string.h>
#include<stdio.h>
#include<stdbool.h>

#include"../global.h"

void initialSerial() {
    serial++;
    symbolTable = realloc(symbolTable, (serial) * sizeof(SymbolTable));
    symbolTable[serial].nowLevel = level;
    symbolTable[serial].lastSameLevel = getLastSameLevel();
    symbolTable[serial].nextSameLevel = UNKNOWN;
    symbolTable[serial].notations = NULL;
    symbolTable[serial].notationsCount = 0;
    symbolTable[serial].notationsCapacity = 8;
}

int getLastSameLevel() {
    for (int i = serial - 1; i >= level; i--) {
        if (symbolTable[i].nowLevel == level) {
            symbolTable[i].nextSameLevel = serial;
            return i;
        }
    }
    return NOLASTSAMELEVEL;
}

void setNotation(int Type, char* TypeName, char* Name) {
    if (symbolTable[serial].notationsCount >= symbolTable[serial].notationsCapacity) {
        symbolTable[serial].notationsCapacity = symbolTable[serial].notationsCapacity * 2;
        symbolTable[serial].notations = realloc(symbolTable[serial].notations, symbolTable[serial].notationsCapacity * sizeof(Notation*));
        if (symbolTable[serial].notations == NULL) {
            fprintf(stderr, "Memory allocation failed!\n");
            exit(EXIT_FAILURE);
        }
    }
    symbolTable[serial].notations[symbolTable[serial].notationsCount]->type = Type;
    strcpy(symbolTable[serial].notations[symbolTable[serial].notationsCount]->typeName, TypeName);
    strcpy(symbolTable[serial].notations[symbolTable[serial].notationsCount]->name, Name);
    symbolTable[serial].notationsCount++;
}

bool hasSameNameNotationSameSerial(char* Name) {
    for (int i = 0; i < symbolTable[serial].notationsCount; i++) {
        if (strcmp(Name, symbolTable[serial].notations[i]) == 0) return true;
    }
    return false;
}

void undateLevel(int type) {
    if (type == INBLOCK) {
        level++;
    } else if (type == OUTBLOCK) {
        if (level == 0) printf("no more block, can't OUTBLOCK!\n");
        else level--;
    } else {
        printf("unknow level update type!\n");
    }
}

/*-----------------PROCESS AST------------------*/
/*--------------------BEGIN--------------------*/
//CompUnit → {Decl} {FuncDef} MainFuncDef
void processCompUnit(Node* CompUnit) {
    int childIdx = 0;
    while (CompUnit->children[childIdx]->type == DeclNd) {
        processDecl(CompUnit->children[childIdx]);
        childIdx++;
    }
    while (CompUnit->children[childIdx]->type == FuncDefNd) {
        processFuncDef(CompUnit->children[childIdx]);
        childIdx++;
    }
    processMainFuncDef(CompUnit->children[childIdx]);
    childIdx++;
    if (childIdx != CompUnit->childCount) printf("process CompUnit wrong childCount!\n");
}

//Decl → ConstDecl | VarDecl
void processDecl(Node* Decl) {
    if (Decl->childCount != 1) {
        printf("process Decl wrong childCount!\n");
        return;
    }
    if (Decl->children[0]->type == ConstDeclNd) {
        processConstDecl(Decl->children[0]);
    } else if (Decl->children[0]->type == VarDeclNd) {
        processVarDecl(Decl->children[0]);
    } else {
        printf("process Decl wrong type!\n");
    }
}

//ConstDecl → 'const' BType ConstDef { ',' ConstDef } ';'
void processConstDecl(Node* ConstDecl) {
    int childIdx = 0;
    if (strcmp(ConstDecl->children[childIdx]->TkCode, "CONSTTK") == 0) childIdx++;
    if (ConstDecl->children[childIdx]->type == BTypeNd) {
        processBType(ConstDecl->children[childIdx]);
        childIdx++;
    }
    if (ConstDecl->children[childIdx]->type == ConstDefNd) {
        processConstDef(ConstDecl->children[childIdx]);
        childIdx++;
    }
    while (strcmp(ConstDecl->children[childIdx]->TkCode, "COMMA") == 0) {
        childIdx++;
        processConstDef(ConstDecl->children[childIdx]);
        childIdx++;
    }
    if (strcmp(ConstDecl->children[childIdx]->TkCode, "SEMICN") == 0) childIdx++;

    if (childIdx != ConstDecl->childCount) printf("process ConstDecl wrong childCount!\n");
}

//BType → 'int'
void processBType(Node* BType) {
    if (BType->childCount != 1) {
        printf("process BType wrong childCount!\n");
        return;
    }
    if (strcmp(BType->children[0]->TkCode, "INTTK") == 0) {
        return;
    } else {
        printf("process BType wrong type!\n");
        return;
    }
}

//ConstDef → Ident [ '[' ConstExp ']' ] '=' ConstInitVal
void processConstDef(Node* ConstDef) {
    int childIdx = 0;
    char name[MAXNOTATIONNAMESIZE];
    char typeName[MAXNOTATIONTYPENAMESIZE];
    int type = CONSTINT;
    strcpy(typeName, "ConstInt");
    if (strcmp(ConstDef->children[childIdx]->TkCode, "IDENFR")) {
        strcpy(name, ConstDef->children[childIdx]->content);
        childIdx++;
    }
    if (strcmp(ConstDef->children[childIdx]->TkCode, "LBRACK")) {
        type = CONSTINTARRAY;
        strcpy(typeName, "ConstIntArray");
        childIdx++;
    }
    if (ConstDef->children[childIdx]->type == ConstExpNd) {
        processConstExp(ConstDef->children[childIdx]);
        childIdx++;
    }
    if (strcmp(ConstDef->children[childIdx]->TkCode, "RBRACK")) childIdx++;
    if (strcmp(ConstDef->children[childIdx]->TkCode, "ASSIGN")) childIdx++;
    if (ConstDef->children[childIdx]->type == ConstInitValNd) {
        processConstInitValNd(ConstDef->children[childIdx]);
        childIdx++;
    }

    if (childIdx != ConstDef->childCount) printf("process ConstDef wrong childCount!\n");

    //error b
    if (hasSameNameNotationSameSerial(name) == false) {
        setNotation(type, typeName, name);
    } else {
        //setErrors( , 'b');
    }  
}

//ConstInitVal → ConstExp | '{' [ ConstExp { ',' ConstExp } ] '}'
void processConstInitValNd(Node* ConstInitVal) {
    int childIdx = 0;
    if (ConstInitVal->children[childIdx]->type == ConstExpNd) {
        processConstExp(ConstInitVal->children[childIdx]);
        childIdx++;
        if (childIdx != ConstInitVal->childCount) printf("process ConstInitVal wrong childCount!\n");
    } else if (strcmp(ConstInitVal->children[childIdx]->TkCode, "LBRACE") == 0) {
        childIdx++;
        if (ConstInitVal->children[childIdx]->type == ConstExpNd) {
            processConstExp(ConstInitVal->children[childIdx]);
            childIdx++;
            while (strcmp(ConstInitVal->children[childIdx]->TkCode, "COMMA") == 0) {
                childIdx++;
                processConstDef(ConstInitVal->children[childIdx]);
                childIdx++;
            }
        }
        if (strcmp(ConstInitVal->children[childIdx]->TkCode, "RBRACE") == 0) childIdx++;
        if (childIdx != ConstInitVal->childCount) printf("process ConstInitVal wrong childCount!\n");
    } else {
        printf("process ConstInitVal wrong type!\n");
    }
}

//VarDecl → [ 'static' ] BType VarDef { ',' VarDef } ';'
void processVarDecl(Node* VarDecl) {
    int childIdx = 0;
    int type = INT;
    if (strcmp(VarDecl->children[childIdx]->TkCode, "STATICTK") == 0) {
        type = STATICINT;
        childIdx++;
    }
    if (VarDecl->children[childIdx]->type == BTypeNd) {
        processBType(VarDecl->children[childIdx]);
        childIdx++;
    }
    if (VarDecl->children[childIdx]->type == VarDefNd) {
        processVarDef(VarDecl->children[childIdx], type);
        childIdx++;
    }
    while (strcmp(VarDecl->children[childIdx]->TkCode, "COMMA") == 0) {
        childIdx++;
        processVarDef(VarDecl->children[childIdx], type);
        childIdx++;
    }
    if (strcmp(VarDecl->children[childIdx]->TkCode, "STATICTK") == 0) childIdx++;
    if (childIdx != VarDecl->childCount) printf("process VarDecl wrong childCount!\n");
}

//VarDef → Ident [ '[' ConstExp ']' ] | Ident [ '[' ConstExp ']' ] '=' InitVal
void processVarDef(Node* VarDef, int Type) {
    int childIdx = 0;
    int type = Type;
    char name[MAXNOTATIONNAMESIZE];
    char typeName[MAXNOTATIONTYPENAMESIZE];
    if (strcmp(VarDef->children[childIdx]->TkCode, "IDENFR") == 0) {
        strcpy(name, VarDef->children[childIdx]->content);
        childIdx++;
    }
    if (strcmp(VarDef->children[childIdx]->TkCode, "LBRACK") == 0) {
        type = (type == STATICINT) ? STATICINTARRAY : INTARRAY;
        childIdx++;
    } 
    if (VarDef->children[childIdx]->type == VarDefNd) {
        processConstExp(VarDef->children[childIdx]);
        childIdx++;
    }
    if (strcmp(VarDef->children[childIdx]->TkCode, "RBRACK") == 0) childIdx++;
    if (strcmp(VarDef->children[childIdx]->TkCode, "ASSIGN") == 0) childIdx++;
    if (VarDef->children[childIdx]->type == InitValNd) {
        processInitVal(VarDef->children[childIdx]);
        childIdx++;
    }
    if (childIdx != VarDef->childCount) printf("process VarDef wrong childCount!\n");

    //error b
    if (hasSameNameNotationSameSerial(name) == false) {
        setNotation(type, typeName, name);
    } else {
        //setErrors( , 'b');
    }  
}

//InitVal → Exp | '{' [ Exp { ',' Exp } ] '}'
void processInitVal(Node* InitVal) {
    int childIdx = 0;
    if (InitVal->children[0]->type == ExpNd) {
        if (InitVal->childCount != 1) printf("process InitVal wrong childCount!\n");
        processExp(InitVal->children[0]);
    } else if (strcmp(InitVal->children[childIdx]->TkCode, "LBRACE") == 0) {
        childIdx++;
        if (InitVal->children[childIdx]->type == ExpNd) {
            processExp(InitVal->children[childIdx]);
            childIdx++;
        }
        while (strcmp(InitVal->children[childIdx]->TkCode, "COMMA") == 0) {
            childIdx++;
            processExp(InitVal->children[childIdx]);
            childIdx++;
        }
        if (strcmp(InitVal->children[childIdx]->TkCode, "RBRACE") == 0) childIdx++;
        if (childIdx != InitVal->childCount) printf("process InitVal wrong childCount!\n");
    } else {
        printf("process InitVal wrong type!\n");
    }
}

//FuncDef → FuncType Ident '(' [FuncFParams] ')' Block
void proceessFuncDef(Node* FuncDef) {
    int childIdx = 0;
    int type = INTFUNC;
    char name[MAXNOTATIONNAMESIZE];
    char typeName[MAXNOTATIONTYPENAMESIZE] = {'I','N','T','F','U','N','C','\0'};
    if (FuncDef->children[childIdx]->type == FuncTypeNd) {
        type = processFuncType(FuncDef->children[childIdx]);
        if (type == VOIDFUNC) strcpy(typeName, "VOIDFUNC");
        childIdx++;
    }
    if (strcmp(FuncDef->children[childIdx]->TkCode, "IDENFR") == 0) {
        strcpy(name, FuncDef->children[childIdx]->content);
        childIdx++;
    }

    //error b
    if (hasSameNameNotationSameSerial(name) == false) {
        setNotation(type, typeName, name);
    } else {
        //setErrors( , 'b');
    }

    undateLevel(INBLOCK);
    initialSerial();
    

    if (strcmp(FuncDef->children[childIdx]->TkCode, "LPARENT") == 0) childIdx++;
    if (FuncDef->children[childIdx]->type == FuncFParamsNd) {
        processFuncFParams(FuncDef->children[childIdx]);
        childIdx++;
    }
    if (strcmp(FuncDef->children[childIdx]->TkCode, "RPARENT") == 0) childIdx++;
    if (FuncDef->children[childIdx]->type == BlockNd) {
        processBlock(FuncDef->children[childIdx]);
        childIdx++;
    }

    updateLevel(OUTBLOCK);

    if (childIdx != FuncDef->childCount) printf("process FuncDef wrong childCount!\n");
}

//MainFuncDef → 'int' 'main' '(' ')' Block
void processMainFuncDef(Node* MainFuncDef) {
    int childIdx = 0;
    if (strcmp(MainFuncDef->children[childIdx]->TkCode, "INTTK") == 0) childIdx++;
    if (strcmp(MainFuncDef->children[childIdx]->TkCode, "MAINTK") == 0) childIdx++;

    undateLevel(INBLOCK);
    initialSerial();

    if (strcmp(MainFuncDef->children[childIdx]->TkCode, "LPARENT") == 0) childIdx++;
    if (strcmp(MainFuncDef->children[childIdx]->TkCode, "RPARENT") == 0) childIdx++;
    if (MainFuncDef->children[childIdx]->type == BlockNd) {
        processBlock(MainFuncDef->children[childIdx]);
        childIdx++;
    }

    undateLevel(OUTBLOCK);

    if (childIdx != MainFuncDef->childCount) printf("process MainFuncDef wrong childCount!\n");
}

//FuncType → 'void' | 'int'
int processFuncType(Node* FuncType) {
    if (FuncType->childCount != 1) {
        printf("process FuncType wrong childCount!\n");
        return -1;
    }
    if (strcmp(FuncType->children[0]->TkCode, "INTTK") == 0) return INTFUNC;
    else if (strcmp(FuncType->children[0]->TkCode, "VOIDTK") == 0) return VOIDFUNC;
    else printf("process FuncType wrong type!\n");
    return -1;
}

//FuncFParams → FuncFParam { ',' FuncFParam }
void processFuncFParams(Node* FuncFRarams) {
    int childIdx = 0;
    if (FuncFRarams->children[childIdx]->type == FuncFParamNd) {
        processFuncFParam(FuncFRarams->children[childIdx]);
        childIdx++;
    }
    while (strcmp(FuncFRarams->children[childIdx]->TkCode, "COMMA")) {
        childIdx++;
        processFuncFParam(FuncFRarams->children[childIdx]);
        childIdx++;
    }
    if (childIdx != FuncFRarams->childCount) printf("process FuncFRarams wrong childCount!\n");
}

//FuncFParam → BType Ident ['[' ']']
void processFuncFRaram(Node* FuncFRaram) {
    int childIdx = 0;
    int type = INT;
    char name[MAXNOTATIONNAMESIZE];
    char typeName[MAXNOTATIONTYPENAMESIZE] = {'I','N','T','\0'};
    if (FuncFRaram->children[childIdx]->TkCode == BTypeNd) childIdx++;
    if (FuncFRaram->children[childIdx]->TkCode == IDENFR) {
        strcpy(name, FuncFRaram->children[childIdx]->content);
        childIdx++;
    }
    if (strcmp(FuncFRaram->children[childIdx]->TkCode, "LBRACK") == 0) {
        strcpy(typeName, "INTARRAY");
        childIdx++;
    }
    if (strcmp(FuncFRaram->children[childIdx]->TkCode, "RBRACK") == 0) childIdx++;

    //error b
    if (hasSameNameNotationSameSerial(name) == false) {
        setNotation(type, typeName, name);
    } else {
        //setErrors( , 'b');
    }

    if (childIdx != FuncFRaram->childCount) printf("process FuncFParam wrong childCount!\n");
}

//Block → '{' { BlockItem } '}'
void processBlock(Node* Block) {
    int childIdx = 0;
    if (strcmp(Block->children[childIdx]->TkCode, "LBRACE") == 0) childIdx++;
    while(Block->children[childIdx]->type == BlockItemNd) {
        processBlockItem(Block->children[childIdx]);
        childIdx++;
    }
    if (strcmp(Block->children[childIdx]->TkCode, "RBRACE") == 0) childIdx++;
    if (childIdx != Block->childCount) printf("process Block wrong childCount!\n");
}

//BlockItem → Decl | Stmt
/*---------------------END---------------------*/