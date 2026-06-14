#pragma once
#include "env.h"
#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include <functional>
#include <iostream>
#include <sstream>
#include <cmath>
#include <algorithm>
#include <iomanip>
#include <limits>
#include <chrono>
#include <ctime>

using namespace std;

// Creates array methods on demand, bound to the array storage they operate on.
inline Val getArrayMethod(const string& propName, const shared_ptr<vector<Val>>& arrayPtr, const function<Val(const Val&, const vector<Val>&)>& callFn) {
    if (propName == "push") {
        return Val::Native([arrayPtr](const vector<Val>& args) {
            for (auto& a : args) arrayPtr->push_back(a);
            return Val::Number(arrayPtr->size());
        });
    }
    if (propName == "pop") {
        return Val::Native([arrayPtr](const vector<Val>& args) {
            if (arrayPtr->empty()) return Val::Undefined();
            Val v = arrayPtr->back();
            arrayPtr->pop_back();
            return v;
        });
    }
    if (propName == "shift") {
        return Val::Native([arrayPtr](const vector<Val>& args) {
            if (arrayPtr->empty()) return Val::Undefined();
            Val v = (*arrayPtr)[0];
            arrayPtr->erase(arrayPtr->begin());
            return v;
        });
    }
    if (propName == "unshift") {
        return Val::Native([arrayPtr](const vector<Val>& args) {
            arrayPtr->insert(arrayPtr->begin(), args.begin(), args.end());
            return Val::Number(arrayPtr->size());
        });
    }
    if (propName == "join") {
        return Val::Native([arrayPtr](const vector<Val>& args) {
            string sep = args.empty() ? "," : args[0].toString();
            string r;
            for (size_t i = 0; i < arrayPtr->size(); ++i) {
                if (i > 0) r += sep;
                r += (*arrayPtr)[i].toString();
            }
            return Val::String(r);
        });
    }
    if (propName == "reverse") {
        return Val::Native([arrayPtr](const vector<Val>& args) {
            std::reverse(arrayPtr->begin(), arrayPtr->end());
            Val res; res.type = VArr; res.arr = arrayPtr;
            return res;
        });
    }
    if (propName == "slice") {
        return Val::Native([arrayPtr](const vector<Val>& args) {
            int start = args.size() > 0 ? (int)args[0].toNumber() : 0;
            int end = args.size() > 1 ? (int)args[1].toNumber() : (int)arrayPtr->size();
            int len = arrayPtr->size();
            if (start < 0) start = max(len + start, 0);
            else start = min(start, len);
            if (end < 0) end = max(len + end, 0);
            else end = min(end, len);
            vector<Val> res;
            for (int i = start; i < end; ++i) res.push_back((*arrayPtr)[i]);
            return Val::Array(res);
        });
    }
    if (propName == "splice") {
        return Val::Native([arrayPtr](const vector<Val>& args) {
            if (args.empty()) return Val::Array();
            int start = (int)args[0].toNumber();
            int len = arrayPtr->size();
            if (start < 0) start = max(len + start, 0);
            else start = min(start, len);
            int deleteCount = args.size() > 1 ? (int)args[1].toNumber() : (len - start);
            deleteCount = max(0, min(deleteCount, len - start));
            vector<Val> deleted;
            for (int i = 0; i < deleteCount; ++i) deleted.push_back((*arrayPtr)[start + i]);
            arrayPtr->erase(arrayPtr->begin() + start, arrayPtr->begin() + start + deleteCount);
            if (args.size() > 2) {
                arrayPtr->insert(arrayPtr->begin() + start, args.begin() + 2, args.end());
            }
            return Val::Array(deleted);
        });
    }
    if (propName == "concat") {
        return Val::Native([arrayPtr](const vector<Val>& args) {
            vector<Val> res = *arrayPtr;
            for (auto& arg : args) {
                if (arg.type == VArr) {
                    res.insert(res.end(), arg.arr->begin(), arg.arr->end());
                } else {
                    res.push_back(arg);
                }
            }
            return Val::Array(res);
        });
    }
    if (propName == "includes") {
        return Val::Native([arrayPtr](const vector<Val>& args) {
            if (args.empty()) return Val::Boolean(false);
            Val search = args[0];
            for (auto& item : *arrayPtr) {
                if (strictEqual(item, search)) return Val::Boolean(true);
            }
            return Val::Boolean(false);
        });
    }
    if (propName == "indexOf") {
        return Val::Native([arrayPtr](const vector<Val>& args) {
            if (args.empty()) return Val::Number(-1);
            Val search = args[0];
            int fromIndex = args.size() > 1 ? (int)args[1].toNumber() : 0;
            int len = arrayPtr->size();
            if (fromIndex < 0) fromIndex = max(len + fromIndex, 0);
            for (int i = fromIndex; i < len; ++i) {
                if (strictEqual((*arrayPtr)[i], search)) return Val::Number(i);
            }
            return Val::Number(-1);
        });
    }
    if (propName == "sort") {
        return Val::Native([callFn, arrayPtr](const vector<Val>& args) {
            if (args.size() > 0 && (args[0].type == VFunc || args[0].type == VNative)) {
                Val cmp = args[0];
                sort(arrayPtr->begin(), arrayPtr->end(), [callFn, cmp](const Val& a, const Val& b) {
                    Val res = callFn(cmp, {a, b});
                    return res.toNumber() < 0;
                });
            } else {
                sort(arrayPtr->begin(), arrayPtr->end(), [](const Val& a, const Val& b) {
                    return a.toString() < b.toString();
                });
            }
            Val res; res.type = VArr; res.arr = arrayPtr;
            return res;
        });
    }
    if (propName == "forEach") {
        return Val::Native([callFn, arrayPtr](const vector<Val>& args) {
            if (args.empty()) return Val::Undefined();
            Val cb = args[0];
            for (size_t i = 0; i < arrayPtr->size(); ++i) {
                callFn(cb, { (*arrayPtr)[i], Val::Number(i), Val::Array(*arrayPtr) });
            }
            return Val::Undefined();
        });
    }
    if (propName == "map") {
        return Val::Native([callFn, arrayPtr](const vector<Val>& args) {
            if (args.empty()) return Val::Array();
            Val cb = args[0];
            vector<Val> newArr;
            for (size_t i = 0; i < arrayPtr->size(); ++i) {
                newArr.push_back(callFn(cb, { (*arrayPtr)[i], Val::Number(i), Val::Array(*arrayPtr) }));
            }
            return Val::Array(newArr);
        });
    }
    if (propName == "filter") {
        return Val::Native([callFn, arrayPtr](const vector<Val>& args) {
            if (args.empty()) return Val::Array();
            Val cb = args[0];
            vector<Val> newArr;
            for (size_t i = 0; i < arrayPtr->size(); ++i) {
                Val res = callFn(cb, { (*arrayPtr)[i], Val::Number(i), Val::Array(*arrayPtr) });
                if (res.isTruthy()) newArr.push_back((*arrayPtr)[i]);
            }
            return Val::Array(newArr);
        });
    }
    if (propName == "reduce") {
        return Val::Native([callFn, arrayPtr](const vector<Val>& args) {
            if (args.empty()) throw runtime_error("Reduce of empty array with no initial value");
            Val cb = args[0];
            bool hasInit = args.size() > 1;
            Val acc = hasInit ? args[1] : (*arrayPtr)[0];
            size_t start = hasInit ? 0 : 1;
            for (size_t i = start; i < arrayPtr->size(); ++i) {
                acc = callFn(cb, { acc, (*arrayPtr)[i], Val::Number(i), Val::Array(*arrayPtr) });
            }
            return acc;
        });
    }
    if (propName == "find") {
        return Val::Native([callFn, arrayPtr](const vector<Val>& args) {
            if (args.empty()) return Val::Undefined();
            Val cb = args[0];
            for (size_t i = 0; i < arrayPtr->size(); ++i) {
                Val res = callFn(cb, { (*arrayPtr)[i], Val::Number(i), Val::Array(*arrayPtr) });
                if (res.isTruthy()) return (*arrayPtr)[i];
            }
            return Val::Undefined();
        });
    }
    if (propName == "some") {
        return Val::Native([callFn, arrayPtr](const vector<Val>& args) {
            if (args.empty()) return Val::Boolean(false);
            Val cb = args[0];
            for (size_t i = 0; i < arrayPtr->size(); ++i) {
                Val res = callFn(cb, { (*arrayPtr)[i], Val::Number(i), Val::Array(*arrayPtr) });
                if (res.isTruthy()) return Val::Boolean(true);
            }
            return Val::Boolean(false);
        });
    }
    if (propName == "every") {
        return Val::Native([callFn, arrayPtr](const vector<Val>& args) {
            if (args.empty()) return Val::Boolean(true);
            Val cb = args[0];
            for (size_t i = 0; i < arrayPtr->size(); ++i) {
                Val res = callFn(cb, { (*arrayPtr)[i], Val::Number(i), Val::Array(*arrayPtr) });
                if (!res.isTruthy()) return Val::Boolean(false);
            }
            return Val::Boolean(true);
        });
    }
    return Val::Undefined();
}

// Creates string methods on demand, bound to the current string value.
inline Val getStringMethod(const string& propName, const string& s) {
    if (propName == "split") {
        return Val::Native([s](const vector<Val>& args) {
            string sep = args.empty() ? "" : args[0].toString();
            vector<Val> res;
            if (sep.empty()) {
                for (char c : s) res.push_back(Val::String(string(1, c)));
            } else {
                size_t pos = 0;
                size_t nextPos;
                while ((nextPos = s.find(sep, pos)) != string::npos) {
                    res.push_back(Val::String(s.substr(pos, nextPos - pos)));
                    pos = nextPos + sep.size();
                }
                res.push_back(Val::String(s.substr(pos)));
            }
            return Val::Array(res);
        });
    }
    if (propName == "slice") {
        return Val::Native([s](const vector<Val>& args) {
            int start = args.size() > 0 ? (int)args[0].toNumber() : 0;
            int end = args.size() > 1 ? (int)args[1].toNumber() : (int)s.size();
            int len = s.size();
            if (start < 0) start = max(len + start, 0);
            else start = min(start, len);
            if (end < 0) end = max(len + end, 0);
            else end = min(end, len);
            if (start > end) return Val::String("");
            return Val::String(s.substr(start, end - start));
        });
    }
    if (propName == "substring") {
        return Val::Native([s](const vector<Val>& args) {
            int start = args.size() > 0 ? (int)args[0].toNumber() : 0;
            int end = args.size() > 1 ? (int)args[1].toNumber() : (int)s.size();
            int len = s.size();
            start = max(0, min(start, len));
            end = max(0, min(end, len));
            if (start > end) swap(start, end);
            return Val::String(s.substr(start, end - start));
        });
    }
    if (propName == "trim") {
        return Val::Native([s](const vector<Val>& args) {
            string r = s;
            r.erase(r.begin(), find_if(r.begin(), r.end(), [](unsigned char ch) { return !isspace(ch); }));
            r.erase(find_if(r.rbegin(), r.rend(), [](unsigned char ch) { return !isspace(ch); }).base(), r.end());
            return Val::String(r);
        });
    }
    if (propName == "toLowerCase") {
        return Val::Native([s](const vector<Val>& args) {
            string r = s;
            transform(r.begin(), r.end(), r.begin(), [](unsigned char c) { return tolower(c); });
            return Val::String(r);
        });
    }
    if (propName == "toUpperCase") {
        return Val::Native([s](const vector<Val>& args) {
            string r = s;
            transform(r.begin(), r.end(), r.begin(), [](unsigned char c) { return toupper(c); });
            return Val::String(r);
        });
    }
    if (propName == "indexOf") {
        return Val::Native([s](const vector<Val>& args) {
            if (args.empty()) return Val::Number(-1);
            string search = args[0].toString();
            int fromIndex = args.size() > 1 ? (int)args[1].toNumber() : 0;
            if (fromIndex < 0) fromIndex = 0;
            if (fromIndex > (int)s.size()) return Val::Number(-1);
            size_t pos = s.find(search, fromIndex);
            return Val::Number(pos == string::npos ? -1 : (int)pos);
        });
    }
    if (propName == "includes") {
        return Val::Native([s](const vector<Val>& args) {
            if (args.empty()) return Val::Boolean(false);
            string search = args[0].toString();
            size_t pos = s.find(search);
            return Val::Boolean(pos != string::npos);
        });
    }
    if (propName == "startsWith") {
        return Val::Native([s](const vector<Val>& args) {
            if (args.empty()) return Val::Boolean(false);
            string search = args[0].toString();
            int pos = args.size() > 1 ? (int)args[1].toNumber() : 0;
            if (pos < 0) pos = 0;
            if (pos > (int)s.size()) return Val::Boolean(false);
            return Val::Boolean(s.compare(pos, search.size(), search) == 0);
        });
    }
    if (propName == "endsWith") {
        return Val::Native([s](const vector<Val>& args) {
            if (args.empty()) return Val::Boolean(false);
            string search = args[0].toString();
            int len = s.size();
            int endPos = args.size() > 1 ? (int)args[1].toNumber() : len;
            if (endPos < 0) endPos = 0;
            if (endPos > len) endPos = len;
            if (endPos < (int)search.size()) return Val::Boolean(false);
            return Val::Boolean(s.compare(endPos - search.size(), search.size(), search) == 0);
        });
    }
    if (propName == "charAt") {
        return Val::Native([s](const vector<Val>& args) {
            int pos = args.size() > 0 ? (int)args[0].toNumber() : 0;
            if (pos < 0 || pos >= (int)s.size()) return Val::String("");
            return Val::String(string(1, s[pos]));
        });
    }
    if (propName == "charCodeAt") {
        return Val::Native([s](const vector<Val>& args) {
            int pos = args.size() > 0 ? (int)args[0].toNumber() : 0;
            if (pos < 0 || pos >= (int)s.size()) return Val::Number(numeric_limits<double>::quiet_NaN());
            return Val::Number((unsigned char)s[pos]);
        });
    }
    if (propName == "replace") {
        return Val::Native([s](const vector<Val>& args) {
            if (args.size() < 2) return Val::String(s);
            string search = args[0].toString();
            string repl = args[1].toString();
            size_t pos = s.find(search);
            if (pos == string::npos) return Val::String(s);
            string r = s;
            r.replace(pos, search.size(), repl);
            return Val::String(r);
        });
    }
    if (propName == "replaceAll") {
        return Val::Native([s](const vector<Val>& args) {
            if (args.size() < 2) return Val::String(s);
            string search = args[0].toString();
            string repl = args[1].toString();
            if (search.empty()) return Val::String(s);
            string r = s;
            size_t pos = 0;
            while ((pos = r.find(search, pos)) != string::npos) {
                r.replace(pos, search.size(), repl);
                pos += repl.size();
            }
            return Val::String(r);
        });
    }
    return Val::Undefined();
}

// Creates number methods on demand, such as toString() and toFixed().
inline Val getNumberMethod(const string& propName, double n) {
    if (propName == "toString") {
        return Val::Native([n](const vector<Val>& args) {
            if (n == (long long)n) return Val::String(to_string((long long)n));
            ostringstream ss;
            ss << n;
            return Val::String(ss.str());
        });
    }
    if (propName == "toFixed") {
        return Val::Native([n](const vector<Val>& args) {
            int digits = args.size() > 0 ? (int)args[0].toNumber() : 0;
            ostringstream ss;
            ss << fixed << setprecision(digits) << n;
            return Val::String(ss.str());
        });
    }
    return Val::Undefined();
}

// Builds the initial global scope with console, Math, Date, and conversion helpers.
inline shared_ptr<Env> createGlobalEnv() {
    auto env = make_shared<Env>();
    
    // console object
    Val console = Val::Object();
    (*console.obj)["log"] = Val::Native([](const vector<Val>& args) {
        for (size_t i = 0; i < args.size(); ++i) {
            if (i > 0) cout << " ";
            cout << args[i].toString();
        }
        cout << "\n";
        return Val::Undefined();
    });
    env->define("console", console);
    
    // Math object
    Val math = Val::Object();
    (*math.obj)["PI"] = Val::Number(3.141592653589793);
    (*math.obj)["E"] = Val::Number(2.718281828459045);
    (*math.obj)["floor"] = Val::Native([](const vector<Val>& args) {
        if (args.empty()) return Val::Number(numeric_limits<double>::quiet_NaN());
        return Val::Number(floor(args[0].toNumber()));
    });
    (*math.obj)["ceil"] = Val::Native([](const vector<Val>& args) {
        if (args.empty()) return Val::Number(numeric_limits<double>::quiet_NaN());
        return Val::Number(ceil(args[0].toNumber()));
    });
    (*math.obj)["round"] = Val::Native([](const vector<Val>& args) {
        if (args.empty()) return Val::Number(numeric_limits<double>::quiet_NaN());
        return Val::Number(round(args[0].toNumber()));
    });
    (*math.obj)["abs"] = Val::Native([](const vector<Val>& args) {
        if (args.empty()) return Val::Number(numeric_limits<double>::quiet_NaN());
        return Val::Number(abs(args[0].toNumber()));
    });
    (*math.obj)["sqrt"] = Val::Native([](const vector<Val>& args) {
        if (args.empty()) return Val::Number(numeric_limits<double>::quiet_NaN());
        return Val::Number(sqrt(args[0].toNumber()));
    });
    (*math.obj)["pow"] = Val::Native([](const vector<Val>& args) {
        double base = args.size() > 0 ? args[0].toNumber() : numeric_limits<double>::quiet_NaN();
        double exp = args.size() > 1 ? args[1].toNumber() : numeric_limits<double>::quiet_NaN();
        return Val::Number(pow(base, exp));
    });
    (*math.obj)["min"] = Val::Native([](const vector<Val>& args) {
        if (args.empty()) return Val::Number(numeric_limits<double>::infinity());
        double res = args[0].toNumber();
        for (size_t i = 1; i < args.size(); ++i) {
            res = min(res, args[i].toNumber());
        }
        return Val::Number(res);
    });
    (*math.obj)["max"] = Val::Native([](const vector<Val>& args) {
        if (args.empty()) return Val::Number(-numeric_limits<double>::infinity());
        double res = args[0].toNumber();
        for (size_t i = 1; i < args.size(); ++i) {
            res = max(res, args[i].toNumber());
        }
        return Val::Number(res);
    });
    (*math.obj)["random"] = Val::Native([](const vector<Val>& args) {
        return Val::Number((double)rand() / RAND_MAX);
    });
    (*math.obj)["trunc"] = Val::Native([](const vector<Val>& args) {
        if (args.empty()) return Val::Number(numeric_limits<double>::quiet_NaN());
        return Val::Number(trunc(args[0].toNumber()));
    });
    env->define("Math", math);
    
    // Globals
    env->define("parseInt", Val::Native([](const vector<Val>& args) {
        if (args.empty()) return Val::Number(numeric_limits<double>::quiet_NaN());
        try {
            size_t idx;
            int val = stoi(args[0].toString(), &idx);
            return Val::Number(val);
        } catch (...) {
            return Val::Number(numeric_limits<double>::quiet_NaN());
        }
    }));
    env->define("parseFloat", Val::Native([](const vector<Val>& args) {
        if (args.empty()) return Val::Number(numeric_limits<double>::quiet_NaN());
        try {
            size_t idx;
            double val = stod(args[0].toString(), &idx);
            return Val::Number(val);
        } catch (...) {
            return Val::Number(numeric_limits<double>::quiet_NaN());
        }
    }));
    env->define("isNaN", Val::Native([](const vector<Val>& args) {
        if (args.empty()) return Val::Boolean(true);
        return Val::Boolean(isnan(args[0].toNumber()));
    }));
    env->define("isFinite", Val::Native([](const vector<Val>& args) {
        if (args.empty()) return Val::Boolean(false);
        double d = args[0].toNumber();
        return Val::Boolean(isfinite(d) && !isnan(d));
    }));
    env->define("String", Val::Native([](const vector<Val>& args) {
        if (args.empty()) return Val::String("");
        return Val::String(args[0].toString());
    }));
    env->define("Number", Val::Native([](const vector<Val>& args) {
        if (args.empty()) return Val::Number(0);
        return Val::Number(args[0].toNumber());
    }));
    env->define("Boolean", Val::Native([](const vector<Val>& args) {
        if (args.empty()) return Val::Boolean(false);
        return Val::Boolean(args[0].isTruthy());
    }));
    
    // Date constructor function
    auto createDateObj = [](double ms) {
        Val d = Val::Object();
        auto msPtr = make_shared<double>(ms);
        
        (*d.obj)["getTime"] = Val::Native([msPtr](const vector<Val>& args) {
            return Val::Number(*msPtr);
        });
        (*d.obj)["getFullYear"] = Val::Native([msPtr](const vector<Val>& args) {
            time_t t = (time_t)(*msPtr / 1000.0);
            struct tm* timeinfo = localtime(&t);
            return Val::Number(timeinfo ? timeinfo->tm_year + 1900 : 1970);
        });
        (*d.obj)["getMonth"] = Val::Native([msPtr](const vector<Val>& args) {
            time_t t = (time_t)(*msPtr / 1000.0);
            struct tm* timeinfo = localtime(&t);
            return Val::Number(timeinfo ? timeinfo->tm_mon : 0);
        });
        (*d.obj)["getDate"] = Val::Native([msPtr](const vector<Val>& args) {
            time_t t = (time_t)(*msPtr / 1000.0);
            struct tm* timeinfo = localtime(&t);
            return Val::Number(timeinfo ? timeinfo->tm_mday : 1);
        });
        (*d.obj)["getHours"] = Val::Native([msPtr](const vector<Val>& args) {
            time_t t = (time_t)(*msPtr / 1000.0);
            struct tm* timeinfo = localtime(&t);
            return Val::Number(timeinfo ? timeinfo->tm_hour : 0);
        });
        (*d.obj)["getMinutes"] = Val::Native([msPtr](const vector<Val>& args) {
            time_t t = (time_t)(*msPtr / 1000.0);
            struct tm* timeinfo = localtime(&t);
            return Val::Number(timeinfo ? timeinfo->tm_min : 0);
        });
        (*d.obj)["getSeconds"] = Val::Native([msPtr](const vector<Val>& args) {
            time_t t = (time_t)(*msPtr / 1000.0);
            struct tm* timeinfo = localtime(&t);
            return Val::Number(timeinfo ? timeinfo->tm_sec : 0);
        });
        (*d.obj)["toString"] = Val::Native([msPtr](const vector<Val>& args) {
            time_t t = (time_t)(*msPtr / 1000.0);
            string ts = ctime(&t);
            if (!ts.empty() && ts.back() == '\n') ts.pop_back();
            return Val::String(ts);
        });
        return d;
    };
    
    Val dateConstructor = Val::Native([createDateObj](const vector<Val>& args) {
        double ms = 0;
        if (args.empty()) {
            auto now = chrono::system_clock::now();
            ms = chrono::duration_cast<chrono::milliseconds>(now.time_since_epoch()).count();
        } else {
            ms = args[0].toNumber();
        }
        return createDateObj(ms);
    });
    
    (*dateConstructor.obj)["now"] = Val::Native([](const vector<Val>& args) {
        auto now = chrono::system_clock::now();
        double ms = chrono::duration_cast<chrono::milliseconds>(now.time_since_epoch()).count();
        return Val::Number(ms);
    });
    
    env->define("Date", dateConstructor);
    
    return env;
}
