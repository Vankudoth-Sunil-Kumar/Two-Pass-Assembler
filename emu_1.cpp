/*
 * emu.cpp  -  SIMPLEX Emulator
 * CS2206 MiniProject
 *
 * Author: Vankudoth Sunil Kumar
 * Roll Number: 2401CS54
 * Declaration: the whole work was done by me and is my original work.
 *
 * Commands:
 *   -run      simple execution log                  -> test0X.txt
 *   -before   every instruction register values     -> test0X_before.txt
 *   -after    every instruction register values     -> test0X_after.txt
 *   -trace    full before | instruction | after     -> test0X_trace.txt
 *   -isa      instruction set reference table       -> test0X_isa.txt
 *   -dump     memory dump                           -> test0X_dump.txt
 *   0         exit
 */

#include <iostream>
#include <fstream>
#include <sstream>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <limits>
#include <bits/stdc++.h>
using namespace std;
static void ignoreline() {
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

#define OP_LDC    0
#define OP_ADC    1
#define OP_LDL    2
#define OP_STL    3
#define OP_LDNL   4
#define OP_STNL   5
#define OP_ADD    6
#define OP_SUB    7
#define OP_SHL    8
#define OP_SHR    9
#define OP_ADJ    10
#define OP_A2SP   11
#define OP_SP2A   12
#define OP_CALL   13
#define OP_RETURN 14
#define OP_BRZ    15
#define OP_BRLZ   16
#define OP_BR     17
#define OP_HALT   18

#define MEM_SIZE  (1 << 20)
#define MAX_STEPS  100000
#define MAX_TRACE    1000

// mnemonic strings indexed by opcode
static const char* MNE[] = {
    "ldc","adc","ldl","stl","ldnl","stnl",
    "add","sub","shl","shr","adj",
    "a2sp","sp2a","call","return","brz","brlz","br","HALT"
};
// whether each opcode takes an operand
static const bool HAS_OP[] = {
    1,1,1,1,1,1, 0,0,0,0,1, 0,0,1,0,1,1,1,0
};
// one-line description of what each instruction does
static const char* ISA_DESC[] = {
    "B:=A ; A:=value",
    "A:=A+value",
    "B:=A ; A:=mem[SP+offset]",
    "mem[SP+offset]:=A ; A:=B",
    "A:=mem[A+offset]",
    "mem[A+offset]:=B",
    "A:=B+A",
    "A:=B-A",
    "A:=B<<A",
    "A:=B>>A",
    "SP:=SP+value",
    "SP:=A ; A:=B",
    "B:=A ; A:=SP",
    "B:=A ; A:=PC ; PC:=PC+offset",
    "PC:=A ; A:=B",
    "if A==0 : PC:=PC+offset",
    "if A<0  : PC:=PC+offset",
    "PC:=PC+offset",
    "stop execution"
};
static int regA  = 0;
static int regB  = 0;
static int regSP = 0;
static unsigned int regPC = 0;

static vector<unsigned int> mem;
static unsigned int progSize = 0;
static string objFile = "";
static string runResult = "";
static int    runSteps  = 0;

static string hex8(unsigned int v) {
    char b[16];
    sprintf(b, "%08X", v);
    return string(b);
}
static string itoa_(int v) {
    char b[24];
    sprintf(b, "%d", v);
    return string(b);
}

// sign-extend a 24-bit value to 32 bits
static int signExt24(unsigned int v) {
    v &= 0x00FFFFFF;
    if (v & 0x00800000) return (int)(v | 0xFF000000);
    return (int)v;
}

static string mneStr(int op, int operand) {
    if (op < 0 || op > OP_HALT) {
        char b[24];
        sprintf(b, "??? opcode=%d", op);
        return string(b);
    }
    string s = MNE[op];
    if (HAS_OP[op]) {
        char b[24];
        sprintf(b, " 0x%X", (unsigned int)operand);
        s += string(b);
    }
    return s;
}

static string rpad(const string& s, int w) {
    if ((int)s.size() >= w) return s.substr(0, w);
    return s + string(w - (int)s.size(), ' ');
}

static string lpad(const string& s, int w) {
    if ((int)s.size() >= w) return s.substr(0, w);
    return string(w - (int)s.size(), ' ') + s;
}

static string baseName(const string& fn) {
    size_t slash1 = fn.find_last_of('/');
    size_t slash2 = fn.find_last_of('\\');
    size_t slash  = string::npos;

    if (slash1 == string::npos)      slash = slash2;
    else if (slash2 == string::npos) slash = slash1;
    else                             slash = (slash1 > slash2 ? slash1 : slash2);

    string name = (slash == string::npos) ? fn : fn.substr(slash + 1);

    size_t dot = name.find_last_of('.');
    if (dot == string::npos) return name;
    return name.substr(0, dot);
}

static string makeOutName(const string& fn, const string& suffix) {
    return baseName(fn) + suffix;
}
// file I/O functions
static bool loadbinaryfile(const string& fn){
    FILE* f=fopen(fn.c_str(),"rb");
    if(!f){
        fprintf(stderr,"Error: cannot open '%s'\n",fn.c_str());
        return false;
    }
    progSize=0;
    unsigned int w;
    while(fread(&w,4,1,f)==1){
         if (progSize >= (unsigned int)MEM_SIZE) {
            fclose(f);
            fprintf(stderr, "Error: program too large\n");
            return false;
        }
         mem[progSize++] = w;
    }
    fclose(f);
    if (!progSize) {
        fprintf(stderr, "Error: empty file\n");
        return false;
    }
    return true;
}
static bool loadmachinecode(const string& fn){
    ifstream fin(fn.c_str());
    if(!fin.is_open()){
        cerr<<"Error: cannot open the file '%s'\n"<<fn.c_str();
        return false;
    }
     progSize=0;
    string line;
    while(getline(fin,line)){
        if(line.empty()) continue;
        unsigned int w;
        stringstream ss;
        ss<<hex<<line;
        ss>>w;

        if (ss.fail()) {
            cerr << "Error: invalid machine code line: " << line << "\n";
            return false;
        }

        if (progSize >= (unsigned int)MEM_SIZE) {
            cerr << "Error: program too large\n";
            return false;
        }

        mem[progSize++] = w;
    }

    fin.close();
    if (!progSize) {
        cerr << "Error: empty file\n";
        return false;
    }

    return true;
}
static bool loadFile(const string& fn){
    size_t dot=fn.find_last_of('.');
    string ext=(dot==string::npos)?"":fn.substr(dot+1);
    if(ext=="mc"){
        return loadmachinecode(fn);
    }
    return loadbinaryfile(fn);
}
static void resetMachine() {
    regA  = 0;
    regB  = 0;
    regSP = 0;
    regPC = 0;
    loadFile(objFile);
}

static void writeFile(const string& name, const string& content) {
    ofstream f(name.c_str());
    if (!f.is_open()) {
        fprintf(stderr, "Warning: cannot write %s\n", name.c_str());
        return;
    }
    f << content;
    f.close();
    printf("[Saved: %s]\n", name.c_str());
}

typedef void (*BeforeCB)(int step, int bA, int bB, int bSP, unsigned int bPC);

typedef void (*AfterCB)(int step, int op, int operand, unsigned int word,
                        int bA, int bB, int bSP, unsigned int bPC,
                        int aA, int aB, int aSP, unsigned int aPC);

static void runEngine(BeforeCB beforeCB, AfterCB afterCB) {
    int steps = 0;
    runSteps  = 0;
    runResult = "";

    while (steps < MAX_STEPS) {
        int bA          = regA;
        int bB          = regB;
        int bSP         = regSP;
        unsigned int bPC = regPC;

        if (regPC >= (unsigned int)MEM_SIZE) {
            runResult = "Runtime error: PC 0x" + hex8(regPC) + " out of range\n";
            return;
        }

        unsigned int word = mem[regPC];
        int op      = (int)(word & 0xFF);
        int operand = signExt24(word >> 8);
        regPC++;
        steps++;
        runSteps = steps;

        if (beforeCB) {
            beforeCB(steps, bA, bB, bSP, bPC);
        }

        switch (op) {
            case OP_LDC:
                regB = regA;
                regA = operand;
                break;

            case OP_ADC:
                regA += operand;
                break;

            case OP_LDL: {
                unsigned int a = (unsigned int)(regSP + operand);
                if (a >= (unsigned int)MEM_SIZE) {
                    runResult = "Runtime error: ldl address out of range\n";
                    goto done;
                }
                regB = regA;
                regA = (int)mem[a];
                break;
            }

            case OP_STL: {
                unsigned int a = (unsigned int)(regSP + operand);
                if (a >= (unsigned int)MEM_SIZE) {
                    runResult = "Runtime error: stl address out of range\n";
                    goto done;
                }
                mem[a] = (unsigned int)regA;
                regA   = regB;
                break;
            }

            case OP_LDNL: {
                unsigned int a = (unsigned int)(regA + operand);
                if (a >= (unsigned int)MEM_SIZE) {
                    runResult = "Runtime error: ldnl address out of range\n";
                    goto done;
                }
                regA = (int)mem[a];
                break;
            }

            case OP_STNL: {
                unsigned int a = (unsigned int)(regA + operand);
                if (a >= (unsigned int)MEM_SIZE) {
                    runResult = "Runtime error: stnl address out of range\n";
                    goto done;
                }
                mem[a] = (unsigned int)regB;
                break;
            }

            case OP_ADD:
                regA = regB + regA;
                break;

            case OP_SUB:
                regA = regB - regA;
                break;

            case OP_SHL:
                regA = regB << regA;
                break;

            case OP_SHR:
                regA = (int)((unsigned int)regB >> (unsigned int)regA);
                break;

            case OP_ADJ:
                regSP += operand;
                break;

            case OP_A2SP:
                regSP = regA;
                regA  = regB;
                break;

            case OP_SP2A:
                regB = regA;
                regA = regSP;
                break;

            case OP_CALL:
                regB  = regA;
                regA  = (int)regPC;
                regPC = (unsigned int)((int)regPC + operand);
                break;

            case OP_RETURN:
                regPC = (unsigned int)regA;
                regA  = regB;
                break;

            case OP_BRZ:
                if (regA == 0) regPC = (unsigned int)((int)regPC + operand);
                break;

            case OP_BRLZ:
                if (regA < 0) regPC = (unsigned int)((int)regPC + operand);
                break;

            case OP_BR:
                regPC = (unsigned int)((int)regPC + operand);
                break;

            case OP_HALT:
                if (afterCB) {
                    afterCB(steps, op, operand, word,
                            bA, bB, bSP, bPC,
                            regA, regB, regSP, regPC);
                }
                runResult = "HALT found\n";
                return;

            default: {
                char b[64];
                sprintf(b, "Runtime error: unknown opcode %d at PC=0x%08X\n", op, bPC);
                runResult = string(b);
                goto done;
            }
        }
        if (afterCB) {
            afterCB(steps, op, operand, word,
                    bA, bB, bSP, bPC,
                    regA, regB, regSP, regPC);
        }
    }
    runResult = "ERROR: infinite loop - stopped after " + itoa_(MAX_STEPS) + " steps\n";
    return;

done:
    return;
}
static string runContent;
static void runBeforeCB(int step, int bA, int bB, int bSP, unsigned int bPC) {
    (void)step;
    (void)bA;
    (void)bB;
    (void)bSP;
    (void)bPC;
}

static void runAfterCB(int step, int op, int operand, unsigned int word,
                       int bA, int bB, int bSP, unsigned int bPC,
                       int aA, int aB, int aSP, unsigned int aPC) {
    (void)step;
    (void)word;
    (void)aA;
    (void)aB;
    (void)aSP;
    (void)aPC;

    runContent += "PC=" + hex8(bPC);
    runContent += ", SP=" + hex8((unsigned int)bSP);
    runContent += ", A="  + hex8((unsigned int)bA);
    runContent += ", B="  + hex8((unsigned int)bB);
    runContent += ", "    + string(MNE[op]);

    if (HAS_OP[op]) {
        runContent += " " + hex8((unsigned int)operand);
    }

    runContent += "\n";
}

void cmdRun() {
    resetMachine();
    runContent = "";

    runEngine(runBeforeCB, runAfterCB);

    if (runResult.find("HALT found") != string::npos) {
        runContent += "Program Execution Finished\n";
        runContent += " " + itoa_(runSteps) + " instructions executed \n";
    } else {
        runContent += runResult;
    }

    printf("\n%s", runContent.c_str());
    writeFile(makeOutName(objFile, ".txt"), runContent);
}

//before command 

static string beforeContent;

static void beforeCB_fn(int step, int bA, int bB, int bSP, unsigned int bPC) {
    char line[160];
    sprintf(line,
            "Step %6d  |  A= %s  |  B= %s  |  SP= %s  |  PC= %s\n",
            step,
            hex8((unsigned int)bA).c_str(),
            hex8((unsigned int)bB).c_str(),
            hex8((unsigned int)bSP).c_str(),
            hex8(bPC).c_str());
    beforeContent += line;
}

void cmdBefore() {
    resetMachine();
    beforeContent  = "";
    beforeContent += "REGISTER VALUES BEFORE EACH INSTRUCTION\n";
    beforeContent += string(70, '-') + "\n";
    beforeContent += "Step        A             B             SP            PC\n";
    beforeContent += string(70, '-') + "\n";
    runEngine(beforeCB_fn, NULL);
    beforeContent += string(70, '-') + "\n";
    beforeContent += runResult;

    printf("\n%s", beforeContent.c_str());
    writeFile(makeOutName(objFile, "_before.txt"), beforeContent);
}

//after command 

static string afterContent;

static void afterCB_fn(int step, int op, int operand, unsigned int word,
                       int bA, int bB, int bSP, unsigned int bPC,
                       int aA, int aB, int aSP, unsigned int aPC) {
    (void)bA;
    (void)bB;
    (void)bSP;
    (void)bPC;
    (void)op;
    (void)operand;
    (void)word;

    char line[160];
    sprintf(line,
            "Step %6d  |  A= %s  |  B= %s  |  SP= %s  |  PC= %s\n",
            step,
            hex8((unsigned int)aA).c_str(),
            hex8((unsigned int)aB).c_str(),
            hex8((unsigned int)aSP).c_str(),
            hex8(aPC).c_str());
    afterContent += line;
}

void cmdAfter() {
    resetMachine();
    afterContent  = "";
    afterContent += "REGISTER VALUES AFTER EACH INSTRUCTION\n";
    afterContent += string(70, '-') + "\n";
    afterContent += "Step        A             B             SP            PC\n";
    afterContent += string(70, '-') + "\n";
    runEngine(NULL, afterCB_fn);
    afterContent += string(70, '-') + "\n";
    afterContent += runResult;

    printf("\n%s", afterContent.c_str());
    writeFile(makeOutName(objFile, "_after.txt"), afterContent);
}

//trace command

#define CRG  10
#define CNO   7
#define CWD  10
#define CMN  16
#define TLW  (1 + 4*(CRG+1) + 1 + (CNO+1) + (CWD+1) + (CMN+1) + 1 + 4*(CRG+1) + 1)

static string sep_line() {
    return string(TLW, '-') + "\n";
}

static string centre(const string& t, int w) {
    int p = (w - (int)t.size()) / 2;
    if (p < 0) p = 0;
    int q = w - (int)t.size() - p;
    if (q < 0) q = 0;
    return string(p, ' ') + t + string(q, ' ');
}
static string traceHeader() {
    int bw = 4 * (CRG + 1) - 1;
    int iw = (CNO + 1) + (CWD + 1) + CMN;
    int aw = 4 * (CRG + 1) - 1;
    string s = sep_line();
    s += "|" + centre("BEFORE", bw)
       + "|" + centre("INSTRUCTION", iw)
       + "|" + centre("AFTER", aw) + "|\n";
    s += sep_line();
    s += "|";
    s += rpad(" A",  CRG) + "|" + rpad(" B",  CRG) + "|";
    s += rpad(" SP", CRG) + "|" + rpad(" PC", CRG) + "|";
    s += rpad(" No", CNO) + "|" + rpad(" Memory", CWD) + "|";
    s += rpad(" Mnemonic+Op", CMN) + "|";
    s += rpad(" A",  CRG) + "|" + rpad(" B",  CRG) + "|";
    s += rpad(" SP", CRG) + "|" + rpad(" PC", CRG) + "|\n";
    s += sep_line();
    return s;
}
static string traceRow(int step, unsigned int word, int op, int operand,
                       int bA, int bB, int bSP, unsigned int bPC,
                       int aA, int aB, int aSP, unsigned int aPC) {
    string r = "|";
    r += rpad(hex8((unsigned int)bA),  CRG) + "|";
    r += rpad(hex8((unsigned int)bB),  CRG) + "|";
    r += rpad(hex8((unsigned int)bSP), CRG) + "|";
    r += rpad(hex8(bPC),               CRG) + "|";
    r += lpad(itoa_(step),             CNO) + "|";
    r += rpad(hex8(word),              CWD) + "|";
    r += rpad(mneStr(op, operand),     CMN) + "|";
    r += rpad(hex8((unsigned int)aA),  CRG) + "|";
    r += rpad(hex8((unsigned int)aB),  CRG) + "|";
    r += rpad(hex8((unsigned int)aSP), CRG) + "|";
    r += rpad(hex8(aPC),               CRG) + "|\n";
    return r;
}

static string traceFile;
static string traceTerm;
static int    traceRows;
static bool   traceTrunc;
static int    tb_A, tb_B, tb_SP;
static unsigned int tb_PC;
static void traceBeforeSave(int step, int bA, int bB, int bSP, unsigned int bPC) {
    (void)step;
    tb_A  = bA;
    tb_B  = bB;
    tb_SP = bSP;
    tb_PC = bPC;
}
// isa command 

static void traceAfterBuild(int step, int op, int operand, unsigned int word,
                            int bA, int bB, int bSP, unsigned int bPC,
                            int aA, int aB, int aSP, unsigned int aPC) {
    (void)bA;
    (void)bB;
    (void)bSP;
    (void)bPC;
    string row = traceRow(step, word, op, operand,
                          tb_A, tb_B, tb_SP, tb_PC,
                          aA, aB, aSP, aPC);
    traceFile += row; 
    printf("%s",row.c_str());
    fflush(stdout);
    printf("Press Enter tocontinue....");
    fflush(stdout);
    ignoreline();
    /*if (!traceTrunc) {
        traceRows++;
        traceTerm += row;
        if (traceRows >= MAX_TRACE) {
            traceTrunc = true;
            traceTerm += sep_line(); 
            traceTerm += "  [ Display limited to " + itoa_(MAX_TRACE) +
                         " rows. Full trace saved to " + makeOutName(objFile, "_trace.txt") + " ]\n";
        }
    }*/
}

void cmdTrace() {
    resetMachine();
    traceFile  = traceHeader();
    //traceTerm  = traceHeader();
   // traceRows  = 0;
    //traceTrunc = false;
    tb_A = tb_B = tb_SP = 0;
    tb_PC = 0;
    printf("\n%s",traceHeader().c_str());
    fflush(stdout);
    ignoreline();

    runEngine(traceBeforeSave, traceAfterBuild);
    string tail=sep_line()+runResult;
    traceFile+=tail;
    printf("%s",tail.c_str());
   // traceFile += sep_line() + runResult;
    //traceTerm += sep_line() + runResult;
    //printf("\n%s", traceTerm.c_str());
    writeFile(makeOutName(objFile, "_trace.txt"), traceFile);
}
void cmdISA() {
    string sep = "+--------+----------+-----------+-----------------------------------+\n";
    string s   = sep;
    s += "| Opcode | Mnemonic |  Operand  |  Operation                        |\n";
    s += sep;
    for (int i = 0; i <= OP_HALT; i++) {
        char b[160];
        sprintf(b, "| %-6d | %-8s | %-9s | %-33s |\n",
                i, MNE[i],
                HAS_OP[i] ? "value/off" : "-",
                ISA_DESC[i]);
        s += b;
    }
    s += sep;
    printf("\n%s", s.c_str());
    writeFile(makeOutName(objFile, "_isa.txt"), s);
}
// dump command

void cmdDump() {
    char b[64];
    string s = "";
    sprintf(b, "Memory Dump  (%u words loaded)\n", progSize);
    s += b;
    s += string(52, '-') + "\n";
    s += "Address     Word0      Word1      Word2      Word3\n";
    s += string(52, '-') + "\n";
    for (unsigned int i = 0; i < progSize; i += 4) {
        sprintf(b, "%08X  ", i);
        s += b;
        for (unsigned int j = 0; j < 4 && i + j < progSize; j++) {
            sprintf(b, "  %08X", mem[i + j]);
            s += b;
        }
        s += "\n";
    }
    s += string(52, '-') + "\n";

    printf("\n%s", s.c_str());
    writeFile(makeOutName(objFile, "_dump.txt"), s);
}
int main(int argc, char* argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <file.o>\n", argv[0]);
        return 1;
    }
    objFile = string(argv[1]);
    mem.assign(MEM_SIZE, 0);

    if (!loadFile(objFile)) {
        return 1;
    }
    printf("Loaded %u word(s) from '%s'\n\n", progSize, argv[1]);
    printf("Commands:\n");
    printf("  -run      simple execution log                    ->  %s\n", makeOutName(objFile, ".txt").c_str());
    printf("  -before   register state before each instruction  ->  %s\n", makeOutName(objFile, "_before.txt").c_str());
    printf("  -after    register state after  each instruction  ->  %s\n", makeOutName(objFile, "_after.txt").c_str());
    printf("  -trace    full instruction trace table            ->  %s\n", makeOutName(objFile, "_trace.txt").c_str());
    printf("  -isa      instruction set table                   ->  %s\n", makeOutName(objFile, "_isa.txt").c_str());
    printf("  -dump     memory dump                             ->  %s\n", makeOutName(objFile, "_dump.txt").c_str());
    printf("  0         exit\n\n");

    string cmd;
    while (true) {
        printf("Enter command or 0 to exit: ");
        fflush(stdout);
        if (!(cin >> cmd)) break;

        if      (cmd == "0")       break;
        else if (cmd == "-run")    cmdRun();
        else if (cmd == "-before") cmdBefore();
        else if (cmd == "-after")  cmdAfter();
        else if (cmd == "-trace")  cmdTrace();
        else if (cmd == "-isa")    cmdISA();
        else if (cmd == "-dump")   cmdDump();
        else {
            printf("Unknown command. Valid: -run  -before  -after  -trace  -isa  -dump  0\n");
        }
        printf("\n");
    }
    printf("Bye.\n");
    return 0;
}