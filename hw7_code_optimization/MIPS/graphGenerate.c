#include <stdlib.h>
#include <stdint.h>
#include <limits.h>
#include <string.h>
#include "../global.h"
#include "graphColor.h"

/* Fixed global colors, no LRU state. Scratch registers are outside the
 * coloring palette. The stack frame is fully planned before emission. */
typedef struct GraphEmitter {
    MIPSFunc *func;
    const LiveFunction *live;
    const InterferenceGraph *graph;
    const GraphColoring *colors;
    MIPSBasicBlock *block;
    int blockIndex, stream, cursor, isMain;
    int *objects, *spills, *phiSlots;
    int saved[8], ra;
} GraphEmitter;
enum { STREAM_HEAD, STREAM_BLOCK, STREAM_TAIL };

static _Noreturn void graphError(const GraphEmitter *e, const char *message) {
    fprintf(stderr, "compiler: graph code generation in %s: %s\n", e->func->funcName, message);
    exit(COMPILE_INTERNAL_ERROR);
}
static int reserveBytes(GraphEmitter *e, int64_t bytes) {
    if (bytes < 0 || bytes > INT_MAX-e->cursor) graphError(e,"stack frame exceeds supported size");
    int start=e->cursor; e->cursor+=(int)bytes; return start;
}
static void append(MIPSInstruction ***array,int *size,MIPSInstruction *i,GraphEmitter *e) {
    MIPSInstruction **next=realloc(*array,((size_t)*size+1)*sizeof(*next));
    if (!next) graphError(e,"cannot allocate instruction buffer");
    *array=next; (*array)[(*size)++]=i;
}
static void emit(GraphEmitter *e,int op,int rs,int rt,int rd,int imm,int off,int sh,char *label) {
    MIPSInstruction *i=newMipsInstruction(op,rs,rt,rd,imm,off,sh,label);
    if (e->stream==STREAM_HEAD) append(&e->func->funcHead,&e->func->funcHeadSize,i,e);
    else if (e->stream==STREAM_TAIL) append(&e->func->funcTail,&e->func->funcTailSize,i,e);
    else addMipsInstructionToMipsBasicBlock(e->block,i);
}
static void rrr(GraphEmitter *e,int op,int rd,int rs,int rt) {
    emit(e,op,rs,rt,rd,-1,-1,-1,NULL);
}
static void li(GraphEmitter *e,int rd,int value) {
    emit(e,MIPS__LI,rd,-1,-1,value,-1,-1,NULL);
}
static void moveReg(GraphEmitter *e,int rd,int rs) {
    if(rd!=rs) rrr(e,MIPS__ADDU,rd,rs,$zero);
}
static void addOffset(GraphEmitter *e,int rd,int base,int offset) {
    if (!offset) {moveReg(e,rd,base);return;}
    if(offset>=-32768 && offset<=32767)
        emit(e,MIPS__ADDIU,base,-1,rd,offset,-1,-1,NULL);
    else { li(e,$k1,offset); rrr(e,MIPS__ADDU,rd,base,$k1); }
}
static void memory(GraphEmitter *e,int op,int rt,int base,int offset) {
    if(offset<-32768 || offset>32767) {
        addOffset(e,$k1,base,offset);base=$k1;offset=0;
    }
    emit(e,op,base,rt,-1,-1,offset,-1,NULL);
}
static void jump(GraphEmitter *e,int op,char *label) {
    emit(e,op,-1,-1,-1,-1,-1,-1,label);
}
static void blockLabel(GraphEmitter *e,char *out,int id) {
    snprintf(out,192,"%s_label%d",e->func->funcName,id);
}
static void tailLabel(GraphEmitter *e,char *out) {
    snprintf(out,192,"%s_tail",e->func->funcName);
}
static int vertex(GraphEmitter *e,int id) {
    if(id<0 || id>=e->graph->registerLimit || e->graph->indexById[id]<0)
        graphError(e,"operand has no virtual-register color or spill slot");
    return e->graph->indexById[id];
}
static int isObject(GraphEmitter *e,int id) {
    return id>=0 && id<e->live->registerLimit && e->objects[id]>=0;
}
static void spillLoad(GraphEmitter *e,int id,int rd) {
    if(e->spills[id]<0) graphError(e,"missing spill slot");
    memory(e,MIPS__LW,rd,$sp,e->spills[id]);
    ++compilerMetrics.spillReloads; ++compilerMetrics.allocatorStackLoads;
}
static void spillStore(GraphEmitter *e,int id,int rs) {
    if(e->spills[id]<0) graphError(e,"missing spill slot");
    memory(e,MIPS__SW,rs,$sp,e->spills[id]); ++compilerMetrics.spillStores;
}
/* An alloca denotes a stack object's address; a spilled pointer denotes
 * a pointer VALUE stored in its own spill slot. */
static int readLocal(GraphEmitter *e,int id,int scratch) {
    if(isObject(e,id)) {addOffset(e,scratch,$sp,e->objects[id]);return scratch;}
    int reg=e->colors->physical[vertex(e,id)];
    if(reg!=GRAPH_SPILLED)return reg;
    spillLoad(e,id,scratch);return scratch;
}
static void symbolAddress(GraphEmitter *e,int source,int index,int rd) {
    Instruction tmp={0};tmp.value_Source[0]=source;tmp.value_Index[0]=index;
    char *name=valueToString(&tmp,0);
    emit(e,MIPS__LA,rd,-1,-1,-1,-1,-1,name+1);free(name);
}
static int readValue(GraphEmitter *e,int source,int id,int scratch) {
    if(source==SOURCE_LOCAL)return readLocal(e,id,scratch);
    if(source==SOURCE_CONSTNUM) {if(!id)return $zero;li(e,scratch,id);return scratch;}
    if(source==SOURCE_GLOBAL || source==SOURCE_STATIC || source==SOURCE_STRINGCONST) {
        symbolAddress(e,source,id,scratch);
        if(source!=SOURCE_STRINGCONST)memory(e,MIPS__LW,scratch,scratch,0);
        return scratch;
    }
    graphError(e,"unsupported scalar operand");
}
static int readAddress(GraphEmitter *e,int source,int id,int scratch) {
    if(source==SOURCE_GLOBAL || source==SOURCE_STATIC || source==SOURCE_STRINGCONST) {
        symbolAddress(e,source,id,scratch);return scratch;
    }
    return readValue(e,source,id,scratch);
}
static int operand(GraphEmitter *e,const Instruction *i,int pos,int scratch) {
    return readValue(e,i->value_Source[pos],i->value_Index[pos],scratch);
}
static int result(GraphEmitter *e,int id) {
    int reg=e->colors->physical[vertex(e,id)];return reg==GRAPH_SPILLED?$v1:reg;
}
static void finish(GraphEmitter *e,int id,int reg) {
    if(e->colors->physical[vertex(e,id)]==GRAPH_SPILLED)spillStore(e,id,reg);
}

static void frameLayout(GraphEmitter *e) {
    int n=e->live->registerLimit,maxArgs=0;
    e->objects=malloc((size_t)n*sizeof(int));
    e->spills=malloc((size_t)n*sizeof(int));
    e->phiSlots=malloc((size_t)n*sizeof(int));
    if(!e->objects || !e->spills || !e->phiSlots)graphError(e,"cannot allocate frame layout");
    for(int id=0;id<n;++id)e->objects[id]=e->spills[id]=e->phiSlots[id]=-1;
    for(int i=0;i<8;++i)e->saved[i]=-1;
    e->ra=-1;
    for(int b=0;b<e->func->basicBlocksSize;++b) {
        MidEndBasicBlock *block=e->func->basicBlocks[b]->midEndBlock;
        for(int j=0;j<block->instructionsSize;++j) {
            Instruction *i=block->instructions[j];
            if(i->opCode==LLVM__CALL && i->value_Source[1]==SOURCE_FUNCTION && i->valuesSize-2>maxArgs)
                maxArgs=i->valuesSize-2;
        }
    }
    /* Outgoing argument area at caller SP: same reverse-order stack ABI as
     * LRU; SP never moves around a call, so all spill offsets remain valid. */
    reserveBytes(e,4LL*maxArgs);
    for(int b=0;b<e->func->basicBlocksSize;++b) {
        MidEndBasicBlock *block=e->func->basicBlocks[b]->midEndBlock;
        for(int j=0;j<block->instructionsSize;++j) {
            Instruction *i=block->instructions[j];
            int id=i->value_Index[0];
            if(i->opCode==LLVM__ALLOCA) {
                if(id<0 || id>=n || i->type_Size[0]<=0 || e->objects[id]>=0)
                    graphError(e,"invalid alloca frame object");
                e->objects[id]=reserveBytes(e,4LL*i->type_Size[0]);
            } else if(i->opCode==LLVM__PHI) {
                if(id<0 || id>=n || e->phiSlots[id]>=0)graphError(e,"invalid Phi frame object");
                e->phiSlots[id]=reserveBytes(e,4);
            }
        }
    }
    uint32_t used=0;
    for(int v=0;v<e->graph->vertexCount;++v) {
        int reg=e->colors->physical[v];
        if(reg==GRAPH_SPILLED)e->spills[e->graph->virtualIds[v]]=reserveBytes(e,4);
        else used|=UINT32_C(1)<<reg;
    }
    if(!e->isMain) {
        for(int s=0;s<8;++s)if(used&(UINT32_C(1)<<($s0+s)))e->saved[s]=reserveBytes(e,4);
        e->ra=reserveBytes(e,4);
    }
    reserveBytes(e,(8-e->cursor%8)%8);
    e->func->frameSize=e->cursor;
    if((int64_t)e->cursor+4LL*e->func->funcAramsSize>INT_MAX)
        graphError(e,"incoming parameter offset exceeds supported size");
    compilerMetrics.graphSpilledValues+=e->colors->spillCount;
    compilerMetrics.graphColoredValues+=e->graph->vertexCount-e->colors->spillCount;
}
static void prologue(GraphEmitter *e) {
    e->stream=STREAM_HEAD;addOffset(e,$sp,$sp,-e->func->frameSize);
    if(!e->isMain) {
        memory(e,MIPS__SW,$ra,$sp,e->ra);
        for(int s=0;s<8;++s)if(e->saved[s]>=0) {
            memory(e,MIPS__SW,$s0+s,$sp,e->saved[s]);++compilerMetrics.graphCalleeSaveStores;
        }
    }
    for(int id=0;id<e->func->funcAramsSize;++id) {
        /* A dead argument can share the color of a live argument, so load
         * only those actually live at the entry point. */
        if(!e->live->blockCount || !livenessContains(e->live->blocks[0].in,id))continue;
        int rd=result(e,id);
        memory(e,MIPS__LW,rd,$sp,e->func->frameSize+4*(e->func->funcAramsSize-1-id));
        finish(e,id,rd);
    }
}
static void epilogue(GraphEmitter *e) {
    e->stream=STREAM_TAIL;char label[192];tailLabel(e,label);jump(e,MIPS__LABEL,label);
    if(e->isMain) {
        addOffset(e,$sp,$sp,e->func->frameSize);li(e,$v0,10);
        emit(e,MIPS__SYSCALL,-1,-1,-1,-1,-1,-1,NULL);
    } else {
        for(int s=7;s>=0;--s)if(e->saved[s]>=0) {
            memory(e,MIPS__LW,$s0+s,$sp,e->saved[s]);++compilerMetrics.graphCalleeSaveRestores;
        }
        memory(e,MIPS__LW,$ra,$sp,e->ra);addOffset(e,$sp,$sp,e->func->frameSize);
        emit(e,MIPS__JR,$ra,-1,-1,-1,-1,-1,NULL);
    }
}

static void arithmetic(GraphEmitter *e,Instruction *i) {
    int id=i->value_Index[0],rd=result(e,id),op=i->opCode;
    if(i->value_Source[1]==SOURCE_CONSTNUM && i->value_Source[2]==SOURCE_CONSTNUM) {
        int a=i->value_Index[1],b=i->value_Index[2];int32_t folded=0;
        if(op==LLVM__ADD)folded=(int32_t)((uint32_t)a+(uint32_t)b);
        else if(op==LLVM__SUB)folded=(int32_t)((uint32_t)a-(uint32_t)b);
        else if(op==LLVM__MUL)folded=(int32_t)((uint32_t)a*(uint32_t)b);
        else if(b)folded=(int32_t)(op==LLVM__DIV?(int64_t)a/b:(int64_t)a%b);
        if(op<=LLVM__MUL || b) {li(e,rd,folded);finish(e,id,rd);return;}
    }
    if((op==LLVM__ADD || op==LLVM__SUB) && i->value_Source[2]==SOURCE_CONSTNUM) {
        int a=operand(e,i,1,$t8);int64_t delta=i->value_Index[2];
        if(op==LLVM__SUB)delta=-delta;
        if(delta>=INT_MIN && delta<=INT_MAX) {
            addOffset(e,rd,a,(int)delta);finish(e,id,rd);return;
        }
    }
    if(op==LLVM__ADD && i->value_Source[1]==SOURCE_CONSTNUM) {
        int b=operand(e,i,2,$t8);addOffset(e,rd,b,i->value_Index[1]);finish(e,id,rd);return;
    }
    int a=operand(e,i,1,$t8),b=operand(e,i,2,$t9);
    if(op==LLVM__ADD || op==LLVM__SUB)rrr(e,op==LLVM__ADD?MIPS__ADDU:MIPS__SUBU,rd,a,b);
    else {
        emit(e,op==LLVM__MUL?MIPS__MULT:MIPS__DIV,a,b,-1,-1,-1,-1,NULL);
        emit(e,op==LLVM__REM?MIPS__MFHI:MIPS__MFLO,-1,-1,rd,-1,-1,-1,NULL);
    }
    finish(e,id,rd);
}
static void comparison(GraphEmitter *e,Instruction *i) {
    int op;
    switch(i->cond) {
        case LLVM__EQ:op=MIPS__SEQ;break;
        case LLVM__NE:op=MIPS__SNE;break;
        case LLVM__SLT:op=MIPS__SLT;break;
        case LLVM__SLE:op=MIPS__SLE;break;
        case LLVM__SGT:op=MIPS__SGT;break;
        case LLVM__SGE:op=MIPS__SGE;break;
        default:graphError(e,"unsupported integer comparison");
    }
    int id=i->value_Index[0],rd=result(e,id);
    int a=operand(e,i,1,$t8),b=operand(e,i,2,$t9);
    rrr(e,op,rd,a,b);finish(e,id,rd);
}
static void loadStore(GraphEmitter *e,Instruction *i) {
    int isLoad=i->opCode==LLVM__LOAD;
    int reg=isLoad?result(e,i->value_Index[0]):operand(e,i,0,$t8);
    int source=i->value_Source[1],id=i->value_Index[1];
    if(source==SOURCE_LOCAL && isObject(e,id))
        memory(e,isLoad?MIPS__LW:MIPS__SW,reg,$sp,e->objects[id]);
    else {
        int base=readAddress(e,source,id,$t9);memory(e,isLoad?MIPS__LW:MIPS__SW,reg,base,0);
    }
    if(isLoad)finish(e,i->value_Index[0],reg);
}
static void gep(GraphEmitter *e,Instruction *i) {
    int id=i->value_Index[0],rd=result(e,id);
    int base=readAddress(e,i->value_Source[1],i->value_Index[1],$t8),index;
    if(i->valuesSize==4) {
        if(i->value_Source[2]!=SOURCE_CONSTNUM || i->value_Index[2]!=0)
            graphError(e,"unsupported nonzero aggregate GEP index");
        index=3;
    } else if(i->valuesSize==3)index=2;
    else graphError(e,"unsupported GEP shape");
    int byteElement=i->value_Source[1]==SOURCE_STRINGCONST;
    if(i->value_Source[index]==SOURCE_CONSTNUM) {
        int delta=(int32_t)((uint32_t)i->value_Index[index]*(byteElement?1u:4u));
        addOffset(e,rd,base,delta);
    } else {
        int v=operand(e,i,index,$t9);
        if(!byteElement) {emit(e,MIPS__SLL,-1,v,$t9,-1,-1,2,NULL);v=$t9;}
        rrr(e,MIPS__ADDU,rd,base,v);
    }
    finish(e,id,rd);
}
static void call(GraphEmitter *e,Instruction *i) {
    if(i->value_Source[1]==SOURCE_DECLARE) {
        int code;
        switch(i->value_Index[1]) {
            case 0:code=5;break;case 1:code=1;break;
            case 2:code=11;break;case 3:code=4;break;
            default:graphError(e,"unknown library call");
        }
        if(code!=5) {
            int reg=code==4?readAddress(e,i->value_Source[2],i->value_Index[2],$t8):operand(e,i,2,$t8);
            moveReg(e,$a0,reg);
        }
        li(e,$v0,code);emit(e,MIPS__SYSCALL,-1,-1,-1,-1,-1,-1,NULL);
    } else if(i->value_Source[1]==SOURCE_FUNCTION) {
        int argc=i->valuesSize-2;
        for(int a=0;a<argc;++a) {
            int isPointer=i->type_Type[a+1]==LLVM__I32_PTR || i->type_Type[a+1]==LLVM__I8_PTR;
            int reg=isPointer?readAddress(e,i->value_Source[a+2],i->value_Index[a+2],$t8):operand(e,i,a+2,$t8);
            memory(e,MIPS__SW,reg,$sp,4*(argc-1-a));
        }
        char *name=valueToString(i,1);jump(e,MIPS__JAL,name+1);free(name);
        /* Values live through calls are in callee-saved registers or spill slots. */
    } else graphError(e,"unknown call target");
    if(i->type_Type[0]!=LLVM__VOID) {
        int id=i->value_Index[0],rd=result(e,id);
        moveReg(e,rd,$v0);finish(e,id,rd);
    }
}
static int phiMoves(GraphEmitter *e,Instruction *i,int label,int emitMoves) {
    if(optimizationLevel_midend<OPTIMIZATION_LEVEL_BASIC || i->modifier<=0)return 0;
    int n=i->valuesSize,stride=n==1?2:3,count=0;
    if(i->modifier>(128-n)/stride)graphError(e,"invalid Phi edge metadata");
    for(int k=0;k<i->modifier;++k) {
        int base=n+k*stride;
        if(n==3 && i->value_Index[base+2]!=label)continue;
        if(i->value_Source[base+1]==-1)continue;
        ++count;if(!emitMoves)continue;
        int dst=i->value_Index[base];
        if(dst<0 || dst>=e->live->registerLimit || e->phiSlots[dst]<0)graphError(e,"missing Phi transfer slot");
        int reg=operand(e,i,base+1,$t8);
        /* Separate transfer slots preserve parallel-copy semantics even when
         * a source is a spilled Phi from the preceding iteration. */
        memory(e,MIPS__SW,reg,$sp,e->phiSlots[dst]);++compilerMetrics.graphPhiStores;
    }
    return count;
}
static void branch(GraphEmitter *e,Instruction *i) {
    char yes[192],no[192],edge[192];
    if(i->valuesSize==1 || i->value_Source[0]==SOURCE_CONSTNUM) {
        int target=i->valuesSize==1?i->value_Index[0]:i->value_Index[i->value_Index[0]?1:2];
        phiMoves(e,i,target,1);blockLabel(e,yes,target);jump(e,MIPS__J,yes);return;
    }
    int y=i->value_Index[1],n=i->value_Index[2],cond=operand(e,i,0,$t8);
    blockLabel(e,yes,y);blockLabel(e,no,n);
    int needsEdge=phiMoves(e,i,n,0)>0;
    if(needsEdge)snprintf(edge,sizeof(edge),"%s_graph_edge_%d",e->func->funcName,e->blockIndex);
    emit(e,MIPS__BEQ,cond,$zero,-1,-1,-1,-1,needsEdge?edge:no);
    phiMoves(e,i,y,1);jump(e,MIPS__J,yes);
    if(needsEdge) {jump(e,MIPS__LABEL,edge);phiMoves(e,i,n,1);jump(e,MIPS__J,no);}
}
static void lower(GraphEmitter *e,Instruction *i) {
    switch(i->opCode) {
        case LLVM__ADD:case LLVM__SUB:case LLVM__MUL:case LLVM__DIV:case LLVM__REM:arithmetic(e,i);break;
        case LLVM__ICMP:comparison(e,i);break;
        case LLVM__CALL:call(e,i);break;
        case LLVM__LOAD:case LLVM__STORE:loadStore(e,i);break;
        case LLVM__GETELEMENTPTR:gep(e,i);break;
        case LLVM__BR:branch(e,i);break;
        case LLVM__RET:{
            if(i->valuesSize)moveReg(e,$v0,operand(e,i,0,$t8));
            char label[192];tailLabel(e,label);jump(e,MIPS__J,label);break;
        }
        case LLVM__ZEXT:{
            int id=i->value_Index[0],rd=result(e,id);
            moveReg(e,rd,operand(e,i,1,$t8));finish(e,id,rd);break;
        }
        case LLVM__PHI:{
            int id=i->value_Index[0],rd=result(e,id);
            if(e->phiSlots[id]<0)graphError(e,"missing Phi load slot");
            memory(e,MIPS__LW,rd,$sp,e->phiSlots[id]);++compilerMetrics.graphPhiLoads;finish(e,id,rd);break;
        }
        case LLVM__LABEL:case LLVM__ALLOCA:break;
        default:graphError(e,"unsupported IR opcode");
    }
}
void graphMIPSGenerate(void) {
    for(int f=0;f<mipsMoudle->Text->mipsFuncsSize;++f) {
        MIPSFunc *func=mipsMoudle->Text->mipsFuncs[f];
        LiveFunction *live=analyzeLiveness(func,optimizationLevel_midend>=OPTIMIZATION_LEVEL_BASIC);
        if(!live)exit(COMPILE_INTERNAL_ERROR);
        InterferenceGraph *g=buildInterferenceGraph(func,live);
        GraphColoring *c=g?colorInterferenceGraph(g,GRAPH_DEFAULT_PALETTE):NULL;
        if(!c){fprintf(stderr,"compiler: graph allocation failed in %s\n",func->funcName);exit(COMPILE_INTERNAL_ERROR);}
        GraphEmitter e={0};e.func=func;e.live=live;e.graph=g;e.colors=c;e.isMain=!strcmp(func->funcName,"main");
        frameLayout(&e);
        free(func->funcHead);free(func->funcTail);
        func->funcHead=func->funcTail=NULL;func->funcHeadSize=func->funcTailSize=0;
        prologue(&e);e.stream=STREAM_BLOCK;
        for(int b=0;b<func->basicBlocksSize;++b) {
            e.block=func->basicBlocks[b];e.blockIndex=b;MidEndBasicBlock *ir=e.block->midEndBlock;
            char label[192];blockLabel(&e,label,ir->labelNum);jump(&e,MIPS__LABEL,label);
            for(int j=0;j<ir->instructionsSize;++j)lower(&e,ir->instructions[j]);
        }
        epilogue(&e);
        free(e.objects);free(e.spills);free(e.phiSlots);
        freeGraphColoring(c);freeInterferenceGraph(g);freeLiveness(live);
    }
}
