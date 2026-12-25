// DavideScript native runtime — proprietary language implementation
// Copyright (c) DavideScript project. No Python runtime required.
#include <algorithm>
#include <cmath>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <variant>
#include <vector>

namespace ds {
struct Error : std::runtime_error { using std::runtime_error::runtime_error; };
struct ReturnFlow { struct ValueBox; std::shared_ptr<ValueBox> value; };
struct BreakFlow {};
struct ContinueFlow {};

struct Value;
struct Env;
struct Expr;
struct Stmt;
struct Function { std::vector<std::string> params; std::shared_ptr<Stmt> body; std::shared_ptr<Env> closure; };
using List = std::vector<Value>;
using Native = std::function<Value(const std::vector<Value>&)>;
struct Value {
    using Data = std::variant<std::monostate, bool, double, std::string, std::shared_ptr<List>, std::shared_ptr<Function>, Native>;
    Data data;
    Value() = default;
    Value(std::nullptr_t) : data(std::monostate{}) {}
    Value(bool x) : data(x) {}
    Value(double x) : data(x) {}
    Value(int x) : data(double(x)) {}
    Value(const std::string& x) : data(x) {}
    Value(const char* x) : data(std::string(x)) {}
    Value(List x) : data(std::make_shared<List>(std::move(x))) {}
    Value(std::shared_ptr<Function> x) : data(std::move(x)) {}
    Value(Native x) : data(std::move(x)) {}
};
struct ReturnFlow::ValueBox { Value value; };

static bool isNull(const Value& v) { return std::holds_alternative<std::monostate>(v.data); }
static bool truth(const Value& v) {
    if (isNull(v)) return false;
    if (auto p=std::get_if<bool>(&v.data)) return *p;
    if (auto p=std::get_if<double>(&v.data)) return *p != 0.0;
    if (auto p=std::get_if<std::string>(&v.data)) return !p->empty();
    if (auto p=std::get_if<std::shared_ptr<List>>(&v.data)) return !(*p)->empty();
    return true;
}
static std::string display(const Value& v) {
    if (isNull(v)) return "vuoto";
    if (auto p=std::get_if<bool>(&v.data)) return *p ? "vero" : "falso";
    if (auto p=std::get_if<double>(&v.data)) { std::ostringstream o; o.precision(15); o << *p; return o.str(); }
    if (auto p=std::get_if<std::string>(&v.data)) return *p;
    if (auto p=std::get_if<std::shared_ptr<List>>(&v.data)) {
        std::string s="["; for (size_t i=0;i<(*p)->size();++i) { if(i) s+=", "; s+=display((**p)[i]); } return s+"]";
    }
    if (std::holds_alternative<std::shared_ptr<Function>>(v.data)) return "<funzione>";
    return "<funzione integrata>";
}
static double number(const Value& v) {
    if (auto p=std::get_if<double>(&v.data)) return *p;
    if (auto p=std::get_if<bool>(&v.data)) return *p ? 1 : 0;
    if (auto p=std::get_if<std::string>(&v.data)) { try { size_t n; double d=std::stod(*p,&n); if(n!=p->size()) throw Error("conversione numerica non valida"); return d; } catch(...) { throw Error("impossibile convertire "+display(v)+" in numero"); } }
    throw Error("era atteso un numero, ricevuto "+display(v));
}
static long long integer(const Value& v) { double d=number(v); if(std::floor(d)!=d) throw Error("era atteso un numero intero"); return (long long)d; }
static bool equal(const Value& a,const Value& b) {
    if(a.data.index()!=b.data.index()) return false;
    if(isNull(a)) return true;
    if(auto p=std::get_if<bool>(&a.data)) return *p==std::get<bool>(b.data);
    if(auto p=std::get_if<double>(&a.data)) return *p==std::get<double>(b.data);
    if(auto p=std::get_if<std::string>(&a.data)) return *p==std::get<std::string>(b.data);
    if(auto p=std::get_if<std::shared_ptr<List>>(&a.data)){const auto& q=*std::get<std::shared_ptr<List>>(b.data);if((*p)->size()!=q.size())return false;for(size_t i=0;i<q.size();++i)if(!equal((**p)[i],q[i]))return false;return true;}
    return false;
}

struct Env : std::enable_shared_from_this<Env> {
    std::shared_ptr<Env> parent; std::unordered_map<std::string,Value> values; std::unordered_set<std::string> constants;
    explicit Env(std::shared_ptr<Env> p=nullptr):parent(std::move(p)){}
    void define(const std::string& n, Value v, bool c=false) { if(values.count(n)) throw Error("'"+n+"' è già definita in questo ambito"); values[n]=std::move(v); if(c) constants.insert(n); }
    Value get(const std::string& n) { auto i=values.find(n); if(i!=values.end()) return i->second; if(parent) return parent->get(n); throw Error("variabile '"+n+"' non definita"); }
    void assign(const std::string& n, Value v) { auto i=values.find(n); if(i!=values.end()) { if(constants.count(n)) throw Error("'"+n+"' è una costante"); i->second=std::move(v); return; } if(parent) { parent->assign(n,std::move(v)); return; } throw Error("variabile '"+n+"' non definita"); }
};

enum class TK { End, Newline, Number, String, Ident, Let, Const, Show, If, Else, While, For, In, Func, Return, True, False, Null, And, Or, Not, Break, Continue, LParen,RParen,LBrace,RBrace,LBracket,RBracket,Comma,Semicolon,Dot,Plus,Minus,Star,Slash,Percent,Equal,EqEq,NotEq,Less,Greater,LessEq,GreaterEq,PlusEq,MinusEq,StarEq,SlashEq,Bang };
struct Token { TK kind; std::string text; double num=0; int line=1,col=1; };
class Lexer {
 std::string s; size_t i=0; int line=1,col=1;
 char peek(size_t n=0) const { return i+n<s.size()?s[i+n]:'\0'; }
 char take(){ char c=s[i++]; if(c=='\n'){++line;col=1;}else ++col; return c; }
 static const std::unordered_map<std::string,TK>& keywords(){ static const std::unordered_map<std::string,TK> k={{"sia",TK::Let},{"costante",TK::Const},{"mostra",TK::Show},{"se",TK::If},{"altrimenti",TK::Else},{"finche",TK::While},{"per",TK::For},{"in",TK::In},{"funzione",TK::Func},{"ritorna",TK::Return},{"vero",TK::True},{"falso",TK::False},{"vuoto",TK::Null},{"e",TK::And},{"o",TK::Or},{"non",TK::Not},{"rompi",TK::Break},{"continua",TK::Continue}}; return k; }
public: explicit Lexer(std::string x):s(std::move(x)){}
 std::vector<Token> scan(){ std::vector<Token> out; auto add=[&](TK k,std::string t,int l,int c,double n=0){out.push_back({k,std::move(t),n,l,c});};
  while(i<s.size()){ char c=peek(); if(c==' '||c=='\t'||c=='\r'){take();continue;} if(c=='\n'){int l=line,cc=col;take();add(TK::Newline,"\\n",l,cc);continue;} if(c=='#'||(c=='/'&&peek(1)=='/')){while(i<s.size()&&peek()!='\n')take();continue;} int l=line,cc=col;
   if(std::isdigit((unsigned char)c)){std::string t;while(std::isdigit((unsigned char)peek()))t+=take();if(peek()=='.'&&std::isdigit((unsigned char)peek(1))){t+=take();while(std::isdigit((unsigned char)peek()))t+=take();}add(TK::Number,t,l,cc,std::stod(t));continue;}
   if(std::isalpha((unsigned char)c)||c=='_'){std::string t;while(std::isalnum((unsigned char)peek())||peek()=='_')t+=take();auto k=keywords().find(t);add(k==keywords().end()?TK::Ident:k->second,t,l,cc);continue;}
   if(c=='\''||c=='"'){char q=take();std::string t;bool closed=false;while(i<s.size()){char x=take();if(x==q){closed=true;break;}if(x=='\\'){if(i>=s.size())break;char e=take();switch(e){case 'n':t+='\n';break;case 't':t+='\t';break;case 'r':t+='\r';break;default:t+=e;}}else t+=x;}if(!closed)throw Error(std::to_string(l)+":"+std::to_string(cc)+": stringa non terminata");add(TK::String,t,l,cc);continue;}
   auto two=std::string()+c+peek(1); TK k; bool pair=true;
   if(two=="==")k=TK::EqEq;else if(two=="!=")k=TK::NotEq;else if(two=="<=")k=TK::LessEq;else if(two==">=")k=TK::GreaterEq;else if(two=="+=")k=TK::PlusEq;else if(two=="-=")k=TK::MinusEq;else if(two=="*=")k=TK::StarEq;else if(two=="/=")k=TK::SlashEq;else pair=false;
   if(pair){take();take();add(k,two,l,cc);continue;} take(); switch(c){case '(':k=TK::LParen;break;case ')':k=TK::RParen;break;case '{':k=TK::LBrace;break;case '}':k=TK::RBrace;break;case '[':k=TK::LBracket;break;case ']':k=TK::RBracket;break;case ',':k=TK::Comma;break;case ';':k=TK::Semicolon;break;case '.':k=TK::Dot;break;case '+':k=TK::Plus;break;case '-':k=TK::Minus;break;case '*':k=TK::Star;break;case '/':k=TK::Slash;break;case '%':k=TK::Percent;break;case '=':k=TK::Equal;break;case '<':k=TK::Less;break;case '>':k=TK::Greater;break;case '!':k=TK::Bang;break;default:throw Error(std::to_string(l)+":"+std::to_string(cc)+": carattere non valido '"+c+"'");}add(k,std::string(1,c),l,cc);
  } out.push_back({TK::End,"",0,line,col});return out; }
};

struct Expr { virtual ~Expr()=default; virtual Value eval(std::shared_ptr<Env>)=0; };
using E=std::shared_ptr<Expr>;
struct Literal:Expr{Value v;explicit Literal(Value x):v(std::move(x)){}Value eval(std::shared_ptr<Env>)override{return v;}};
struct Variable:Expr{std::string n;explicit Variable(std::string x):n(std::move(x)){}Value eval(std::shared_ptr<Env> e)override{return e->get(n);}};
struct ListExpr:Expr{std::vector<E> xs;Value eval(std::shared_ptr<Env> e)override{List a;for(auto&x:xs)a.push_back(x->eval(e));return Value(std::move(a));}};
struct Unary:Expr{TK op;E x;Value eval(std::shared_ptr<Env> e)override{Value v=x->eval(e);if(op==TK::Minus)return Value(-number(v));return Value(!truth(v));}};
struct Binary:Expr{TK op;E a,b;Value eval(std::shared_ptr<Env> e)override{Value x=a->eval(e);if(op==TK::And)return Value(truth(x)&&truth(b->eval(e)));if(op==TK::Or)return Value(truth(x)||truth(b->eval(e)));Value y=b->eval(e);switch(op){case TK::Plus:if(auto p=std::get_if<std::string>(&x.data))return Value(*p+display(y));if(std::holds_alternative<std::string>(y.data))return Value(display(x)+display(y));if(auto p=std::get_if<std::shared_ptr<List>>(&x.data)){auto q=std::get_if<std::shared_ptr<List>>(&y.data);if(!q)throw Error("per concatenare liste servono due liste");auto z=**p;z.insert(z.end(),(*q)->begin(),(*q)->end());return Value(std::move(z));}return Value(number(x)+number(y));case TK::Minus:return Value(number(x)-number(y));case TK::Star:return Value(number(x)*number(y));case TK::Slash:if(number(y)==0)throw Error("divisione per zero");return Value(number(x)/number(y));case TK::Percent:if(number(y)==0)throw Error("divisione per zero");return Value(std::fmod(number(x),number(y)));case TK::EqEq:return Value(equal(x,y));case TK::NotEq:return Value(!equal(x,y));case TK::Less:if(auto p=std::get_if<std::string>(&x.data)){auto q=std::get_if<std::string>(&y.data);if(!q)throw Error("confronto tra tipi incompatibili");return Value(*p<*q);}return Value(number(x)<number(y));case TK::Greater:if(auto p=std::get_if<std::string>(&x.data)){auto q=std::get_if<std::string>(&y.data);if(!q)throw Error("confronto tra tipi incompatibili");return Value(*p>*q);}return Value(number(x)>number(y));case TK::LessEq:if(auto p=std::get_if<std::string>(&x.data)){auto q=std::get_if<std::string>(&y.data);if(!q)throw Error("confronto tra tipi incompatibili");return Value(*p<=*q);}return Value(number(x)<=number(y));case TK::GreaterEq:if(auto p=std::get_if<std::string>(&x.data)){auto q=std::get_if<std::string>(&y.data);if(!q)throw Error("confronto tra tipi incompatibili");return Value(*p>=*q);}return Value(number(x)>=number(y));default:throw Error("operatore non supportato");}}};
struct Call:Expr{E callee;std::vector<E> args;Value eval(std::shared_ptr<Env> e)override;};
struct Index:Expr{E target,index;Value eval(std::shared_ptr<Env> e)override{Value a=target->eval(e),b=index->eval(e);long long i=integer(b);if(auto p=std::get_if<std::shared_ptr<List>>(&a.data)){if(i<0)i+=(long long)(*p)->size();if(i<0||i>=(long long)(*p)->size())throw Error("indice fuori dai limiti");return (**p)[(size_t)i];}if(auto p=std::get_if<std::string>(&a.data)){if(i<0)i+=(long long)p->size();if(i<0||i>=(long long)p->size())throw Error("indice fuori dai limiti");return Value(std::string(1,(*p)[(size_t)i]));}throw Error("il valore non supporta gli indici");}};
struct Stmt {virtual ~Stmt()=default;virtual void exec(std::shared_ptr<Env>)=0;};using S=std::shared_ptr<Stmt>;
struct Block:Stmt{std::vector<S> xs;void exec(std::shared_ptr<Env> e)override{auto local=std::make_shared<Env>(e);for(auto&s:xs)s->exec(local);}};
struct Program:Stmt{std::vector<S> xs;void exec(std::shared_ptr<Env> e)override{for(auto&s:xs)s->exec(e);}};
struct Let:Stmt{std::string n;E x;bool c;void exec(std::shared_ptr<Env> e)override{e->define(n,x->eval(e),c);}};
struct Show:Stmt{E x;void exec(std::shared_ptr<Env> e)override{std::cout<<display(x->eval(e))<<'\n';}};
struct ExprStmt:Stmt{E x;void exec(std::shared_ptr<Env> e)override{(void)x->eval(e);}};
struct Assign:Stmt{std::string n;TK op;E x;void exec(std::shared_ptr<Env> e)override{Value v=x->eval(e);if(op!=TK::Equal){Value old=e->get(n);TK b=op==TK::PlusEq?TK::Plus:op==TK::MinusEq?TK::Minus:op==TK::StarEq?TK::Star:TK::Slash;Binary expr;expr.op=b;expr.a=std::make_shared<Literal>(old);expr.b=std::make_shared<Literal>(v);v=expr.eval(e);}e->assign(n,v);}};
struct If:Stmt{E cond;S yes,no;void exec(std::shared_ptr<Env> e)override{if(truth(cond->eval(e))){if(yes)yes->exec(e);}else if(no)no->exec(e);}};
struct While:Stmt{E cond;S body;void exec(std::shared_ptr<Env> e)override{while(truth(cond->eval(e))){try{body->exec(e);}catch(ContinueFlow&){continue;}catch(BreakFlow&){break;}}}};
struct For:Stmt{std::string n;E seq;S body;void exec(std::shared_ptr<Env> e)override{Value v=seq->eval(e);std::vector<Value> values;if(auto p=std::get_if<std::shared_ptr<List>>(&v.data))values=**p;else if(auto p=std::get_if<std::string>(&v.data)){for(char c:*p)values.emplace_back(std::string(1,c));}else throw Error("il valore dopo 'in' non è iterabile");for(auto&x:values){auto local=std::make_shared<Env>(e);local->define(n,x);try{body->exec(local);}catch(ContinueFlow&){continue;}catch(BreakFlow&){break;}}}};
struct FuncStmt:Stmt{std::string n;std::vector<std::string> params;S body;void exec(std::shared_ptr<Env> e)override{auto f=std::make_shared<Function>();f->params=params;f->body=body;f->closure=e;e->define(n,Value(f),true);}};
struct ReturnStmt:Stmt{E x;void exec(std::shared_ptr<Env> e)override{auto b=std::make_shared<ReturnFlow::ValueBox>();b->value=x?x->eval(e):Value();throw ReturnFlow{b};}};
struct BreakStmt:Stmt{void exec(std::shared_ptr<Env>)override{throw BreakFlow{};}};struct ContinueStmt:Stmt{void exec(std::shared_ptr<Env>)override{throw ContinueFlow{};}};
Value Call::eval(std::shared_ptr<Env> e){Value f=callee->eval(e);std::vector<Value> a;for(auto&x:args)a.push_back(x->eval(e));if(auto p=std::get_if<std::shared_ptr<Function>>(&f.data)){auto fn=*p;if(a.size()!=fn->params.size())throw Error("la funzione richiede "+std::to_string(fn->params.size())+" argomenti, ricevuti "+std::to_string(a.size()));auto local=std::make_shared<Env>(fn->closure);for(size_t i=0;i<a.size();++i)local->define(fn->params[i],a[i]);try{fn->body->exec(local);}catch(ReturnFlow&r){return r.value->value;}return Value();}if(auto p=std::get_if<Native>(&f.data))return (*p)(a);throw Error("il valore non è una funzione");}

class Parser{std::vector<Token> t;size_t i=0;Token cur(){return t[i];}bool check(std::initializer_list<TK> ks){for(auto k:ks)if(cur().kind==k)return true;return false;}Token take(){return t[i++];}bool match(std::initializer_list<TK> ks){if(check(ks)){take();return true;}return false;}Token expect(TK k,const std::string&what){if(cur().kind!=k)throw Error(std::to_string(cur().line)+":"+std::to_string(cur().col)+": atteso "+what);return take();}void separators(){while(match({TK::Newline,TK::Semicolon})){} }
 E expression(){return logicOr();}E logicOr(){E x=logicAnd();while(match({TK::Or})){auto n=std::make_shared<Binary>();n->op=TK::Or;n->a=x;n->b=logicAnd();x=n;}return x;}E logicAnd(){E x=equality();while(match({TK::And})){auto n=std::make_shared<Binary>();n->op=TK::And;n->a=x;n->b=equality();x=n;}return x;}E equality(){E x=compare();while(check({TK::EqEq,TK::NotEq})){auto op=take().kind;auto n=std::make_shared<Binary>();n->op=op;n->a=x;n->b=compare();x=n;}return x;}E compare(){E x=term();while(check({TK::Less,TK::Greater,TK::LessEq,TK::GreaterEq})){auto op=take().kind;auto n=std::make_shared<Binary>();n->op=op;n->a=x;n->b=term();x=n;}return x;}E term(){E x=factor();while(check({TK::Plus,TK::Minus})){auto op=take().kind;auto n=std::make_shared<Binary>();n->op=op;n->a=x;n->b=factor();x=n;}return x;}E factor(){E x=unary();while(check({TK::Star,TK::Slash,TK::Percent})){auto op=take().kind;auto n=std::make_shared<Binary>();n->op=op;n->a=x;n->b=unary();x=n;}return x;}E unary(){if(check({TK::Minus,TK::Not})){auto op=take().kind;auto n=std::make_shared<Unary>();n->op=op;n->x=unary();return n;}return postfix();}E postfix(){E x=primary();for(;;){if(match({TK::LParen})){auto n=std::make_shared<Call>();n->callee=x;if(!check({TK::RParen})){do{n->args.push_back(expression());}while(match({TK::Comma}));}expect(TK::RParen,")");x=n;}else if(match({TK::LBracket})){auto n=std::make_shared<Index>();n->target=x;n->index=expression();expect(TK::RBracket,"]");x=n;}else break;}return x;}
 E primary(){if(match({TK::Number}))return std::make_shared<Literal>(Value(t[i-1].num));if(match({TK::String}))return std::make_shared<Literal>(Value(t[i-1].text));if(match({TK::True}))return std::make_shared<Literal>(Value(true));if(match({TK::False}))return std::make_shared<Literal>(Value(false));if(match({TK::Null}))return std::make_shared<Literal>(Value());if(match({TK::Ident}))return std::make_shared<Variable>(t[i-1].text);if(match({TK::LParen})){E x=expression();expect(TK::RParen,")");return x;}if(match({TK::LBracket})){auto n=std::make_shared<ListExpr>();if(!check({TK::RBracket})){do{n->xs.push_back(expression());}while(match({TK::Comma}));}expect(TK::RBracket,"]");return n;}throw Error(std::to_string(cur().line)+":"+std::to_string(cur().col)+": espressione non valida");}
 S blockOrStatement(){if(match({TK::LBrace})){auto b=std::make_shared<Block>();separators();while(!check({TK::RBrace,TK::End})){b->xs.push_back(statement());separators();}expect(TK::RBrace,"}");return b;}return statement();}
public:explicit Parser(std::vector<Token>x):t(std::move(x)){}S statement(){if(match({TK::Let,TK::Const})){bool c=t[i-1].kind==TK::Const;auto n=expect(TK::Ident,"nome variabile").text;expect(TK::Equal,"=");auto s=std::make_shared<Let>();s->n=n;s->x=expression();s->c=c;return s;}if(match({TK::Show})){auto s=std::make_shared<Show>();s->x=expression();return s;}if(match({TK::If})){expect(TK::LParen,"(");auto cond=expression();expect(TK::RParen,")");auto s=std::make_shared<If>();s->cond=cond;s->yes=blockOrStatement();separators();if(match({TK::Else}))s->no=blockOrStatement();return s;}if(match({TK::While})){expect(TK::LParen,"(");auto cond=expression();expect(TK::RParen,")");auto s=std::make_shared<While>();s->cond=cond;s->body=blockOrStatement();return s;}if(match({TK::For})){auto n=expect(TK::Ident,"variabile iteratore").text;expect(TK::In,"in");auto s=std::make_shared<For>();s->n=n;s->seq=expression();s->body=blockOrStatement();return s;}if(match({TK::Func})){auto n=expect(TK::Ident,"nome funzione").text;expect(TK::LParen,"(");std::vector<std::string> ps;if(!check({TK::RParen})){do{ps.push_back(expect(TK::Ident,"parametro").text);}while(match({TK::Comma}));}expect(TK::RParen,")");auto s=std::make_shared<FuncStmt>();s->n=n;s->params=std::move(ps);s->body=blockOrStatement();return s;}if(match({TK::Return})){auto s=std::make_shared<ReturnStmt>();if(!check({TK::Newline,TK::Semicolon,TK::RBrace,TK::End}))s->x=expression();return s;}if(match({TK::Break}))return std::make_shared<BreakStmt>();if(match({TK::Continue}))return std::make_shared<ContinueStmt>();if(check({TK::Ident})&&i+1<t.size()&&checkAssign(t[i+1].kind)){auto n=take().text;auto op=take().kind;auto s=std::make_shared<Assign>();s->n=n;s->op=op;s->x=expression();return s;}auto s=std::make_shared<ExprStmt>();s->x=expression();return s;}
 static bool checkAssign(TK k){return k==TK::Equal||k==TK::PlusEq||k==TK::MinusEq||k==TK::StarEq||k==TK::SlashEq;}
 S parse(){auto p=std::make_shared<Program>();separators();while(!check({TK::End})){p->xs.push_back(statement());separators();}return p;}
};

static void installBuiltins(const std::shared_ptr<Env>& e){
 e->define("lunghezza",Value(Native([](const std::vector<Value>&a)->Value{if(a.size()!=1)throw Error("lunghezza() richiede 1 argomento");if(auto p=std::get_if<std::shared_ptr<List>>(&a[0].data))return Value((double)(*p)->size());if(auto p=std::get_if<std::string>(&a[0].data))return Value((double)p->size());throw Error("lunghezza() richiede testo o lista");})));
 e->define("testo",Value(Native([](const std::vector<Value>&a)->Value{if(a.size()!=1)throw Error("testo() richiede 1 argomento");return Value(display(a[0]));})));
 e->define("numero",Value(Native([](const std::vector<Value>&a)->Value{if(a.size()!=1)throw Error("numero() richiede 1 argomento");return Value(number(a[0]));})));
 e->define("tipo",Value(Native([](const std::vector<Value>&a)->Value{if(a.size()!=1)throw Error("tipo() richiede 1 argomento");const auto&v=a[0];return Value(isNull(v)?"vuoto":std::holds_alternative<bool>(v.data)?"booleano":std::holds_alternative<double>(v.data)?"numero":std::holds_alternative<std::string>(v.data)?"testo":std::holds_alternative<std::shared_ptr<List>>(v.data)?"lista":"funzione");})));
 e->define("intervallo",Value(Native([](const std::vector<Value>&a)->Value{if(a.empty()||a.size()>2)throw Error("intervallo() richiede 1 o 2 argomenti");long long start=a.size()==1?0:integer(a[0]),end=integer(a.back());if(std::llabs(end-start)>1000000)throw Error("intervallo troppo grande");List v;for(long long i=start;i<end;++i)v.emplace_back((double)i);return Value(std::move(v));})));
 e->define("aggiungi",Value(Native([](const std::vector<Value>&a)->Value{if(a.size()!=2||!std::holds_alternative<std::shared_ptr<List>>(a[0].data))throw Error("aggiungi(lista, valore) richiede una lista e un valore");auto p=std::get<std::shared_ptr<List>>(a[0].data);p->push_back(a[1]);return a[0];})));
 e->define("contiene",Value(Native([](const std::vector<Value>&a)->Value{if(a.size()!=2)throw Error("contiene() richiede 2 argomenti");if(auto p=std::get_if<std::shared_ptr<List>>(&a[0].data)){for(auto&x:**p)if(equal(x,a[1]))return Value(true);return Value(false);}if(auto p=std::get_if<std::string>(&a[0].data))return Value(p->find(display(a[1]))!=std::string::npos);throw Error("contiene() richiede testo o lista");})));
 e->define("massimo",Value(Native([](const std::vector<Value>&a)->Value{if(a.size()!=1||!std::holds_alternative<std::shared_ptr<List>>(a[0].data)||std::get<std::shared_ptr<List>>(a[0].data)->empty())throw Error("massimo() richiede una lista non vuota");double m=number((*std::get<std::shared_ptr<List>>(a[0].data))[0]);for(auto&x:*std::get<std::shared_ptr<List>>(a[0].data))m=std::max(m,number(x));return Value(m);} )));
 e->define("minimo",Value(Native([](const std::vector<Value>&a)->Value{if(a.size()!=1||!std::holds_alternative<std::shared_ptr<List>>(a[0].data)||std::get<std::shared_ptr<List>>(a[0].data)->empty())throw Error("minimo() richiede una lista non vuota");double m=number((*std::get<std::shared_ptr<List>>(a[0].data))[0]);for(auto&x:*std::get<std::shared_ptr<List>>(a[0].data))m=std::min(m,number(x));return Value(m);} )));
 e->define("assoluto",Value(Native([](const std::vector<Value>&a)->Value{if(a.size()!=1)throw Error("assoluto() richiede 1 argomento");return Value(std::fabs(number(a[0])));} )));
 e->define("arrotonda",Value(Native([](const std::vector<Value>&a)->Value{if(a.empty()||a.size()>2)throw Error("arrotonda() richiede 1 o 2 argomenti");int n=a.size()==2?(int)integer(a[1]):0;double p=std::pow(10.0,n);return Value(std::round(number(a[0])*p)/p);} )));
 e->define("radice",Value(Native([](const std::vector<Value>&a)->Value{if(a.size()!=1||number(a[0])<0)throw Error("radice() richiede un numero non negativo");return Value(std::sqrt(number(a[0])));} )));
}
}

int main(int argc,char**argv){using namespace ds;try{if(argc<2){std::cout<<"DavideScript 1.0.0 - motore nativo\nUso: DavideScript <file.ScriptD> [--versione]\n";return 0;}std::string arg=argv[1];if(arg=="--versione"||arg=="--version"){std::cout<<"DavideScript 1.0.0 (Native Engine)\n";return 0;}std::ifstream f(arg,std::ios::binary);if(!f)throw Error("impossibile aprire il file: "+arg);std::ostringstream b;b<<f.rdbuf();Lexer lexer(b.str());Parser parser(lexer.scan());S program=parser.parse();auto global=std::make_shared<Env>();installBuiltins(global);program->exec(global);return 0;}catch(const ReturnFlow&){std::cerr<<"Errore DavideScript: ritorna fuori da una funzione\n";return 1;}catch(const BreakFlow&){std::cerr<<"Errore DavideScript: rompi fuori da un ciclo\n";return 1;}catch(const ContinueFlow&){std::cerr<<"Errore DavideScript: continua fuori da un ciclo\n";return 1;}catch(const std::exception&e){std::cerr<<"Errore DavideScript: "<<e.what()<<'\n';return 1;}}
