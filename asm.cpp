/*
 * asm.cpp - Two Pass Assembler for the SIMPLEX instruction set
 * CS2206 MiniProject
 *
 * Name: Vankudoth Sunil Kumar
 * Roll Number: 2401CS54
 * Declaration: the whole work was done by me and is my original work.
 *
 * Outputs: <inputfile>.o   (binary object file)
 *          <inputfile>.lst (listing file)
 *          <inputfile>.log (error/warning log file)
 */

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <algorithm>
#include <iomanip>
#include <cerrno>
#include <cstdlib>
#include <cctype>

#define NO_OPERAND  0
#define IMM_OPERAND 1
#define OFF_OPERAND 2

using namespace std;

struct OpcodeEntry {
    string mnemonic;
    int opcode;
    int operandKind;
};

struct ParsedLine {
    string label;
    string mnemonic;
    string operandStr;
    bool isData;
    bool isSET;
    bool hasInstruction;
    int pc;
    int sourceLine;
};

struct Message {
    int lineNum;
    string text;
};

//GLOBAL VARIABLES

vector<OpcodeEntry> opcodeTable;
vector<ParsedLine> parsedLines;
map<string, int> labelTable;
set<string> usedLabels;
vector<Message> errorList;
vector<Message> warningList;
vector<pair<int,unsigned int> > machineWords;
string baseFileName;
bool haltFound = false;

void initOpcodeTable();
void addError(int lineNum, const string& msg);
void addWarning(int lineNum, const string& msg);
string stripComment(const string& line);
string trimSpaces(const string& s);
bool isValidLabelName(const string& s);
bool parseNumber(const string& s, long& outVal);
OpcodeEntry* findOpcode(const string& mnem);
void firstPass(const string& filename);
bool secondPass();
void writeListingFile();
void writeObjectFile();
void writeLogFile();
string buildBaseFileName(const string& filename);
string toLower(const string& s);

string toLower(const string& s) {
    string result = s;
    for (int i = 0; i < (int)result.size(); i++) {
        result[i] = (char)tolower((unsigned char)result[i]);
    }
    return result;
}

string stripComment(const string& line) {
    size_t pos = line.find(';');
    if (pos != string::npos)
        return line.substr(0, pos);
    return line;
}

string trimSpaces(const string& s) {
    int start = 0;
    int end   = (int)s.size() - 1;

    while (start <= end && (s[start] == ' ' || s[start] == '\t'))
        start++;

    while (end >= start && (s[end] == ' ' || s[end] == '\t' || s[end] == '\r' || s[end] == '\n'))
        end--;

    if (start > end) return "";
    return s.substr(start, end - start + 1);
}

bool isValidLabelName(const string& s) {
    if (s.empty()) return false;

    if (!isalpha((unsigned char)s[0]))
        return false;

    for (int i = 1; i < (int)s.size(); i++) {
        if (!isalnum((unsigned char)s[i]))
            return false;
    }
    return true;
}

bool parseNumber(const string& s, long& outVal) {
    if (s.empty()) return false;

    const char* start = s.c_str();
    char* end = NULL;

    errno = 0;
    outVal = strtol(start, &end, 0);

    if (end == start) return false;
    if (*end != '\0') return false;
    if (errno != 0) return false;

    return true;
}

OpcodeEntry* findOpcode(const string& mnem) {
    for (int i = 0; i < (int)opcodeTable.size(); i++) {
        if (opcodeTable[i].mnemonic == mnem)
            return &opcodeTable[i];
    }
    return NULL;
}
void addError(int lineNum, const string& msg) {
    Message m;
    m.lineNum = lineNum;
    m.text = "Error at line " + to_string(lineNum) + ": " + msg;
    errorList.push_back(m);
}

void addWarning(int lineNum, const string& msg) {
    Message m;
    m.lineNum = lineNum;
    m.text = "Warning at line " + to_string(lineNum) + ": " + msg;
    warningList.push_back(m);
}

string buildBaseFileName(const string& filename) {
    size_t slashPos = filename.find_last_of("/\\");
    string base = (slashPos == string::npos) ? filename : filename.substr(slashPos + 1);

    size_t dotPos = base.find_last_of('.');
    if (dotPos != string::npos)
        base = base.substr(0, dotPos);

    return base;
}

void initOpcodeTable() {
    OpcodeEntry table[] = {
        {"ldc",    0,  IMM_OPERAND},
        {"adc",    1,  IMM_OPERAND},
        {"ldl",    2,  IMM_OPERAND},
        {"stl",    3,  IMM_OPERAND},
        {"ldnl",   4,  IMM_OPERAND},
        {"stnl",   5,  IMM_OPERAND},
        {"add",    6,  NO_OPERAND},
        {"sub",    7,  NO_OPERAND},
        {"shl",    8,  NO_OPERAND},
        {"shr",    9,  NO_OPERAND},
        {"adj",    10, IMM_OPERAND},
        {"a2sp",   11, NO_OPERAND},
        {"sp2a",   12, NO_OPERAND},
        {"call",   13, OFF_OPERAND},
        {"return", 14, NO_OPERAND},
        {"brz",    15, OFF_OPERAND},
        {"brlz",   16, OFF_OPERAND},
        {"br",     17, OFF_OPERAND},
        {"HALT",   18, NO_OPERAND}
    };

    int count = (int)(sizeof(table) / sizeof(table[0]));
    for (int i = 0; i < count; i++) {
        opcodeTable.push_back(table[i]);
    }
}

void tokeniseLine(const string& line, string& outLabel, string& outMnem, string& outOperand)
{
    outLabel   = "";
    outMnem    = "";
    outOperand = "";

    string s = trimSpaces(line);
    if (s.empty()) return;

    size_t colonPos = s.find(':');
    if (colonPos != string::npos) {
        string possibleLabel = trimSpaces(s.substr(0, colonPos));
        if (isValidLabelName(possibleLabel)) {
            outLabel = possibleLabel;
            s = trimSpaces(s.substr(colonPos + 1));
        }
    }

    if (s.empty()) return;

    size_t spacePos = s.find_first_of(" \t");
    if (spacePos == string::npos) {
        outMnem = s;
    } else {
        outMnem = s.substr(0, spacePos);
        outOperand = trimSpaces(s.substr(spacePos + 1));

        size_t extraSpace = outOperand.find_first_of(" \t");
        if (extraSpace != string::npos) {
            outOperand = outOperand.substr(0, extraSpace);
        }
    }
}

void firstPass(const string& filename) {
    ifstream fin(filename.c_str());
    if (!fin.is_open()) {
        cerr << "Error: cannot open file '" << filename << "'\n";
        exit(1);
    }

    string rawLine;
    int lineNum   = 0;
    int currentPC = 0;

    while (getline(fin, rawLine)) {
        lineNum++;

        string cleaned = trimSpaces(stripComment(rawLine));

        ParsedLine pl;
        pl.label          = "";
        pl.mnemonic       = "";
        pl.operandStr     = "";
        pl.isData         = false;
        pl.isSET          = false;
        pl.hasInstruction = false;
        pl.pc             = currentPC;
        pl.sourceLine     = lineNum;

        if (cleaned.empty()) {
            parsedLines.push_back(pl);
            continue;
        }

        // check for extra tokens beyond mnemonic + operand
        {
            string tmp = cleaned;
            size_t cp = tmp.find(':');
            if (cp != string::npos) {
                string possLbl = trimSpaces(tmp.substr(0, cp));
                if (isValidLabelName(possLbl))
                    tmp = trimSpaces(tmp.substr(cp + 1));
            }
            int tokenCount = 0;
            istringstream iss(tmp);
            string tok;
            while (iss >> tok) tokenCount++;
            if (tokenCount > 2) {
                addError(lineNum, "Extra text at end of line: '" + cleaned + "'");
            }
        }

        string lbl, mnem, operand;
        tokeniseLine(cleaned, lbl, mnem, operand);

        // Handle label if present.
        if (!lbl.empty()) {
            if (!isValidLabelName(lbl)) {
                addError(lineNum, "Invalid label name: '" + lbl + "'");
                parsedLines.push_back(pl);
                continue;
            }

            if (labelTable.count(lbl)) {
                addError(lineNum, "Duplicate label definition: '" + lbl + "'");
            }

            pl.label = lbl;
        }

        if (mnem == "SET") {
            if (lbl.empty()) {
                addError(lineNum, "SET must have a label");
                parsedLines.push_back(pl);
                continue;
            }
            if (operand.empty()) {
                addError(lineNum, "SET requires an operand value");
                parsedLines.push_back(pl);
                continue;
            }
            long val = 0;
            if (!parseNumber(operand, val)) {
                addError(lineNum, "SET operand must be a number: '" + operand + "'");
                parsedLines.push_back(pl);
                continue;
            }
            if (!labelTable.count(lbl))
                labelTable[lbl] = (int)val;
            pl.isSET          = true;
            pl.hasInstruction = false;
            pl.mnemonic       = mnem;
            pl.operandStr     = operand;
            parsedLines.push_back(pl);
            continue;
        }

        if (mnem == "data") {
            if (operand.empty()) {
                addError(lineNum, "data directive requires a value operand");
                parsedLines.push_back(pl);
                continue;
            }
            if (!lbl.empty() && !labelTable.count(lbl))
                labelTable[lbl] = currentPC;

            pl.mnemonic       = mnem;
            pl.operandStr     = operand;
            pl.isData         = true;
            pl.hasInstruction = true;
            pl.pc             = currentPC;
            currentPC++;
            parsedLines.push_back(pl);
            continue;
        }

        if (mnem.empty()) {
            if (!lbl.empty() && !labelTable.count(lbl))
                labelTable[lbl] = currentPC;
            pl.pc = currentPC;
            parsedLines.push_back(pl);
            continue;
        }

        OpcodeEntry* entry = findOpcode(mnem);
        if (entry == NULL) {
            addError(lineNum, "Unknown mnemonic: '" + mnem + "'");
            if (!lbl.empty() && !labelTable.count(lbl))
                labelTable[lbl] = currentPC;
            currentPC++;
            parsedLines.push_back(pl);
            continue;
        }

        if (mnem == "HALT") haltFound = true;

        bool needsOperand = (entry->operandKind != NO_OPERAND);
        bool hasOperand   = !operand.empty();

        if (needsOperand && !hasOperand) {
            addError(lineNum, "Missing operand for '" + mnem + "'");
        } else if (!needsOperand && hasOperand) {
            addError(lineNum, "Unexpected operand for '" + mnem + "' (takes no operand)");
        }

        if (!lbl.empty() && !labelTable.count(lbl))
            labelTable[lbl] = currentPC;

        pl.mnemonic       = mnem;
        pl.operandStr     = operand;
        pl.hasInstruction = true;
        pl.pc             = currentPC;

        currentPC++;
        parsedLines.push_back(pl);
    }

    fin.close();
}

bool secondPass() {
    bool ok = true;

    for (int i = 0; i < (int)parsedLines.size(); i++) {
        ParsedLine& pl = parsedLines[i];

        if (!pl.hasInstruction) continue;

        OpcodeEntry* entry = NULL;
        if (!pl.isData) {
            entry = findOpcode(pl.mnemonic);
            if (entry == NULL) continue;
        }

        // Case 1: data directive 
        // Case 2: instruction with no operand 
        // Case 3: instruction with operand

        unsigned int word = 0;

        if (pl.isData) {
            long val = 0;
            if (!parseNumber(pl.operandStr, val)) {
                addError(pl.sourceLine, "Invalid number in data directive: '" + pl.operandStr + "'");
                ok = false;
                continue;
            }
            word = (unsigned int)(long)val;
        }
        else if (pl.operandStr.empty()) {
            word = (unsigned int)(entry->opcode & 0xFF);
        }
        else {
            long val = 0;

            if (labelTable.count(pl.operandStr)) {
                usedLabels.insert(pl.operandStr);
                int labelAddr = labelTable[pl.operandStr];

                if (entry->operandKind == OFF_OPERAND) {
                    val = (long)labelAddr - (long)(pl.pc + 1);
                } else {
                    val = (long)labelAddr;
                }
            }
            else {
                if (!parseNumber(pl.operandStr, val)) {
                    addError(pl.sourceLine, "Undefined label or invalid number: '" + pl.operandStr + "'");
                    ok = false;
                    continue;
                }
            }

            unsigned int operandBits = (unsigned int)(val & 0x00FFFFFF);
            word = (operandBits << 8) | (unsigned int)(entry->opcode & 0xFF);
        }

        machineWords.push_back(make_pair(i, word));
    }

    // warn about labels that were defined but never used
    for (map<string,int>::iterator it = labelTable.begin(); it != labelTable.end(); ++it) {
        if (!usedLabels.count(it->first)) {
            for (int i = 0; i < (int)parsedLines.size(); i++) {
                if (parsedLines[i].label == it->first) {
                    addWarning(parsedLines[i].sourceLine, "Unused label: '" + it->first + "'");
                    break;
                }
            }
        }
    }

    if (!haltFound) {
        addWarning(0, "No HALT instruction found in program");
    }

    return ok;
}
void machinecodefile(){
    string mcName = baseFileName + ".mc";
    ofstream fout(mcName.c_str());
    if (!fout.is_open()) {
        cerr << "Error: cannot write listing file '" << mcName << "'\n";
        return;
    }
    for (int i = 0; i < (int)machineWords.size(); i++) {
        unsigned int word = machineWords[i].second;
         fout << " " << setw(8) << setfill('0') << hex << uppercase << word<<endl;
    }
     fout.close();
    cout << "Machine code file is written to: " << mcName << "\n";
}

void writeListingFile() {
    string lstName = baseFileName + ".lst";
    ofstream fout(lstName.c_str());
    if (!fout.is_open()) {
        cerr << "Error: cannot write listing file '" << lstName << "'\n";
        return;
    }

    map<int, unsigned int> codeMap;
    for (int i = 0; i < (int)machineWords.size(); i++)
        codeMap[machineWords[i].first] = machineWords[i].second;

    map<int, string> addrToLabel;
    for (map<string,int>::iterator it = labelTable.begin(); it != labelTable.end(); ++it)
        addrToLabel[it->second] = it->first;

    set<int> printedLabelAddrs;

    for (int i = 0; i < (int)parsedLines.size(); i++) {
        ParsedLine& pl = parsedLines[i];

        if (!pl.label.empty() && !pl.isSET) {
            int addr = pl.pc;
            if (!printedLabelAddrs.count(addr)) {
                fout << setw(8) << setfill('0') << hex << uppercase << addr << " " << pl.label << ":\n";
                printedLabelAddrs.insert(addr);
            }
        }

        if (pl.hasInstruction && codeMap.count(i)) {
            unsigned int word = codeMap[i];

            fout << setw(8) << setfill('0') << hex << uppercase << (unsigned int)pl.pc;
            fout << " " << setw(8) << setfill('0') << hex << uppercase << word;

            if (pl.isData) {
                fout << " data " << pl.operandStr;
            } else if (pl.isSET) {
                fout << " SET " << pl.operandStr;
            } else {
                fout << " " << pl.mnemonic;

                if (!pl.operandStr.empty()) {
                    OpcodeEntry* entry = findOpcode(pl.mnemonic);
                    if (entry && entry->operandKind == OFF_OPERAND) {
                        int target = pl.pc + 1 + (int)((word >> 8) & 0xFFFFFF);
                        if (word & 0x80000000) {
                            int signedOff = (int)((word >> 8) | 0xFF000000);
                            target = pl.pc + 1 + signedOff;
                        }
                        if (addrToLabel.count(target))
                            fout << " " << addrToLabel[target];
                        else
                            fout << " " << pl.operandStr;
                    } else {
                        fout << " " << pl.operandStr;
                    }
                }
            }
            fout << "\n";
        }
    }

    fout.close();
    cout << "Listing file written to: " << lstName << "\n";
}

void writeObjectFile() {
    string objName = baseFileName + ".o";
    ofstream fout(objName.c_str(), ios::binary);
    if (!fout.is_open()) {
        cerr << "Error: cannot write object file '" << objName << "'\n";
        return;
    }

    for (int i = 0; i < (int)machineWords.size(); i++) {
        unsigned int word = machineWords[i].second;
        fout.write((const char*)&word, sizeof(unsigned int));
    }

    fout.close();
    cout << "Object file written to:  " << objName << "\n";
}

void writeLogFile() {
    string logName = baseFileName + ".log";
    ofstream fout(logName.c_str());
    if (!fout.is_open()) {
        cerr << "Error: cannot write log file '" << logName << "'\n";
        return;
    }

    sort(errorList.begin(), errorList.end(), [](const Message& a, const Message& b){
        return a.lineNum < b.lineNum;
    });
    sort(warningList.begin(), warningList.end(), [](const Message& a, const Message& b){
        return a.lineNum < b.lineNum;
    });

    if (errorList.empty() && warningList.empty()) {
        fout << "Assembly successful. No errors or warnings.\n";
        fout << "Object file:  " << baseFileName << ".o\n";
        fout << "Listing file: " << baseFileName << ".lst\n";
    } else {
        for (int i = 0; i < (int)errorList.size(); i++)
            fout << errorList[i].text << "\n";

        for (int i = 0; i < (int)warningList.size(); i++)
            fout << warningList[i].text << "\n";

        fout << "\nTotal errors: "  << errorList.size()  << "\n";
        fout << "Total warnings: " << warningList.size() << "\n";
    }

    fout.close();
    cout << "Log file written to:    " << logName << "\n";
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        cerr << "Usage: " << argv[0] << " <sourcefile.asm>\n";
        return 1;
    }

    string inputFile = argv[1];
    baseFileName     = buildBaseFileName(inputFile);

    initOpcodeTable();
    firstPass(inputFile);
    bool secondOk = secondPass();

    if (!errorList.empty()) {
        cout << errorList.size() << " error(s) found. See " << baseFileName << ".log\n";
    } else {
        cout << "Assembly successful.\n";
    }

    writeLogFile();

    if (errorList.empty() && secondOk) {
        writeObjectFile();
        writeListingFile();
        machinecodefile();

    }

    return errorList.empty() ? 0 : 1;
}