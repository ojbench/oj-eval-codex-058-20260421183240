// Implementation for Problem 058 - Pokedex (ACMOJ 1277)
// Single-header submission implementing required classes, iterator, persistence, and type logic.

#ifndef SRC_HPP_POKEDEX_058
#define SRC_HPP_POKEDEX_058

#include <bits/stdc++.h>
using namespace std;

// ================= Exceptions =================
class BasicException {
protected:
    const char *message; // kept for compatibility
    std::string storage; // own the message
public:
    explicit BasicException(const char *_message): message(_message), storage(_message?_message:"") { message = storage.c_str(); }
    virtual const char *what() const { return message; }
    virtual ~BasicException() = default;
};

class ArgumentException: public BasicException {
public:
    explicit ArgumentException(const char *msg): BasicException(msg) {}
};

class IteratorException: public BasicException {
public:
    explicit IteratorException(const char *msg): BasicException(msg) {}
};

// ================= Pokemon record =================
struct Pokemon {
    char name[12];
    int id;
    vector<string> types;
};

// Helpers: trim and split
static inline string trim_copy(const string &s){
    size_t l=0,r=s.size();
    while(l<r && isspace((unsigned char)s[l])) ++l;
    while(r>l && isspace((unsigned char)s[r-1])) --r;
    return s.substr(l,r-l);
}

static inline vector<string> split_types(const string &s){
    vector<string> out;
    string cur;
    for(char c: s){
        if(c=='#'){
            if(!cur.empty()) out.push_back(cur);
            cur.clear();
        }else{
            cur.push_back(c);
        }
    }
    if(!cur.empty()) out.push_back(cur);
    return out;
}

// Allowed types set
static inline const unordered_set<string>& allowed_types(){
    static const unordered_set<string> s = {
        "water","fire","grass","electric","ground","flying","dragon"
    };
    return s;
}

// Type effectiveness chart: attacker -> defender -> multiplier
static inline float effectiveness(const string &atk, const string &def){
    // Simplified chart per README descriptions
    if(atk=="water"){
        if(def=="fire") return 2.0f;
        if(def=="grass") return 0.5f;
        if(def=="dragon") return 0.5f;
    } else if(atk=="fire"){
        if(def=="grass") return 2.0f;
        if(def=="water") return 0.5f;
        if(def=="dragon") return 0.5f;
    } else if(atk=="grass"){
        if(def=="water") return 2.0f;
        if(def=="ground") return 2.0f;
        if(def=="fire") return 0.5f;
        if(def=="flying") return 0.5f;
        if(def=="dragon") return 0.5f;
    } else if(atk=="electric"){
        if(def=="water") return 2.0f;
        if(def=="grass") return 0.5f;
        if(def=="flying") return 2.0f;
        if(def=="ground") return 0.0f;
        if(def=="dragon") return 0.5f;
    } else if(atk=="ground"){
        if(def=="fire") return 2.0f;
        if(def=="electric") return 2.0f;
        if(def=="grass") return 0.5f;
        if(def=="flying") return 0.0f;
    } else if(atk=="flying"){
        if(def=="grass") return 2.0f;
        if(def=="electric") return 0.5f; // electric resists flying
    } else if(atk=="dragon"){
        if(def=="dragon") return 2.0f;
    }
    return 1.0f;
}

static inline float attack_multiplier(const string &atk, const vector<string> &defTypes){
    float mul = 1.0f;
    for(const string &t: defTypes){
        float m = effectiveness(atk, t);
        mul *= m;
        if(mul==0.0f) break;
    }
    return mul;
}

// Name validation: only A-Z a-z letters
static inline bool valid_name(const string &name){
    if(name.empty() || name.size()>10) return false;
    for(char c: name){
        if(!((c>='a'&&c<='z') || (c>='A'&&c<='Z'))) return false;
    }
    return true;
}

// Types validation: 1..7 types, all allowed
static inline bool valid_types_list(const vector<string> &ts, string &bad){
    if(ts.empty() || ts.size()>7) { bad = ""; return false; }
    const auto &allow = allowed_types();
    for(const string &t: ts){
        if(t.empty() || allow.find(t)==allow.end()){ bad=t; return false; }
    }
    return true;
}

class Pokedex {
private:
    string fileName;
    // Maintain by id ascending in storage
    vector<Pokemon> items;

    static inline bool cmp_id(const Pokemon &a, const Pokemon &b){ return a.id < b.id; }

    void load(){
        items.clear();
        if(fileName.empty()) return;
        ifstream fin(fileName);
        if(!fin) return;
        string line;
        while(getline(fin, line)){
            line = trim_copy(line);
            if(line.empty()) continue;
            stringstream ss(line);
            long long idll; string nm; string typesStr;
            if(!(ss>>idll)) continue;
            if(!(ss>>nm)) continue;
            if(!(ss>>typesStr)) typesStr="";
            Pokemon p;
            p.id = (int)idll;
            memset(p.name,0,sizeof(p.name));
            strncpy(p.name, nm.c_str(), sizeof(p.name)-1);
            p.types = split_types(typesStr);
            items.push_back(p);
        }
        sort(items.begin(), items.end(), cmp_id);
    }

    void save() const {
        if(fileName.empty()) return;
        ofstream fout(fileName, ios::trunc);
        if(!fout) return;
        for(const auto &p: items){
            fout << p.id << ' ' << p.name << ' ';
            for(size_t i=0;i<p.types.size();++i){
                if(i) fout << '#';
                fout << p.types[i];
            }
            fout << '\n';
        }
    }

    int index_of_id(int id) const {
        int l=0,r=(int)items.size()-1;
        while(l<=r){
            int m=(l+r)/2;
            if(items[m].id==id) return m;
            if(items[m].id<id) l=m+1; else r=m-1;
        }
        return -1;
    }

public:
    explicit Pokedex(const char *_fileName){
        fileName = _fileName? string(_fileName): string();
        if(!fileName.empty()){
            ifstream fin(fileName);
            if(!fin){ ofstream create(fileName); }
        }
        load();
    }

    ~Pokedex(){
        save();
    }

    bool pokeAdd(const char *name, int id, const char *types){
        string nm = name? string(name): string();
        if(!valid_name(nm)){
            static string msg; msg = string("Argument Error: PM Name Invalid (")+nm+")";
            throw ArgumentException(msg.c_str());
        }
        if(id<=0){
            static string msg; msg = string("Argument Error: PM ID Invalid (")+to_string(id)+")";
            throw ArgumentException(msg.c_str());
        }
        vector<string> ts = split_types(types? string(types): string());
        string bad;
        if(!valid_types_list(ts, bad)){
            static string msg;
            if(!bad.empty()) msg = string("Argument Error: PM Type Invalid (")+bad+")";
            else msg = string("Argument Error: PM Type Invalid ()");
            throw ArgumentException(msg.c_str());
        }
        if(index_of_id(id)!=-1) return false;
        for(const auto &p: items){ if(nm==p.name) return false; }
        Pokemon p;
        memset(p.name,0,sizeof(p.name));
        strncpy(p.name, nm.c_str(), sizeof(p.name)-1);
        p.id = id;
        p.types = ts;
        items.push_back(p);
        sort(items.begin(), items.end(), cmp_id);
        return true;
    }

    bool pokeDel(int id){
        if(id<=0){
            static string msg; msg = string("Argument Error: PM ID Invalid (")+to_string(id)+")";
            throw ArgumentException(msg.c_str());
        }
        int idx = index_of_id(id);
        if(idx==-1) return false;
        items.erase(items.begin()+idx);
        return true;
    }

    std::string pokeFind(int id) const {
        if(id<=0){
            static string msg; msg = string("Argument Error: PM ID Invalid (")+to_string(id)+")";
            throw ArgumentException(msg.c_str());
        }
        int idx = index_of_id(id);
        if(idx==-1) return string("None");
        return string(items[idx].name);
    }

    std::string typeFind(const char *types) const {
        vector<string> query = split_types(types? string(types): string());
        string bad;
        if(!valid_types_list(query, bad)){
            static string msg;
            if(!bad.empty()) msg = string("Argument Error: PM Type Invalid (")+bad+")";
            else msg = string("Argument Error: PM Type Invalid ()");
            throw ArgumentException(msg.c_str());
        }
        vector<const Pokemon*> res;
        for(const auto &p: items){
            bool ok=true;
            for(const string &t: query){
                if(find(p.types.begin(), p.types.end(), t)==p.types.end()){ ok=false; break; }
            }
            if(ok) res.push_back(&p);
        }
        if(res.empty()) return string("None");
        string out = to_string(res.size());
        for(auto *pp: res){ out += "\n"; out += pp->name; }
        return out;
    }

    float attack(const char *type, int id) const {
        string atk = type? string(type): string();
        string bad;
        vector<string> ts = split_types(atk);
        if(ts.size()!=1 || !valid_types_list(ts, bad)){
            static string msg;
            string inval = atk;
            if(!bad.empty()) inval = bad;
            msg = string("Argument Error: PM Type Invalid (")+inval+")";
            throw ArgumentException(msg.c_str());
        }
        if(id<=0){
            static string msg; msg = string("Argument Error: PM ID Invalid (")+to_string(id)+")";
            throw ArgumentException(msg.c_str());
        }
        int idx = index_of_id(id);
        if(idx==-1) return -1.0f;
        return attack_multiplier(ts[0], items[idx].types);
    }

    int catchTry() const {
        if(items.empty()) return 0;
        const vector<Pokemon> &sorted = items; // already sorted by id asc
        vector<char> owned(sorted.size(), 0);
        owned[0] = 1; // own min id
        int ownedCount = 1;
        bool changed = true;
        while(changed){
            changed=false;
            for(size_t i=0;i<sorted.size();++i){
                if(owned[i]) continue;
                bool ok=false;
                for(size_t j=0;j<sorted.size() && !ok;++j){
                    if(!owned[j]) continue;
                    for(const string &atk: sorted[j].types){
                        float mul = attack_multiplier(atk, sorted[i].types);
                        if(mul >= 2.0f - 1e-6){ ok=true; break; }
                    }
                }
                if(ok){ owned[i]=1; ++ownedCount; changed=true; }
            }
        }
        return ownedCount;
    }

    // =============== iterator ===============
    struct iterator {
        const vector<Pokemon>* ref;
        int idx;
        iterator(): ref(nullptr), idx(0) {}
        iterator(const vector<Pokemon>* r, int i): ref(r), idx(i) {}

        iterator &operator++(){
            if(!ref) throw IteratorException("Iterator Error: Invalid Iterator");
            if(idx < 0 || idx > (int)ref->size()) throw IteratorException("Iterator Error: Out of Bound");
            if(idx == (int)ref->size()) throw IteratorException("Iterator Error: Out of Bound");
            ++idx; return *this;
        }
        iterator &operator--(){
            if(!ref) throw IteratorException("Iterator Error: Invalid Iterator");
            if(idx <= 0) throw IteratorException("Iterator Error: Out of Bound");
            --idx; return *this;
        }
        iterator operator++(int){ iterator tmp=*this; ++(*this); return tmp; }
        iterator operator--(int){ iterator tmp=*this; --(*this); return tmp; }
        iterator & operator = (const iterator &rhs){ ref = rhs.ref; idx = rhs.idx; return *this; }
        bool operator == (const iterator &rhs) const { return ref==rhs.ref && idx==rhs.idx; }
        bool operator != (const iterator &rhs) const { return !(*this==rhs); }
        Pokemon & operator*() const {
            if(!ref || idx<0 || idx>=(int)ref->size()) throw IteratorException("Iterator Error: Dereference");
            return const_cast<Pokemon&>((*ref)[idx]);
        }
        Pokemon *operator->() const { return &(**this); }
    };

    iterator begin(){ return iterator(&items, 0); }
    iterator end(){ return iterator(&items, (int)items.size()); }
};

#endif // SRC_HPP_POKEDEX_058

