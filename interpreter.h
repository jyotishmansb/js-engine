#pragma once
#include "parser.h"
#include "builtins.h"
#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <stdexcept>
#include <cmath>

using namespace std;

struct ReturnSignal { Val val; };
struct BreakSignal {};
struct ContinueSignal {};

// Walks the AST and executes each JavaScript construct.
class Interpreter {
    // Evaluates arithmetic, comparison, equality, in, and instanceof operators.
    Val evalBin(NP node, shared_ptr<Env> env) {
        Val l = eval(node->left, env);
        Val r = eval(node->right, env);
        string op = node->op;
        
        if (op == "+") {
            if (l.type == VStr || r.type == VStr) {
                return Val::String(l.toString() + r.toString());
            }
            return Val::Number(l.toNumber() + r.toNumber());
        }
        if (op == "-") return Val::Number(l.toNumber() - r.toNumber());
        if (op == "*") return Val::Number(l.toNumber() * r.toNumber());
        if (op == "/") return Val::Number(l.toNumber() / r.toNumber());
        if (op == "%") return Val::Number(fmod(l.toNumber(), r.toNumber()));
        if (op == "**") return Val::Number(pow(l.toNumber(), r.toNumber()));
        
        if (op == "==") return Val::Boolean(looseEqual(l, r));
        if (op == "===") return Val::Boolean(strictEqual(l, r));
        if (op == "!=") return Val::Boolean(!looseEqual(l, r));
        if (op == "!==") return Val::Boolean(!strictEqual(l, r));
        
        if (op == "<") return Val::Boolean(compareLessThan(l, r));
        if (op == ">") return Val::Boolean(compareLessThan(r, l));
        if (op == "<=") return Val::Boolean(compareLessThan(l, r) || strictEqual(l, r));
        if (op == ">=") return Val::Boolean(compareLessThan(r, l) || strictEqual(l, r));
        
        if (op == "in") {
            if (r.type != VObj) throw runtime_error("Right-hand side of 'in' must be an object");
            return Val::Boolean(r.obj->find(l.toString()) != r.obj->end());
        }
        if (op == "instanceof") {
            return Val::Boolean(l.type == VObj && r.type == VNative);
        }
        throw runtime_error("Unknown binary operator: " + op);
    }
    
    // Evaluates unary operators such as !, +, -, and typeof.
    Val evalUn(NP node, shared_ptr<Env> env) {
        Val arg = eval(node->arg, env);
        if (node->op == "!") return Val::Boolean(!arg.isTruthy());
        if (node->op == "-") return Val::Number(-arg.toNumber());
        if (node->op == "+") return Val::Number(arg.toNumber());
        if (node->op == "typeof") {
            if (arg.type == VNum) return Val::String("number");
            if (arg.type == VStr) return Val::String("string");
            if (arg.type == VBool) return Val::String("boolean");
            if (arg.type == VNull) return Val::String("object");
            if (arg.type == VUndef) return Val::String("undefined");
            if (arg.type == VArr || arg.type == VObj) return Val::String("object");
            if (arg.type == VFunc || arg.type == VNative) return Val::String("function");
            return Val::String("undefined");
        }
        throw runtime_error("Unknown unary operator: " + node->op);
    }
    
    // Handles assignment to variables and object/array members.
    Val evalAssign(NP node, shared_ptr<Env> env) {
        Val r = eval(node->right, env);
        string op = node->op;
        
        if (node->left->type == NId) {
            string name = node->left->name;
            if (op == "=") {
                env->assign(name, r);
                return r;
            }
            Val l = env->lookup(name);
            Val newVal;
            if (op == "+=") {
                if (l.type == VStr || r.type == VStr) newVal = Val::String(l.toString() + r.toString());
                else newVal = Val::Number(l.toNumber() + r.toNumber());
            } else if (op == "-=") newVal = Val::Number(l.toNumber() - r.toNumber());
            else if (op == "*=") newVal = Val::Number(l.toNumber() * r.toNumber());
            else if (op == "/=") newVal = Val::Number(l.toNumber() / r.toNumber());
            else if (op == "%=") newVal = Val::Number(fmod(l.toNumber(), r.toNumber()));
            else throw runtime_error("Unknown assignment operator: " + op);
            
            env->assign(name, newVal);
            return newVal;
        }
        else if (node->left->type == NMember) {
            NP memNode = node->left;
            Val objVal = eval(memNode->obj, env);
            if (objVal.type != VObj && objVal.type != VArr && objVal.type != VFunc && objVal.type != VNative) {
                throw runtime_error("Cannot set property on non-object");
            }
            string propName = memNode->computed ? eval(memNode->prop, env).toString() : memNode->prop->name;
            
            if (op == "=") {
                if (objVal.type == VArr) {
                    int idx = stoi(propName);
                    if (idx >= (int)objVal.arr->size()) objVal.arr->resize(idx + 1, Val::Undefined());
                    (*objVal.arr)[idx] = r;
                } else {
                    (*objVal.obj)[propName] = r;
                }
                return r;
            }
            
            Val l;
            if (objVal.type == VArr) {
                int idx = stoi(propName);
                l = (idx >= 0 && idx < (int)objVal.arr->size()) ? (*objVal.arr)[idx] : Val::Undefined();
            } else {
                auto it = objVal.obj->find(propName);
                l = (it != objVal.obj->end()) ? it->second : Val::Undefined();
            }
            
            Val newVal;
            if (op == "+=") {
                if (l.type == VStr || r.type == VStr) newVal = Val::String(l.toString() + r.toString());
                else newVal = Val::Number(l.toNumber() + r.toNumber());
            } else if (op == "-=") newVal = Val::Number(l.toNumber() - r.toNumber());
            else if (op == "*=") newVal = Val::Number(l.toNumber() * r.toNumber());
            else if (op == "/=") newVal = Val::Number(l.toNumber() / r.toNumber());
            else if (op == "%=") newVal = Val::Number(fmod(l.toNumber(), r.toNumber()));
            
            if (objVal.type == VArr) {
                int idx = stoi(propName);
                if (idx >= (int)objVal.arr->size()) objVal.arr->resize(idx + 1, Val::Undefined());
                (*objVal.arr)[idx] = newVal;
            } else {
                (*objVal.obj)[propName] = newVal;
            }
            return newVal;
        }
        throw runtime_error("Invalid left-hand side in assignment");
    }
    
    // Handles prefix/postfix ++ and -- for variables and members.
    Val evalUpdate(NP node, shared_ptr<Env> env) {
        string op = node->op;
        bool prefix = node->prefix;
        
        if (node->arg->type == NId) {
            string name = node->arg->name;
            Val oldVal = env->lookup(name);
            double oldNum = oldVal.toNumber();
            double newNum = (op == "++") ? oldNum + 1 : oldNum - 1;
            env->assign(name, Val::Number(newNum));
            return Val::Number(prefix ? newNum : oldNum);
        }
        else if (node->arg->type == NMember) {
            NP memNode = node->arg;
            Val objVal = eval(memNode->obj, env);
            if (objVal.type != VObj && objVal.type != VArr && objVal.type != VFunc && objVal.type != VNative) {
                throw runtime_error("Cannot update property of non-object");
            }
            string propName = memNode->computed ? eval(memNode->prop, env).toString() : memNode->prop->name;
            
            Val oldVal;
            if (objVal.type == VArr) {
                int idx = stoi(propName);
                oldVal = (idx >= 0 && idx < (int)objVal.arr->size()) ? (*objVal.arr)[idx] : Val::Undefined();
            } else {
                auto it = objVal.obj->find(propName);
                oldVal = (it != objVal.obj->end()) ? it->second : Val::Undefined();
            }
            
            double oldNum = oldVal.toNumber();
            double newNum = (op == "++") ? oldNum + 1 : oldNum - 1;
            
            if (objVal.type == VArr) {
                int idx = stoi(propName);
                if (idx >= (int)objVal.arr->size()) objVal.arr->resize(idx + 1, Val::Undefined());
                (*objVal.arr)[idx] = Val::Number(newNum);
            } else {
                (*objVal.obj)[propName] = Val::Number(newNum);
            }
            return Val::Number(prefix ? newNum : oldNum);
        }
        throw runtime_error("Invalid operand in update expression");
    }
    
    // Implements short-circuit behavior for && and ||.
    Val evalLogic(NP node, shared_ptr<Env> env) {
        Val l = eval(node->left, env);
        if (node->op == "||") {
            if (l.isTruthy()) return l;
            return eval(node->right, env);
        } else if (node->op == "&&") {
            if (!l.isTruthy()) return l;
            return eval(node->right, env);
        }
        throw runtime_error("Unknown logical operator: " + node->op);
    }
    
    Val evalCond(NP node, shared_ptr<Env> env) {
        Val test = eval(node->test, env);
        if (test.isTruthy()) return eval(node->cons, env);
        return eval(node->alt, env);
    }
    
    // Evaluates function calls and expands spread arguments.
    Val evalCall(NP node, shared_ptr<Env> env) {
        Val callee = eval(node->callee, env);
        vector<Val> args;
        for (auto& a : node->args) {
            if (a->type == NSpread) {
                Val sa = eval(a->arg, env);
                if (sa.type == VArr) {
                    args.insert(args.end(), sa.arr->begin(), sa.arr->end());
                } else if (sa.type == VStr) {
                    for (char c : sa.str) args.push_back(Val::String(string(1, c)));
                }
            } else {
                args.push_back(eval(a, env));
            }
        }
        return callFunction(callee, args);
    }
    
    // Reads properties from arrays, strings, numbers, objects, and functions.
    Val evalMember(NP node, shared_ptr<Env> env) {
        Val objVal = eval(node->obj, env);
        string propName = node->computed ? eval(node->prop, env).toString() : node->prop->name;
        
        if (objVal.type == VArr) {
            if (propName == "length") return Val::Number(objVal.arr->size());
            try {
                size_t idx;
                int i = stoi(propName, &idx);
                if (i >= 0 && i < (int)objVal.arr->size()) return (*objVal.arr)[i];
                return Val::Undefined();
            } catch (...) {}
            
            return getArrayMethod(propName, objVal.arr, [this](const Val& f, const vector<Val>& args) {
                return this->callFunction(f, args);
            });
        }
        
        if (objVal.type == VStr) {
            if (propName == "length") return Val::Number(objVal.str.size());
            return getStringMethod(propName, objVal.str);
        }
        
        if (objVal.type == VNum) {
            return getNumberMethod(propName, objVal.num);
        }
        
        if (objVal.type == VObj || objVal.type == VFunc || objVal.type == VNative) {
            auto it = objVal.obj->find(propName);
            if (it != objVal.obj->end()) return it->second;
            return Val::Undefined();
        }
        return Val::Undefined();
    }
    
    // Handles new Date(...) and other native constructors.
    Val evalNew(NP node, shared_ptr<Env> env) {
        Val callee = eval(node->callee, env);
        vector<Val> args;
        for (auto& a : node->args) {
            if (a->type == NSpread) {
                Val sa = eval(a->arg, env);
                if (sa.type == VArr) {
                    args.insert(args.end(), sa.arr->begin(), sa.arr->end());
                }
            } else {
                args.push_back(eval(a, env));
            }
        }
        if (callee.type == VNative) {
            return callee.native(args);
        }
        throw runtime_error("new called on non-constructor");
    }
    
    // Builds array literals and expands spread elements.
    Val evalArr(NP node, shared_ptr<Env> env) {
        vector<Val> elems;
        for (auto& el : node->elems) {
            if (el->type == NSpread) {
                Val sa = eval(el->arg, env);
                if (sa.type == VArr) {
                    elems.insert(elems.end(), sa.arr->begin(), sa.arr->end());
                } else if (sa.type == VStr) {
                    for (char c : sa.str) elems.push_back(Val::String(string(1, c)));
                }
            } else if (el->type == NUndef) {
                elems.push_back(Val::Undefined());
            } else {
                elems.push_back(eval(el, env));
            }
        }
        return Val::Array(elems);
    }
    
    // Builds object literals, including computed keys and spread properties.
    Val evalObj(NP node, shared_ptr<Env> env) {
        Val obj = Val::Object();
        for (auto& prop : node->props) {
            if (prop.key->type == NSpread) {
                Val sa = eval(prop.key->arg, env);
                if (sa.type == VObj) {
                    for (auto& pair : *sa.obj) {
                        (*obj.obj)[pair.first] = pair.second;
                    }
                }
            } else {
                string keyName;
                if (prop.key->type == NStr) keyName = prop.key->str;
                else if (prop.key->type == NNum) {
                    if (prop.key->num == (long long)prop.key->num) keyName = to_string((long long)prop.key->num);
                    else {
                        ostringstream ss;
                        ss << prop.key->num;
                        keyName = ss.str();
                    }
                }
                else if (prop.key->type == NId) keyName = prop.key->name;
                else keyName = eval(prop.key, env).toString();
                
                Val val = eval(prop.val, env);
                (*obj.obj)[keyName] = val;
            }
        }
        return obj;
    }
    
    Val evalFuncExpr(NP node, shared_ptr<Env> env) {
        return Val::Func(node->params, node->body, env, false, false);
    }
    
    Val evalArrow(NP node, shared_ptr<Env> env) {
        return Val::Func(node->params, node->body, env, true, node->isExprBody);
    }
    
    Val evalVarDecl(NP node, shared_ptr<Env> env) {
        bool cnst = (node->kind == "const");
        for (auto& decl : node->decls) {
            Val initVal = decl.init ? eval(decl.init, env) : Val::Undefined();
            env->define(decl.name, initVal, cnst);
        }
        return Val::Undefined();
    }
    
    // Evaluates a block inside a child lexical environment.
    Val evalBlock(NP node, shared_ptr<Env> env) {
        auto blockEnv = make_shared<Env>(env);
        for (auto& stmt : node->stmts) {
            eval(stmt, blockEnv);
        }
        return Val::Undefined();
    }
    
    // Runs classic for(init; test; update) loops.
    Val evalFor(NP node, shared_ptr<Env> env) {
        auto loopEnv = make_shared<Env>(env);
        if (node->init) {
            eval(node->init, loopEnv);
        }
        while (true) {
            if (node->test) {
                Val cond = eval(node->test, loopEnv);
                if (!cond.isTruthy()) break;
            }
            try {
                eval(node->body, loopEnv);
            } catch (BreakSignal&) {
                break;
            } catch (ContinueSignal&) {
                // fall through to update
            }
            if (node->update) {
                eval(node->update, loopEnv);
            }
        }
        return Val::Undefined();
    }
    
    // Runs for..in over object keys or array indexes.
    Val evalForIn(NP node, shared_ptr<Env> env) {
        Val objVal = eval(node->iterObj, env);
        vector<string> keys;
        if (objVal.type == VObj) {
            for (auto& pair : *objVal.obj) keys.push_back(pair.first);
        } else if (objVal.type == VArr) {
            for (size_t i = 0; i < objVal.arr->size(); ++i) keys.push_back(to_string(i));
        }
        
        for (auto& key : keys) {
            auto iterEnv = make_shared<Env>(env);
            iterEnv->define(node->iterVar, Val::String(key), node->iterKind == "const");
            try {
                eval(node->body, iterEnv);
            } catch (BreakSignal&) {
                break;
            } catch (ContinueSignal&) {
                continue;
            }
        }
        return Val::Undefined();
    }
    
    // Runs for..of over array values or string characters.
    Val evalForOf(NP node, shared_ptr<Env> env) {
        Val objVal = eval(node->iterObj, env);
        vector<Val> values;
        if (objVal.type == VArr) {
            values = *objVal.arr;
        } else if (objVal.type == VStr) {
            for (char c : objVal.str) values.push_back(Val::String(string(1, c)));
        } else {
            throw runtime_error("Right-hand side of for..of is not iterable");
        }
        
        for (auto& val : values) {
            auto iterEnv = make_shared<Env>(env);
            iterEnv->define(node->iterVar, val, node->iterKind == "const");
            try {
                eval(node->body, iterEnv);
            } catch (BreakSignal&) {
                break;
            } catch (ContinueSignal&) {
                continue;
            }
        }
        return Val::Undefined();
    }
    
    // Runs while loops, including break and continue control flow.
    Val evalWhile(NP node, shared_ptr<Env> env) {
        while (true) {
            Val cond = eval(node->test, env);
            if (!cond.isTruthy()) break;
            try {
                eval(node->body, env);
            } catch (BreakSignal&) {
                break;
            } catch (ContinueSignal&) {
                continue;
            }
        }
        return Val::Undefined();
    }
    
    // Runs do..while loops at least once.
    Val evalDoWhile(NP node, shared_ptr<Env> env) {
        while (true) {
            try {
                eval(node->body, env);
            } catch (BreakSignal&) {
                break;
            } catch (ContinueSignal&) {
                // fall through to test
            }
            Val cond = eval(node->test, env);
            if (!cond.isTruthy()) break;
        }
        return Val::Undefined();
    }
    
    // Evaluates switch cases with fall-through until break.
    Val evalSwitch(NP node, shared_ptr<Env> env) {
        Val testVal = eval(node->test, env);
        auto switchEnv = make_shared<Env>(env);
        
        try {
            size_t numCases = node->cases.size();
            size_t matchIndex = numCases;
            size_t defaultIndex = numCases;
            
            for (size_t i = 0; i < numCases; ++i) {
                auto& c = node->cases[i];
                if (!c->test) {
                    defaultIndex = i;
                    continue;
                }
                Val caseVal = eval(c->test, env);
                if (strictEqual(testVal, caseVal)) {
                    matchIndex = i;
                    break;
                }
            }
            
            size_t startIndex = (matchIndex < numCases) ? matchIndex : defaultIndex;
            if (startIndex < numCases) {
                for (size_t i = startIndex; i < numCases; ++i) {
                    for (auto& stmt : node->cases[i]->stmts) {
                        eval(stmt, switchEnv);
                    }
                }
            }
        } catch (BreakSignal&) {
            // break exited switch block
        }
        return Val::Undefined();
    }
    
    // Stores a function declaration in the current environment.
    Val evalFuncDecl(NP node, shared_ptr<Env> env) {
        Val fn = Val::Func(node->params, node->body, env, false, false);
        env->define(node->fname, fn);
        return Val::Undefined();
    }

public:
    // Invokes either a native C++ built-in or a user-defined JavaScript function.
    Val callFunction(const Val& fn, const vector<Val>& args) {
        if (fn.type == VNative) {
            return fn.native(args);
        }
        if (fn.type == VFunc) {
            auto callEnv = make_shared<Env>(fn.closure);
            size_t numParams = fn.params.size();
            for (size_t i = 0; i < numParams; ++i) {
                string paramName = fn.params[i];
                if (paramName.compare(0, 3, "...") == 0) {
                    string restName = paramName.substr(3);
                    vector<Val> restArgs;
                    for (size_t j = i; j < args.size(); ++j) {
                        restArgs.push_back(args[j]);
                    }
                    callEnv->define(restName, Val::Array(restArgs));
                    break;
                } else {
                    Val argVal = (i < args.size()) ? args[i] : Val::Undefined();
                    callEnv->define(paramName, argVal);
                }
            }
            
            if (fn.isExprBody) {
                return eval(fn.body, callEnv);
            } else {
                try {
                    eval(fn.body, callEnv);
                } catch (ReturnSignal& sig) {
                    return sig.val;
                }
                return Val::Undefined();
            }
        }
        throw runtime_error("Called a non-callable value");
    }
    
    // Main AST dispatcher. Every node type eventually comes through here.
    Val eval(NP node, shared_ptr<Env> env) {
        if (!node) return Val::Undefined();
        
        switch (node->type) {
            case NProgram: {
                Val last = Val::Undefined();
                for (auto& stmt : node->stmts) last = eval(stmt, env);
                return last;
            }
            case NNum: return Val::Number(node->num);
            case NStr: return Val::String(node->str);
            case NBool: return Val::Boolean(node->bval);
            case NNull: return Val::Null();
            case NUndef: return Val::Undefined();
            case NId: return env->lookup(node->name);
            
            case NBin: return evalBin(node, env);
            case NUn: return evalUn(node, env);
            case NAssign: return evalAssign(node, env);
            case NUpdate: return evalUpdate(node, env);
            case NLogic: return evalLogic(node, env);
            case NCond: return evalCond(node, env);
            
            case NCall: return evalCall(node, env);
            case NMember: return evalMember(node, env);
            case NNew: return evalNew(node, env);
            case NArr: return evalArr(node, env);
            case NObj: return evalObj(node, env);
            
            case NFuncExpr: return evalFuncExpr(node, env);
            case NArrow: return evalArrow(node, env);
            
            case NExprStmt: return eval(node->arg, env);
            case NVarDecl: return evalVarDecl(node, env);
            case NBlock: return evalBlock(node, env);
            case NIf: {
                Val cond = eval(node->test, env);
                if (cond.isTruthy()) return eval(node->cons, env);
                else if (node->alt) return eval(node->alt, env);
                return Val::Undefined();
            }
            case NFor: return evalFor(node, env);
            case NForIn: return evalForIn(node, env);
            case NForOf: return evalForOf(node, env);
            case NWhile: return evalWhile(node, env);
            case NDoWhile: return evalDoWhile(node, env);
            case NSwitch: return evalSwitch(node, env);
            
            case NReturn: {
                Val val = node->arg ? eval(node->arg, env) : Val::Undefined();
                throw ReturnSignal{val};
            }
            case NBreak: throw BreakSignal{};
            case NContinue: throw ContinueSignal{};
            case NFuncDecl: return evalFuncDecl(node, env);
            case NEmpty: return Val::Undefined();
            default:
                throw runtime_error("Unknown AST Node Type");
        }
    }
};
