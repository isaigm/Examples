#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#define  MEM_SIZE 30000

typedef struct cpu_t
{
    bool    jump_right;
    bool    jump_left;
    int     ptr;
    uint8_t *ram;
} cpu_t;

cpu_t create_cpu()
{
    cpu_t cpu;
    cpu.ptr        = 0;
    cpu.jump_right = false;
    cpu.jump_left  = false;
    uint8_t *ram   = malloc(sizeof(uint8_t) * MEM_SIZE);
    memset(ram, 0, MEM_SIZE);
    cpu.ram = ram;
    return cpu;
}

void deallocate_cpu(cpu_t cpu){
    if (cpu.ram != NULL){
        free(cpu.ram);
    }
}

void exec_instruction(cpu_t *cpu, char opcode){
    uint8_t byte    = 0x00;
    cpu->jump_right = false;
    cpu->jump_left  = false;
    switch (opcode){
        case '>':
            cpu->ptr++;
            break;
        case '<':
            cpu->ptr--;
            break;
        case '+':
            cpu->ram[cpu->ptr]++;
            break;
        case '-':
            cpu->ram[cpu->ptr]--;
            break;
        case '.':
            printf("%c", cpu->ram[cpu->ptr]);
            break;
        case ',':
            int ch = getchar();
            cpu->ram[cpu->ptr] = (ch == EOF) ? 0 : (uint8_t) ch;
            break;
        case '[':
            if (cpu->ram[cpu->ptr] == 0) cpu->jump_right = true;
            break;
        case ']':
            if (cpu->ram[cpu->ptr] != 0) cpu->jump_left  = true;
            break;
        default:
            break;
    }
}

void exec_program(cpu_t *cpu, const char *program, int len){
    int pc = 0;
    int brackets = 0;
    while (pc < len)
    {
        char opcode = program[pc];
        exec_instruction(cpu, opcode);
        if (cpu->jump_left){
            brackets = -1;
            pc--;
            while (brackets != 0)
            {
                if (program[pc] == '[') brackets++;
                else if (program[pc] == ']') brackets--;
                pc--;
            }
            pc += 2;
        }
        else if (cpu->jump_right) {
            brackets = 1;
            pc++;
            while (brackets > 0) {
                if (program[pc] == '[') brackets++;
                else if (program[pc] == ']') brackets--;
                pc++;
            }
        }
        else {
            pc++;
        }
    }
}

bool is_balanced(const char *program, int len)
{
    int brackets = 0;
    for (int i = 0; i < len; i++){
        if (program[i] == '[') brackets++;
        else if (program[i] == ']') brackets--;
        if (brackets < 0) return false;
    }
    return brackets == 0;
}

int main()
{
    char program[] =
    "++++++++[>+>++++<<-]>++>>+<[-[>>+<<-]+>>]>+["
    "-<<<["
    "->[+[-]+>++>>>-<<]<[<]>>++++++[<<+++++>>-]+<<++.[-]<<"
    "]>.>+[>>]>+"
    "]";

    int len = sizeof(program) / sizeof(char) - 1;
    if (is_balanced(program, len)) {
        cpu_t cpu = create_cpu();
        exec_program(&cpu, program, len);
        deallocate_cpu(cpu);
    }
    return 0;
}
