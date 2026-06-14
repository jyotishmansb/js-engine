#pragma once
#include "lexer.h"
#include <memory>
#include <functional>
using namespace std;

enum NT {
    NProgram,NNum,NStr,NBool,NNull,NUndef,NId,NBin,NUn,NAssign,NUpdate,
    NLogic,NCond,NCall,NMember,NNew,NArr,NObj,NFuncExpr,NArrow,NSpread,
    NExprStmt,NVarDecl,NBlock,NIf,NFor,NForIn,NForOf,NWhile,NDoWhile,
    NSwitch,NCase,NReturn,NBreak,NContinue,NFuncDecl,NEmpty
};

struct Node;
using NP = shared_ptr<Node>;
struct ObjP { NP key,val; };

struct Node {
    NT type;
    double num=0; string str; bool bval=false;
    string name,op,kind;
    NP left,right,arg,test,cons,alt,callee,obj,prop,body,init,update;
    vector<NP> args,elems,stmts,cases;
    vector<ObjP> props;
    vector<string> params;
    string fname,iterVar,iterKind;
    NP iterObj;
    bool computed=false,prefix=true,isArrow=false,isExprBody=false;
    struct VD { string name; NP init; };
    vector<VD> decls;
    Node(NT t):type(t){}
};

NP mn(NT t){return make_shared<Node>(t);}

class Parser {
    vector<Tok>ts;size_t p=0;
    Tok&cur(){return ts[p];}
    Tok&pk(int o=1){return ts[min(p+(size_t)o,ts.size()-1)];}
    bool at(TT t){return cur().type==t;}
    Tok adv(){return ts[p++];}
    Tok expect(TT t){if(!at(t))throw runtime_error("Expected "+to_string(t)+" got '"+cur().val+"'");return adv();}
    bool match(TT t){if(at(t)){adv();return true;}return false;}
    void semi(){match(TSEMI);}
    bool isAsgn(){return at(TASSIGN)||at(TPLUSEQ)||at(TMINUSEQ)||at(TSTAREQ)||at(TSLASHEQ)||at(TPERCEQ);}

    // Program is the root node: a list of statements until end-of-file.
    NP parseProgram(){auto n=mn(NProgram);while(!at(TEOF))n->stmts.push_back(parseStmt());return n;}

    // Parses top-level and block-level statements such as loops, conditionals, and declarations.
    NP parseStmt(){
        if(at(TLBRACE))return parseBlock();
        if(at(TLET)||at(TCONST)||at(TVAR))return parseVarDecl();
        if(at(TIF))return parseIf();
        if(at(TFOR))return parseFor();
        if(at(TWHILE))return parseWhile();
        if(at(TDO))return parseDoWhile();
        if(at(TSWITCH))return parseSwitch();
        if(at(TFUNC)&&pk().type==TID)return parseFuncDecl();
        if(at(TRETURN)){adv();auto n=mn(NReturn);if(!at(TSEMI)&&!at(TRBRACE))n->arg=parseExpr();semi();return n;}
        if(at(TBREAK)){adv();semi();return mn(NBreak);}
        if(at(TCONTINUE)){adv();semi();return mn(NContinue);}
        if(at(TSEMI)){adv();return mn(NEmpty);}
        auto n=mn(NExprStmt);n->arg=parseExpr();semi();return n;
    }

    // A block creates a grouped statement list, later evaluated with a child environment.
    NP parseBlock(){expect(TLBRACE);auto n=mn(NBlock);while(!at(TRBRACE)&&!at(TEOF))n->stmts.push_back(parseStmt());expect(TRBRACE);return n;}

    // Parses let/const/var declarations, including comma-separated declarations.
    NP parseVarDecl(){
        auto n=mn(NVarDecl);n->kind=adv().val;
        do{Node::VD d;d.name=expect(TID).val;d.init=match(TASSIGN)?parseAssign():nullptr;n->decls.push_back(d);}while(match(TCOMMA));
        semi();return n;
    }

    NP parseIf(){adv();expect(TLPAREN);auto n=mn(NIf);n->test=parseExpr();expect(TRPAREN);n->cons=parseStmt();if(match(TELSE))n->alt=parseStmt();return n;}

    NP parseFor(){
        adv();expect(TLPAREN);
        if(at(TLET)||at(TCONST)||at(TVAR)){
            size_t sv=p;string kd=adv().val;
            if(at(TID)){string vn=adv().val;
                if(at(TIN)){adv();auto n=mn(NForIn);n->iterKind=kd;n->iterVar=vn;n->iterObj=parseExpr();expect(TRPAREN);n->body=parseStmt();return n;}
                if(at(TOF)){adv();auto n=mn(NForOf);n->iterKind=kd;n->iterVar=vn;n->iterObj=parseExpr();expect(TRPAREN);n->body=parseStmt();return n;}
            }
            p=sv;
        }
        auto n=mn(NFor);
        if(!at(TSEMI)){if(at(TLET)||at(TCONST)||at(TVAR))n->init=parseVarDecl();else{auto e=mn(NExprStmt);e->arg=parseExpr();semi();n->init=e;}}else semi();
        n->test=!at(TSEMI)?parseExpr():nullptr;semi();
        n->update=!at(TRPAREN)?parseExpr():nullptr;
        expect(TRPAREN);n->body=parseStmt();return n;
    }

    NP parseWhile(){adv();expect(TLPAREN);auto n=mn(NWhile);n->test=parseExpr();expect(TRPAREN);n->body=parseStmt();return n;}
    NP parseDoWhile(){adv();auto n=mn(NDoWhile);n->body=parseStmt();expect(TWHILE);expect(TLPAREN);n->test=parseExpr();expect(TRPAREN);semi();return n;}

    NP parseSwitch(){
        adv();expect(TLPAREN);auto n=mn(NSwitch);n->test=parseExpr();expect(TRPAREN);expect(TLBRACE);
        while(!at(TRBRACE)&&!at(TEOF)){
            auto c=mn(NCase);
            if(match(TCASE))c->test=parseExpr();else{expect(TDEFAULT);c->test=nullptr;}
            expect(TCOLON);
            while(!at(TCASE)&&!at(TDEFAULT)&&!at(TRBRACE)&&!at(TEOF))c->stmts.push_back(parseStmt());
            n->cases.push_back(c);
        }
        expect(TRBRACE);return n;
    }

    NP parseFuncDecl(){adv();auto n=mn(NFuncDecl);n->fname=expect(TID).val;n->params=parseParams();n->body=parseBlock();return n;}

    vector<string> parseParams(){
        expect(TLPAREN);vector<string>ps;
        while(!at(TRPAREN)){bool r=match(TSPREAD);string nm=expect(TID).val;if(r)nm="..."+nm;ps.push_back(nm);
            if(match(TASSIGN))parseAssign();if(!at(TRPAREN))expect(TCOMMA);}
        expect(TRPAREN);return ps;
    }

    NP parseExpr(){return parseAssign();}

    // Assignment is right-associative, so expressions like a = b = 1 work.
    NP parseAssign(){
        auto l=parseTernary();
        if(isAsgn()){auto n=mn(NAssign);n->op=adv().val;n->left=l;n->right=parseAssign();return n;}
        return l;
    }

    NP parseTernary(){
        auto e=parseOr();
        if(match(TQUESTION)){auto n=mn(NCond);n->test=e;n->cons=parseAssign();expect(TCOLON);n->alt=parseAssign();return n;}
        return e;
    }

    NP parseOr(){auto l=parseAnd();while(match(TOR)){auto n=mn(NLogic);n->op="||";n->left=l;n->right=parseAnd();l=n;}return l;}
    NP parseAnd(){auto l=parseEq();while(match(TAND)){auto n=mn(NLogic);n->op="&&";n->left=l;n->right=parseEq();l=n;}return l;}

    NP parseEq(){
        auto l=parseCmp();
        while(at(TEQ)||at(TNEQ)||at(TSEQ)||at(TSNEQ)){auto n=mn(NBin);n->op=adv().val;n->left=l;n->right=parseCmp();l=n;}
        return l;
    }

    NP parseCmp(){
        auto l=parseAdd();
        while(at(TLT)||at(TGT)||at(TLTE)||at(TGTE)||at(TINSTANCEOF)||at(TIN)){auto n=mn(NBin);n->op=adv().val;n->left=l;n->right=parseAdd();l=n;}
        return l;
    }

    NP parseAdd(){
        auto l=parseMul();
        while(at(TPLUS)||at(TMINUS)){auto n=mn(NBin);n->op=adv().val;n->left=l;n->right=parseMul();l=n;}
        return l;
    }

    NP parseMul(){
        auto l=parseExp();
        while(at(TSTAR)||at(TSLASH)||at(TPERCENT)){auto n=mn(NBin);n->op=adv().val;n->left=l;n->right=parseExp();l=n;}
        return l;
    }

    NP parseExp(){
        auto l=parseUnary();
        if(match(TPOWER)){auto n=mn(NBin);n->op="**";n->left=l;n->right=parseExp();return n;}
        return l;
    }

    NP parseUnary(){
        if(at(TNOT)||at(TMINUS)||at(TPLUS)||at(TTYPEOF)){auto n=mn(NUn);n->op=adv().val;n->arg=parseUnary();return n;}
        if(at(TINC)||at(TDEC)){auto n=mn(NUpdate);n->op=adv().val;n->prefix=true;n->arg=parsePostfix();return n;}
        return parsePostfix();
    }

    NP parsePostfix(){
        auto e=parseCallMember();
        if(at(TINC)||at(TDEC)){auto n=mn(NUpdate);n->op=adv().val;n->prefix=false;n->arg=e;return n;}
        return e;
    }

    NP parseCallMember(){
        auto o=at(TNEW)?parseNew():parsePrimary();
        while(true){
            if(at(TLPAREN)){auto n=mn(NCall);n->callee=o;n->args=parseArgList();o=n;}
            else if(match(TDOT)){auto n=mn(NMember);n->obj=o;n->computed=false;auto pr=mn(NId);pr->name=expect(TID).val;n->prop=pr;o=n;}
            else if(at(TLBRACK)){adv();auto n=mn(NMember);n->obj=o;n->computed=true;n->prop=parseExpr();expect(TRBRACK);o=n;}
            else break;
        }
        return o;
    }

    NP parseNew(){adv();auto n=mn(NNew);n->callee=parseCallMember();
        if(n->callee->type==NCall){n->args=n->callee->args;n->callee=n->callee->callee;}return n;}

    vector<NP> parseArgList(){
        expect(TLPAREN);vector<NP>as;
        while(!at(TRPAREN)&&!at(TEOF)){
            if(at(TSPREAD)){adv();auto s=mn(NSpread);s->arg=parseAssign();as.push_back(s);}
            else as.push_back(parseAssign());
            if(!at(TRPAREN))expect(TCOMMA);
        }
        expect(TRPAREN);return as;
    }

    bool tryArrow(NP&res){
        size_t sv=p;
        try{
            vector<string>ps;expect(TLPAREN);
            while(!at(TRPAREN)&&!at(TEOF)){bool r=match(TSPREAD);string nm=expect(TID).val;if(r)nm="..."+nm;ps.push_back(nm);if(match(TASSIGN))parseAssign();if(!at(TRPAREN))expect(TCOMMA);}
            expect(TRPAREN);
            if(!at(TARROW)){p=sv;return false;}
            adv();auto n=mn(NArrow);n->params=ps;n->isArrow=true;
            if(at(TLBRACE)){n->body=parseBlock();n->isExprBody=false;}else{n->body=parseAssign();n->isExprBody=true;}
            res=n;return true;
        }catch(...){p=sv;return false;}
    }

    NP parsePrimary(){
        if(at(TID)&&pk().type==TARROW){auto n=mn(NArrow);n->params.push_back(adv().val);expect(TARROW);n->isArrow=true;
            if(at(TLBRACE)){n->body=parseBlock();n->isExprBody=false;}else{n->body=parseAssign();n->isExprBody=true;}return n;}
        if(at(TNUM)){auto n=mn(NNum);n->num=stod(adv().val);return n;}
        if(at(TSTR)){auto n=mn(NStr);n->str=adv().val;return n;}
        if(at(TTRUE)){adv();auto n=mn(NBool);n->bval=true;return n;}
        if(at(TFALSE)){adv();auto n=mn(NBool);n->bval=false;return n;}
        if(at(TNULL)){adv();return mn(NNull);}
        if(at(TUNDEF)){adv();return mn(NUndef);}
        if(at(TID)){auto n=mn(NId);n->name=adv().val;return n;}
        if(at(TLPAREN)){NP ar;if(tryArrow(ar))return ar;adv();auto e=parseExpr();expect(TRPAREN);return e;}
        if(at(TLBRACK)){adv();auto n=mn(NArr);while(!at(TRBRACK)&&!at(TEOF)){
            if(at(TCOMMA)){n->elems.push_back(mn(NUndef));adv();continue;}
            if(at(TSPREAD)){adv();auto s=mn(NSpread);s->arg=parseAssign();n->elems.push_back(s);}
            else n->elems.push_back(parseAssign());
            if(!at(TRBRACK))match(TCOMMA);
        }expect(TRBRACK);return n;}
        if(at(TLBRACE))return parseObjLit();
        if(at(TFUNC))return parseFuncExpr();
        throw runtime_error("Unexpected: '"+cur().val+"'");
    }

    // Parses object literals, including shorthand properties, methods, and spread.
    NP parseObjLit(){
        adv();auto n=mn(NObj);
        while(!at(TRBRACE)&&!at(TEOF)){
            if(at(TSPREAD)){adv();auto s=mn(NSpread);s->arg=parseAssign();n->props.push_back({s,s});if(!at(TRBRACE))match(TCOMMA);continue;}
            NP key;
            if(at(TSTR)){key=mn(NStr);key->str=adv().val;}
            else if(at(TNUM)){key=mn(NNum);key->num=stod(adv().val);}
            else if(at(TLBRACK)){adv();key=parseExpr();expect(TRBRACK);}
            else{key=mn(NId);key->name=adv().val;}
            NP val;
            if(match(TCOLON))val=parseAssign();
            else if(at(TLPAREN)){val=mn(NFuncExpr);val->params=parseParams();val->body=parseBlock();}
            else{val=mn(NId);val->name=key->name;}
            n->props.push_back({key,val});
            if(!at(TRBRACE))match(TCOMMA);
        }
        expect(TRBRACE);return n;
    }

    NP parseFuncExpr(){adv();auto n=mn(NFuncExpr);if(at(TID))n->fname=adv().val;n->params=parseParams();n->body=parseBlock();return n;}

public:
    Parser(const vector<Tok>&t):ts(t){}

    // Entry point used by main.cpp after lexing.
    NP parse(){return parseProgram();}
};
