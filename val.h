#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include <functional>
#include <sstream>
#include <cmath>
#include <algorithm>
#include <iomanip>
#include <limits>

using namespace std;

// Forward declaration of Node (NP) from parser.h
struct Node;
using NP = shared_ptr<Node>;

enum ValType {
    VNum, VStr, VBool, VNull, VUndef, VObj, VArr, VFunc, VNative
};

struct Env;

// Runtime representation for every JavaScript value handled by the interpreter.
struct Val {
    ValType type = VUndef;
    double num = 0;
    string str;
    bool bval = false;
    
    shared_ptr<unordered_map<string, Val>> obj = nullptr;
    shared_ptr<vector<Val>> arr = nullptr;
    
    // Functions
    vector<string> params;
    NP body = nullptr;
    shared_ptr<Env> closure = nullptr;
    bool isArrow = false;
    bool isExprBody = false;
    
    // Native bindings
    function<Val(const vector<Val>&)> native = nullptr;
    
    static Val Number(double n) { Val v; v.type = VNum; v.num = n; return v; }
    static Val String(string s) { Val v; v.type = VStr; v.str = s; return v; }
    static Val Boolean(bool b) { Val v; v.type = VBool; v.bval = b; return v; }
    static Val Null() { Val v; v.type = VNull; return v; }
    static Val Undefined() { Val v; v.type = VUndef; return v; }
    static Val Array(vector<Val> a = {}) {
        Val v; v.type = VArr; v.arr = make_shared<vector<Val>>(a); return v;
    }
    static Val Object() {
        Val v; v.type = VObj; v.obj = make_shared<unordered_map<string, Val>>(); return v;
    }
    static Val Func(const vector<string>& p, NP b, shared_ptr<Env> c, bool arrow = false, bool expr = false) {
        Val v; v.type = VFunc; v.params = p; v.body = b; v.closure = c; v.isArrow = arrow; v.isExprBody = expr;
        v.obj = make_shared<unordered_map<string, Val>>();
        return v;
    }
    static Val Native(function<Val(const vector<Val>&)> fn) {
        Val v; v.type = VNative; v.native = fn;
        v.obj = make_shared<unordered_map<string, Val>>();
        return v;
    }
    
    // Implements JavaScript-style truthiness for if, loops, &&, ||, and Boolean().
    bool isTruthy() const {
        if (type == VUndef || type == VNull) return false;
        if (type == VBool) return bval;
        if (type == VNum) return num != 0 && !isnan(num);
        if (type == VStr) return !str.empty();
        return true;
    }
    
    // Converts values using JavaScript-like string conversion rules.
    string toString() const {
        if (type == VUndef) return "undefined";
        if (type == VNull) return "null";
        if (type == VBool) return bval ? "true" : "false";
        if (type == VNum) {
            if (num == (long long)num) return to_string((long long)num);
            ostringstream ss;
            ss << num;
            return ss.str();
        }
        if (type == VStr) return str;
        if (type == VArr) {
            string r;
            for (size_t i = 0; i < arr->size(); ++i) {
                if (i > 0) r += ",";
                if ((*arr)[i].type != VNull && (*arr)[i].type != VUndef) {
                    r += (*arr)[i].toString();
                }
            }
            return r;
        }
        if (type == VObj) return "[object Object]";
        if (type == VFunc || type == VNative) return "[function]";
        return "";
    }
    
    // Converts values using JavaScript-like numeric coercion rules.
    double toNumber() const {
        if (type == VUndef) return numeric_limits<double>::quiet_NaN();
        if (type == VNull) return 0;
        if (type == VBool) return bval ? 1 : 0;
        if (type == VNum) return num;
        if (type == VStr) {
            if (str.empty()) return 0;
            try {
                size_t idx;
                double d = stod(str, &idx);
                return d;
            } catch (...) {
                return numeric_limits<double>::quiet_NaN();
            }
        }
        if (type == VArr) {
            if (arr->empty()) return 0;
            if (arr->size() == 1) return (*arr)[0].toNumber();
            return numeric_limits<double>::quiet_NaN();
        }
        return numeric_limits<double>::quiet_NaN();
    }
};

// Strict equality for === and !==.
inline bool strictEqual(const Val& a, const Val& b) {
    if (a.type != b.type) return false;
    if (a.type == VUndef || a.type == VNull) return true;
    if (a.type == VNum) {
        if (isnan(a.num) || isnan(b.num)) return false;
        return a.num == b.num;
    }
    if (a.type == VStr) return a.str == b.str;
    if (a.type == VBool) return a.bval == b.bval;
    if (a.type == VArr) return a.arr == b.arr;
    if (a.type == VObj) return a.obj == b.obj;
    if (a.type == VFunc) return (a.body == b.body) && (a.closure == b.closure);
    if (a.type == VNative) return true;
    return false;
}

inline bool looseEqual(const Val& a, const Val& b);

// Loose equality for == and !=, including basic JS coercion behavior.
inline bool looseEqual(const Val& a, const Val& b) {
    if (a.type == b.type) return strictEqual(a, b);
    if ((a.type == VNull && b.type == VUndef) || (a.type == VUndef && b.type == VNull)) return true;
    if (a.type == VNum && b.type == VStr) return a.num == b.toNumber();
    if (a.type == VStr && b.type == VNum) return a.toNumber() == b.num;
    if (a.type == VBool) return looseEqual(Val::Number(a.toNumber()), b);
    if (b.type == VBool) return looseEqual(a, Val::Number(b.toNumber()));
    if ((a.type == VStr || a.type == VNum) && b.type == VObj) return looseEqual(a, Val::String(b.toString()));
    if (a.type == VObj && (b.type == VStr || b.type == VNum)) return looseEqual(Val::String(a.toString()), b);
    return false;
}

// Shared comparison helper for <, >, <=, and >=.
inline bool compareLessThan(const Val& a, const Val& b) {
    if (a.type == VStr && b.type == VStr) return a.str < b.str;
    return a.toNumber() < b.toNumber();
}
