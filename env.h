#pragma once
#include "val.h"
#include <unordered_map>
#include <string>
#include <memory>
#include <stdexcept>

using namespace std;

struct Env {
    shared_ptr<Env> parent;
    unordered_map<string, Val> vars;
    unordered_map<string, bool> isConst;
    
    Env(shared_ptr<Env> p = nullptr) : parent(p) {}
    
    void define(const string& name, Val v, bool cnst = false) {
        vars[name] = v;
        isConst[name] = cnst;
    }
    
    void assign(const string& name, Val v) {
        auto cur = this;
        while (cur) {
            auto it = cur->vars.find(name);
            if (it != cur->vars.end()) {
                if (cur->isConst[name]) {
                    throw runtime_error("Assignment to constant variable: " + name);
                }
                it->second = v;
                return;
            }
            cur = cur->parent.get();
        }
        // Assign to global if not declared anywhere
        getGlobal()->define(name, v);
    }
    
    Val lookup(const string& name) {
        auto cur = this;
        while (cur) {
            auto it = cur->vars.find(name);
            if (it != cur->vars.end()) return it->second;
            cur = cur->parent.get();
        }
        throw runtime_error("Variable not found: " + name);
    }
    
private:
    Env* getGlobal() {
        Env* cur = this;
        while (cur->parent) {
            cur = cur->parent.get();
        }
        return cur;
    }
};
