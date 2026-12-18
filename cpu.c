#include "cpu_common.h"

/* 每个阶段通过 CPU 结构体中的暂存值传递数据。请补全以下六个阶段。 */
void fetch(CPU *cpu)
{
    uint64_t byte0 = read_mem(cpu, cpu->pc, 1);
    cpu->valP = cpu->pc + 1;
    cpu->rA = cpu->rB = RNONE, cpu->valC = 0;
    
    if (cpu->stat != AOK) return;
    cpu->icode = (int)(byte0 >> 4);
    cpu->ifun = (int)(byte0 & 15);

    if (cpu->icode > 0xb) {cpu->stat = INS; return;}
    
    if (cpu->icode == I_RRMOVQ || cpu->icode == I_IRMOVQ || cpu->icode == I_RMMOVQ || cpu->icode == I_MRMOVQ || cpu->icode == I_ALU || cpu->icode == I_PUSHQ || cpu->icode == I_POPQ)
    {
        uint64_t byte1 = read_mem(cpu, cpu->valP, 1);
        cpu->valP += 1;
        if (cpu->stat != AOK) return;

        cpu->rA = (int)(byte1 >> 4);
        cpu->rB = (int)(byte1 & 15);
    }

    if (cpu->icode == I_IRMOVQ || cpu->icode == I_RMMOVQ || cpu->icode == I_MRMOVQ || cpu->icode == I_JMP || cpu->icode == I_CALL)
    {
        uint64_t qword = read_mem(cpu, cpu->valP, 8);
        cpu->valP += 8;
        if (cpu->stat != AOK) return;
        
        cpu->valC = qword;
    }

    switch (cpu->icode)
    {
    case I_RRMOVQ: case I_JMP:
        cpu->stat = 0 <= cpu->ifun && cpu->ifun <= 6 ? cpu->stat : INS;
        break;
    case I_ALU:
        cpu->stat = 0 <= cpu->ifun && cpu->ifun <= 3 ? cpu->stat : INS;
        break;
    default:
        cpu->stat = cpu->ifun == 0 ? cpu->stat : INS;
        break;
    }
    if (cpu->stat != AOK) return;

    switch (cpu->icode)
    {
    case I_RRMOVQ: case I_RMMOVQ: case I_MRMOVQ: case I_ALU:
        cpu->stat = cpu->rA != RNONE && cpu->rB != RNONE ? cpu->stat : INS;
        break;
    case I_PUSHQ: case I_POPQ:
        cpu->stat = cpu->rA != RNONE && cpu->rB == RNONE ? cpu->stat : INS;
        break;
    case I_IRMOVQ:
        cpu->stat = cpu->rA == RNONE && cpu->rB != RNONE ? cpu->stat : INS;
        break;
    }
    if (cpu->stat != AOK) return;

    if (cpu->icode == I_HALT) cpu->stat = HLT;
}

void decode(CPU *cpu)
{
    cpu->reg[RNONE] = 0, cpu->valA = 0, cpu->valB = 0;
    
    switch (cpu->icode)
    {
    case I_RRMOVQ:
        cpu->valA = cpu->reg[cpu->rA];
        break;
     case I_MRMOVQ:
        cpu->valB = cpu->reg[cpu->rB];
        break;
    case I_RMMOVQ: case I_ALU:
        cpu->valA = cpu->reg[cpu->rA];
        cpu->valB = cpu->reg[cpu->rB];
        break;
    case I_PUSHQ:
        cpu->valA = cpu->reg[cpu->rA];
        cpu->valB = cpu->reg[RSP];
        break;
    case I_POPQ: case I_RET:
        cpu->valA = cpu->valB = cpu->reg[RSP];
        break;
    case I_CALL:
        cpu->valB = cpu->reg[RSP];
        break;
    }
}

void execute(CPU *cpu)
{
    cpu->valE = 0, cpu->cnd = 0;
    
    switch (cpu->icode)
    {
    case I_RRMOVQ:
        cpu->valE = cpu->valA;
        cpu->cnd = check_cond(cpu, cpu->ifun);
        break;
    case I_IRMOVQ:
        cpu->valE = cpu->valC;
        break;
    case I_RMMOVQ: case I_MRMOVQ:
        cpu->valE = cpu->valB + cpu->valC;
        break;
    case I_ALU:
        switch (cpu->ifun)
        {
        case 0: cpu->valE = cpu->valB + cpu->valA; break;
        case 1: cpu->valE = cpu->valB - cpu->valA; break;
        case 2: cpu->valE = cpu->valB & cpu->valA; break;
        case 3: cpu->valE = cpu->valB ^ cpu->valA; break;
        }
        int signA = (int64_t)cpu->valA < 0, signB = (int64_t)cpu->valB < 0, signE = (int64_t)cpu->valE < 0;
        cpu->zf = cpu->valE == 0;
        cpu->sf = signE;
        if (cpu->ifun == 0)
            cpu->of = (signA == signB) && (signE != signA);
        else if (cpu->ifun == 1)
            cpu->of = (signA != signB) && (signE != signB);
        else
            cpu->of = 0;
        break;
    case I_JMP:
        cpu->cnd = check_cond(cpu, cpu->ifun);
        break;
    case I_CALL: case I_PUSHQ:
        cpu->valE = cpu->valB - 8;
        break;
    case I_RET: case I_POPQ:
        cpu->valE = cpu->valB + 8;
        break;
    }
}

void memory_stage(CPU *cpu)
{
    cpu->valM = 0;

    switch (cpu->icode)
    {
    case I_RMMOVQ:
        write_mem(cpu, cpu->valE, 8, cpu->valA);
        break;
    case I_MRMOVQ:
        cpu->valM = read_mem(cpu, cpu->valE, 8);
        break;
    case I_CALL:
        write_mem(cpu, cpu->valE, 8, cpu->valP);
        break;
    case I_RET:
        cpu->valM = read_mem(cpu, cpu->valA, 8);
        break;
    case I_PUSHQ:
        write_mem(cpu, cpu->valE, 8, cpu->valA);
        break;
    case I_POPQ:
        cpu->valM = read_mem(cpu, cpu->valA, 8);
        break;
    }
}

void write_back(CPU *cpu)
{
    switch (cpu->icode)
    {
    case I_RRMOVQ:
        if (cpu->cnd) cpu->reg[cpu->rB] = cpu->valA;
        break;
    case I_IRMOVQ:
        cpu->reg[cpu->rB] = cpu->valC;
        break;
    case I_MRMOVQ:
        cpu->reg[cpu->rA] = cpu->valM;
        break;
    case I_ALU:
        cpu->reg[cpu->rB] = cpu->valE;
        break;
    case I_CALL: case I_RET: case I_PUSHQ:
        cpu->reg[RSP] = cpu->valE;
        break;
    case I_POPQ:
        cpu->reg[RSP] = cpu->valE;
        cpu->reg[cpu->rA] = cpu->valM;
        break;
    }
    
    cpu->reg[RNONE] = 0;
}

void update_pc(CPU *cpu)
{
    switch (cpu->icode)
    {
    case I_JMP:
        cpu->pc = cpu->cnd ? cpu->valC : cpu->valP;
        break;
    case I_CALL:
        cpu->pc = cpu->valC;
        break;
    case I_RET:
        cpu->pc = cpu->valM;
        break;
    default:
        cpu->pc = cpu->valP;
        break;
    }
}
