#pragma once
#include <string>
#include <vector>
#include <map>
#include <cctype>
#include <stdexcept>
using namespace std;

enum TT {
    TNUM,TSTR,TID,TLET,TCONST,TVAR,TIF,TELSE,TFOR,TWHILE,TDO,TSWITCH,TCASE,TDEFAULT,
    TBREAK,TCONTINUE,TFUNC,TRETURN,TTRUE,TFALSE,TNULL,TUNDEF,TNEW,TTYPEOF,TINSTANCEOF,
    TIN,TOF,TPLUS,TMINUS,TSTAR,TSLASH,TPERCENT,TPOWER,TASSIGN,TPLUSEQ,TMINUSEQ,TSTAREQ,
    TSLASHEQ,TPERCEQ,TEQ,TNEQ,TSEQ,TSNEQ,TLT,TGT,TLTE,TGTE,TAND,TOR,TNOT,TINC,TDEC,
    TLPAREN,TRPAREN,TLBRACE,TRBRACE,TLBRACK,TRBRACK,TSEMI,TCOMMA,TDOT,TCOLON,TQUESTION,
    TARROW,TSPREAD,TEOF
};

struct Tok { TT type; string val; };

class Lexer {
    string s; size_t p=0;
    char c(){return p<s.size()?s[p]:0;}
    char pk(){return p+1<s.size()?s[p+1]:0;}
    void adv(){p++;}

    // Skips whitespace and both single-line and block comments.
    void skip(){
        while(p<s.size()){
            if(isspace((unsigned char)c()))adv();
            else if(c()=='/'&&pk()=='/'){while(p<s.size()&&c()!='\n')adv();}
            else if(c()=='/'&&pk()=='*'){adv();adv();while(p<s.size()&&!(c()=='*'&&pk()=='/'))adv();if(p<s.size()){adv();adv();}}
            else break;
        }
    }
    Tok num(){
        string r;
        while(p<s.size()&&(isdigit((unsigned char)c())||c()=='.'))r+=c(),adv();
        if(p<s.size()&&(c()=='e'||c()=='E')){r+=c();adv();if(p<s.size()&&(c()=='+'||c()=='-'))r+=c(),adv();while(p<s.size()&&isdigit((unsigned char)c()))r+=c(),adv();}
        return{TNUM,r};
    }
    Tok str(char q){
        adv();string r;
        while(p<s.size()&&c()!=q){
            if(c()=='\\'){adv();switch(c()){case'n':r+='\n';break;case't':r+='\t';break;case'\\':r+='\\';break;case'\'':r+='\'';break;case'"':r+='"';break;case'`':r+='`';break;default:r+=c();}}
            else r+=c();
            adv();
        }
        if(p<s.size())adv();
        return{TSTR,r};
    }
    Tok id(){
        string r;
        while(p<s.size()&&(isalnum((unsigned char)c())||c()=='_'||c()=='$'))r+=c(),adv();
        static map<string,TT>kw={{"let",TLET},{"const",TCONST},{"var",TVAR},{"if",TIF},{"else",TELSE},{"for",TFOR},{"while",TWHILE},{"do",TDO},{"switch",TSWITCH},{"case",TCASE},{"default",TDEFAULT},{"break",TBREAK},{"continue",TCONTINUE},{"function",TFUNC},{"return",TRETURN},{"true",TTRUE},{"false",TFALSE},{"null",TNULL},{"undefined",TUNDEF},{"new",TNEW},{"typeof",TTYPEOF},{"instanceof",TINSTANCEOF},{"in",TIN},{"of",TOF}};
        auto it=kw.find(r);
        return{it!=kw.end()?it->second:TID,r};
    }
public:
    Lexer(const string&src):s(src){}

    // Converts raw JavaScript source code into a token stream for the parser.
    vector<Tok> tokenize(){
        vector<Tok>ts;
        while(p<s.size()){
            skip();if(p>=s.size())break;
            if(isdigit((unsigned char)c())||(c()=='.'&&isdigit((unsigned char)pk()))){ts.push_back(num());continue;}
            if(c()=='"'||c()=='\''||c()=='`'){ts.push_back(str(c()));continue;}
            if(isalpha((unsigned char)c())||c()=='_'||c()=='$'){ts.push_back(id());continue;}
            char ch=c();adv();
            switch(ch){
            case'+':if(c()=='+'){adv();ts.push_back({TINC,"++"});}else if(c()=='='){adv();ts.push_back({TPLUSEQ,"+="});}else ts.push_back({TPLUS,"+"});break;
            case'-':if(c()=='-'){adv();ts.push_back({TDEC,"--"});}else if(c()=='='){adv();ts.push_back({TMINUSEQ,"-="});}else ts.push_back({TMINUS,"-"});break;
            case'*':if(c()=='*'){adv();ts.push_back({TPOWER,"**"});}else if(c()=='='){adv();ts.push_back({TSTAREQ,"*="});}else ts.push_back({TSTAR,"*"});break;
            case'/':if(c()=='='){adv();ts.push_back({TSLASHEQ,"/="});}else ts.push_back({TSLASH,"/"});break;
            case'%':if(c()=='='){adv();ts.push_back({TPERCEQ,"%="});}else ts.push_back({TPERCENT,"%"});break;
            case'=':if(c()=='>'){adv();ts.push_back({TARROW,"=>"});}else if(c()=='='){adv();if(c()=='='){adv();ts.push_back({TSEQ,"==="});}else ts.push_back({TEQ,"=="});}else ts.push_back({TASSIGN,"="});break;
            case'!':if(c()=='='){adv();if(c()=='='){adv();ts.push_back({TSNEQ,"!=="});}else ts.push_back({TNEQ,"!="});}else ts.push_back({TNOT,"!"});break;
            case'<':if(c()=='='){adv();ts.push_back({TLTE,"<="});}else ts.push_back({TLT,"<"});break;
            case'>':if(c()=='='){adv();ts.push_back({TGTE,">="});}else ts.push_back({TGT,">"});break;
            case'&':if(c()=='&'){adv();ts.push_back({TAND,"&&"});}break;
            case'|':if(c()=='|'){adv();ts.push_back({TOR,"||"});}break;
            case'?':ts.push_back({TQUESTION,"?"});break;
            case'.':if(c()=='.'&&pk()=='.'){adv();adv();ts.push_back({TSPREAD,"..."});}else ts.push_back({TDOT,"."});break;
            case'(':ts.push_back({TLPAREN,"("});break;case')':ts.push_back({TRPAREN,")"});break;
            case'{':ts.push_back({TLBRACE,"{"});break;case'}':ts.push_back({TRBRACE,"}"});break;
            case'[':ts.push_back({TLBRACK,"["});break;case']':ts.push_back({TRBRACK,"]"});break;
            case';':ts.push_back({TSEMI,";"});break;case',':ts.push_back({TCOMMA,","});break;
            case':':ts.push_back({TCOLON,":"});break;
            default:throw runtime_error(string("Bad char: ")+ch);
            }
        }
        ts.push_back({TEOF,""});
        return ts;
    }
};
