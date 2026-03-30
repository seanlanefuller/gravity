#include <iostream>
#include <fstream>
#include <vector>
#include <map>
#include <sstream>
#include <string>
#include <exception>
#include <cctype>
using namespace std;

// ---------------------- Basic Structures ----------------------
struct Note {
    int midiPitch;
    double duration; // quarter-note counts
    int velocity;
    string pitchStr; // original
};

struct Stack {
    string name;
    vector<Note> notes;
    string instrument; // MIDI instrument name
    int midiChannel;   // assigned MIDI channel
};

struct Measure {
    map<string, Stack> stacks;
};

// ---------------------- Globals ----------------------
map<string,int> drumMap = {{"kick",36},{"snare",38},{"hihat",42}};
map<string,int> midiInstruments = {
    {"acoustic_grand_piano",0}, {"bright_acoustic_piano",1}, {"electric_guitar_jazz",26},
    {"electric_bass_finger",33}, {"drum_kit",0} // drum uses channel 10
};

map<string,int> intVars;                  // integer variables
map<string,int> activeVars;               // loop variables
map<string,vector<Note>> variables;      // motifs/chords
map<int, Measure> measures;               // measure number -> measure
map<string, Stack> stacks;                // stack definitions

int tempo = 120;
string key = "C";
int currentMeasureNum = 0;

// ---------------------- Utilities ----------------------
int noteNameToSemitone(char note){
    switch(note){case 'C':return 0;case 'D':return 2;case 'E':return 4;
                  case 'F':return 5;case 'G':return 7;case 'A':return 9;case 'B':return 11;}
    return 0;
}

int parsePitch(const string &p){
    if(p.empty()) return 60;
    char note = p[0];
    int base = noteNameToSemitone(note);
    int octave = 4;
    for(char c: p){ if(c>='0' && c<='9') octave = c-'0'; }
    if(p.find('#')!=string::npos) base+=1;
    else if(p.find('b')!=string::npos) base-=1;
    return (octave+1)*12 + base;
}

double parseDuration(const string &d){
    if(d=="1/1") return 4.0;
    if(d=="1/2") return 2.0;
    if(d=="1/4") return 1.0;
    if(d=="1/8") return 0.5;
    return 1.0;
}

int evalInt(const string &s){
    if(s.empty()) return 0;
    if(isdigit(s[0])) return stoi(s);
    if(activeVars.count(s)) return activeVars[s];
    if(intVars.count(s)) return intVars[s];
    cerr<<"[ERROR] Unknown variable or literal: "<<s<<"\n";
    return 0;
}

int applyPitchOp(int midi, const string &op, int val){
    if(op=="up") return midi + val;
    if(op=="down") return midi - val;
    if(op=="upOctave") return midi + 12;
    if(op=="downOctave") return midi -12;
    return midi;
}

double applyDurationOp(double dur, const string &op, double val){
    if(op=="add") return dur + val;
    if(op=="subtract") return dur - val;
    if(op=="multiply") return dur * val;
    if(op=="divide") return dur / val;
    return dur;
}

// ---------------------- Execution Context ----------------------
struct ExecContext{
    string type;
    string loopVar;
    int loopCounter;
    int loopLimit;
    int loopStartLine;
    bool skipBlock;
};
vector<ExecContext> execStack;

// ---------------------- Trace ----------------------
void traceLine(int lineNum, const string &line){
    cout<<"[TRACE] Line "<<lineNum+1<<": "<<line<<"\n";
}

// ---------------------- Execute Line ----------------------
void executeLine(const string &line, int &lineNum, const vector<string> &lines){
    traceLine(lineNum,line);
    string token; stringstream ss(line); ss>>token;
    if(execStack.size() && execStack.back().skipBlock) return;

    try{
        if(token=="key"){ ss>>key; }
        else if(token=="tempo"){ string t; ss>>t; tempo=evalInt(t); }
        else if(token=="stack"){
            string stackName; ss>>stackName;
            string instTok, instName;
            ss>>instTok>>instName;
            Stack s; s.name=stackName;
            if(instTok=="instrument") s.instrument = instName;
            if(instName=="drum_kit") s.midiChannel = 9;
            else s.midiChannel = stacks.size()%15; // avoid channel 10 unless drum
            stacks[stackName]=s;
        }
        else if(token=="let"){
            string varName; ss>>varName;
            string eq; ss>>eq;
            string rest; getline(ss, rest);
            while(!rest.empty() && isspace(rest[0])) rest.erase(0,1);
            while(!rest.empty() && isspace(rest.back())) rest.pop_back();
            if(rest[0]=='[' && rest.back()==']'){
                rest = rest.substr(1,rest.size()-2);
                stringstream sseq(rest); string noteStr,durStr;
                vector<Note> seq;
                while(sseq >> noteStr){
                    if(!(sseq>>durStr)) durStr="1/4";
                    int midi = drumMap.count(noteStr)? drumMap[noteStr] : parsePitch(noteStr);
                    double dur = parseDuration(durStr);
                    seq.push_back({midi,dur,80,noteStr});
                }
                variables[varName] = seq;
            } else {
                int val = stoi(rest);
                intVars[varName]=val;
            }
        }
        else if(token=="for"){
            string varName,dots,limitStr; ss>>varName>>dots>>limitStr;
            int limit = evalInt(limitStr);
            ExecContext ctx; ctx.type="for"; ctx.loopVar=varName; ctx.loopCounter=1;
            ctx.loopLimit=limit; ctx.loopStartLine=lineNum+1; ctx.skipBlock=false;
            execStack.push_back(ctx); activeVars[varName]=1;
        }
        else if(token=="endfor"){
            if(execStack.empty()) return;
            ExecContext &ctx=execStack.back();
            if(ctx.type=="for" && ctx.loopCounter<ctx.loopLimit){
                ctx.loopCounter++; activeVars[ctx.loopVar]=ctx.loopCounter;
                lineNum=ctx.loopStartLine-1; ctx.skipBlock=false;
            } else { activeVars.erase(ctx.loopVar); execStack.pop_back(); }
        }
        else if(token=="measure"){
            string expr; ss>>expr;
            currentMeasureNum = evalInt(expr);
            if(!measures.count(currentMeasureNum)) measures[currentMeasureNum] = Measure();
        }
        else{
            size_t colon=line.find(':');
            if(colon==string::npos) return;
            string stackName=line.substr(0,colon);
            string rest=line.substr(colon+1); stringstream ss2(rest);
            string noteStr,durStr,op;
            if(currentMeasureNum==0){ cerr<<"[WARNING] No measure defined yet for line "<<lineNum+1<<"\n"; return; }
            if(!measures[currentMeasureNum].stacks.count(stackName))
                measures[currentMeasureNum].stacks[stackName]=stacks[stackName];
            while(ss2>>noteStr){
                if(!(ss2>>durStr)) durStr="1/4";
                int midi=drumMap.count(noteStr)? drumMap[noteStr]:parsePitch(noteStr);
                double dur=parseDuration(durStr);
                if(ss2>>op){
                    if(op=="up" || op=="down"){ string valStr; ss2>>valStr; midi=applyPitchOp(midi,op,evalInt(valStr)); }
                    else if(op=="upOctave"||op=="downOctave") midi=applyPitchOp(midi,op,0);
                    else if(op=="add"||op=="subtract"||op=="multiply"||op=="divide"){ string valStr; ss2>>valStr; dur=applyDurationOp(dur,op,stod(valStr)); }
                }
                measures[currentMeasureNum].stacks[stackName].notes.push_back({midi,dur,80,noteStr});
            }
        }
    }
    catch(const exception &e){ cerr<<"[ERROR] Exception at line "<<lineNum+1<<": "<<e.what()<<"\n"; }
    catch(...){ cerr<<"[ERROR] Unknown exception at line "<<lineNum+1<<"\n"; }
}

// ---------------------- Parse Script ----------------------
void parseScript(const string &filename){
    ifstream in(filename); string line;
    vector<string> lines;
    while(getline(in,line)){ if(line.empty()||line[0]=='#') continue; lines.push_back(line);}
    for(int i=0;i<lines.size();i++) executeLine(lines[i],i,lines);
}

// ---------------------- ABC Output ----------------------
void outputABC(const string &filename){
    ofstream out(filename);
    out<<"X:1\nT:Generated Song\nM:4/4\nL:1/4\nQ:"<<tempo<<"\nK:"<<key<<"\n";
    for(auto &s : stacks){
        out<<"[V:"<<s.first<<"]\n";
        for(auto &m : measures){
            if(m.second.stacks.count(s.first)){
                for(auto &n : m.second.stacks[s.first].notes){
                    out<<n.pitchStr<<" ";
                }
            }
        }
        out<<"\n";
    }
}

// ---------------------- MIDI Output (Simple SMF) ----------------------
#include "MidiFile.h" // optional: https://github.com/craigsapp/midifile
using namespace smf;

void outputMIDI(const string &filename){
smf::MidiFile midifile;
midifile.absoluteTicks();
midifile.setTicksPerQuarterNote(480);

int trackNum = 0;

for(auto &s : stacks){
    midifile.addTrack();
    int channel = s.second.midiChannel;
    int time = 0;

    if(channel != 9) {
        midifile.addTimbre(trackNum, 0, channel,
            midiInstruments[s.second.instrument]);
    }

    for(auto &m : measures){
        if(!m.second.stacks.count(s.first)) continue;

        for(auto &n : m.second.stacks[s.first].notes){
            int durTicks = int(n.duration * 480);

            midifile.addNoteOn(trackNum, time, channel, n.midiPitch, n.velocity);
            midifile.addNoteOff(trackNum, time + durTicks, channel, n.midiPitch);

            time += durTicks;
        }
    }

    trackNum++;
}

midifile.sortTracks();
midifile.write(filename);

    cout<<"[INFO] MIDI written to "<<filename<<"\n";
}

// ---------------------- Main ----------------------
int main(){
    try{
        parseScript("song.txt");
        cout<<"[INFO] Finished parsing script. Total measures: "<<measures.size()<<"\n";
    } catch(const exception &e){ cerr<<"[FATAL] Exception in main: "<<e.what()<<"\n"; }
      catch(...){ cerr<<"[FATAL] Unknown exception in main\n"; }

    outputABC("song.abc");
    outputMIDI("song.mid");
    return 0;
}
