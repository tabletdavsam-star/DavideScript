// DavideScript 3.0.0 - motore nativo C++17 con sistema plugin
// File singolo, nessuna dipendenza esterna.
#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cmath>
#include <climits>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <filesystem>
#include <numeric>
#include <optional>
#include <regex>
#include <set>
#include <map>
#include <cstdint>
#include <functional>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <mutex>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <variant>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#pragma comment(lib, "Ws2_32.lib")
#else
#include <arpa/inet.h>
#include <cerrno>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace ds {
struct Error : std::runtime_error { using std::runtime_error::runtime_error; };
struct Value; struct Env; struct Expr; struct Stmt;
using List = std::vector<Value>;
using Dict = std::map<std::string, Value>;
struct Function { std::vector<std::string> params; std::vector<std::shared_ptr<Expr>> defaults; std::shared_ptr<Stmt> body; std::shared_ptr<Env> closure; };
using Native = std::function<Value(const std::vector<Value>&)>;
struct Value {
    using Data = std::variant<std::monostate,bool,double,std::string,std::shared_ptr<List>,std::shared_ptr<Dict>,std::shared_ptr<Function>,Native>;
    Data data;
    Value() = default; Value(std::nullptr_t):data(std::monostate{}){} Value(bool x):data(x){}
    Value(int x):data(double(x)){} Value(long long x):data(double(x)){} Value(double x):data(x){}
    Value(const char* x):data(std::string(x)){} Value(std::string x):data(std::move(x)){}
    Value(List x):data(std::make_shared<List>(std::move(x))){} Value(Dict x):data(std::make_shared<Dict>(std::move(x))){}
    Value(std::shared_ptr<Function> x):data(std::move(x)){} Value(Native x):data(std::move(x)){}
};
struct ReturnFlow { Value value; }; struct BreakFlow {}; struct ContinueFlow {}; struct ExitFlow { int code; };
static bool isNull(const Value&v){return std::holds_alternative<std::monostate>(v.data);}
static double num(const Value&v){
    if(auto p=std::get_if<double>(&v.data))return *p;
    if(auto p=std::get_if<bool>(&v.data))return *p?1.0:0.0;
    if(auto p=std::get_if<std::string>(&v.data)){try{size_t n=0;double x=std::stod(*p,&n);if(n!=p->size())throw Error("testo non convertibile in numero");return x;}catch(const Error&){throw;}catch(...){throw Error("testo non convertibile in numero: "+*p);}}
    throw Error("era atteso un numero");
}
static long long integer(const Value&v){double x=num(v);if(!std::isfinite(x)||std::floor(x)!=x||x<(double)LLONG_MIN||x>(double)LLONG_MAX)throw Error("era atteso un intero valido");return (long long)x;}
static bool truth(const Value&v){if(isNull(v))return false;if(auto p=std::get_if<bool>(&v.data))return *p;if(auto p=std::get_if<double>(&v.data))return *p!=0;if(auto p=std::get_if<std::string>(&v.data))return !p->empty();if(auto p=std::get_if<std::shared_ptr<List>>(&v.data))return !(*p)->empty();if(auto p=std::get_if<std::shared_ptr<Dict>>(&v.data))return !(*p)->empty();return true;}
static std::string str(const Value&v){
    if(isNull(v)) return "vuoto";
    if(auto p=std::get_if<bool>(&v.data)) return *p?"vero":"falso";
    if(auto p=std::get_if<double>(&v.data)){std::ostringstream o;o<<std::setprecision(15)<<*p;return o.str();}
    if(auto p=std::get_if<std::string>(&v.data))return *p;
    if(auto p=std::get_if<std::shared_ptr<List>>(&v.data)){std::string s="[";for(size_t i=0;i<(*p)->size();++i){if(i)s+=", ";s+=str((**p)[i]);}return s+"]";}
    if(auto p=std::get_if<std::shared_ptr<Dict>>(&v.data)){std::string s="{";bool first=true;for(auto&kv:**p){if(!first)s+=", ";first=false;s+=kv.first+": "+str(kv.second);}return s+"}";}
    return std::holds_alternative<std::shared_ptr<Function>>(v.data)?"<funzione>":"<funzione nativa>";
}
static bool eq(const Value&a,const Value&b){if(a.data.index()!=b.data.index())return false;if(isNull(a))return true;if(auto p=std::get_if<bool>(&a.data))return *p==std::get<bool>(b.data);if(auto p=std::get_if<double>(&a.data))return *p==std::get<double>(b.data);if(auto p=std::get_if<std::string>(&a.data))return *p==std::get<std::string>(b.data);if(auto p=std::get_if<std::shared_ptr<List>>(&a.data)){auto q=std::get<std::shared_ptr<List>>(b.data);if((*p)->size()!=q->size())return false;for(size_t i=0;i<q->size();++i)if(!eq((**p)[i],(*q)[i]))return false;return true;}if(auto p=std::get_if<std::shared_ptr<Dict>>(&a.data)){auto q=std::get<std::shared_ptr<Dict>>(b.data);if((*p)->size()!=q->size())return false;for(auto&kv:**p){auto it=q->find(kv.first);if(it==q->end()||!eq(kv.second,it->second))return false;}return true;}return false;}
struct Env : std::enable_shared_from_this<Env>{std::shared_ptr<Env> parent;std::unordered_map<std::string,Value> vars;std::unordered_set<std::string> constants;explicit Env(std::shared_ptr<Env>p=nullptr):parent(std::move(p)){};void define(const std::string&n,Value v,bool c=false){if(vars.count(n))throw Error("nome già definito: "+n);vars[n]=std::move(v);if(c)constants.insert(n);}Value get(const std::string&n){auto i=vars.find(n);if(i!=vars.end())return i->second;if(parent)return parent->get(n);throw Error("nome non definito: "+n);}void set(const std::string&n,Value v){auto i=vars.find(n);if(i!=vars.end()){if(constants.count(n))throw Error("impossibile modificare la costante: "+n);i->second=std::move(v);return;}if(parent){parent->set(n,std::move(v));return;}throw Error("nome non definito: "+n);}};

enum class K{End,NL,Num,Text,Id,Let,Const,Show,If,Else,While,For,In,Func,Ret,True,False,Null,And,Or,Not,Break,Continue,Choose,Case,Default,Try,Catch,Finally,Repeat,Times,Do,DictWord,Import,UsePlugin,Lp,Rp,Lb,Rb,Ls,Rs,Comma,Semi,Colon,Plus,Minus,Mul,Div,Mod,Pow,Assign,Eq,Ne,Lt,Gt,Le,Ge,AddEq,SubEq,MulEq,DivEq,Inc,Dec,Bang};
struct Tok{K k;std::string s;double n=0;int line=1,col=1;};
class Lexer{
 std::string s;size_t p=0;int line=1,col=1;char peek(size_t n=0)const{return p+n<s.size()?s[p+n]:'\0';}char take(){char c=s[p++];if(c=='\n'){++line;col=1;}else ++col;return c;}
 static const std::unordered_map<std::string,K>& words(){static const std::unordered_map<std::string,K>w={{"sia",K::Let},{"costante",K::Const},{"mostra",K::Show},{"se",K::If},{"altrimenti",K::Else},{"finche",K::While},{"mentre",K::While},{"per",K::For},{"in",K::In},{"funzione",K::Func},{"ritorna",K::Ret},{"vero",K::True},{"falso",K::False},{"vuoto",K::Null},{"e",K::And},{"o",K::Or},{"non",K::Not},{"rompi",K::Break},{"continua",K::Continue},{"scegli",K::Choose},{"caso",K::Case},{"predefinito",K::Default},{"prova",K::Try},{"cattura",K::Catch},{"infine",K::Finally},{"ripeti",K::Repeat},{"volte",K::Times},{"fai",K::Do},{"dizionario",K::DictWord},{"importa",K::Import},{"usa_plugin",K::UsePlugin}};return w;}
public: explicit Lexer(std::string x):s(std::move(x)){}
 std::vector<Tok> scan(){std::vector<Tok>v;auto add=[&](K k,std::string x,int l,int c,double n=0){v.push_back({k,std::move(x),n,l,c});};while(p<s.size()){char c=peek();if(c==' '||c=='\t'||c=='\r'){take();continue;}if(c=='\n'){int l=line,cc=col;take();add(K::NL,"",l,cc);continue;}if(c=='/'&&peek(1)=='*'){take();take();while(p<s.size()&&!(peek()=='*'&&peek(1)=='/'))take();if(p>=s.size())throw Error("commento multilinea non terminato");take();take();continue;}if(c=='#'||(c=='/'&&peek(1)=='/')){while(p<s.size()&&peek()!='\n')take();continue;}int l=line,cc=col;
 if(std::isdigit((unsigned char)c)){std::string x;while(std::isdigit((unsigned char)peek()))x+=take();if(peek()=='.'&&std::isdigit((unsigned char)peek(1))){x+=take();while(std::isdigit((unsigned char)peek()))x+=take();}add(K::Num,x,l,cc,std::stod(x));continue;}
 if(s.compare(p,std::string("Modalità").size(),"Modalità")==0 && (p+std::string("Modalità").size()==s.size() || !(std::isalnum((unsigned char)s[p+std::string("Modalità").size()])||s[p+std::string("Modalità").size()]=='_'))){std::string x="Modalità";for(size_t n=0;n<x.size();++n)take();add(K::Id,x,l,cc);continue;}
 if(std::isalpha((unsigned char)c)||c=='_'){std::string x;while(std::isalnum((unsigned char)peek())||peek()=='_')x+=take();auto i=words().find(x);add(i==words().end()?K::Id:i->second,x,l,cc);continue;}
 if(c=='\''||c=='"'){char q=take();std::string x;bool closed=false;while(p<s.size()){char z=take();if(z==q){closed=true;break;}if(z=='\\'){if(p>=s.size())break;char e=take();switch(e){case 'n':x+='\n';break;case 't':x+='\t';break;case 'r':x+='\r';break;case '\\':x+='\\';break;case '\'':x+='\'';break;case '"':x+='"';break;default:x+=e;}}else x+=z;}if(!closed)throw Error(std::to_string(l)+":"+std::to_string(cc)+": testo non terminato");add(K::Text,x,l,cc);continue;}
 std::string two;two+=c;two+=peek(1);K k;bool pair=true;if(two=="==")k=K::Eq;else if(two=="!=")k=K::Ne;else if(two=="<=")k=K::Le;else if(two==">=")k=K::Ge;else if(two=="+=")k=K::AddEq;else if(two=="-=")k=K::SubEq;else if(two=="*=")k=K::MulEq;else if(two=="/=")k=K::DivEq;else if(two=="**")k=K::Pow;else if(two=="++")k=K::Inc;else if(two=="--")k=K::Dec;else pair=false;if(pair){take();take();add(k,two,l,cc);continue;}take();switch(c){case '(':k=K::Lp;break;case ')':k=K::Rp;break;case '{':k=K::Lb;break;case '}':k=K::Rb;break;case '[':k=K::Ls;break;case ']':k=K::Rs;break;case ',':k=K::Comma;break;case ';':k=K::Semi;break;case ':':k=K::Colon;break;case '+':k=K::Plus;break;case '-':k=K::Minus;break;case '*':k=K::Mul;break;case '/':k=K::Div;break;case '%':k=K::Mod;break;case '=':k=K::Assign;break;case '<':k=K::Lt;break;case '>':k=K::Gt;break;case '!':k=K::Bang;break;default:throw Error(std::to_string(l)+":"+std::to_string(cc)+": carattere non valido: "+c);}add(k,std::string(1,c),l,cc);
 }v.push_back({K::End,"",0,line,col});return v;}
};
struct Expr{virtual ~Expr()=default;virtual Value eval(std::shared_ptr<Env>)=0;};using E=std::shared_ptr<Expr>;
struct Stmt{virtual ~Stmt()=default;virtual void run(std::shared_ptr<Env>)=0;virtual bool isPluginStatement()const{return false;}};using S=std::shared_ptr<Stmt>;
struct Lit:Expr{Value v;explicit Lit(Value x):v(std::move(x)){}Value eval(std::shared_ptr<Env>)override{return v;}};
struct Var:Expr{std::string n;explicit Var(std::string x):n(std::move(x)){}Value eval(std::shared_ptr<Env>e)override{return e->get(n);}};
struct Interpolated:Expr{std::string value;explicit Interpolated(std::string x):value(std::move(x)){}Value eval(std::shared_ptr<Env>e)override{std::string out;for(size_t i=0;i<value.size();){if(value[i]=='{'){size_t end=value.find('}',i+1);if(end!=std::string::npos){std::string name=value.substr(i+1,end-i-1);if(!name.empty()&&(std::isalpha((unsigned char)name[0])||name[0]=='_')&&std::all_of(name.begin()+1,name.end(),[](unsigned char c){return std::isalnum(c)||c=='_';})){out+=str(e->get(name));i=end+1;continue;}}}out+=value[i++];}return Value(out);}};
struct Arr:Expr{std::vector<E>x;Value eval(std::shared_ptr<Env>e)override{List a;for(auto&q:x)a.push_back(q->eval(e));return Value(std::move(a));}};
struct DictExpr:Expr{std::vector<std::pair<std::string,E>>x;Value eval(std::shared_ptr<Env>e)override{Dict d;for(auto&kv:x)d[kv.first]=kv.second->eval(e);return Value(std::move(d));}};
struct Unary:Expr{K op;E x;Value eval(std::shared_ptr<Env>e)override{Value v=x->eval(e);if(op==K::Minus)return Value(-num(v));return Value(!truth(v));}};
struct Binary:Expr{K op;E a,b;Value eval(std::shared_ptr<Env>e)override{Value x=a->eval(e);if(op==K::And)return Value(truth(x)&&truth(b->eval(e)));if(op==K::Or)return Value(truth(x)||truth(b->eval(e)));Value y=b->eval(e);switch(op){case K::Plus:if(std::holds_alternative<std::string>(x.data)||std::holds_alternative<std::string>(y.data))return Value(str(x)+str(y));if(auto p=std::get_if<std::shared_ptr<List>>(&x.data)){auto q=std::get_if<std::shared_ptr<List>>(&y.data);if(!q)throw Error("concatenazione: servono due liste");List z=**p;z.insert(z.end(),(*q)->begin(),(*q)->end());return Value(std::move(z));}return Value(num(x)+num(y));case K::Minus:return Value(num(x)-num(y));case K::Mul:return Value(num(x)*num(y));case K::Div:if(num(y)==0)throw Error("divisione per zero");return Value(num(x)/num(y));case K::Mod:if(num(y)==0)throw Error("resto con divisore zero");return Value(std::fmod(num(x),num(y)));case K::Pow:return Value(std::pow(num(x),num(y)));case K::Eq:return Value(eq(x,y));case K::Ne:return Value(!eq(x,y));case K::Lt:if(auto p=std::get_if<std::string>(&x.data)){auto q=std::get_if<std::string>(&y.data);if(!q)throw Error("confronto tra tipi incompatibili");return Value(*p<*q);}return Value(num(x)<num(y));case K::Gt:if(auto p=std::get_if<std::string>(&x.data)){auto q=std::get_if<std::string>(&y.data);if(!q)throw Error("confronto tra tipi incompatibili");return Value(*p>*q);}return Value(num(x)>num(y));case K::Le:if(auto p=std::get_if<std::string>(&x.data)){auto q=std::get_if<std::string>(&y.data);if(!q)throw Error("confronto tra tipi incompatibili");return Value(*p<=*q);}return Value(num(x)<=num(y));case K::Ge:if(auto p=std::get_if<std::string>(&x.data)){auto q=std::get_if<std::string>(&y.data);if(!q)throw Error("confronto tra tipi incompatibili");return Value(*p>=*q);}return Value(num(x)>=num(y));default:throw Error("operatore non valido");}}};
struct Call:Expr{E f;std::vector<E>a;Value eval(std::shared_ptr<Env>)override;};
struct Index:Expr{E target,index;Value eval(std::shared_ptr<Env>e)override{Value v=target->eval(e);Value key=index->eval(e);if(auto p=std::get_if<std::shared_ptr<List>>(&v.data)){long long i=integer(key);{if(i<0)i+=(long long)(*p)->size();if(i<0||i>=(long long)(*p)->size())throw Error("indice lista fuori limite");return (**p)[(size_t)i];}}if(auto p=std::get_if<std::string>(&v.data)){long long i=integer(key);if(i<0)i+=(long long)p->size();if(i<0||i>=(long long)p->size())throw Error("indice testo fuori limite");return Value(std::string(1,(*p)[(size_t)i]));}if(auto p=std::get_if<std::shared_ptr<Dict>>(&v.data)){std::string k=str(key);auto it=(*p)->find(k);return it==(*p)->end()?Value():it->second;}throw Error("valore non indicizzabile");}};
struct Block:Stmt{std::vector<S>x;void run(std::shared_ptr<Env>e)override{auto local=std::make_shared<Env>(e);for(auto&s:x)s->run(local);}};
static std::optional<double> closeWhenSeconds;
static std::chrono::steady_clock::time_point scriptStartedAt;
static bool closeWhenConfigured=false;
static bool closeWhenResultMode=false;
static double closeWhenResultSeconds=0.0;
static std::string closeWhenResultKey;
static std::mutex closeWhenResultMutex;
static std::condition_variable closeWhenResultCv;
static bool closeWhenResultTriggered=false;
static std::chrono::steady_clock::time_point closeWhenResultAt;
struct MostrabileResult{std::string text;std::chrono::steady_clock::time_point at;};
static std::vector<MostrabileResult> mostrabiliResults;

struct CloseWhenStmt:Stmt{
    std::string mode;
    E value;
    void run(std::shared_ptr<Env>e)override{
        if(closeWhenConfigured)throw Error("chiudi_quando può essere dichiarato una sola volta per script");
        Value raw=value->eval(e);
        double seconds=num(raw);
        if(!std::isfinite(seconds)||seconds<0||seconds>31536000.0)
            throw Error("chiudi_quando: il tempo deve essere compreso tra 0 e 31536000 secondi");
        closeWhenConfigured=true;
        if(mode=="tempo"){
            closeWhenSeconds=seconds;
            const auto deadline=scriptStartedAt+std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::duration<double>(seconds));
            std::thread([deadline](){std::this_thread::sleep_until(deadline);std::cout.flush();std::cerr.flush();std::_Exit(86);}).detach();
            return;
        }
        closeWhenResultMode=true;
        closeWhenResultKey=str(raw);
        closeWhenResultSeconds=seconds;
        if(closeWhenResultKey.empty())throw Error("chiudi_quando risultato: il risultato atteso non può essere vuoto");
        {
            std::lock_guard<std::mutex> lock(closeWhenResultMutex);
            for(const auto& result:mostrabiliResults){
                if(result.text.find(closeWhenResultKey)!=std::string::npos){
                    closeWhenResultTriggered=true;
                    closeWhenResultAt=result.at;
                    break;
                }
            }
        }
        std::thread([seconds](){
            std::unique_lock<std::mutex> lock(closeWhenResultMutex);
            closeWhenResultCv.wait(lock,[](){return closeWhenResultTriggered;});
            const auto deadline=closeWhenResultAt+std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::duration<double>(seconds));
            lock.unlock();
            std::this_thread::sleep_until(deadline);
            std::cout.flush();std::cerr.flush();std::_Exit(86);
        }).detach();
    }
};
struct MostrabileRisultatoStmt:Stmt{
    E message;
    void run(std::shared_ptr<Env>e)override{
        std::string result=str(message->eval(e));
        std::cout<<result<<'\n';
        const auto generatedAt=std::chrono::steady_clock::now();
        {
            std::lock_guard<std::mutex> lock(closeWhenResultMutex);
            mostrabiliResults.push_back({result,generatedAt});
            if(closeWhenResultMode&&!closeWhenResultTriggered&&result.find(closeWhenResultKey)!=std::string::npos){
                closeWhenResultTriggered=true;
                closeWhenResultAt=generatedAt;
            }
        }
        closeWhenResultCv.notify_all();
    }
};
struct Program:Stmt{std::vector<S>x;void run(std::shared_ptr<Env>e)override{bool codiceIniziato=false;for(auto&s:x){bool plugin=s->isPluginStatement();if(plugin&&codiceIniziato)throw Error("usa_plugin deve comparire all'inizio del file, prima delle altre istruzioni");if(!plugin)codiceIniziato=true;s->run(e);}}};
struct Define:Stmt{std::string n;E x;bool c;void run(std::shared_ptr<Env>e)override{e->define(n,x->eval(e),c);}};
struct Show:Stmt{E x;void run(std::shared_ptr<Env>e)override{std::cout<<str(x->eval(e))<<'\n';}};
struct ExprStmt:Stmt{E x;void run(std::shared_ptr<Env>e)override{(void)x->eval(e);}};
struct SetIndex:Stmt{E target,index,value;K op=K::Assign;void run(std::shared_ptr<Env>e)override{Value obj=target->eval(e);Value ix=index->eval(e),v=value->eval(e);if(op!=K::Assign){Value old;if(auto p=std::get_if<std::shared_ptr<List>>(&obj.data)){long long n=integer(ix);if(n<0)n+=(long long)(*p)->size();if(n<0||n>=(long long)(*p)->size())throw Error("indice lista fuori limite");old=(**p)[(size_t)n];}else if(auto p=std::get_if<std::shared_ptr<Dict>>(&obj.data)){auto it=(*p)->find(str(ix));old=it==(*p)->end()?Value():it->second;}else throw Error("assegnazione indicizzata non supportata");Binary b;b.op=op==K::AddEq?K::Plus:op==K::SubEq?K::Minus:op==K::MulEq?K::Mul:K::Div;b.a=std::make_shared<Lit>(old);b.b=std::make_shared<Lit>(v);v=b.eval(e);}if(auto p=std::get_if<std::shared_ptr<List>>(&obj.data)){long long n=integer(ix);if(n<0)n+=(long long)(*p)->size();if(n<0||n>=(long long)(*p)->size())throw Error("indice lista fuori limite");(**p)[(size_t)n]=v;return;}if(auto p=std::get_if<std::shared_ptr<Dict>>(&obj.data)){(**p)[str(ix)]=v;return;}throw Error("si può modificare solo una lista o un dizionario");}};
struct Repeat:Stmt{E count;S body;void run(std::shared_ptr<Env>e)override{long long n=integer(count->eval(e));if(n<0||n>10000000)throw Error("ripeti: numero consentito 0..10000000");for(long long i=0;i<n;++i){try{body->run(e);}catch(ContinueFlow&){continue;}catch(BreakFlow&){break;}}}};
struct DoWhile:Stmt{S body;E cond;void run(std::shared_ptr<Env>e)override{size_t guard=0;do{if(++guard>10000000)throw Error("limite di sicurezza del ciclo superato");try{body->run(e);}catch(ContinueFlow&){}catch(BreakFlow&){break;}}while(truth(cond->eval(e)));}};
struct TryCatch:Stmt{S attempt,handler,finalizer;std::string errorName;void run(std::shared_ptr<Env>e)override{std::exception_ptr pending;try{attempt->run(e);}catch(const ReturnFlow&){pending=std::current_exception();}catch(const BreakFlow&){pending=std::current_exception();}catch(const ContinueFlow&){pending=std::current_exception();}catch(const ExitFlow&){pending=std::current_exception();}catch(const std::exception&ex){if(handler){try{auto local=std::make_shared<Env>(e);local->define(errorName.empty()?"errore":errorName,Value(ex.what()));handler->run(local);}catch(...){pending=std::current_exception();}}else pending=std::current_exception();}try{if(finalizer)finalizer->run(e);}catch(...){pending=std::current_exception();}if(pending)std::rethrow_exception(pending);}};
static thread_local std::filesystem::path currentScriptDir;
struct PluginLoadContext { std::vector<std::string> loaded; std::vector<std::string> loading; };
static thread_local PluginLoadContext* activePluginContext = nullptr;
struct PluginContextScope {
    PluginLoadContext context;
    PluginLoadContext* previous;
    PluginContextScope() : previous(activePluginContext) { activePluginContext = &context; }
    ~PluginContextScope() { activePluginContext = previous; }
};
static void runImported(const std::string&,std::shared_ptr<Env>);
static void runPlugin(const std::string&,std::shared_ptr<Env>);struct ImportStmt:Stmt{std::string path;void run(std::shared_ptr<Env>e)override{runImported(path,e);}};struct PluginStmt:Stmt{std::string path;void run(std::shared_ptr<Env>e)override{runPlugin(path,e);}bool isPluginStatement()const override{return true;}};
struct Choose:Stmt{E value;std::vector<std::pair<E,S>>cases;S fallback;void run(std::shared_ptr<Env>e)override{Value v=value->eval(e);for(auto&c:cases)if(eq(v,c.first->eval(e))){c.second->run(e);return;}if(fallback)fallback->run(e);}};
struct Set:Stmt{std::string n;K op;E x;void run(std::shared_ptr<Env>e)override{Value v=x->eval(e);if(op!=K::Assign){Value old=e->get(n);Binary b;b.op=op==K::AddEq?K::Plus:op==K::SubEq?K::Minus:op==K::MulEq?K::Mul:K::Div;b.a=std::make_shared<Lit>(old);b.b=std::make_shared<Lit>(v);v=b.eval(e);}e->set(n,v);}};
struct If:Stmt{E c;S yes,no;void run(std::shared_ptr<Env>e)override{if(truth(c->eval(e)))yes->run(e);else if(no)no->run(e);}};
struct While:Stmt{E c;S body;void run(std::shared_ptr<Env>e)override{size_t guard=0;while(truth(c->eval(e))){if(++guard>10000000)throw Error("limite di sicurezza del ciclo superato");try{body->run(e);}catch(ContinueFlow&){continue;}catch(BreakFlow&){break;}}}};
struct For:Stmt{std::string n;E seq;S body;void run(std::shared_ptr<Env>e)override{Value v=seq->eval(e);List a;if(auto p=std::get_if<std::shared_ptr<List>>(&v.data))a=**p;else if(auto p=std::get_if<std::string>(&v.data)){for(char c:*p)a.emplace_back(std::string(1,c));}else throw Error("il valore non è iterabile");for(auto&x:a){auto local=std::make_shared<Env>(e);local->define(n,x);try{body->run(local);}catch(ContinueFlow&){continue;}catch(BreakFlow&){break;}}}};
struct Func:Stmt{std::string n;std::vector<std::string>p;std::vector<E>defaults;S body;void run(std::shared_ptr<Env>e)override{auto f=std::make_shared<Function>();f->params=p;f->defaults=defaults;f->body=body;f->closure=e;e->define(n,Value(f),true);}};
struct Ret:Stmt{E x;void run(std::shared_ptr<Env>e)override{throw ReturnFlow{x?x->eval(e):Value()};}};
struct Break:Stmt{void run(std::shared_ptr<Env>)override{throw BreakFlow{};}};struct Continue:Stmt{void run(std::shared_ptr<Env>)override{throw ContinueFlow{};}};
Value Call::eval(std::shared_ptr<Env>e){Value fn=f->eval(e);std::vector<Value>args;for(auto&x:a)args.push_back(x->eval(e));if(auto p=std::get_if<std::shared_ptr<Function>>(&fn.data)){auto q=*p;if(args.size()>q->params.size())throw Error("troppi argomenti nella chiamata");auto local=std::make_shared<Env>(q->closure);for(size_t i=0;i<q->params.size();++i){Value v;if(i<args.size())v=args[i];else if(i<q->defaults.size()&&q->defaults[i])v=q->defaults[i]->eval(local);else throw Error("argomento obbligatorio mancante: "+q->params[i]);local->define(q->params[i],v); }try{q->body->run(local);}catch(ReturnFlow&r){return r.value;}return Value();}if(auto p=std::get_if<Native>(&fn.data))return (*p)(args);throw Error("il valore non è chiamabile");}
class Parser{
 std::vector<Tok>t;size_t i=0;Tok cur(){return t[i];}bool is(std::initializer_list<K>ks){for(K k:ks)if(cur().k==k)return true;return false;}Tok take(){return t[i++];}bool match(std::initializer_list<K>ks){if(is(ks)){take();return true;}return false;}Tok need(K k,const std::string&w){if(cur().k!=k)throw Error(std::to_string(cur().line)+":"+std::to_string(cur().col)+": atteso "+w);return take();}void sep(){while(match({K::NL,K::Semi})){} }
 E expr(){return logicOr();}E logicOr(){E x=logicAnd();while(match({K::Or})){auto n=std::make_shared<Binary>();n->op=K::Or;n->a=x;n->b=logicAnd();x=n;}return x;}E logicAnd(){E x=equality();while(match({K::And})){auto n=std::make_shared<Binary>();n->op=K::And;n->a=x;n->b=equality();x=n;}return x;}E equality(){E x=compare();while(is({K::Eq,K::Ne})){K op=take().k;auto n=std::make_shared<Binary>();n->op=op;n->a=x;n->b=compare();x=n;}return x;}E compare(){E x=term();while(is({K::Lt,K::Gt,K::Le,K::Ge})){K op=take().k;auto n=std::make_shared<Binary>();n->op=op;n->a=x;n->b=term();x=n;}return x;}E term(){E x=factor();while(is({K::Plus,K::Minus})){K op=take().k;auto n=std::make_shared<Binary>();n->op=op;n->a=x;n->b=factor();x=n;}return x;}E factor(){E x=power();while(is({K::Mul,K::Div,K::Mod})){K op=take().k;auto n=std::make_shared<Binary>();n->op=op;n->a=x;n->b=power();x=n;}return x;}E power(){E x=unary();if(match({K::Pow})){auto n=std::make_shared<Binary>();n->op=K::Pow;n->a=x;n->b=power();return n;}return x;}E unary(){if(is({K::Minus,K::Not,K::Bang})){K op=take().k;auto n=std::make_shared<Unary>();n->op=op;n->x=unary();return n;}return postfix();}E postfix(){E x=primary();for(;;){if(match({K::Lp})){auto n=std::make_shared<Call>();n->f=x;if(!is({K::Rp})){do{n->a.push_back(expr());}while(match({K::Comma}));}need(K::Rp,")");x=n;}else if(match({K::Ls})){auto n=std::make_shared<Index>();n->target=x;n->index=expr();need(K::Rs,"]");x=n;}else break;}return x;}
 E primary(){if(match({K::Num}))return std::make_shared<Lit>(Value(t[i-1].n));if(match({K::Text}))return std::make_shared<Interpolated>(t[i-1].s);if(match({K::True}))return std::make_shared<Lit>(Value(true));if(match({K::False}))return std::make_shared<Lit>(Value(false));if(match({K::Null}))return std::make_shared<Lit>(Value());if(match({K::Id}))return std::make_shared<Var>(t[i-1].s);if(match({K::Lp})){E x=expr();need(K::Rp,")");return x;}if(match({K::Ls})){auto n=std::make_shared<Arr>();if(!is({K::Rs})){do{n->x.push_back(expr());}while(match({K::Comma}));}need(K::Rs,"]");return n;}if(match({K::DictWord})){need(K::Lb,"{");auto n=std::make_shared<DictExpr>();sep();while(!is({K::Rb,K::End})){Tok key=take();if(key.k!=K::Id&&key.k!=K::Text)throw Error("chiave dizionario: usa un nome o un testo");need(K::Colon,":");n->x.push_back({key.s,expr()});if(!match({K::Comma}))break;sep();}need(K::Rb,"}");return n;}throw Error(std::to_string(cur().line)+":"+std::to_string(cur().col)+": espressione non valida");}
 S body(){if(match({K::Lb})){auto b=std::make_shared<Block>();sep();while(!is({K::Rb,K::End})){b->x.push_back(statement());sep();}need(K::Rb,"}");return b;}return statement();}
 static bool assignment(K k){return k==K::Assign||k==K::AddEq||k==K::SubEq||k==K::MulEq||k==K::DivEq;}
public:explicit Parser(std::vector<Tok>x):t(std::move(x)){}S statement(){
 if(is({K::Id})&&cur().s=="chiudi_quando"){take();Tok mode=need(K::Id,"modalità");if(mode.s!="tempo"&&mode.s!="risultato")throw Error(std::to_string(mode.line)+":"+std::to_string(mode.col)+": modalità non valida: usa tempo o risultato");auto q=std::make_shared<CloseWhenStmt>();q->mode=mode.s;q->value=expr();return q;}
 if(is({K::Id})&&cur().s=="mostrabile_risultato"){take();need(K::Show,"mostra");auto q=std::make_shared<MostrabileRisultatoStmt>();q->message=expr();return q;}
 if(match({K::Let,K::Const})){bool c=t[i-1].k==K::Const;auto n=need(K::Id,"nome variabile").s;need(K::Assign,"=");auto q=std::make_shared<Define>();q->n=n;q->x=expr();q->c=c;return q;}
 if(match({K::Show})){auto q=std::make_shared<Show>();q->x=expr();return q;}
 if(match({K::If})){need(K::Lp,"(");auto c=expr();need(K::Rp,")");auto q=std::make_shared<If>();q->c=c;q->yes=body();sep();if(match({K::Else})){if(is({K::If})){q->no=statement();}else q->no=body();}return q;}
 if(match({K::While})){need(K::Lp,"(");auto c=expr();need(K::Rp,")");auto q=std::make_shared<While>();q->c=c;q->body=body();return q;}
 if(match({K::Do})){auto q=std::make_shared<DoWhile>();q->body=body();sep();need(K::While,"mentre");need(K::Lp,"(");q->cond=expr();need(K::Rp,")");return q;}
 if(match({K::Repeat})){auto q=std::make_shared<Repeat>();q->count=expr();need(K::Times,"volte");q->body=body();return q;}
 if(match({K::Choose})){auto q=std::make_shared<Choose>();need(K::Lp,"(");q->value=expr();need(K::Rp,")");need(K::Lb,"{");sep();while(match({K::Case})){E v=expr();need(K::Colon,":");auto b=body();q->cases.push_back({v,b});sep();}if(match({K::Default})){need(K::Colon,":");q->fallback=body();sep();}need(K::Rb,"}");return q;}
 if(match({K::For})){auto n=need(K::Id,"variabile").s;need(K::In,"in");auto q=std::make_shared<For>();q->n=n;q->seq=expr();q->body=body();return q;}
 if(match({K::Func})){auto n=need(K::Id,"nome funzione").s;need(K::Lp,"(");std::vector<std::string>p;std::vector<E>defs;if(!is({K::Rp})){do{p.push_back(need(K::Id,"parametro").s);if(match({K::Assign}))defs.push_back(expr());else defs.push_back(nullptr);if(defs.back()&& !is({K::Comma,K::Rp})){throw Error("valore predefinito non valido");}}while(match({K::Comma}));}need(K::Rp,")");bool seenDefault=false;for(auto&d:defs){if(d)seenDefault=true;else if(seenDefault)throw Error("i parametri obbligatori devono precedere quelli facoltativi");}auto q=std::make_shared<Func>();q->n=n;q->p=std::move(p);q->defaults=std::move(defs);q->body=body();return q;}
 if(match({K::UsePlugin})){Tok f=need(K::Text,"percorso della cartella o del file plugin");auto q=std::make_shared<PluginStmt>();q->path=f.s;return q;} if(match({K::Import})){Tok f=need(K::Text,"percorso del file da importare");auto q=std::make_shared<ImportStmt>();q->path=f.s;return q;}
 if(match({K::Ret})){auto q=std::make_shared<Ret>();if(!is({K::NL,K::Semi,K::Rb,K::End}))q->x=expr();return q;}
 if(match({K::Try})){auto q=std::make_shared<TryCatch>();q->attempt=body();sep();if(match({K::Catch})){if(match({K::Lp})){q->errorName=need(K::Id,"nome errore").s;need(K::Rp,")");}q->handler=body();sep();}if(match({K::Finally}))q->finalizer=body();if(!q->handler&&!q->finalizer)throw Error("prova richiede cattura o infine");return q;}
 if(match({K::Break}))return std::make_shared<Break>();
 if(match({K::Continue}))return std::make_shared<Continue>();
 if(is({K::Id})&&i+1<t.size()&&t[i+1].k==K::Inc){std::string n=take().s;take();auto q=std::make_shared<Set>();q->n=n;q->op=K::AddEq;q->x=std::make_shared<Lit>(1);return q;}
 if(is({K::Id})&&i+1<t.size()&&t[i+1].k==K::Dec){std::string n=take().s;take();auto q=std::make_shared<Set>();q->n=n;q->op=K::SubEq;q->x=std::make_shared<Lit>(1);return q;}
 if(is({K::Id})&&i+1<t.size()&&assignment(t[i+1].k)){auto n=take().s;K op=take().k;auto q=std::make_shared<Set>();q->n=n;q->op=op;q->x=expr();return q;}
 if(is({K::Id})&&i+4<t.size()&&t[i+1].k==K::Ls){size_t j=i+2;int depth=1;while(j<t.size()&&depth){if(t[j].k==K::Ls)++depth;else if(t[j].k==K::Rs)--depth;if(depth)++j;}if(j+1<t.size()&&assignment(t[j+1].k)){E target=std::make_shared<Var>(take().s);take();E ix=expr();need(K::Rs,"]");K op=take().k;auto q=std::make_shared<SetIndex>();q->target=target;q->index=ix;q->op=op;q->value=expr();return q;}}
 auto q=std::make_shared<ExprStmt>();q->x=expr();return q;}
 S parse(){auto q=std::make_shared<Program>();sep();while(!is({K::End})){q->x.push_back(statement());sep();}return q;}
};
static void runImported(const std::string&path,std::shared_ptr<Env>env){static thread_local std::vector<std::string>stack;std::filesystem::path p=path;if(p.is_relative()){if(!stack.empty())p=std::filesystem::path(stack.back()).parent_path()/p;else if(!currentScriptDir.empty())p=currentScriptDir/p;}p=std::filesystem::absolute(p).lexically_normal();std::string full=p.string();if(std::find(stack.begin(),stack.end(),full)!=stack.end())throw Error("importazione ricorsiva rilevata: "+full);if(stack.size()>=32)throw Error("limite di importazioni annidate superato");std::ifstream f(p,std::ios::binary);if(!f)throw Error("impossibile importare il file: "+full);std::ostringstream b;b<<f.rdbuf();stack.push_back(full);try{Lexer lex(b.str());Parser parser(lex.scan());parser.parse()->run(env);stack.pop_back();}catch(...){stack.pop_back();throw;}} static void runPlugin(const std::string&path,std::shared_ptr<Env>env){
    if(!activePluginContext)throw Error("contesto plugin non inizializzato");
    auto& loaded=activePluginContext->loaded;
    auto& loading=activePluginContext->loading;
    if(loaded.size()+loading.size()>=5)throw Error("limite massimo di 5 plugin per script raggiunto");
    std::filesystem::path p(path);
    if(p.is_relative()&&!currentScriptDir.empty())p=currentScriptDir/p;
    p=std::filesystem::absolute(p).lexically_normal();
    std::error_code ec;
    if(std::filesystem::is_directory(p,ec))p/="main.ScriptD";
    if(ec||!std::filesystem::is_regular_file(p,ec)||ec)
        throw Error("plugin non valido: serve un file .ScriptD oppure una cartella con main.ScriptD: "+p.string());
    std::string extension=p.extension().string();
    std::transform(extension.begin(),extension.end(),extension.begin(),
        [](unsigned char ch){return (char)std::tolower(ch);});
    if(extension!=".scriptd")throw Error("il file plugin deve avere estensione .ScriptD: "+p.string());
    p=std::filesystem::canonical(p,ec);
    if(ec)throw Error("impossibile risolvere il percorso del plugin: "+ec.message());
    std::string full=p.string();
    if(std::find(loaded.begin(),loaded.end(),full)!=loaded.end())throw Error("plugin già caricato: "+full);
    if(std::find(loading.begin(),loading.end(),full)!=loading.end())throw Error("caricamento ricorsivo del plugin: "+full);
    std::ifstream f(p,std::ios::binary);
    if(!f)throw Error("impossibile aprire il plugin: "+full);
    std::ostringstream b;b<<f.rdbuf();
    loading.push_back(full);
    auto previousDir=currentScriptDir;
    currentScriptDir=p.parent_path();
    try{
        Lexer lex(b.str());Parser parser(lex.scan());parser.parse()->run(env);
        currentScriptDir=previousDir;loading.pop_back();loaded.push_back(full);
    }catch(...){
        currentScriptDir=previousDir;loading.pop_back();throw;
    }
}
static void arity(const std::vector<Value>&a,size_t n,const std::string&name){if(a.size()!=n)throw Error(name+"() richiede "+std::to_string(n)+" argomenti");}
static std::mt19937_64& rng(){static std::mt19937_64 g((uint64_t)std::chrono::high_resolution_clock::now().time_since_epoch().count());return g;}
static void builtin(const std::shared_ptr<Env>&e,const std::string&n,Native f){e->define(n,Value(std::move(f)),true);}

#ifdef _WIN32
using DsSocket = SOCKET;
static constexpr DsSocket invalidDsSocket = INVALID_SOCKET;
static void dsCloseSocket(DsSocket s){if(s!=invalidDsSocket)closesocket(s);}
static bool dsSocketWouldBlock(){int e=WSAGetLastError();return e==WSAEWOULDBLOCK||e==WSAEINPROGRESS;}
static void dsSetNonBlocking(DsSocket s){u_long mode=1;if(ioctlsocket(s,FIONBIO,&mode)!=0)throw Error("Godot TCP: impossibile configurare il socket (errore "+std::to_string(WSAGetLastError())+")");}
static void dsInitSockets(){static bool ready=false;if(!ready){WSADATA data{};int e=WSAStartup(MAKEWORD(2,2),&data);if(e!=0)throw Error("Godot TCP: inizializzazione Winsock fallita ("+std::to_string(e)+")");ready=true;}}
static std::string dsSocketError(){return std::to_string(WSAGetLastError());}
#else
using DsSocket = int;
static constexpr DsSocket invalidDsSocket = -1;
static void dsCloseSocket(DsSocket s){if(s!=invalidDsSocket)::close(s);}
static bool dsSocketWouldBlock(){return errno==EAGAIN||errno==EWOULDBLOCK||errno==EINPROGRESS;}
static void dsSetNonBlocking(DsSocket s){int flags=fcntl(s,F_GETFL,0);if(flags<0||fcntl(s,F_SETFL,flags|O_NONBLOCK)<0)throw Error("Godot TCP: impossibile configurare il socket ("+std::string(std::strerror(errno))+")");}
static void dsInitSockets(){}
static std::string dsSocketError(){return std::strerror(errno);}
#endif

static DsSocket godotListenSocket=invalidDsSocket;
static DsSocket godotClientSocket=invalidDsSocket;
static std::string godotReceiveBuffer;
static void dsCloseGodotClient(){dsCloseSocket(godotClientSocket);godotClientSocket=invalidDsSocket;godotReceiveBuffer.clear();}
static void dsCloseGodotSockets(){dsCloseGodotClient();dsCloseSocket(godotListenSocket);godotListenSocket=invalidDsSocket;}

static Value dsGodotServerStart(const std::vector<Value>&a){
    arity(a,1,"ds_tcp_server_avvia");
    long long port=integer(a[0]);
    if(port<1||port>65535)throw Error("ds_tcp_server_avvia(): la porta deve essere compresa tra 1 e 65535");
    dsInitSockets();
    dsCloseGodotSockets();
    godotListenSocket=::socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    if(godotListenSocket==invalidDsSocket)throw Error("Godot TCP: creazione socket fallita ("+dsSocketError()+")");
    int reuse=1;
#ifdef _WIN32
    setsockopt(godotListenSocket,SOL_SOCKET,SO_REUSEADDR,reinterpret_cast<const char*>(&reuse),sizeof(reuse));
#else
    setsockopt(godotListenSocket,SOL_SOCKET,SO_REUSEADDR,&reuse,sizeof(reuse));
#endif
    sockaddr_in address{};
    address.sin_family=AF_INET;
    address.sin_port=htons(static_cast<unsigned short>(port));
    address.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    if(::bind(godotListenSocket,reinterpret_cast<sockaddr*>(&address),sizeof(address))!=0){
        std::string error=dsSocketError();dsCloseGodotSockets();
        throw Error("Godot TCP: impossibile aprire 127.0.0.1:"+std::to_string(port)+" ("+error+")");
    }
    if(::listen(godotListenSocket,1)!=0){
        std::string error=dsSocketError();dsCloseGodotSockets();
        throw Error("Godot TCP: avvio server fallito ("+error+")");
    }
    dsSetNonBlocking(godotListenSocket);
    return Value(true);
}
static Value dsGodotConnected(const std::vector<Value>&a){
    arity(a,0,"ds_tcp_connesso");
    if(godotClientSocket!=invalidDsSocket)return Value(true);
    if(godotListenSocket==invalidDsSocket)return Value(false);
    sockaddr_in clientAddress{};
#ifdef _WIN32
    int addressLength=sizeof(clientAddress);
#else
    socklen_t addressLength=sizeof(clientAddress);
#endif
    DsSocket client=::accept(godotListenSocket,reinterpret_cast<sockaddr*>(&clientAddress),&addressLength);
    if(client==invalidDsSocket){if(dsSocketWouldBlock())return Value(false);throw Error("Godot TCP: errore durante l'accettazione della connessione ("+dsSocketError()+")");}
    godotClientSocket=client;
    godotReceiveBuffer.clear();
    return Value(true);
}
static Value dsGodotSend(const std::vector<Value>&a){
    arity(a,1,"ds_tcp_invia");
    if(godotClientSocket==invalidDsSocket)throw Error("Godot TCP: Godot non è connesso");
    std::string message=str(a[0]);
    if(message.find('\n')!=std::string::npos)throw Error("Godot TCP: il messaggio non può contenere ritorni a capo");
    message.push_back('\n');
    size_t sent=0;
    while(sent<message.size()){
#ifdef _WIN32
        int n=::send(godotClientSocket,message.data()+sent,static_cast<int>(message.size()-sent),0);
#else
#ifdef MSG_NOSIGNAL
        ssize_t n=::send(godotClientSocket,message.data()+sent,message.size()-sent,MSG_NOSIGNAL);
#else
        ssize_t n=::send(godotClientSocket,message.data()+sent,message.size()-sent,0);
#endif
#endif
        if(n<=0){std::string error=dsSocketError();dsCloseGodotClient();throw Error("Godot TCP: invio fallito ("+error+")");}
        sent+=static_cast<size_t>(n);
    }
    return Value(true);
}
static Value dsGodotReceive(const std::vector<Value>&a){
    arity(a,0,"ds_tcp_ricevi");
    if(godotClientSocket==invalidDsSocket)return Value();
    fd_set readSet;FD_ZERO(&readSet);FD_SET(godotClientSocket,&readSet);
    timeval timeout{};timeout.tv_sec=0;timeout.tv_usec=0;
#ifdef _WIN32
    int ready=select(0,&readSet,nullptr,nullptr,&timeout);
#else
    int ready=select(godotClientSocket+1,&readSet,nullptr,nullptr,&timeout);
#endif
    if(ready<0)throw Error("Godot TCP: controllo ricezione fallito ("+dsSocketError()+")");
    if(ready>0){
        char buffer[4096];
#ifdef _WIN32
        int received=::recv(godotClientSocket,buffer,sizeof(buffer),0);
#else
        ssize_t received=::recv(godotClientSocket,buffer,sizeof(buffer),0);
#endif
        if(received==0){dsCloseGodotClient();return Value();}
        if(received<0){if(!dsSocketWouldBlock())throw Error("Godot TCP: ricezione fallita ("+dsSocketError()+")");}
        else godotReceiveBuffer.append(buffer,static_cast<size_t>(received));
    }
    size_t end=godotReceiveBuffer.find('\n');
    if(end==std::string::npos)return Value();
    std::string message=godotReceiveBuffer.substr(0,end);
    godotReceiveBuffer.erase(0,end+1);
    if(!message.empty()&&message.back()=='\r')message.pop_back();
    return Value(std::move(message));
}
static Value dsGodotClose(const std::vector<Value>&a){arity(a,0,"ds_tcp_chiudi");dsCloseGodotSockets();return Value(true);}

static void install(const std::shared_ptr<Env>&e){
 builtin(e,"ds_tcp_server_avvia",dsGodotServerStart);
 builtin(e,"ds_tcp_connesso",dsGodotConnected);
 builtin(e,"ds_tcp_invia",dsGodotSend);
 builtin(e,"ds_tcp_ricevi",dsGodotReceive);
 builtin(e,"ds_tcp_chiudi",dsGodotClose);
 builtin(e,"lunghezza",[](auto&a)->Value{arity(a,1,"lunghezza");if(auto p=std::get_if<std::shared_ptr<List>>(&a[0].data))return Value((double)(*p)->size());if(auto p=std::get_if<std::string>(&a[0].data))return Value((double)p->size());throw Error("lunghezza() richiede testo o lista");});
 builtin(e,"testo",[](auto&a)->Value{arity(a,1,"testo");return Value(str(a[0]));});builtin(e,"numero",[](auto&a)->Value{arity(a,1,"numero");return Value(num(a[0]));});
 builtin(e,"tipo",[](auto&a)->Value{arity(a,1,"tipo");const auto&v=a[0];return Value(isNull(v)?"vuoto":std::holds_alternative<bool>(v.data)?"booleano":std::holds_alternative<double>(v.data)?"numero":std::holds_alternative<std::string>(v.data)?"testo":std::holds_alternative<std::shared_ptr<List>>(v.data)?"lista":"funzione");});
 builtin(e,"intervallo",[](auto&a)->Value{if(a.empty()||a.size()>3)throw Error("intervallo() richiede 1, 2 o 3 argomenti");long long start=a.size()==1?0:integer(a[0]),end=integer(a.size()==1?a[0]:a[1]),step=a.size()==3?integer(a[2]):(start<=end?1:-1);if(step==0)throw Error("passo di intervallo nullo");List v;for(long long x=start;(step>0?x<end:x>end);x+=step){if(v.size()>=1000000)throw Error("intervallo troppo grande");v.emplace_back(x);}return Value(std::move(v));});
 builtin(e,"aggiungi",[](auto&a)->Value{arity(a,2,"aggiungi");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("aggiungi() richiede una lista");(*p)->push_back(a[1]);return a[0];});
 builtin(e,"rimuovi",[](auto&a)->Value{arity(a,2,"rimuovi");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("rimuovi() richiede una lista");long long i=integer(a[1]);if(i<0)i+=(long long)(*p)->size();if(i<0||i>=(long long)(*p)->size())throw Error("indice fuori limite");Value v=(**p)[(size_t)i];(*p)->erase((*p)->begin()+i);return v;});
 builtin(e,"contiene",[](auto&a)->Value{arity(a,2,"contiene");if(auto p=std::get_if<std::shared_ptr<List>>(&a[0].data)){for(auto&x:**p)if(eq(x,a[1]))return Value(true);return Value(false);}if(auto p=std::get_if<std::string>(&a[0].data))return Value(p->find(str(a[1]))!=std::string::npos);throw Error("contiene() richiede testo o lista");});
 builtin(e,"massimo",[](auto&a)->Value{arity(a,1,"massimo");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p||(*p)->empty())throw Error("massimo() richiede lista non vuota");double m=num((**p)[0]);for(auto&x:**p)m=std::max(m,num(x));return Value(m);});builtin(e,"minimo",[](auto&a)->Value{arity(a,1,"minimo");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p||(*p)->empty())throw Error("minimo() richiede lista non vuota");double m=num((**p)[0]);for(auto&x:**p)m=std::min(m,num(x));return Value(m);});
 builtin(e,"assoluto",[](auto&a)->Value{arity(a,1,"assoluto");return Value(std::fabs(num(a[0])));});builtin(e,"arrotonda",[](auto&a)->Value{if(a.empty()||a.size()>2)throw Error("arrotonda() richiede 1 o 2 argomenti");int n=a.size()==2?(int)integer(a[1]):0;double p=std::pow(10.0,n);return Value(std::round(num(a[0])*p)/p);});builtin(e,"radice",[](auto&a)->Value{arity(a,1,"radice");double x=num(a[0]);if(x<0)throw Error("radice di numero negativo");return Value(std::sqrt(x));});
 builtin(e,"potenza",[](auto&a)->Value{arity(a,2,"potenza");return Value(std::pow(num(a[0]),num(a[1])));});builtin(e,"casuale",[](auto&a)->Value{if(a.size()>2)throw Error("casuale() accetta 0, 1 o 2 argomenti");if(a.empty())return Value(std::generate_canonical<double,53>(rng()));long long lo=a.size()==1?0:integer(a[0]),hi=integer(a.back());if(lo>hi)std::swap(lo,hi);return Value((long long)std::uniform_int_distribution<long long>(lo,hi)(rng()));});
 builtin(e,"leggi",[](auto&a)->Value{if(a.size()>1)throw Error("leggi() accetta al massimo un messaggio");if(!a.empty())std::cout<<str(a[0]);std::string x;if(!std::getline(std::cin,x))return Value();return Value(x);});builtin(e,"attendi",[](auto&a)->Value{arity(a,1,"attendi");long long ms=integer(a[0]);if(ms<0||ms>86400000)throw Error("attendi(): intervallo consentito 0..86400000 ms");std::this_thread::sleep_for(std::chrono::milliseconds(ms));return Value();});builtin(e,"chiudi",[](auto&a)->Value{if(a.size()>1)throw Error("chiudi() accetta al massimo un codice");int code=a.empty()?0:(int)integer(a[0]);throw ExitFlow{code};});
 builtin(e,"maiuscolo",[](auto&a)->Value{arity(a,1,"maiuscolo");std::string s=str(a[0]);for(char&c:s)c=(char)std::toupper((unsigned char)c);return Value(s);});builtin(e,"minuscolo",[](auto&a)->Value{arity(a,1,"minuscolo");std::string s=str(a[0]);for(char&c:s)c=(char)std::tolower((unsigned char)c);return Value(s);});builtin(e,"taglia",[](auto&a)->Value{arity(a,1,"taglia");std::string s=str(a[0]);auto b=s.find_first_not_of(" \t\r\n"),z=s.find_last_not_of(" \t\r\n");return Value(b==std::string::npos?"":s.substr(b,z-b+1));});builtin(e,"sostituisci",[](auto&a)->Value{arity(a,3,"sostituisci");std::string s=str(a[0]),from=str(a[1]),to=str(a[2]);if(from.empty())return Value(s);size_t p=0;while((p=s.find(from,p))!=std::string::npos){s.replace(p,from.size(),to);p+=to.size();}return Value(s);});builtin(e,"dividi",[](auto&a)->Value{arity(a,2,"dividi");std::string s=str(a[0]),d=str(a[1]);if(d.empty())throw Error("separatore vuoto");List out;size_t p=0,q;while((q=s.find(d,p))!=std::string::npos){out.emplace_back(s.substr(p,q-p));p=q+d.size();}out.emplace_back(s.substr(p));return Value(std::move(out));});builtin(e,"unisci",[](auto&a)->Value{arity(a,2,"unisci");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("unisci() richiede una lista");std::string d=str(a[1]),s;for(size_t i=0;i<(*p)->size();++i){if(i)s+=d;s+=str((**p)[i]);}return Value(s);});
 builtin(e,"inverti",[](auto&a)->Value{arity(a,1,"inverti");if(auto p=std::get_if<std::shared_ptr<List>>(&a[0].data)){List x=**p;std::reverse(x.begin(),x.end());return Value(std::move(x));}if(auto p=std::get_if<std::string>(&a[0].data)){std::string x=*p;std::reverse(x.begin(),x.end());return Value(x);}throw Error("inverti() richiede testo o lista");});builtin(e,"primo",[](auto&a)->Value{arity(a,1,"primo");if(auto p=std::get_if<std::shared_ptr<List>>(&a[0].data)){if((*p)->empty())return Value();return (**p)[0];}if(auto p=std::get_if<std::string>(&a[0].data)){return p->empty()?Value():Value(std::string(1,(*p)[0]));}throw Error("primo() richiede testo o lista");});builtin(e,"ultimo",[](auto&a)->Value{arity(a,1,"ultimo");if(auto p=std::get_if<std::shared_ptr<List>>(&a[0].data)){if((*p)->empty())return Value();return (**p).back();}if(auto p=std::get_if<std::string>(&a[0].data)){return p->empty()?Value():Value(std::string(1,p->back()));}throw Error("ultimo() richiede testo o lista");});
 builtin(e,"scrivi_file",[](auto&a)->Value{if(a.size()!=2&&a.size()!=3)throw Error("scrivi_file(percorso, testo[, aggiungi])");std::ios::openmode m=std::ios::out|std::ios::binary;if(a.size()==3&&truth(a[2]))m|=std::ios::app;std::ofstream f(str(a[0]),m);if(!f)throw Error("impossibile scrivere il file");f<<str(a[1]);if(!f)throw Error("errore durante la scrittura");return Value(true);});builtin(e,"leggi_file",[](auto&a)->Value{arity(a,1,"leggi_file");std::ifstream f(str(a[0]),std::ios::binary);if(!f)throw Error("impossibile aprire il file");std::ostringstream b;b<<f.rdbuf();return Value(b.str());});builtin(e,"esiste_file",[](auto&a)->Value{arity(a,1,"esiste_file");std::ifstream f(str(a[0]),std::ios::binary);return Value((bool)f);});
 builtin(e,"ora",[](auto&a)->Value{if(!a.empty())throw Error("ora() non accetta argomenti");std::time_t t=std::time(nullptr);std::tm tm{};
#ifdef _WIN32
 localtime_s(&tm,&t);
#else
 localtime_r(&t,&tm);
#endif
 char b[32];std::strftime(b,sizeof(b),"%H:%M:%S",&tm);return Value(b);});

 // Matematica estesa
 builtin(e,"pavimento",[](auto&a)->Value{arity(a,1,"pavimento");return Value(std::floor(num(a[0])));});
 builtin(e,"soffitto",[](auto&a)->Value{arity(a,1,"soffitto");return Value(std::ceil(num(a[0])));});
 builtin(e,"troncamento",[](auto&a)->Value{arity(a,1,"troncamento");return Value(std::trunc(num(a[0])));});
 builtin(e,"seno",[](auto&a)->Value{arity(a,1,"seno");return Value(std::sin(num(a[0])));});
 builtin(e,"coseno",[](auto&a)->Value{arity(a,1,"coseno");return Value(std::cos(num(a[0])));});
 builtin(e,"tangente",[](auto&a)->Value{arity(a,1,"tangente");return Value(std::tan(num(a[0])));});
 builtin(e,"arcoseno",[](auto&a)->Value{arity(a,1,"arcoseno");double x=num(a[0]);if(x < -1 || x > 1)throw Error("arcoseno(): valore fuori da [-1,1]");return Value(std::asin(x));});
 builtin(e,"arcocoseno",[](auto&a)->Value{arity(a,1,"arcocoseno");double x=num(a[0]);if(x < -1 || x > 1)throw Error("arcocoseno(): valore fuori da [-1,1]");return Value(std::acos(x));});
 builtin(e,"arcotangente",[](auto&a)->Value{arity(a,1,"arcotangente");return Value(std::atan(num(a[0])));});
 builtin(e,"logaritmo",[](auto&a)->Value{arity(a,1,"logaritmo");double x=num(a[0]);if(x<=0)throw Error("logaritmo(): serve un numero positivo");return Value(std::log(x));});
 builtin(e,"logaritmo10",[](auto&a)->Value{arity(a,1,"logaritmo10");double x=num(a[0]);if(x<=0)throw Error("logaritmo10(): serve un numero positivo");return Value(std::log10(x));});
 builtin(e,"esponenziale",[](auto&a)->Value{arity(a,1,"esponenziale");return Value(std::exp(num(a[0])));});
 builtin(e,"gradi",[](auto&a)->Value{arity(a,1,"gradi");return Value(num(a[0])*180.0/3.14159265358979323846);});
 builtin(e,"radianti",[](auto&a)->Value{arity(a,1,"radianti");return Value(num(a[0])*3.14159265358979323846/180.0);});
 builtin(e,"limita",[](auto&a)->Value{arity(a,3,"limita");double x=num(a[0]),lo=num(a[1]),hi=num(a[2]);if(lo>hi)throw Error("limita(): limite minimo maggiore del massimo");return Value(std::max(lo,std::min(x,hi)));});
 builtin(e,"media",[](auto&a)->Value{arity(a,1,"media");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p||(*p)->empty())throw Error("media() richiede una lista non vuota");double s=0;for(auto&v:**p)s+=num(v);return Value(s/(double)(*p)->size());});
 builtin(e,"somma",[](auto&a)->Value{arity(a,1,"somma");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("somma() richiede una lista");double s=0;for(auto&v:**p)s+=num(v);return Value(s);});
 builtin(e,"fattoriale",[](auto&a)->Value{arity(a,1,"fattoriale");long long n=integer(a[0]);if(n<0||n>170)throw Error("fattoriale(): valore consentito 0..170");double r=1;for(long long i=2;i<=n;++i)r*=i;return Value(r);});
 builtin(e,"segno_numerico",[](auto&a)->Value{arity(a,1,"segno");double x=num(a[0]);return Value(x<0?-1:x>0?1:0);});
 builtin(e,"pari",[](auto&a)->Value{arity(a,1,"pari");return Value(integer(a[0])%2==0);});
 builtin(e,"dispari",[](auto&a)->Value{arity(a,1,"dispari");return Value(integer(a[0])%2!=0);});

 // Testo esteso
 builtin(e,"inizia_con_testo",[](auto&a)->Value{arity(a,2,"inizia_con");std::string s=str(a[0]),p=str(a[1]);return Value(s.size()>=p.size()&&s.compare(0,p.size(),p)==0);});
 builtin(e,"finisce_con_testo",[](auto&a)->Value{arity(a,2,"finisce_con");std::string s=str(a[0]),p=str(a[1]);return Value(s.size()>=p.size()&&s.compare(s.size()-p.size(),p.size(),p)==0);});
 builtin(e,"conta_testo",[](auto&a)->Value{arity(a,2,"conta_testo");std::string s=str(a[0]),q=str(a[1]);if(q.empty())return Value((double)s.size()+1);size_t n=0,pos=0;while((pos=s.find(q,pos))!=std::string::npos){++n;pos+=q.size();}return Value((double)n);});
 builtin(e,"ripeti_stringa",[](auto&a)->Value{arity(a,2,"ripeti_testo");std::string s=str(a[0]);long long n=integer(a[1]);if(n<0||n>100000||(!s.empty()&&s.size()*(unsigned long long)n>10000000))throw Error("ripeti_testo(): risultato troppo grande");std::string out;for(long long i=0;i<n;++i)out+=s;return Value(out);});
 builtin(e,"sinistra",[](auto&a)->Value{arity(a,2,"sinistra");std::string s=str(a[0]);long long n=integer(a[1]);if(n<0)throw Error("sinistra(): lunghezza negativa");return Value(s.substr(0,(size_t)n));});
 builtin(e,"destra",[](auto&a)->Value{arity(a,2,"destra");std::string s=str(a[0]);long long n=integer(a[1]);if(n<0)throw Error("destra(): lunghezza negativa");size_t z=std::min(s.size(),(size_t)n);return Value(s.substr(s.size()-z));});
 builtin(e,"sottotesto",[](auto&a)->Value{if(a.size()!=2&&a.size()!=3)throw Error("sottotesto(testo, inizio[, lunghezza])");std::string s=str(a[0]);long long start=integer(a[1]);if(start<0)start+=(long long)s.size();if(start<0||start>(long long)s.size())throw Error("sottotesto(): indice fuori limite");size_t count=a.size()==3?(size_t)std::max(0LL,integer(a[2])):std::string::npos;return Value(s.substr((size_t)start,count));});
 builtin(e,"codice_carattere",[](auto&a)->Value{arity(a,1,"codice_carattere");std::string s=str(a[0]);if(s.empty())throw Error("codice_carattere(): testo vuoto");return Value((int)(unsigned char)s[0]);});
 builtin(e,"carattere",[](auto&a)->Value{arity(a,1,"carattere");long long n=integer(a[0]);if(n<0||n>255)throw Error("carattere(): codice consentito 0..255");return Value(std::string(1,(char)n));});
 builtin(e,"inverti_maiuscole",[](auto&a)->Value{arity(a,1,"inverti_maiuscole");std::string s=str(a[0]);for(char&c:s){unsigned char u=(unsigned char)c;if(std::islower(u))c=(char)std::toupper(u);else if(std::isupper(u))c=(char)std::tolower(u);}return Value(s);});
 builtin(e,"riempi_sinistra",[](auto&a)->Value{if(a.size()!=2&&a.size()!=3)throw Error("riempi_sinistra(testo, larghezza[, carattere])");std::string s=str(a[0]),fill=a.size()==3?str(a[2]):" ";long long n=integer(a[1]);if(n<0||n>1000000||fill.size()!=1)throw Error("riempi_sinistra(): argomenti non validi");if((size_t)n>s.size())s=std::string((size_t)n-s.size(),fill[0])+s;return Value(s);});
 builtin(e,"riempi_destra",[](auto&a)->Value{if(a.size()!=2&&a.size()!=3)throw Error("riempi_destra(testo, larghezza[, carattere])");std::string s=str(a[0]),fill=a.size()==3?str(a[2]):" ";long long n=integer(a[1]);if(n<0||n>1000000||fill.size()!=1)throw Error("riempi_destra(): argomenti non validi");if((size_t)n>s.size())s+=std::string((size_t)n-s.size(),fill[0]);return Value(s);});

 // Liste estese
 builtin(e,"ordina",[](auto&a)->Value{arity(a,1,"ordina");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("ordina() richiede una lista");List out=**p;std::stable_sort(out.begin(),out.end(),[](const Value&x,const Value&y){if(std::holds_alternative<std::string>(x.data)&&std::holds_alternative<std::string>(y.data))return std::get<std::string>(x.data)<std::get<std::string>(y.data);return num(x)<num(y);});return Value(std::move(out));});
 builtin(e,"unici",[](auto&a)->Value{arity(a,1,"unici");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("unici() richiede una lista");List out;for(auto&x:**p){bool found=false;for(auto&y:out)if(eq(x,y)){found=true;break;}if(!found)out.push_back(x);}return Value(std::move(out));});
 builtin(e,"copia_lista",[](auto&a)->Value{arity(a,1,"copia_lista");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("copia_lista() richiede una lista");return Value(**p);});
 builtin(e,"unisci_liste",[](auto&a)->Value{arity(a,2,"unisci_liste");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);auto q=std::get_if<std::shared_ptr<List>>(&a[1].data);if(!p||!q)throw Error("unisci_liste() richiede due liste");List out=**p;out.insert(out.end(),(*q)->begin(),(*q)->end());return Value(std::move(out));});
 builtin(e,"taglia_lista",[](auto&a)->Value{arity(a,3,"taglia_lista");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("taglia_lista() richiede una lista");long long start=integer(a[1]),count=integer(a[2]);if(start<0)start+=(long long)(*p)->size();if(start<0||count<0||(size_t)start>(*p)->size())throw Error("taglia_lista(): intervallo non valido");size_t b=(size_t)start,z=std::min((size_t)count,(*p)->size()-b);return Value(List((*p)->begin()+b,(*p)->begin()+b+z));});
 builtin(e,"svuota_lista",[](auto&a)->Value{arity(a,1,"svuota_lista");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("svuota_lista() richiede una lista");(*p)->clear();return Value(true);});
 builtin(e,"inserisci_lista",[](auto&a)->Value{arity(a,3,"inserisci_lista");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("inserisci_lista() richiede una lista");long long i=integer(a[1]);if(i<0)i+=(long long)(*p)->size();if(i<0||i>(long long)(*p)->size())throw Error("inserisci_lista(): indice fuori limite");(*p)->insert((*p)->begin()+i,a[2]);return a[0];});
 builtin(e,"indice_di",[](auto&a)->Value{arity(a,2,"indice_di");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("indice_di() richiede una lista");for(size_t i=0;i<(*p)->size();++i)if(eq((**p)[i],a[1]))return Value((double)i);return Value(-1);});
 builtin(e,"frequenza",[](auto&a)->Value{arity(a,2,"frequenza");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("frequenza() richiede una lista");double n=0;for(auto&x:**p)if(eq(x,a[1]))++n;return Value(n);});
 builtin(e,"prendi_casuale",[](auto&a)->Value{arity(a,1,"prendi_casuale");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p||(*p)->empty())throw Error("prendi_casuale() richiede una lista non vuota");std::uniform_int_distribution<size_t>d(0,(*p)->size()-1);return (**p)[d(rng())];});

 // File system
 builtin(e,"dimensione_file",[](auto&a)->Value{arity(a,1,"dimensione_file");std::error_code ec;auto n=std::filesystem::file_size(str(a[0]),ec);if(ec)throw Error("dimensione_file(): "+ec.message());return Value((double)n);});
 builtin(e,"crea_cartella",[](auto&a)->Value{arity(a,1,"crea_cartella");std::error_code ec;bool ok=std::filesystem::create_directories(str(a[0]),ec);if(ec)throw Error("crea_cartella(): "+ec.message());return Value(ok);});
 builtin(e,"esiste_cartella",[](auto&a)->Value{arity(a,1,"esiste_cartella");std::error_code ec;return Value(std::filesystem::is_directory(str(a[0]),ec)&&!ec);});
 builtin(e,"elimina_file",[](auto&a)->Value{arity(a,1,"elimina_file");std::error_code ec;bool ok=std::filesystem::remove(str(a[0]),ec);if(ec)throw Error("elimina_file(): "+ec.message());return Value(ok);});
 builtin(e,"rinomina_file",[](auto&a)->Value{arity(a,2,"rinomina_file");std::error_code ec;std::filesystem::rename(str(a[0]),str(a[1]),ec);if(ec)throw Error("rinomina_file(): "+ec.message());return Value(true);});
 builtin(e,"elenco_cartella",[](auto&a)->Value{arity(a,1,"elenco_cartella");std::error_code ec;std::filesystem::directory_iterator it(str(a[0]),ec),end;if(ec)throw Error("elenco_cartella(): "+ec.message());List out;for(;it!=end;it.increment(ec)){if(ec)throw Error("elenco_cartella(): "+ec.message());out.emplace_back(it->path().filename().string());if(out.size()>100000)throw Error("elenco_cartella(): troppi elementi");}return Value(std::move(out));});
 builtin(e,"percorso_assoluto",[](auto&a)->Value{arity(a,1,"percorso_assoluto");std::error_code ec;auto p=std::filesystem::absolute(str(a[0]),ec);if(ec)throw Error("percorso_assoluto(): "+ec.message());return Value(p.lexically_normal().string());});
 builtin(e,"unisci_percorso",[](auto&a)->Value{if(a.empty()||a.size()>16)throw Error("unisci_percorso() accetta da 1 a 16 argomenti");std::filesystem::path p;for(auto&x:a)p/=str(x);return Value(p.lexically_normal().string());});

 // Data e tempo
 builtin(e,"timestamp",[](auto&a)->Value{if(!a.empty())throw Error("timestamp() non accetta argomenti");return Value((double)std::time(nullptr));});
 builtin(e,"anno",[](auto&a)->Value{if(!a.empty())throw Error("anno() non accetta argomenti");std::time_t t=std::time(nullptr);std::tm tm{};
 #ifdef _WIN32
 localtime_s(&tm,&t);
 #else
 localtime_r(&t,&tm);
 #endif
 return Value(tm.tm_year+1900);});
 builtin(e,"mese",[](auto&a)->Value{if(!a.empty())throw Error("mese() non accetta argomenti");std::time_t t=std::time(nullptr);std::tm tm{};
 #ifdef _WIN32
 localtime_s(&tm,&t);
 #else
 localtime_r(&t,&tm);
 #endif
 return Value(tm.tm_mon+1);});
 builtin(e,"giorno",[](auto&a)->Value{if(!a.empty())throw Error("giorno() non accetta argomenti");std::time_t t=std::time(nullptr);std::tm tm{};
 #ifdef _WIN32
 localtime_s(&tm,&t);
 #else
 localtime_r(&t,&tm);
 #endif
 return Value(tm.tm_mday);});
 builtin(e,"giorno_settimana",[](auto&a)->Value{if(!a.empty())throw Error("giorno_settimana() non accetta argomenti");std::time_t t=std::time(nullptr);std::tm tm{};
 #ifdef _WIN32
 localtime_s(&tm,&t);
 #else
 localtime_r(&t,&tm);
 #endif
 return Value(tm.tm_wday);});


 // DavideScript 2.1.0: 200 nuove funzioni native
 builtin(e,"parte_intera",[](const std::vector<Value>&a)->Value{arity(a,1,"parte_intera"); double z=std::trunc(num(a[0])); return Value(z);});
 builtin(e,"frazione",[](const std::vector<Value>&a)->Value{arity(a,1,"frazione"); double z=num(a[0])-std::trunc(num(a[0])); return Value(z);});
 builtin(e,"segno_calcolato",[](const std::vector<Value>&a)->Value{arity(a,1,"segno"); double z=(num(a[0])>0?1:(num(a[0])<0?-1:0)); return Value(z);});
 builtin(e,"reciproco",[](const std::vector<Value>&a)->Value{arity(a,1,"reciproco"); double z=1.0/num(a[0]); return Value(z);});
 builtin(e,"quadrato",[](const std::vector<Value>&a)->Value{arity(a,1,"quadrato"); double z=num(a[0])*num(a[0]); return Value(z);});
 builtin(e,"cubo",[](const std::vector<Value>&a)->Value{arity(a,1,"cubo"); double z=num(a[0])*num(a[0])*num(a[0]); return Value(z);});
 builtin(e,"doppio",[](const std::vector<Value>&a)->Value{arity(a,1,"doppio"); double z=num(a[0])*2; return Value(z);});
 builtin(e,"triplo",[](const std::vector<Value>&a)->Value{arity(a,1,"triplo"); double z=num(a[0])*3; return Value(z);});
 builtin(e,"meta",[](const std::vector<Value>&a)->Value{arity(a,1,"meta"); double z=num(a[0])/2; return Value(z);});
 builtin(e,"negativo",[](const std::vector<Value>&a)->Value{arity(a,1,"negativo"); double z=-num(a[0]); return Value(z);});
 builtin(e,"valore_minimo",[](const std::vector<Value>&a)->Value{arity(a,1,"valore_minimo"); double z=std::numeric_limits<double>::lowest(); return Value(z);});
 builtin(e,"valore_massimo",[](const std::vector<Value>&a)->Value{arity(a,1,"valore_massimo"); double z=std::numeric_limits<double>::max(); return Value(z);});
 builtin(e,"infinito",[](const std::vector<Value>&a)->Value{arity(a,1,"infinito"); double z=std::numeric_limits<double>::infinity(); return Value(z);});
 builtin(e,"nan_numero",[](const std::vector<Value>&a)->Value{arity(a,1,"nan_numero"); double z=std::numeric_limits<double>::quiet_NaN(); return Value(z);});
 builtin(e,"seno_iperbolico",[](const std::vector<Value>&a)->Value{arity(a,1,"seno_iperbolico"); double z=std::sinh(num(a[0])); return Value(z);});
 builtin(e,"coseno_iperbolico",[](const std::vector<Value>&a)->Value{arity(a,1,"coseno_iperbolico"); double z=std::cosh(num(a[0])); return Value(z);});
 builtin(e,"tangente_iperbolica",[](const std::vector<Value>&a)->Value{arity(a,1,"tangente_iperbolica"); double z=std::tanh(num(a[0])); return Value(z);});
 builtin(e,"arcoseno_iperbolico",[](const std::vector<Value>&a)->Value{arity(a,1,"arcoseno_iperbolico"); double z=std::asinh(num(a[0])); return Value(z);});
 builtin(e,"arcocoseno_iperbolico",[](const std::vector<Value>&a)->Value{arity(a,1,"arcocoseno_iperbolico"); double z=std::acosh(num(a[0])); return Value(z);});
 builtin(e,"arcotangente_iperbolica",[](const std::vector<Value>&a)->Value{arity(a,1,"arcotangente_iperbolica"); double z=std::atanh(num(a[0])); return Value(z);});
 builtin(e,"errore",[](const std::vector<Value>&a)->Value{arity(a,1,"errore"); double z=std::erf(num(a[0])); return Value(z);});
 builtin(e,"errore_complementare",[](const std::vector<Value>&a)->Value{arity(a,1,"errore_complementare"); double z=std::erfc(num(a[0])); return Value(z);});
 builtin(e,"gamma",[](const std::vector<Value>&a)->Value{arity(a,1,"gamma"); double z=std::tgamma(num(a[0])); return Value(z);});
 builtin(e,"log_gamma",[](const std::vector<Value>&a)->Value{arity(a,1,"log_gamma"); double z=std::lgamma(num(a[0])); return Value(z);});
 builtin(e,"resto",[](const std::vector<Value>&a)->Value{arity(a,2,"resto"); double z=std::remainder(num(a[0]),num(a[1])); return Value(z);});
 builtin(e,"quoziente",[](const std::vector<Value>&a)->Value{arity(a,2,"quoziente"); double z=std::trunc(num(a[0])/num(a[1])); return Value(z);});
 builtin(e,"minimo_due",[](const std::vector<Value>&a)->Value{arity(a,2,"minimo_due"); double z=std::min(num(a[0]),num(a[1])); return Value(z);});
 builtin(e,"massimo_due",[](const std::vector<Value>&a)->Value{arity(a,2,"massimo_due"); double z=std::max(num(a[0]),num(a[1])); return Value(z);});
 builtin(e,"distanza",[](const std::vector<Value>&a)->Value{arity(a,2,"distanza"); double z=std::fabs(num(a[0])-num(a[1])); return Value(z);});
 builtin(e,"interpola",[](const std::vector<Value>&a)->Value{arity(a,3,"interpola"); double z=num(a[0])+(num(a[1])-num(a[0]))*num(a[2]); return Value(z);});
 builtin(e,"percentuale",[](const std::vector<Value>&a)->Value{arity(a,2,"percentuale"); double z=num(a[0])*num(a[1])/100.0; return Value(z);});
 builtin(e,"percento_di",[](const std::vector<Value>&a)->Value{arity(a,2,"percento_di"); double z=num(a[0])*100.0/num(a[1]); return Value(z);});
 builtin(e,"logaritmo2",[](const std::vector<Value>&a)->Value{arity(a,1,"logaritmo2"); double z=std::log2(num(a[0])); return Value(z);});
 builtin(e,"logaritmo1piu",[](const std::vector<Value>&a)->Value{arity(a,1,"logaritmo1piu"); double z=std::log1p(num(a[0])); return Value(z);});
 builtin(e,"esponenziale_meno_uno",[](const std::vector<Value>&a)->Value{arity(a,1,"esponenziale_meno_uno"); double z=std::expm1(num(a[0])); return Value(z);});
 builtin(e,"radice_cubica",[](const std::vector<Value>&a)->Value{arity(a,1,"radice_cubica"); double z=std::cbrt(num(a[0])); return Value(z);});
 builtin(e,"ipotenusa",[](const std::vector<Value>&a)->Value{arity(a,2,"ipotenusa"); double z=std::hypot(num(a[0]),num(a[1])); return Value(z);});
 builtin(e,"angolo",[](const std::vector<Value>&a)->Value{arity(a,2,"angolo"); double z=std::atan2(num(a[0]),num(a[1])); return Value(z);});
 builtin(e,"mantissa",[](const std::vector<Value>&a)->Value{arity(a,1,"mantissa"); int exp_placeholder=0; double z=std::frexp(num(a[0]),&exp_placeholder); return Value(z);});
 builtin(e,"decimale_positivo",[](const std::vector<Value>&a)->Value{arity(a,1,"decimale_positivo"); double z=std::fabs(num(a[0]))-std::floor(std::fabs(num(a[0]))); return Value(z);});
 builtin(e,"potenza_due",[](const std::vector<Value>&a)->Value{arity(a,2,"potenza_due"); double z=std::ldexp(num(a[0]),(int)integer(a[1])); return Value(z);});
 builtin(e,"prodotto",[](const std::vector<Value>&a)->Value{arity(a,2,"prodotto"); double z=num(a[0])*num(a[1]); return Value(z);});
 builtin(e,"differenza",[](const std::vector<Value>&a)->Value{arity(a,2,"differenza"); double z=num(a[0])-num(a[1]); return Value(z);});
 builtin(e,"quoziente_reale",[](const std::vector<Value>&a)->Value{arity(a,2,"quoziente_reale"); double z=num(a[0])/num(a[1]); return Value(z);});
 builtin(e,"somma_due",[](const std::vector<Value>&a)->Value{arity(a,2,"somma_due"); double z=num(a[0])+num(a[1]); return Value(z);});
 builtin(e,"media_due",[](const std::vector<Value>&a)->Value{arity(a,2,"media_due"); double z=(num(a[0])+num(a[1]))/2.0; return Value(z);});
 builtin(e,"media_geometrica",[](const std::vector<Value>&a)->Value{arity(a,2,"media_geometrica"); double z=std::sqrt(num(a[0])*num(a[1])); return Value(z);});
 builtin(e,"media_armonica",[](const std::vector<Value>&a)->Value{arity(a,2,"media_armonica"); double z=2.0/(1.0/num(a[0])+1.0/num(a[1])); return Value(z);});
 builtin(e,"clamp_unitario",[](const std::vector<Value>&a)->Value{arity(a,1,"clamp_unitario"); double z=std::max(-1.0,std::min(1.0,num(a[0]))); return Value(z);});
 builtin(e,"is_finito",[](const std::vector<Value>&a)->Value{arity(a,1,"is_finito"); double z=std::isfinite(num(a[0]))?1:0; return Value(z);});
 builtin(e,"is_nan",[](const std::vector<Value>&a)->Value{arity(a,1,"is_nan"); double z=std::isnan(num(a[0]))?1:0; return Value(z);});
 builtin(e,"conta_carattere",[](const std::vector<Value>&a)->Value{arity(a,2,"conta_carattere"); std::string s=str(a[0]),c=str(a[1]); if(c.empty()) return Value(0); return Value((double)std::count(s.begin(),s.end(),c[0]));});
 builtin(e,"conta_parola",[](const std::vector<Value>&a)->Value{arity(a,1,"conta_parola"); std::istringstream in(str(a[0])); std::string w; double k=0; while(in>>w)++k; return Value(k);});
 builtin(e,"testo_ha_prefisso",[](const std::vector<Value>&a)->Value{arity(a,2,"inizia_con"); std::string s=str(a[0]),q=str(a[1]); return Value(s.rfind(q,0)==0);});
 builtin(e,"testo_ha_suffisso",[](const std::vector<Value>&a)->Value{arity(a,2,"finisce_con"); std::string s=str(a[0]),q=str(a[1]); return Value(s.size()>=q.size() && s.compare(s.size()-q.size(),q.size(),q)==0);});
 builtin(e,"posizione",[](const std::vector<Value>&a)->Value{arity(a,2,"posizione"); std::string s=str(a[0]),q=str(a[1]); auto p=s.find(q); return Value(p==std::string::npos?-1.0:(double)p);});
 builtin(e,"ultima_posizione",[](const std::vector<Value>&a)->Value{arity(a,2,"ultima_posizione"); std::string s=str(a[0]),q=str(a[1]); auto p=s.rfind(q); return Value(p==std::string::npos?-1.0:(double)p);});
 builtin(e,"solo_numeri",[](const std::vector<Value>&a)->Value{arity(a,1,"solo_numeri"); std::string s=str(a[0]); return Value(!s.empty()&&std::all_of(s.begin(),s.end(),[](unsigned char c){return std::isdigit(c);}));});
 builtin(e,"solo_lettere",[](const std::vector<Value>&a)->Value{arity(a,1,"solo_lettere"); std::string s=str(a[0]); return Value(!s.empty()&&std::all_of(s.begin(),s.end(),[](unsigned char c){return std::isalpha(c);}));});
 builtin(e,"solo_spazi",[](const std::vector<Value>&a)->Value{arity(a,1,"solo_spazi"); std::string s=str(a[0]); return Value(!s.empty()&&std::all_of(s.begin(),s.end(),[](unsigned char c){return std::isspace(c);}));});
 builtin(e,"e_vuoto",[](const std::vector<Value>&a)->Value{arity(a,1,"e_vuoto"); std::string s=str(a[0]); return Value(s.empty());});
 builtin(e,"lunghezza_byte",[](const std::vector<Value>&a)->Value{arity(a,1,"lunghezza_byte"); std::string s=str(a[0]); return Value((double)s.size());});
 builtin(e,"ripeti_testo_n",[](const std::vector<Value>&a)->Value{arity(a,2,"ripeti_testo"); std::string s=str(a[0]); long long k=integer(a[1]); if(k<0||k>1000000||s.size()*(size_t)k>10000000)throw Error("ripeti_testo(): dimensione non valida"); std::string o;for(long long i=0;i<k;++i)o+=s;return Value(o);});
 builtin(e,"senza_spazi",[](const std::vector<Value>&a)->Value{arity(a,1,"senza_spazi"); std::string s=str(a[0]),o;for(unsigned char c:s)if(!std::isspace(c))o+=(char)c;return Value(o);});
 builtin(e,"rimuovi_spazi",[](const std::vector<Value>&a)->Value{arity(a,1,"rimuovi_spazi"); std::string s=str(a[0]),o;for(unsigned char c:s)if(!std::isspace(c))o+=(char)c;return Value(o);});
 builtin(e,"normalizza_spazi",[](const std::vector<Value>&a)->Value{arity(a,1,"normalizza_spazi");std::istringstream in(str(a[0]));std::string w,o;while(in>>w){if(!o.empty())o+=" ";o+=w;}return Value(o);});
 builtin(e,"prima_lettera",[](const std::vector<Value>&a)->Value{arity(a,1,"prima_lettera");std::string s=str(a[0]);return Value(s.empty()?"":s.substr(0,1));});
 builtin(e,"ultima_lettera",[](const std::vector<Value>&a)->Value{arity(a,1,"ultima_lettera");std::string s=str(a[0]);return Value(s.empty()?"":s.substr(s.size()-1));});
 builtin(e,"rimuovi_primo",[](const std::vector<Value>&a)->Value{arity(a,1,"rimuovi_primo");std::string s=str(a[0]);if(!s.empty())s.erase(0,1);return Value(s);});
 builtin(e,"rimuovi_ultimo",[](const std::vector<Value>&a)->Value{arity(a,1,"rimuovi_ultimo");std::string s=str(a[0]);if(!s.empty())s.pop_back();return Value(s);});
 builtin(e,"doppio_testo",[](const std::vector<Value>&a)->Value{arity(a,1,"doppio_testo");std::string s=str(a[0]);return Value(s+s);});
 builtin(e,"inserisci_testo",[](const std::vector<Value>&a)->Value{arity(a,3,"inserisci_testo");std::string s=str(a[0]),x=str(a[1]),y=str(a[2]);long long i=integer(a[1]); if(i<0)i+=(long long)s.size(); if(i<0||i>(long long)s.size())throw Error("indice fuori limite"); return Value(s.substr(0,(size_t)i)+y+s.substr((size_t)i));});
 builtin(e,"sovrascrivi_testo",[](const std::vector<Value>&a)->Value{arity(a,3,"sovrascrivi_testo");std::string s=str(a[0]),x=str(a[1]),y=str(a[2]);long long i=integer(a[1]);if(i<0)i+=(long long)s.size();if(i<0||i>(long long)s.size())throw Error("indice fuori limite");return Value(s.substr(0,(size_t)i)+y+s.substr(std::min(s.size(),(size_t)i+y.size())));});
 builtin(e,"contiene_maiuscole",[](const std::vector<Value>&a)->Value{arity(a,1,"contiene_maiuscole"); std::string s=str(a[0]); return Value(std::any_of(s.begin(),s.end(),[](unsigned char c){return std::isupper(c);}));});
 builtin(e,"contiene_minuscole",[](const std::vector<Value>&a)->Value{arity(a,1,"contiene_minuscole"); std::string s=str(a[0]); return Value(std::any_of(s.begin(),s.end(),[](unsigned char c){return std::islower(c);}));});
 builtin(e,"contiene_cifre",[](const std::vector<Value>&a)->Value{arity(a,1,"contiene_cifre"); std::string s=str(a[0]); return Value(std::any_of(s.begin(),s.end(),[](unsigned char c){return std::isdigit(c);}));});
 builtin(e,"contiene_simboli",[](const std::vector<Value>&a)->Value{arity(a,1,"contiene_simboli"); std::string s=str(a[0]); return Value(std::any_of(s.begin(),s.end(),[](unsigned char c){return std::ispunct(c);}));});
 builtin(e,"inverti_parole",[](const std::vector<Value>&a)->Value{arity(a,1,"inverti_parole");std::istringstream in(str(a[0]));std::vector<std::string>v;std::string w;while(in>>w)v.push_back(w);std::reverse(v.begin(),v.end());std::string o;for(auto&x:v){if(!o.empty())o+=" ";o+=x;}return Value(o);});
 builtin(e,"conta_righe",[](const std::vector<Value>&a)->Value{arity(a,1,"conta_righe"); std::string s=str(a[0]); return Value((double)(s.empty()?0:std::count(s.begin(),s.end(),'\n')+1));});
 builtin(e,"conta_vocali",[](const std::vector<Value>&a)->Value{arity(a,1,"conta_vocali"); std::string s=str(a[0]); return Value((double)std::count_if(s.begin(),s.end(),[](unsigned char c){c=(unsigned char)std::tolower(c);return c=='a'||c=='e'||c=='i'||c=='o'||c=='u';}));});
 builtin(e,"conta_consonanti",[](const std::vector<Value>&a)->Value{arity(a,1,"conta_consonanti"); std::string s=str(a[0]); return Value((double)std::count_if(s.begin(),s.end(),[](unsigned char c){c=(unsigned char)std::tolower(c);return std::isalpha(c)&&c!='a'&&c!='e'&&c!='i'&&c!='o'&&c!='u';}));});
 builtin(e,"solo_ascii",[](const std::vector<Value>&a)->Value{arity(a,1,"solo_ascii"); std::string s=str(a[0]); return Value(std::all_of(s.begin(),s.end(),[](unsigned char c){return c<128;}));});
 builtin(e,"codifica_esadecimale",[](const std::vector<Value>&a)->Value{arity(a,1,"codifica_esadecimale");static const char*h="0123456789ABCDEF";std::string s=str(a[0]),o;for(unsigned char c:s){o+=h[c>>4];o+=h[c&15];}return Value(o);});
 builtin(e,"decodifica_esadecimale",[](const std::vector<Value>&a)->Value{arity(a,1,"decodifica_esadecimale");std::string s=str(a[0]),o;if(s.size()%2)throw Error("hex non valido");auto v=[](char c)->int{if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;if(c>='A'&&c<='F')return c-'A'+10;return -1;};for(size_t i=0;i<s.size();i+=2){int x=v(s[i]),y=v(s[i+1]);if(x<0||y<0)throw Error("hex non valido");o+=(char)(x*16+y);}return Value(o);});
 builtin(e,"maschera_testo",[](const std::vector<Value>&a)->Value{if(a.size()!=2&&a.size()!=3)throw Error("maschera_testo(testo,visibili[,carattere])");std::string s=str(a[0]),m=a.size()==3?str(a[2]):"*";long long k=integer(a[1]);if(k<0||m.size()!=1)throw Error("argomenti non validi");if((size_t)k>=s.size())return Value(s);return Value(std::string(s.size()-(size_t)k,m[0])+s.substr(s.size()-(size_t)k));});
 builtin(e,"rimuovi_cifre",[](const std::vector<Value>&a)->Value{arity(a,1,"rimuovi_cifre");std::string s=str(a[0]),o;for(unsigned char c:s)if(!std::isdigit(c))o+=(char)c;return Value(o);});
 builtin(e,"rimuovi_lettere",[](const std::vector<Value>&a)->Value{arity(a,1,"rimuovi_lettere");std::string s=str(a[0]),o;for(unsigned char c:s)if(!std::isalpha(c))o+=(char)c;return Value(o);});
 builtin(e,"rimuovi_punteggiatura",[](const std::vector<Value>&a)->Value{arity(a,1,"rimuovi_punteggiatura");std::string s=str(a[0]),o;for(unsigned char c:s)if(!std::ispunct(c))o+=(char)c;return Value(o);});
 builtin(e,"mantieni_cifre",[](const std::vector<Value>&a)->Value{arity(a,1,"mantieni_cifre");std::string s=str(a[0]),o;for(unsigned char c:s)if(std::isdigit(c))o+=(char)c;return Value(o);});
 builtin(e,"mantieni_lettere",[](const std::vector<Value>&a)->Value{arity(a,1,"mantieni_lettere");std::string s=str(a[0]),o;for(unsigned char c:s)if(std::isalpha(c))o+=(char)c;return Value(o);});
 builtin(e,"mantieni_ascii",[](const std::vector<Value>&a)->Value{arity(a,1,"mantieni_ascii");std::string s=str(a[0]),o;for(unsigned char c:s)if(c<128)o+=(char)c;return Value(o);});
 builtin(e,"sostituisci_primo",[](const std::vector<Value>&a)->Value{arity(a,3,"sostituisci_primo");std::string s=str(a[0]),x=str(a[1]),y=str(a[2]);auto p=s.find(x);if(p!=std::string::npos)s.replace(p,x.size(),y);return Value(s);});
 builtin(e,"sostituisci_ultimo",[](const std::vector<Value>&a)->Value{arity(a,3,"sostituisci_ultimo");std::string s=str(a[0]),x=str(a[1]),y=str(a[2]);auto p=s.rfind(x);if(p!=std::string::npos)s.replace(p,x.size(),y);return Value(s);});
 builtin(e,"taglia_inizio",[](const std::vector<Value>&a)->Value{arity(a,2,"taglia_inizio");std::string s=str(a[0]);long long k=integer(a[1]);if(k<0)throw Error("lunghezza negativa");size_t z=std::min(s.size(),(size_t)k);return Value(s.substr(z));});
 builtin(e,"taglia_fine",[](const std::vector<Value>&a)->Value{arity(a,2,"taglia_fine");std::string s=str(a[0]);long long k=integer(a[1]);if(k<0)throw Error("lunghezza negativa");size_t z=std::min(s.size(),(size_t)k);return Value(s.substr(0,s.size()-z));});
 builtin(e,"centra_testo",[](const std::vector<Value>&a)->Value{if(a.size()!=2&&a.size()!=3)throw Error("centra_testo(testo,larghezza[,riempimento])");std::string s=str(a[0]),f=a.size()==3?str(a[2]):" ";long long w=integer(a[1]);if(w<0||w>1000000||f.size()!=1)throw Error("argomenti non validi");if((size_t)w<=s.size())return Value(s);size_t n=(size_t)w-s.size();return Value(std::string(n/2,f[0])+s+std::string(n-n/2,f[0]));});
 builtin(e,"ripeti_carattere",[](const std::vector<Value>&a)->Value{arity(a,2,"ripeti_carattere"); std::string s=str(a[0]); long long k=integer(a[1]); if(k<0||k>1000000||s.size()*(size_t)k>10000000)throw Error("ripeti_carattere(): dimensione non valida"); std::string o;for(long long i=0;i<k;++i)o+=s;return Value(o);});
 builtin(e,"prefisso",[](const std::vector<Value>&a)->Value{arity(a,2,"prefisso");std::string s=str(a[0]);return Value(str(a[1])+s);});
 builtin(e,"suffisso",[](const std::vector<Value>&a)->Value{arity(a,2,"suffisso");std::string s=str(a[0]);return Value(s+str(a[1]));});
 builtin(e,"confronta_testo",[](const std::vector<Value>&a)->Value{arity(a,2,"confronta_testo"); std::string s=str(a[0]),q=str(a[1]); return Value(s==q?0:(s<q?-1:1));});
 builtin(e,"uguale_senza_maiuscole",[](const std::vector<Value>&a)->Value{arity(a,2,"uguale_senza_maiuscole"); std::string s=str(a[0]),q=str(a[1]); for(char&c:s)c=(char)std::tolower((unsigned char)c);for(char&c:q)c=(char)std::tolower((unsigned char)c);return Value(s==q);});
 builtin(e,"conteggio_sottotesto",[](const std::vector<Value>&a)->Value{arity(a,2,"conteggio_sottotesto"); std::string s=str(a[0]),q=str(a[1]); if(q.empty())return Value(0); double c=0; size_t p=0; while((p=s.find(q,p))!=std::string::npos){++c;p+=q.size();} return Value(c);});
 builtin(e,"estrai_parole",[](const std::vector<Value>&a)->Value{arity(a,1,"estrai_parole");std::istringstream in(str(a[0]));List o;std::string w;while(in>>w)o.emplace_back(w);return Value(std::move(o));});
 builtin(e,"carattere_iniziale",[](const std::vector<Value>&a)->Value{arity(a,1,"carattere_iniziale");std::string s=str(a[0]);return Value(s.empty()?"":s.substr(0,1));});
 builtin(e,"carattere_finale",[](const std::vector<Value>&a)->Value{arity(a,1,"carattere_finale");std::string s=str(a[0]);return Value(s.empty()?"":s.substr(s.size()-1));});
 builtin(e,"primo_indice",[](const std::vector<Value>&a)->Value{arity(a,1,"primo_indice");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("primo_indice() richiede una lista");List v=**p;for(size_t i=0;i<v.size();++i)if(eq(v[i],a[1]))return Value((double)i);return Value(-1);});
 builtin(e,"ultimo_indice",[](const std::vector<Value>&a)->Value{arity(a,1,"ultimo_indice");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("ultimo_indice() richiede una lista");List v=**p;for(size_t i=v.size();i>0;--i)if(eq(v[i-1],a[1]))return Value((double)(i-1));return Value(-1);});
 builtin(e,"lista_inversa",[](const std::vector<Value>&a)->Value{arity(a,1,"lista_inversa");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_inversa() richiede una lista");List v=**p;std::reverse(v.begin(),v.end());return Value(std::move(v));});
 builtin(e,"lista_senza_primo",[](const std::vector<Value>&a)->Value{arity(a,1,"lista_senza_primo");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_senza_primo() richiede una lista");List v=**p;if(!v.empty())v.erase(v.begin());return Value(std::move(v));});
 builtin(e,"lista_senza_ultimo",[](const std::vector<Value>&a)->Value{arity(a,1,"lista_senza_ultimo");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_senza_ultimo() richiede una lista");List v=**p;if(!v.empty())v.pop_back();return Value(std::move(v));});
 builtin(e,"lista_doppia",[](const std::vector<Value>&a)->Value{arity(a,1,"lista_doppia");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_doppia() richiede una lista");List v=**p;long long k=2;if(k<0||k>100000)throw Error("ripetizioni non valide");List o;for(long long i=0;i<k;++i)o.insert(o.end(),v.begin(),v.end());return Value(std::move(o));});
 builtin(e,"lista_tripla",[](const std::vector<Value>&a)->Value{arity(a,1,"lista_tripla");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_tripla() richiede una lista");List v=**p;long long k=3;if(k<0||k>100000)throw Error("ripetizioni non valide");List o;for(long long i=0;i<k;++i)o.insert(o.end(),v.begin(),v.end());return Value(std::move(o));});
 builtin(e,"lista_concatenata",[](const std::vector<Value>&a)->Value{arity(a,1,"lista_concatenata");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_concatenata() richiede una lista");List v=**p;auto q=std::get_if<std::shared_ptr<List>>(&a[1].data);if(!q)throw Error("secondo argomento non lista");v.insert(v.end(),(*q)->begin(),(*q)->end());return Value(std::move(v));});
 builtin(e,"lista_piattita",[](const std::vector<Value>&a)->Value{arity(a,1,"lista_piattita");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_piattita() richiede una lista");List o;for(auto&x:**p){if(auto q=std::get_if<std::shared_ptr<List>>(&x.data))o.insert(o.end(),(*q)->begin(),(*q)->end());else o.push_back(x);}return Value(std::move(o));});
 builtin(e,"lista_somma",[](const std::vector<Value>&a)->Value{arity(a,1,"lista_somma");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_somma() richiede una lista");List v=**p;if(v.empty())throw Error("lista vuota");std::vector<double>x;for(auto&z:v)x.push_back(num(z));return Value(std::accumulate(x.begin(),x.end(),0.0));});
 builtin(e,"lista_media",[](const std::vector<Value>&a)->Value{arity(a,1,"lista_media");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_media() richiede una lista");List v=**p;if(v.empty())throw Error("lista vuota");std::vector<double>x;for(auto&z:v)x.push_back(num(z));return Value(std::accumulate(x.begin(),x.end(),0.0)/x.size());});
 builtin(e,"lista_mediana",[](const std::vector<Value>&a)->Value{arity(a,1,"lista_mediana");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_mediana() richiede una lista");List v=**p;if(v.empty())throw Error("lista vuota");std::vector<double>x;for(auto&z:v)x.push_back(num(z));std::sort(x.begin(),x.end());size_t m=x.size()/2;return Value(x.size()%2?x[m]:(x[m-1]+x[m])/2);});
 builtin(e,"lista_varianza",[](const std::vector<Value>&a)->Value{arity(a,1,"lista_varianza");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_varianza() richiede una lista");List v=**p;if(v.empty())throw Error("lista vuota");std::vector<double>x;for(auto&z:v)x.push_back(num(z));double m=std::accumulate(x.begin(),x.end(),0.0)/x.size(),z=0;for(double y:x)z+=(y-m)*(y-m);return Value(z/x.size());});
 builtin(e,"lista_dev_standard",[](const std::vector<Value>&a)->Value{arity(a,1,"lista_dev_standard");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_dev_standard() richiede una lista");List v=**p;if(v.empty())throw Error("lista vuota");std::vector<double>x;for(auto&z:v)x.push_back(num(z));double m=std::accumulate(x.begin(),x.end(),0.0)/x.size(),z=0;for(double y:x)z+=(y-m)*(y-m);return Value(std::sqrt(z/x.size()));});
 builtin(e,"lista_prodotto",[](const std::vector<Value>&a)->Value{arity(a,1,"lista_prodotto");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_prodotto() richiede una lista");List v=**p;if(v.empty())throw Error("lista vuota");std::vector<double>x;for(auto&z:v)x.push_back(num(z));double z=1;for(double y:x)z*=y;return Value(z);});
 builtin(e,"lista_minimo_indice",[](const std::vector<Value>&a)->Value{arity(a,1,"lista_minimo_indice");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_minimo_indice() richiede una lista");List v=**p;if(v.empty())return Value(-1);size_t k=0;for(size_t i=1;i<v.size();++i)if(num(v[i])<num(v[k]))k=i;return Value((double)k);});
 builtin(e,"lista_massimo_indice",[](const std::vector<Value>&a)->Value{arity(a,1,"lista_massimo_indice");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_massimo_indice() richiede una lista");List v=**p;if(v.empty())return Value(-1);size_t k=0;for(size_t i=1;i<v.size();++i)if(num(v[i])>num(v[k]))k=i;return Value((double)k);});
 builtin(e,"lista_pari",[](const std::vector<Value>&a)->Value{arity(a,1,"lista_pari");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_pari() richiede una lista");List v=**p;List o;for(auto&x:v)if(std::fmod(num(x),2)==0)o.push_back(x);return Value(std::move(o));});
 builtin(e,"lista_dispari",[](const std::vector<Value>&a)->Value{arity(a,1,"lista_dispari");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_dispari() richiede una lista");List v=**p;List o;for(auto&x:v)if(std::fmod(num(x),2)!=0)o.push_back(x);return Value(std::move(o));});
 builtin(e,"lista_positivi",[](const std::vector<Value>&a)->Value{arity(a,1,"lista_positivi");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_positivi() richiede una lista");List v=**p;List o;for(auto&x:v)if(num(x)>0)o.push_back(x);return Value(std::move(o));});
 builtin(e,"lista_negativi",[](const std::vector<Value>&a)->Value{arity(a,1,"lista_negativi");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_negativi() richiede una lista");List v=**p;List o;for(auto&x:v)if(num(x)<0)o.push_back(x);return Value(std::move(o));});
 builtin(e,"lista_zeri",[](const std::vector<Value>&a)->Value{arity(a,1,"lista_zeri");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_zeri() richiede una lista");List v=**p;List o;for(auto&x:v)if(num(x)==0)o.push_back(x);return Value(std::move(o));});
 builtin(e,"lista_testi",[](const std::vector<Value>&a)->Value{arity(a,1,"lista_testi");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_testi() richiede una lista");List v=**p;List o;for(auto&x:v)if(std::holds_alternative<std::string>(x.data))o.push_back(x);return Value(std::move(o));});
 builtin(e,"lista_numeri",[](const std::vector<Value>&a)->Value{arity(a,1,"lista_numeri");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_numeri() richiede una lista");List v=**p;List o;for(auto&x:v)if(std::holds_alternative<double>(x.data))o.push_back(x);return Value(std::move(o));});
 builtin(e,"lista_booleani",[](const std::vector<Value>&a)->Value{arity(a,1,"lista_booleani");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_booleani() richiede una lista");List v=**p;List o;for(auto&x:v)if(std::holds_alternative<bool>(x.data))o.push_back(x);return Value(std::move(o));});
 builtin(e,"lista_senza_vuoti",[](const std::vector<Value>&a)->Value{arity(a,1,"lista_senza_vuoti");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_senza_vuoti() richiede una lista");List v=**p;List o;for(auto&x:v)if(!isNull(x))o.push_back(x);return Value(std::move(o));});
 builtin(e,"lista_appiattisci_uno",[](const std::vector<Value>&a)->Value{arity(a,1,"lista_appiattisci_uno");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_appiattisci_uno() richiede una lista");List o;for(auto&x:**p){if(auto q=std::get_if<std::shared_ptr<List>>(&x.data))o.insert(o.end(),(*q)->begin(),(*q)->end());else o.push_back(x);}return Value(std::move(o));});
 builtin(e,"lista_prendi_primi",[](const std::vector<Value>&a)->Value{arity(a,2,"lista_prendi_primi");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_prendi_primi() richiede una lista");List v=**p;long long k=integer(a[1]);if(k<0)throw Error("quantita negativa");if((size_t)k<v.size())v.resize((size_t)k);return Value(std::move(v));});
 builtin(e,"lista_prendi_ultimi",[](const std::vector<Value>&a)->Value{arity(a,2,"lista_prendi_ultimi");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_prendi_ultimi() richiede una lista");List v=**p;long long k=integer(a[1]);if(k<0)throw Error("quantita negativa");if((size_t)k<v.size())v=List(v.end()-k,v.end());return Value(std::move(v));});
 builtin(e,"lista_taglia_fondo",[](const std::vector<Value>&a)->Value{arity(a,2,"lista_taglia_fondo");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_taglia_fondo() richiede una lista");List v=**p;long long k=integer(a[1]);if(k<0)throw Error("quantita negativa");if((size_t)k<v.size())v.resize(v.size()-k);return Value(std::move(v));});
 builtin(e,"lista_ruota_sinistra",[](const std::vector<Value>&a)->Value{arity(a,2,"lista_ruota_sinistra");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista richiesta");List v=**p;if(v.empty())return Value(std::move(v));long long k=integer(a[1])%(long long)v.size();if(k<0)k+=(long long)v.size();size_t shift=(size_t)k;std::rotate(v.begin(),v.begin()+shift,v.end());return Value(std::move(v));});
 builtin(e,"lista_ruota_destra",[](const std::vector<Value>&a)->Value{arity(a,2,"lista_ruota_destra");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista richiesta");List v=**p;if(v.empty())return Value(std::move(v));long long k=integer(a[1])%(long long)v.size();if(k<0)k+=(long long)v.size();size_t shift=(v.size()-(size_t)k)%v.size();std::rotate(v.begin(),v.begin()+shift,v.end());return Value(std::move(v));});
 builtin(e,"lista_duplicati",[](const std::vector<Value>&a)->Value{arity(a,1,"lista_duplicati");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_duplicati() richiede una lista");List v=**p;List o;for(size_t i=0;i<v.size();++i){bool seen=false;for(size_t j=0;j<i;++j)if(eq(v[i],v[j]))seen=true;if(seen)o.push_back(v[i]);}return Value(std::move(o));});
 builtin(e,"lista_senza_duplicati",[](const std::vector<Value>&a)->Value{arity(a,1,"lista_senza_duplicati");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_senza_duplicati() richiede una lista");List v=**p;List o;for(size_t i=0;i<v.size();++i){bool seen=false;for(size_t j=0;j<i;++j)if(eq(v[i],v[j]))seen=true;if(!seen)o.push_back(v[i]);}return Value(std::move(o));});
 builtin(e,"lista_frequenze",[](const std::vector<Value>&a)->Value{arity(a,1,"lista_frequenze");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_frequenze() richiede una lista");List v=**p;List o;for(auto&x:v){bool seen=false;for(auto&z:o)if(eq(z,x)){seen=true;break;}if(!seen){double c=0;for(auto&z:v)if(eq(z,x))++c;o.emplace_back(List{x,Value(c)});}}return Value(std::move(o));});
 builtin(e,"lista_zip",[](const std::vector<Value>&a)->Value{arity(a,2,"lista_zip");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_zip() richiede una lista");List v=**p;auto q=std::get_if<std::shared_ptr<List>>(&a[1].data);if(!q)throw Error("secondo argomento non lista");List o;for(size_t i=0;i<std::min(v.size(),(*q)->size());++i)o.emplace_back(List{v[i],(**q)[i]});return Value(std::move(o));});
 builtin(e,"lista_indici",[](const std::vector<Value>&a)->Value{arity(a,1,"lista_indici");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_indici() richiede una lista");List v=**p;List o;for(size_t i=0;i<v.size();++i)o.emplace_back((double)i);return Value(std::move(o));});
 builtin(e,"lista_valori_unici",[](const std::vector<Value>&a)->Value{arity(a,1,"lista_valori_unici");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_valori_unici() richiede una lista");List v=**p;List o;for(size_t i=0;i<v.size();++i){bool seen=false;for(size_t j=0;j<i;++j)if(eq(v[i],v[j]))seen=true;if(!seen)o.push_back(v[i]);}return Value(std::move(o));});
 builtin(e,"lista_riempi",[](const std::vector<Value>&a)->Value{arity(a,3,"lista_riempi");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_riempi() richiede una lista");List v=**p;long long k=integer(a[1]);if(k<0||k>1000000)throw Error("dimensione non valida");while(v.size()<(size_t)k)v.push_back(a[2]);return Value(std::move(v));});
 builtin(e,"lista_ripeti",[](const std::vector<Value>&a)->Value{arity(a,2,"lista_ripeti");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_ripeti() richiede una lista");List v=**p;long long k=integer(a[1]);if(k<0||k>100000)throw Error("ripetizioni non valide");List o;for(long long i=0;i<k;++i)o.insert(o.end(),v.begin(),v.end());return Value(std::move(o));});
 builtin(e,"lista_somma_cumulativa",[](const std::vector<Value>&a)->Value{arity(a,1,"lista_somma_cumulativa");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_somma_cumulativa() richiede una lista");List v=**p;List o;double z=0;for(auto&x:v){z+=num(x);o.emplace_back(z);}return Value(std::move(o));});
 builtin(e,"lista_differenze",[](const std::vector<Value>&a)->Value{arity(a,1,"lista_differenze");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_differenze() richiede una lista");List v=**p;List o;for(size_t i=1;i<v.size();++i)o.emplace_back(num(v[i])-num(v[i-1]));return Value(std::move(o));});
 builtin(e,"lista_moltiplica",[](const std::vector<Value>&a)->Value{arity(a,2,"lista_moltiplica");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_moltiplica() richiede una lista");List v=**p;double k=num(a[1]);for(auto&x:v)x=Value(num(x)*k);return Value(std::move(v));});
 builtin(e,"lista_aggiungi_inizio",[](const std::vector<Value>&a)->Value{arity(a,2,"lista_aggiungi_inizio");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_aggiungi_inizio() richiede una lista");List v=**p;v.insert(v.begin(),a[1]);return Value(std::move(v));});
 builtin(e,"lista_aggiungi_fine",[](const std::vector<Value>&a)->Value{arity(a,2,"lista_aggiungi_fine");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_aggiungi_fine() richiede una lista");List v=**p;v.push_back(a[1]);return Value(std::move(v));});
 builtin(e,"lista_rimuovi_valore",[](const std::vector<Value>&a)->Value{arity(a,2,"lista_rimuovi_valore");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_rimuovi_valore() richiede una lista");List v=**p;v.erase(std::remove_if(v.begin(),v.end(),[&](const Value&x){return eq(x,a[1]);}),v.end());return Value(std::move(v));});
 builtin(e,"lista_sostituisci_indice",[](const std::vector<Value>&a)->Value{arity(a,3,"lista_sostituisci_indice");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_sostituisci_indice() richiede una lista");List v=**p;long long i=integer(a[1]);if(i<0)i+=(long long)v.size();if(i<0||i>=(long long)v.size())throw Error("indice fuori limite");v[(size_t)i]=a[2];return Value(std::move(v));});
 builtin(e,"lista_spezza",[](const std::vector<Value>&a)->Value{arity(a,2,"lista_spezza");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_spezza() richiede una lista");List v=**p;long long k=integer(a[1]);if(k<=0)throw Error("dimensione blocco non valida");List o;for(size_t i=0;i<v.size();i+=(size_t)k){size_t z=std::min(v.size(),i+(size_t)k);o.emplace_back(List(v.begin()+i,v.begin()+z));}return Value(std::move(o));});
 builtin(e,"lista_campiona",[](const std::vector<Value>&a)->Value{arity(a,2,"lista_campiona");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_campiona() richiede una lista");List v=**p;long long k=integer(a[1]);if(k<0||k>(long long)v.size())throw Error("campione non valido");std::shuffle(v.begin(),v.end(),rng());v.resize((size_t)k);return Value(std::move(v));});
 builtin(e,"lista_mescola",[](const std::vector<Value>&a)->Value{arity(a,1,"lista_mescola");auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error("lista_mescola() richiede una lista");List v=**p;std::shuffle(v.begin(),v.end(),rng());return Value(std::move(v));});
 builtin(e,"percorso_nome",[](const std::vector<Value>&a)->Value{arity(a,1,"percorso_nome");std::filesystem::path p(str(a[0]));return Value(p.filename().string());});
 builtin(e,"percorso_estensione",[](const std::vector<Value>&a)->Value{arity(a,1,"percorso_estensione");std::filesystem::path p(str(a[0]));return Value(p.extension().string());});
 builtin(e,"percorso_parent",[](const std::vector<Value>&a)->Value{arity(a,1,"percorso_parent");std::filesystem::path p(str(a[0]));return Value(p.parent_path().string());});
 builtin(e,"percorso_stem",[](const std::vector<Value>&a)->Value{arity(a,1,"percorso_stem");std::filesystem::path p(str(a[0]));return Value(p.stem().string());});
 builtin(e,"percorso_relativo",[](const std::vector<Value>&a)->Value{arity(a,2,"percorso_relativo");std::error_code ec;auto p=std::filesystem::relative(str(a[0]),str(a[1]),ec);if(ec)throw Error(ec.message());return Value(p.string());});
 builtin(e,"percorso_normalizza",[](const std::vector<Value>&a)->Value{arity(a,1,"percorso_normalizza");std::filesystem::path p(str(a[0]));return Value(p.lexically_normal().string());});
 builtin(e,"percorso_esiste",[](const std::vector<Value>&a)->Value{arity(a,1,"percorso_esiste");std::filesystem::path p(str(a[0]));std::error_code ec;bool z=std::filesystem::exists(p,ec);if(ec)throw Error(ec.message());return Value(z);});
 builtin(e,"percorso_is_file",[](const std::vector<Value>&a)->Value{arity(a,1,"percorso_is_file");std::filesystem::path p(str(a[0]));std::error_code ec;bool z=std::filesystem::is_regular_file(p,ec);if(ec)throw Error(ec.message());return Value(z);});
 builtin(e,"percorso_is_cartella",[](const std::vector<Value>&a)->Value{arity(a,1,"percorso_is_cartella");std::filesystem::path p(str(a[0]));std::error_code ec;bool z=std::filesystem::is_directory(p,ec);if(ec)throw Error(ec.message());return Value(z);});
 builtin(e,"percorso_vuoto",[](const std::vector<Value>&a)->Value{arity(a,1,"percorso_vuoto");return Value(str(a[0]).empty());});
 builtin(e,"crea_file_vuoto",[](const std::vector<Value>&a)->Value{arity(a,1,"crea_file_vuoto");std::ofstream f(str(a[0]),std::ios::app|std::ios::binary);if(!f)throw Error("creazione file fallita");return Value(true);});
 builtin(e,"copia_file",[](const std::vector<Value>&a)->Value{arity(a,2,"copia_file");std::error_code ec;std::filesystem::copy(str(a[0]),str(a[1]),std::filesystem::copy_options::recursive,ec);if(ec)throw Error(ec.message());return Value(true);});
 builtin(e,"copia_cartella",[](const std::vector<Value>&a)->Value{arity(a,2,"copia_cartella");std::error_code ec;std::filesystem::copy(str(a[0]),str(a[1]),std::filesystem::copy_options::recursive,ec);if(ec)throw Error(ec.message());return Value(true);});
 builtin(e,"sposta_file",[](const std::vector<Value>&a)->Value{arity(a,2,"sposta_file");std::error_code ec;std::filesystem::rename(str(a[0]),str(a[1]),ec);if(ec)throw Error(ec.message());return Value(true);});
 builtin(e,"elimina_cartella",[](const std::vector<Value>&a)->Value{arity(a,1,"elimina_cartella");std::error_code ec;auto n=std::filesystem::remove_all(str(a[0]),ec);if(ec)throw Error(ec.message());return Value((double)n);});
 builtin(e,"cartella_corrente",[](const std::vector<Value>&a)->Value{arity(a,0,"cartella_corrente");std::error_code ec;auto p=std::filesystem::current_path(ec);if(ec)throw Error(ec.message());return Value(p.string());});
 builtin(e,"cambia_cartella",[](const std::vector<Value>&a)->Value{arity(a,1,"cambia_cartella");std::error_code ec;std::filesystem::current_path(str(a[0]),ec);if(ec)throw Error(ec.message());return Value(true);});
 builtin(e,"spazio_file",[](const std::vector<Value>&a)->Value{arity(a,1,"spazio_file");std::error_code ec;auto n=std::filesystem::file_size(str(a[0]),ec);if(ec)throw Error(ec.message());return Value((double)n);});
 builtin(e,"data_modifica_file",[](const std::vector<Value>&a)->Value{arity(a,1,"data_modifica_file");std::error_code ec;auto t=std::filesystem::last_write_time(str(a[0]),ec);if(ec)throw Error(ec.message());return Value((double)t.time_since_epoch().count());});
 builtin(e,"data_accesso_file",[](const std::vector<Value>&a)->Value{arity(a,1,"data_accesso_file");std::error_code ec;auto t=std::filesystem::last_write_time(str(a[0]),ec);if(ec)throw Error(ec.message());return Value((double)t.time_since_epoch().count());});
 builtin(e,"is_file_nascosto",[](const std::vector<Value>&a)->Value{arity(a,1,"is_file_nascosto");std::filesystem::path p(str(a[0]));std::error_code ec;bool z=(!p.filename().string().empty()&&p.filename().string()[0]=='.');if(ec)throw Error(ec.message());return Value(z);});
 builtin(e,"lista_file",[](const std::vector<Value>&a)->Value{arity(a,1,"lista_file");std::error_code ec;List out;for(auto&x:std::filesystem::directory_iterator(str(a[0]),ec)){if(ec)throw Error(ec.message());if(x.is_regular_file(ec))out.emplace_back(x.path().filename().string());}return Value(std::move(out));});
 builtin(e,"lista_cartelle",[](const std::vector<Value>&a)->Value{arity(a,1,"lista_cartelle");std::error_code ec;List out;for(auto&x:std::filesystem::directory_iterator(str(a[0]),ec)){if(ec)throw Error(ec.message());if(x.is_directory(ec))out.emplace_back(x.path().filename().string());}return Value(std::move(out));});
 builtin(e,"conta_file_cartella",[](const std::vector<Value>&a)->Value{arity(a,1,"conta_file_cartella");std::error_code ec;double total=0;for(auto&x:std::filesystem::directory_iterator(str(a[0]),ec)){if(ec)throw Error(ec.message());if(x.is_regular_file(ec))++total;}return Value(total);});
 builtin(e,"conta_cartelle",[](const std::vector<Value>&a)->Value{arity(a,1,"conta_cartelle");std::error_code ec;double total=0;for(auto&x:std::filesystem::directory_iterator(str(a[0]),ec)){if(ec)throw Error(ec.message());if(x.is_directory(ec))++total;}return Value(total);});
 builtin(e,"dimensione_cartella",[](const std::vector<Value>&a)->Value{arity(a,1,"dimensione_cartella");std::error_code ec;double total=0;for(auto&x:std::filesystem::directory_iterator(str(a[0]),ec)){if(ec)throw Error(ec.message());if(x.is_regular_file(ec))total+=(double)x.file_size(ec);}return Value(total);});
 builtin(e,"crea_file_se_non_esiste",[](const std::vector<Value>&a)->Value{arity(a,1,"crea_file_se_non_esiste");if(std::filesystem::exists(str(a[0])))return Value(false);std::ofstream f(str(a[0]));if(!f)throw Error("creazione file fallita");return Value(true);});
 builtin(e,"aggiungi_file",[](const std::vector<Value>&a)->Value{arity(a,2,"aggiungi_file");std::ofstream f(str(a[0]),std::ios::app|std::ios::binary);if(!f)throw Error("apertura file fallita");f<<str(a[1]);return Value(true);});
 builtin(e,"svuota_file",[](const std::vector<Value>&a)->Value{arity(a,1,"svuota_file");std::ofstream f(str(a[0]),std::ios::trunc|std::ios::binary);if(!f)throw Error("apertura file fallita");return Value(true);});
 builtin(e,"leggi_righe_file",[](const std::vector<Value>&a)->Value{arity(a,1,"leggi_righe_file");std::ifstream f(str(a[0]));if(!f)throw Error("apertura file fallita");List o;std::string x;while(std::getline(f,x))o.emplace_back(x);return Value(std::move(o));});
 builtin(e,"minuto",[](const std::vector<Value>&a)->Value{arity(a,0,"minuto");std::time_t t=std::time(nullptr);std::tm tm{};
#ifdef _WIN32
localtime_s(&tm,&t);
#else
localtime_r(&t,&tm);
#endif
return Value(tm.tm_min);});
 builtin(e,"secondo",[](const std::vector<Value>&a)->Value{arity(a,0,"secondo");std::time_t t=std::time(nullptr);std::tm tm{};
#ifdef _WIN32
localtime_s(&tm,&t);
#else
localtime_r(&t,&tm);
#endif
return Value(tm.tm_sec);});
 builtin(e,"ora_24",[](const std::vector<Value>&a)->Value{arity(a,0,"ora_24");std::time_t t=std::time(nullptr);std::tm tm{};
#ifdef _WIN32
localtime_s(&tm,&t);
#else
localtime_r(&t,&tm);
#endif
return Value(tm.tm_hour);});
 builtin(e,"giorno_anno",[](const std::vector<Value>&a)->Value{arity(a,0,"giorno_anno");std::time_t t=std::time(nullptr);std::tm tm{};
#ifdef _WIN32
localtime_s(&tm,&t);
#else
localtime_r(&t,&tm);
#endif
return Value(tm.tm_yday+1);});
 builtin(e,"settimana_anno",[](const std::vector<Value>&a)->Value{arity(a,0,"settimana_anno");std::time_t t=std::time(nullptr);std::tm tm{};
#ifdef _WIN32
localtime_s(&tm,&t);
#else
localtime_r(&t,&tm);
#endif
return Value(tm.tm_yday/7+1);});
 builtin(e,"giorno_mese",[](const std::vector<Value>&a)->Value{arity(a,0,"giorno_mese");std::time_t t=std::time(nullptr);std::tm tm{};
#ifdef _WIN32
localtime_s(&tm,&t);
#else
localtime_r(&t,&tm);
#endif
return Value(tm.tm_mday);});
 builtin(e,"giorno_anno_corrente",[](const std::vector<Value>&a)->Value{arity(a,0,"giorno_anno_corrente");std::time_t t=std::time(nullptr);std::tm tm{};
#ifdef _WIN32
localtime_s(&tm,&t);
#else
localtime_r(&t,&tm);
#endif
return Value(tm.tm_yday+1);});
 builtin(e,"anno_bisestile",[](const std::vector<Value>&a)->Value{arity(a,1,"anno_bisestile");long long y=integer(a[0]);return Value((y%4==0&&y%100!=0)||y%400==0);});
 builtin(e,"giorni_nel_mese",[](const std::vector<Value>&a)->Value{arity(a,2,"giorni_nel_mese");int y=(int)integer(a[0]),m=(int)integer(a[1]);if(m<1||m>12)throw Error("mese non valido");static int d[]={31,28,31,30,31,30,31,31,30,31,30,31};return Value(d[m-1]+(m==2&&((y%4==0&&y%100!=0)||y%400==0)));});
 builtin(e,"giorni_da_epoch",[](const std::vector<Value>&a)->Value{arity(a,1,"giorni_da_epoch");return Value(std::floor(num(a[0])/86400.0));});
 builtin(e,"millisecondi_epoch",[](const std::vector<Value>&a)->Value{arity(a,0,"millisecondi_epoch");return Value((double)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count());});
 builtin(e,"microsecondi_epoch",[](const std::vector<Value>&a)->Value{arity(a,0,"microsecondi_epoch");return Value((double)std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::system_clock::now().time_since_epoch()).count());});
 builtin(e,"nanosecondi_epoch",[](const std::vector<Value>&a)->Value{arity(a,0,"nanosecondi_epoch");return Value((double)std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::system_clock::now().time_since_epoch()).count());});
 builtin(e,"cronometro_ms",[](const std::vector<Value>&a)->Value{arity(a,0,"cronometro_ms");return Value((double)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());});
 builtin(e,"cronometro_secondi",[](const std::vector<Value>&a)->Value{arity(a,0,"cronometro_secondi");return Value(std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count());});


 // DavideScript 2.1.0 - 700 nuove funzioni native specializzate
 // Le famiglie sono registrate con lambda condivise per mantenere rapida la compilazione.
 for(int n=0;n<100;++n){std::string name="arrotonda_decimali_"+std::to_string(n);builtin(e,name,[n,name](const std::vector<Value>&a)->Value{arity(a,1,name);double p=std::pow(10.0,n);return Value(std::round(num(a[0])*p)/p);});}
 const std::string cifre="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
 for(int base=2;base<=36;++base){
  std::string n1="testo_base_"+std::to_string(base);builtin(e,n1,[base,n1,cifre](const std::vector<Value>&a)->Value{arity(a,1,n1);long long v=integer(a[0]);bool neg=v<0;unsigned long long x=neg?(unsigned long long)(-(v+1))+1ULL:(unsigned long long)v;std::string out;do{out.push_back(cifre[x%(unsigned)base]);x/=(unsigned)base;}while(x);if(neg)out.push_back('-');std::reverse(out.begin(),out.end());return Value(out);});
  std::string n2="numero_da_base_"+std::to_string(base);builtin(e,n2,[base,n2](const std::vector<Value>&a)->Value{arity(a,1,n2);std::string x=str(a[0]);try{size_t used=0;long long v=std::stoll(x,&used,base);if(used!=x.size())throw Error("caratteri non validi per la base");return Value(v);}catch(const Error&){throw;}catch(...){throw Error("numero non valido per la base");}});
 }
 for(int pct=1;pct<=100;++pct){std::string name="percentile_"+std::to_string(pct);builtin(e,name,[pct,name](const std::vector<Value>&a)->Value{arity(a,1,name);auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p||(*p)->empty())throw Error(name+"() richiede una lista numerica non vuota");std::vector<double>v;for(const auto&x:**p)v.push_back(num(x));std::sort(v.begin(),v.end());double pos=(pct/100.0)*(v.size()-1);size_t lo=(size_t)std::floor(pos),hi=(size_t)std::ceil(pos);return Value(v[lo]+(v[hi]-v[lo])*(pos-lo));});}
 for(int z=2;z<=51;++z){std::string name="blocchi_lista_"+std::to_string(z);builtin(e,name,[z,name](const std::vector<Value>&a)->Value{arity(a,1,name);auto p=std::get_if<std::shared_ptr<List>>(&a[0].data);if(!p)throw Error(name+"() richiede una lista");List out;for(size_t i=0;i<(*p)->size();i+=(size_t)z){List part;size_t stop=std::min((*p)->size(),i+(size_t)z);for(size_t j=i;j<stop;++j)part.push_back((**p)[j]);out.emplace_back(std::move(part));}return Value(std::move(out));});}
 for(int z=2;z<=51;++z){std::string name="ripeti_testo_"+std::to_string(z);builtin(e,name,[z,name](const std::vector<Value>&a)->Value{arity(a,1,name);std::string x=str(a[0]);if(x.size()&&x.size()*(unsigned long long)z>10000000ULL)throw Error("risultato troppo grande");std::string out;out.reserve(x.size()*(size_t)z);for(int i=0;i<z;++i)out+=x;return Value(out);});}
 for(int c=32;c<=126;++c){std::string name="carattere_ascii_"+std::to_string(c);builtin(e,name,[c,name](const std::vector<Value>&a)->Value{arity(a,0,name);return Value(std::string(1,(char)c));});}
 for(int z=1;z<=35;++z){std::string name="primi_"+std::to_string(z);builtin(e,name,[z,name](const std::vector<Value>&a)->Value{arity(a,0,name);List out;for(long long n=2;out.size()<(size_t)z;++n){bool prime=true;for(long long d=2;d*d<=n;++d)if(n%d==0){prime=false;break;}if(prime)out.emplace_back(n);}return Value(std::move(out));});}
 for(int w=1;w<=100;++w){
  std::string left="testo_allinea_sinistra_"+std::to_string(w);builtin(e,left,[w,left](const std::vector<Value>&a)->Value{if(a.size()!=1&&a.size()!=2)throw Error(left+"(testo[, riempimento])");std::string x=str(a[0]),f=a.size()==2?str(a[1]):" ";if(f.size()!=1)throw Error("riempimento deve essere un carattere");if(x.size()<(size_t)w)x=std::string((size_t)w-x.size(),f[0])+x;return Value(x);});
  std::string right="testo_allinea_destra_"+std::to_string(w);builtin(e,right,[w,right](const std::vector<Value>&a)->Value{if(a.size()!=1&&a.size()!=2)throw Error(right+"(testo[, riempimento])");std::string x=str(a[0]),f=a.size()==2?str(a[1]):" ";if(f.size()!=1)throw Error("riempimento deve essere un carattere");if(x.size()<(size_t)w)x+=std::string((size_t)w-x.size(),f[0]);return Value(x);});
 }

 e->define("PI",Value(3.141592653589793),true);e->define("E",Value(2.718281828459045),true);e->define("VER",Value("3.0.0"),true);
}

struct MobileRunResult { std::string output; std::string error; int exitCode=0; };
static std::mutex mobileExecutionMutex;

// Entry point shared by desktop and Android: the same lexer, parser, environment and runtime.
MobileRunResult executeSource(const std::string& source, const std::string& scriptPath) {
    std::lock_guard<std::mutex> lock(mobileExecutionMutex);
    MobileRunResult result;
    std::ostringstream capturedOut, capturedErr;
    auto* oldOut = std::cout.rdbuf(capturedOut.rdbuf());
    auto* oldErr = std::cerr.rdbuf(capturedErr.rdbuf());
    try {
        std::filesystem::path p = scriptPath.empty()
            ? std::filesystem::current_path() / "main.ScriptD"
            : std::filesystem::absolute(scriptPath);
        currentScriptDir = p.parent_path();
        Lexer lexer(source);
        Parser parser(lexer.scan());
        S program = parser.parse();
        auto env = std::make_shared<Env>();
        install(env);
        PluginContextScope pluginScope;
        program->run(env);
    } catch (ExitFlow& x) {
        result.exitCode = x.code;
    } catch (ReturnFlow&) {
        result.exitCode = 1;
        capturedErr << "Errore DavideScript: ritorna fuori da una funzione\\n";
    } catch (BreakFlow&) {
        result.exitCode = 1;
        capturedErr << "Errore DavideScript: rompi fuori da un ciclo\\n";
    } catch (ContinueFlow&) {
        result.exitCode = 1;
        capturedErr << "Errore DavideScript: continua fuori da un ciclo\\n";
    } catch (const std::exception& x) {
        result.exitCode = 1;
        capturedErr << "Errore DavideScript: " << x.what() << '\\n';
    }
    std::cout.rdbuf(oldOut);
    std::cerr.rdbuf(oldErr);
    result.output = capturedOut.str();
    result.error = capturedErr.str();
    return result;
}

std::string validateSource(const std::string& source) {
    try {
        Lexer lexer(source);
        Parser parser(lexer.scan());
        (void)parser.parse();
        return {};
    } catch (const std::exception& e) {
        return e.what();
    }
}


#ifdef _WIN32
static HANDLE standaloneConsoleCloseEvent = nullptr;

static BOOL WINAPI standaloneConsoleControlHandler(DWORD controlType) {
    if (controlType == CTRL_CLOSE_EVENT) {
        HANDLE event = standaloneConsoleCloseEvent;
        if (event) SetEvent(event);
        return TRUE;
    }
    return FALSE;
}

static void keepStandaloneConsoleOpen() {
    DWORD processIds[8]{};
    const DWORD attachedProcesses = GetConsoleProcessList(processIds, 8);
    if (attachedProcesses != 1) return;

    HANDLE closeEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!closeEvent) return;

    standaloneConsoleCloseEvent = closeEvent;
    if (!SetConsoleCtrlHandler(standaloneConsoleControlHandler, TRUE)) {
        standaloneConsoleCloseEvent = nullptr;
        CloseHandle(closeEvent);
        return;
    }

    std::cout.flush();
    std::cerr.flush();
    WaitForSingleObject(closeEvent, INFINITE);

    SetConsoleCtrlHandler(standaloneConsoleControlHandler, FALSE);
    standaloneConsoleCloseEvent = nullptr;
    CloseHandle(closeEvent);
}
#endif

}
#ifndef DAVIDESCRIPT_NO_MAIN
int main(int argc,char**argv){
    using namespace ds;
    int result=0;
    bool explicitExit=false;
    try{
        if(argc<2){
            std::cout<<"DavideScript 3.0.0 - motore nativo C++17\n"
                     <<"Uso: DavideScript <programma.ScriptD>\n"
                     <<"     DavideScript --version\n"
                     <<"     DavideScript --help\n";
            return 0;
        }
        std::string arg=argv[1];
        if(arg=="--version"||arg=="--versione"){
            std::cout<<"DavideScript 3.0.0 (Native Engine C++17)\n";
            return 0;
        }
        if(arg=="--help"||arg=="-h"){
            std::cout<<"DavideScript 3.0.0\n"
                     <<"Esegui uno script: DavideScript <programma.ScriptD>\n"
                     <<"Versione: DavideScript --version\n"
                     <<"Plugin: usa_plugin percorso (tra virgolette) all'inizio del file\n";
            return 0;
        }
        closeWhenSeconds.reset();
        closeWhenConfigured=false;
        closeWhenResultMode=false;
        closeWhenResultSeconds=0.0;
        closeWhenResultKey.clear();
        closeWhenResultTriggered=false;
        mostrabiliResults.clear();
        scriptStartedAt=std::chrono::steady_clock::now();
        currentScriptDir=std::filesystem::absolute(arg).parent_path();
        std::ifstream f(arg,std::ios::binary);
        if(!f)throw Error("impossibile aprire il file: "+arg);
        std::ostringstream b;b<<f.rdbuf();
        Lexer lex(b.str());Parser parser(lex.scan());S program=parser.parse();
        auto env=std::make_shared<Env>();install(env);
        PluginContextScope pluginScope;
        program->run(env);
    }catch(ExitFlow&x){
        result=x.code;explicitExit=true;
    }catch(ReturnFlow&){
        std::cerr<<"Errore DavideScript: ritorna fuori da una funzione\n";result=1;
    }catch(BreakFlow&){
        std::cerr<<"Errore DavideScript: rompi fuori da un ciclo\n";result=1;
    }catch(ContinueFlow&){
        std::cerr<<"Errore DavideScript: continua fuori da un ciclo\n";result=1;
    }catch(const std::exception&x){
        std::cerr<<"Errore DavideScript: "<<x.what()<<'\n';result=1;
    }
    if(closeWhenSeconds.has_value()&&!explicitExit){
        const auto deadline=scriptStartedAt+std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::duration<double>(*closeWhenSeconds));
        std::this_thread::sleep_until(deadline);
        return 86; // Reserved for the Windows launcher: close its console window.
    }
    if(closeWhenResultMode&&!explicitExit){
        std::unique_lock<std::mutex> lock(closeWhenResultMutex);
        closeWhenResultCv.wait(lock,[](){return closeWhenResultTriggered;});
        const auto deadline=closeWhenResultAt+std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::duration<double>(closeWhenResultSeconds));
        lock.unlock();
        std::this_thread::sleep_until(deadline);
        return 86;
    }
#ifdef _WIN32
    // Explorer can launch the engine directly, bypassing the CMD /K file
    // association. In that case the engine itself must keep its console alive.
    if(!closeWhenConfigured) keepStandaloneConsoleOpen();
#endif
    (void)explicitExit;
    return result;
}

#endif
