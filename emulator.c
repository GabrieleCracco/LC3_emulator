#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

#define DEBUGGING

// Registri
#define R0 0
#define R1 1
#define R2 2
#define R3 3
#define R4 4
#define R5 5
#define R6 6
#define R7 7

#define RPC 8       // Program Counter
#define RCND 9      // Conditional Register

#define TOTR 10     // Number of registers

uint16_t PC_START = 0x3000;
uint16_t running = 1;

// La memoria avra' dimensione UINT16_MAX+1 (2^16+1) perche'
// quello e' il massimo numero di celle di memoria che possiamo
// identificare con indirizzi a 16 bit (la cui lunghezza e' 
// dettata proprio dall'architettura del calcolatore)
uint16_t mem[UINT16_MAX+1] = {0};

// Inizializziamo i registri del calcolatore
uint16_t reg[TOTR] = {0};

void printregisters() {
    for (int i = 0; i < TOTR; i++) {
        printf(" R%d: 0x%04x\n", i, reg[i]);
    } 
    printf("\n");
}

// Per lettura e scrittura in memoria
uint16_t mr(uint16_t address) { return mem[address];  }
void mw(uint16_t address, uint16_t val) { mem[address] = val; }

// Per estrarre l'OpCode da un'istruzione
uint16_t opc(uint16_t instruction) { return (instruction>>12); }

// Per implementare la funzionalita' dell'RCND, creiamo una
// funzione che verra' eseguita alla fine di ogni operazione
// di cui vogliamo tener traccia del risultato e che aggiornera'
// il registro:

// 1<<0 (001) per risultato positivo
// 1<<1 (010) per risultato zero
// 1<<2 (100) per risultato negativo

void uf(uint16_t reg_n) {
    if (reg[reg_n] == 0)
        reg[RCND] = 1<<1;
    else if (reg[reg_n]>>15)    // Un numero negativo avra' l'ultimo bit pari a 1
        reg[RCND] = 1<<2;
    else
        reg[RCND] = 1<<0;
}

// L'istruzione ADD si presenta nelle forme

// 0001 xxx xxx 0 00 xxx
// opc  DR1 SR1 f   SR2
// dove l'operazione intesa e'
// DR1 = SR1 + SR2

// 0001 xxx xxx 1 xxxxx
// opc  DR1 SR1 f IMM5
// dove l'operazione intesa e'
// DR1 = SR1 + IMM5
// con IMM5 una costante a 5 bit

void add(uint16_t instruction) {
    // Estraiamo dall'istruzione i valori dei primi due registri
    uint16_t DR1 = ((instruction >> 9) & 0x7);
    uint16_t SR1 = ((instruction >> 6) & 0x7);
    // Verifichiamo quale delle due varianti di ADD dobbiamo effettuare
    if ((instruction>>5) & 0x1) {
        uint16_t IMM5 = (instruction & 0x1F);
        if ((IMM5 >> 4) & 0x1) {                // Conversione di IMM5 da 5 a 16 bit
            IMM5 = ((0xFFFF << 5) | IMM5);
        }
        reg[DR1] = reg[SR1] + IMM5;
    }
    else {
        uint16_t SR2 = (instruction & 0x7);
        reg[DR1] = reg[SR1] + reg[SR2];
    }
    uf(DR1);        // Salviamo l'esito nel registro di flag
}

// L'istruzione AND ha lo stesso funzionamento di ADD, ma con 
// l'operatore logico

void and(uint16_t instruction) {
    // Estraiamo dall'istruzione i valori dei primi due registri
    uint16_t DR1 = ((instruction >> 9) & 0x7);
    uint16_t SR1 = ((instruction >> 6) & 0x7);
    // Verifichiamo quale delle due varianti di ADD dobbiamo effettuare
    if ((instruction>>5) & 0x1) {
        uint16_t IMM5 = (instruction & 0x1F);
        if ((IMM5 >> 4) & 0x1) {                // Conversione di IMM5 da 5 a 16 bit
            IMM5 = ((0xFFFF << 5) | IMM5);
        }
        reg[DR1] = reg[SR1] & IMM5;
    }
    else {
        uint16_t SR2 = (instruction & 0x7);
        reg[DR1] = reg[SR1] & reg[SR2];
    }
    uf(DR1);        // Salviamo l'esito nel registro di flag
}

// L'istruzione LD ha la funzione di caricare un dato dalla 
// memoria in un registro DR1; la posizione in memoria del
// dato e' determinato da un offset del RPC

// 0010 xxx xxxxxxxxx
// opc  DR1  OFFSET9

void ld(uint16_t instruction) {
    uint16_t DR1 = ((instruction >> 9) & 0x7);
    uint16_t OFFSET9 = (instruction & 0x1FF);

    reg[DR1] = mr(reg[RPC] + OFFSET9);
    uf(DR1);
}

// L'istruzione LDI ha la stessa funzione di LD, ma l'offset
// riporta a una cella contenente l'indirizzo in memoria del
// dato

void ldi(uint16_t instruction) {
    uint16_t DR1 = ((instruction >> 9) & 0x7);
    uint16_t OFFSET9 = (instruction & 0x1FF);

    reg[DR1] = mr(mr(reg[RPC] + OFFSET9));
    uf(DR1);
}

// L'istruzione LDR ha la stessa funzione di LD, ma l'offset
// viene applicato all'indirizzo contenuto nel registro BASER

// 0110 xxx xxx   xxxxxx
// opc  DR1 BASER OFFSET6

void ldr(uint16_t instruction) {
    uint16_t DR1 = ((instruction >> 9) & 0x7);
    uint16_t BASER = ((instruction >> 6) & 0x7);
    uint16_t OFFSET6 = (instruction & 0x3F);

    reg[DR1] = mr(reg[BASER] + OFFSET6);
    uf(DR1);
}

// L'istruzione LEA ha la stessa funzione di LD, ma quello che 
// viene salvato in memoria non e' il valore contenuto dall'
// indirizzo calcolato, ma l'indirizzo stesso

void lea(uint16_t instruction) {
    uint16_t DR1 = ((instruction >> 9) & 0x7);
    uint16_t OFFSET9 = (instruction & 0x1FF);

    reg[DR1] = reg[RPC] + OFFSET9;
    uf(DR1);
}

// L'istruzione NOT effettua un'operazione di complemento all'
// operando contenuto nel registro SR1

// 1001 xxx xxx 111111
// opc  DR1 SR1

void not(uint16_t instruction) {
    uint16_t DR1 = ((instruction >> 9) & 0x7);
    uint16_t SR1 = ((instruction >> 6) & 0x7);
    
    reg[DR1] =~ reg[SR1];
    uf(DR1);
}

// L'istruzione ST ha lo scopo di salvare il valore contenuto
// in un registro in una determinata locazione di memoria, calcolata
// grazie a un offset del program counter

// 0011 xxx xxxxxxxxx
// opc  SR1  OFFSET9

void st(uint16_t instruction) {
    uint16_t SR1 = ((instruction >> 9) & 0x7);
    uint16_t OFFSET9 = (instruction & 0x1FF);

    mw(reg[RPC] + OFFSET9, reg[SR1]);
}

// L'istruzione STI ha lo stesso funzionamento di ST, ma 
// l'offset permette di ottenere la cella contenente
// l'indirizzo nel quale salvare il contenuto del registro SR1

void sti(uint16_t instruction) {
    uint16_t SR1 = ((instruction >> 9) & 0x7);
    uint16_t OFFSET9 = (instruction & 0x1FF);

    mw(mr(reg[RPC] + OFFSET9), reg[SR1]);
}

// L'istruzione STR ha lo stesso funzionamento di STR, ma
// l'offset viene applicato a partire dall'indirizzo contenuto 
// dal registro BASER

void str(uint16_t instruction) {
    uint16_t SR1 = ((instruction >> 9) & 0x7);
    uint16_t BASER = ((instruction >> 6) & 0x7);
    uint16_t OFFSET6 = (instruction & 0x3F);

    mw(reg[BASER] + OFFSET6, SR1);
}

// L'istruzione JMP permette di far passare il RPC direttamente
// a un valore contenuto nel registro BASER

// 1100 000 xxx   000000
// opc      BASER

void jmp(uint16_t instruction) {
    uint16_t BASER = ((instruction >> 6) & 0x7);

    reg[RPC] = reg[BASER];
}

// L'istruzione JSR permette di implementare subroutine; puo'
// essere eseguito in due modalita' differenti:

// JSR, ovvero il salto viene calcolato incrementando al RPC
// l'offset
// 0100 1 xxxxxxxxxxx
// opc  f  OFFSET11

// JSRR, ovvero il salto avviene all'indirizzo contenuto da BASER
// 0100 0 00 xxx   000000
// opc  f    BASER

void jsr(uint16_t instruction) {
    reg[R7] = reg[RPC];     // Salviamo il valore di RPC nel registro R7 (utilizzato come stack)

    if ((instruction >> 11) & 0x1) {
        uint16_t OFFSET11 = (instruction & 0xB);
        reg[RPC] = reg[RPC] + OFFSET11;
    }
    else {
        uint16_t BASER = ((instruction >> 6) & 0x7);
        reg[RPC] = reg[BASER];
    }
}

// L'istruzione BR consiste in un salto condizionale, determinato
// dai valori di NZP dell'istruzione e del registro RCND

// 0000 xxx xxxxxxxxx
// opc  NZP  OFFSET9

void br(uint16_t instruction) { 
    uint16_t NZP = ((instruction >> 9) & 0x7);
    uint16_t OFFSET = (instruction & 0x1FF);

    if (NZP & reg[RCND]) {
        reg[RPC] = reg[RPC] + OFFSET;
    }
}

// L'istruzione TRAP consiste in una serie di sotto istruzioni
// che permettono la comunicazione con lo stdin e stdout di
// un device (in questo caso la nostra tastiera e il nostro 
// terminale). La sua truttura base sara'
// 1111 0000 xxxxxxxx
// opc       trapvect
// dove trapvect e' un indice in un secondo set di istruzioni

// Trap Vect 0x20 scrive in R0 un carattere preso da tastiera

void tgetc() { reg[R0] = getchar(); }

// Trap Vect 0x21 stampa a terminale un carattere preso da R0

void tout() { printf("%c", (char) reg[R0]); }

// Trap Vect 0x22 stampa a terminale tutti i caratteri dall'
// indirizzo contenuto in R0, incrementando progressivamente 
// e fino a un carattere terminatore 0x0000

void tputs() {
    uint16_t OFFSET = 0;
    while(mr(reg[R0] + OFFSET))
        printf("%c", (char) mr(reg[R0] + OFFSET++));
    printf("\n");
}

// Trap Vect 0x23 scrive in R0 un carattere preso da tastiera
// e successivamente lo stampa a terminale

void tin() { tgetc(); tout(); }

// Trap Vect 0x24 come 0x22, ma ogni locazione di memoria
// contiene due caratteri, contenuti nel seguente ordine
// | x...x x...x |
// |   1     0   |
// | x...x x...x |
// |   3     2   |
// | x...x x...x |
// |   5     4   |

uint16_t getsplitchar(uint16_t OFFSET) {
    return (mr(reg[R0] + ((int) OFFSET/2)) >> ((OFFSET%2)*8)) & 0xFF;
}

void tputsp() {
    uint16_t OFFSET = 0;
    while(getsplitchar(OFFSET))
        printf("%c", (char) getsplitchar(OFFSET++));
    printf("\n");
}

// Trap Vect 0x25 interrompe la macchina virtuale

void thalt() { running = 0; }

// Trap Vect 0x26 scrive in R0 un numero preso da tastiera

void tinu16() { scanf("%hu", &reg[R0]); }

// Trap Vect 0x27 stampa a terminale un numero preso da R0

void toutu16() { printf("%hu\n", reg[R0]); }

void trap(uint16_t instruction) {
    switch ((instruction & 0xFF)-0x20) {
        case 0:
            #ifdef DEBUGGING
            printf("tgetc\n");
            #endif
            tgetc();
        break;
        case 1:
            #ifdef DEBUGGING
            printf("tout\n");
            #endif
            tout();
        break;
        case 2:
            #ifdef DEBUGGING
            printf("tputs\n");
            #endif
            tputs();
        break;
        case 3:
            #ifdef DEBUGGING
            printf("tin\n");
            #endif
            tin();
        break;
        case 4:
            #ifdef DEBUGGING
            printf("tputsp\n");
            #endif
            tputsp();
        break;
        case 5:
            #ifdef DEBUGGING
            printf("thalt\n");
            #endif
            thalt();
        break;
        case 6:
            #ifdef DEBUGGING
            printf("tinu16\n");
            #endif
            tinu16();
        break;
        case 7:
            #ifdef DEBUGGING
            printf("toutu16\n");
            #endif
            toutu16();
        break;
    }
}

// Per eseguire la funzione corretta in base all'OpCode
void instructions(uint16_t instruction) {
    #ifdef DEBUGGING
    printf(" Instruction 0x%04x OpCode 0x%01x\n\n", instruction, opc(instruction));
    #endif
    switch (opc(instruction)) {
        case 0:
            #ifdef DEBUGGING
            printf("BR\n");
            #endif
            br(instruction);
        break;
        case 1:
            #ifdef DEBUGGING
            printf("ADD\n");
            #endif
            add(instruction);
        break;
        case 2:
            #ifdef DEBUGGING
            printf("LD\n");
            #endif
            ld(instruction);
        break;
        case 3:
            #ifdef DEBUGGING
            printf("ST\n");
            #endif
            st(instruction);
        break;
        case 4:
            #ifdef DEBUGGING
            printf("JSR\n");
            #endif
            jsr(instruction);
        break;
        case 5:
            #ifdef DEBUGGING
            printf("AND\n");
            #endif
            and(instruction);
        break;
        case 6:
            #ifdef DEBUGGING
            printf("LDR\n");
            #endif
            ldr(instruction);
        break;
        case 7:
            #ifdef DEBUGGING
            printf("STR\n");
            #endif
            str(instruction);
        break;
        case 8:
            //rti(instruction);
        break;
        case 9:
            #ifdef DEBUGGING
            printf("NOT\n");
            #endif
            not(instruction);
        break;
        case 10:
            #ifdef DEBUGGING
            printf("LDI\n");
            #endif
            ldi(instruction);
        break;
        case 11:
            #ifdef DEBUGGING
            printf("STI\n");
            #endif
            sti(instruction);
        break;
        case 12:
            #ifdef DEBUGGING
            printf("JMP\n");
            #endif
            jmp(instruction);
        break;
        case 13:
            //
        break;
        case 14:
            #ifdef DEBUGGING
            printf("LEA\n");
            #endif
            lea(instruction);
        break;
        case 15:
            #ifdef DEBUGGING
            printf("TRAP ");
            #endif
            trap(instruction);
        break;
    }
    #ifdef DEBUGGING
    printregisters();
    #endif
}

void start(uint16_t offset) {
    reg[RPC] = PC_START + offset;
    while (running) {
        #ifdef DEBUGGING
        printf(" PC: 0x%04x\n", reg[RPC]);
        #endif
        uint16_t instruction = mr(reg[RPC]++);
        instructions(instruction);
        if (instruction==0) break;
        #ifdef DEBUGGING
        printf("\n");
        #endif
    }
}

// Per caricare un programma dentro la memoria

void load_program_binary(char *fname, uint16_t offset) {
    // Open (binary) file containing the VM program
    FILE *in = fopen(fname, "rb");  
    if (NULL==in) {
        fprintf(stderr, "Cannot open file %s.\n", fname);
        exit(1);    
    }
    // The position from were we start copying the file
    // to the main memory
    uint16_t *p = mem + PC_START + offset;
    // Load the program in memory
    fread(p, sizeof(uint16_t), (UINT16_MAX-PC_START), in);
    // Close the file stream
    fclose(in);
}

void load_program_text(char *fname, uint16_t offset) {
    // Open (binary) file containing the VM program
    FILE *in = fopen(fname, "r");  
    if (NULL==in) {
        fprintf(stderr, "Cannot open file %s.\n", fname);
        exit(1);    
    }
    // Read each line and convert it to a uint16_t, store in mem array
    int i = PC_START + offset;
    char buffer[17];
    while (fscanf(in, "%16[^\n]%*c", buffer) == 1) {
        mem[i] = strtol(buffer, NULL, 2);
        i++;
    }
    // Close the file
    fclose(in);
}

int main(int argc, char **argv) {
    #ifdef DEBUGGING
    printf(" Reading program file...\n");
    #endif
    load_program_text(argv[1], 0x0);

    #ifdef DEBUGGING
    printf(" Starting VM file...\n\n");
    printregisters();
    printf("\n");
    #endif
    start(0x0);

    return 0;
}

