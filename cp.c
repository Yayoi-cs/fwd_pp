#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#define COLOR_RESET "\033[0m"
#define COLOR_CYAN "\033[0;36m"
#define COLOR_GREEN "\033[0;32m"
#define COLOR_RED "\033[0;31m"
#define COLOR_YELLOW "\033[0;33m"
#define COLOR_MAGENTA "\033[0;35m"

#define info(fmt, ...) printf(COLOR_CYAN "[*] " fmt COLOR_RESET "\n", ##__VA_ARGS__)
#define success(fmt, ...) printf(COLOR_GREEN "[*] " fmt COLOR_RESET "\n", ##__VA_ARGS__)
#define error(fmt, ...) printf(COLOR_RED "[-] " fmt COLOR_RESET "\n", ##__VA_ARGS__)

#define OP(i) (((i) >> 12) & 0xf)
#define RS(i) (((i) >> 8) & 0xf)
#define RT(i) (((i) >> 4) & 0xf)
#define RD(i) ((i) & 0xf)

#define MAX_MEM 100
#define MAX_CYCLES 50

enum { LOAD=1, STORE=2, ADD=3, SUB=4, MUL=5, DIV=6, HALT=15 };

struct {
    int valid;
    uint16_t instr;
    int pc;
} ifid;

struct {
    int valid;
    int op, rs, rt, rd, type;
    int rs_val, rt_val;
} idex;

struct {
    int valid;
    int op, rd, rt, type;
    int result, rt_val;
} exmem;

struct {
    int valid;
    int op, rd, rt, type;
    int data;
} memwb;

uint16_t mem[MAX_MEM];
int regs[16];
int pc = 0, cycles = 0, prog_size = 0, halt = 0;

int fwd_rs, fwd_rt, fwd_rs_val, fwd_rt_val;

struct { char *name; int code, type; } ops[] = {
    {"ADD", ADD, 0}, {"SUB", SUB, 0}, {"MUL", MUL, 0}, {"DIV", DIV, 0},
    {"LOAD", LOAD, 1}, {"STORE", STORE, 1}, {"HALT", HALT, 2}, {0,0,0}
};

char *trim(char *s) {
    while (*s == ' ' || *s == '\t') s++;
    char *e = s + strlen(s) - 1;
    while (e > s && (*e == ' ' || *e == '\t' || *e == '\n')) e--;
    e[1] = 0;
    return s;
}

int parse_reg(char *s) {
    return (s[0] == 'R' && s[1] >= '0' && s[1] <= '9') ? s[1] - '0' : -1;
}

int parse_addr(char *s, int *reg, int *imm) {
    char *p = strchr(s, '(');
    if (p) {
        *p = 0;
        *imm = atoi(s);
        *reg = parse_reg(p + 1);
        return *reg >= 0;
    }
    *imm = atoi(s);
    *reg = 0;
    return 1;
}

uint16_t assemble(char *line) {
    char buf[256];
    strcpy(buf, line);

    char *p = strchr(buf, '#');
    if (p) *p = 0;

    char *tok = strtok(trim(buf), " ,\t");
    if (!tok) return 0xFFFF;

    for (int i = 0; tok[i]; i++) tok[i] = toupper(tok[i]);

    int op_code = -1, op_type = -1;
    for (int i = 0; ops[i].name; i++) {
        if (!strcmp(tok, ops[i].name)) {
            op_code = ops[i].code;
            op_type = ops[i].type;
            break;
        }
    }
    if (op_code < 0) return 0;

    uint16_t instr = op_code << 12;

    if (op_type == 0) {
        int rd = parse_reg(strtok(0, " ,\t"));
        int rs = parse_reg(strtok(0, " ,\t"));
        int rt = parse_reg(strtok(0, " ,\t"));
        if (rd < 0 || rs < 0 || rt < 0) return 0;
        instr |= (rs << 8) | (rt << 4) | rd;
    } else if (op_type == 1) {
        int rt = parse_reg(strtok(0, " ,\t"));
        if (rt < 0) return 0;
        int rs, imm;
        if (!parse_addr(strtok(0, " ,\t"), &rs, &imm)) return 0;
        instr |= (rs << 8) | (rt << 4) | (imm & 0xf);
    }

    info("ASM: %s -> 0x%04X", line, instr);
    return instr;
}

void asmer() {
    char line[256];
    int addr = 0;

    while (1) {
        printf("asm[%02d]> ", addr);
        fgets(line, sizeof(line), stdin);

        char *s = trim(line);
        for (int i = 0; s[i]; i++) s[i] = toupper(s[i]);

        if (!strcmp(s, "RUN")) {
            prog_size = addr;
            return;
        }

        uint16_t instr = assemble(line);
        if (instr != 0xFFFF && instr != 0) {
            mem[addr++] = instr;
        }
    }
}

void dofwd() {
    fwd_rs = fwd_rt = 0;
    if (!idex.valid) return;

    if (exmem.valid) {
        int dest = (exmem.type == 0) ? exmem.rd : exmem.rt;
        if (dest > 0) {
            if (dest == idex.rs) {
                fwd_rs = 1;
                fwd_rs_val = exmem.result;
                success("Fwd: EX/MEM -> EX (RS=%d)", idex.rs);
            }
            if (dest == idex.rt && idex.type == 0) {
                fwd_rt = 1;
                fwd_rt_val = exmem.result;
                success("Fwd: EX/MEM -> EX (RT=%d)", idex.rt);
            }
        }
    }

    if (memwb.valid && !fwd_rs) {
        int dest = (memwb.type == 0) ? memwb.rd : memwb.rt;
        if (dest > 0 && dest == idex.rs) {
            fwd_rs = 2;
            fwd_rs_val = memwb.data;
            success("Fwd: MEM/WB -> EX (RS=%d)", idex.rs);
        }
    }
    if (memwb.valid && !fwd_rt && idex.type == 0) {
        int dest = (memwb.type == 0) ? memwb.rd : memwb.rt;
        if (dest > 0 && dest == idex.rt) {
            fwd_rt = 2;
            fwd_rt_val = memwb.data;
            success("Fwd: MEM/WB -> EX (RT=%d)", idex.rt);
        }
    }
}

void IF() {
    if (pc >= prog_size || halt) {
        ifid.valid = 0;
        return;
    }
    ifid.instr = mem[pc];
    ifid.pc = pc++;
    ifid.valid = 1;
    info("IF: PC=%d, I=0x%04x", ifid.pc, ifid.instr);
}

void ID() {
    if (!ifid.valid) {
        idex.valid = 0;
        return;
    }

    idex.op = OP(ifid.instr);
    idex.rs = RS(ifid.instr);
    idex.rt = RT(ifid.instr);
    idex.rd = RD(ifid.instr);
    idex.type = (idex.op > 2) ? 0 : 1;

    if (idex.op == HALT) {
        halt = 1;
        idex.valid = 0;
        return;
    }

    idex.rs_val = regs[idex.rs];
    idex.rt_val = regs[idex.rt];
    idex.valid = 1;
    info("ID: OP=%d, RS=%d(%d), RT=%d(%d)", idex.op, idex.rs, idex.rs_val, idex.rt, idex.rt_val);
}

void EX() {
    if (!idex.valid) {
        exmem.valid = 0;
        return;
    }

    int rs_val = fwd_rs ? fwd_rs_val : idex.rs_val;
    int rt_val = fwd_rt ? fwd_rt_val : idex.rt_val;
    int result = 0;

    if (idex.type == 0) {
        switch (idex.op) {
            case ADD: result = rs_val + rt_val; break;
            case SUB: result = rs_val - rt_val; break;
            case MUL: result = rs_val * rt_val; break;
            case DIV: result = rt_val ? rs_val / rt_val : 0; break;
        }
    } else {
        result = idex.rd + rs_val;
    }

    exmem.op = idex.op;
    exmem.rd = idex.rd;
    exmem.rt = idex.rt;
    exmem.type = idex.type;
    exmem.result = result;
    exmem.rt_val = rt_val;
    exmem.valid = 1;
    info("EX: ALU=%d", result);
}

void MEM() {
    if (!exmem.valid) {
        memwb.valid = 0;
        return;
    }

    int data = exmem.result;
    if (exmem.op == LOAD) {
        data = mem[exmem.result];
        info("MEM: LD mem[%d]=%d", exmem.result, data);
    } else if (exmem.op == STORE) {
        mem[exmem.result] = exmem.rt_val;
        info("MEM: ST mem[%d]=%d", exmem.result, exmem.rt_val);
    }

    memwb.op = exmem.op;
    memwb.rd = exmem.rd;
    memwb.rt = exmem.rt;
    memwb.type = exmem.type;
    memwb.data = data;
    memwb.valid = 1;
}

void WB() {
    if (!memwb.valid || memwb.op == STORE) return;

    int dest = (memwb.type == 0) ? memwb.rd : memwb.rt;
    if (dest > 0) {
        regs[dest] = memwb.data;
        info("WB: R%d=%d", dest, memwb.data);
    }
}

void print_state() {
    printf(COLOR_MAGENTA "[Cycle %d @ PC: %d]" COLOR_RESET "\n", cycles, pc);
    printf("Regs: ");
    for (int i = 0; i < 8; i++) printf("R%d=%d ", i, regs[i]);
    puts("");
}

void run() {
    while (cycles < MAX_CYCLES && !halt) {
        print_state();

        WB();
        MEM();
        dofwd();
        EX();
        ID();
        IF();

        cycles++;

        if (!ifid.valid && !idex.valid && !exmem.valid && !memwb.valid) break;
    }
    print_state();
}

int main() {
    memset(mem, 0, sizeof(mem));
    memset(regs, 0, sizeof(regs));

    asmer();
    run();
    return 0;
}
