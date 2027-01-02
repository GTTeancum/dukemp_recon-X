"""Host parity of exact original UI ID lookup and optional terminal miss leaf."""
import pathlib, json, subprocess, tempfile, sys, hashlib
here=pathlib.Path(__file__).resolve().parent
root=here.parents[2]
g=(root/'src/duke_base/classes/ui_group_e.cpp').read_text()
v=(root/'src/duke_base/classes/ui_view_e.cpp').read_text()
assert hashlib.sha256(g.encode()).hexdigest()=='b387c69c2fa9db077dd2eaa1c76edf5820d701c5003e04ab96a82b531d0951b9'
path, before, after = json.loads((root/'port/xbox_ui_reverse_miss_overlay.json').read_text())['changes'][0]['edits'][0]
assert path=='src/duke_base/classes/ui_group_e.cpp' and g.count(before)==1
on=g.replace(before,after,1)
def method(s,name):
 i=s.index(name); a=s.index('{',i); depth=1;j=a+1
 while depth:
  depth+=(s[j]=='{')-(s[j]=='}');j+=1
 return s[i:j]
defs=[method(g,'ui_view_e *ui_group_e::'+x+'(') for x in ('get_prev_child','get_last_child','get_first_child')]
leaf=method(v,'ui_view_e *ui_view_e::find_view_by_id(')
base=method(g,'ui_view_e *ui_group_e::find_view_by_id(')
cand=method(on,'ui_view_e *ui_group_e::find_view_by_id(')
# Test-only legal class shells; virtual calls trace exact visit identity.
prefix=r'''
#include <vector>
#include <memory>
#include <random>
#include <cassert>
#include <iostream>
#include <algorithm>
#include <cstdint>
'''
shell=r'''
std::vector<int> visits;
struct entity_base_t {entity_base_t *child_list=nullptr,*next_in_context=nullptr,*prev_in_context=nullptr;};
struct ui_view_e: entity_base_t {
 int id,serial;
 ui_view_e(int a,int b):id(a),serial(b){}
 virtual ~ui_view_e()=default;
 int get_id(){visits.push_back(serial);return id;}
 virtual ui_view_e *find_view_by_id(int);
};
struct ui_group_e:ui_view_e {
 using ui_view_e::ui_view_e;
 ui_view_e *get_prev_child(ui_view_e *);
 ui_view_e *get_last_child();
 ui_view_e *get_first_child();
 ui_view_e *find_view_by_id(int) override;
};
'''
code=prefix
for ns,body,flag in [('A',base,0),('B',cand,1)]:
 code+=f'#define DUKEMP_XBOX_UI_ID_REVERSE_MISS {flag}\nnamespace {ns} {{\n'+shell+'\n'.join(defs+[leaf,body])+'\n}\n#undef DUKEMP_XBOX_UI_ID_REVERSE_MISS\n'
code+=r'''
template<class V,class G> struct Tree {
 std::vector<std::unique_ptr<V>> ptr;
 std::vector<std::vector<int>> children;
 V *make(int id,bool group){
  int n=ptr.size();if(group)ptr.emplace_back(new G(id,n));else ptr.emplace_back(new V(id,n));
  children.emplace_back(); return ptr.back().get();
 }
 void relink(int parent){
  auto p=ptr[parent].get(); auto &c=children[parent];p->child_list=c.empty()?nullptr:ptr[c[0]].get();
  for(size_t i=0;i<c.size();i++){
   auto v=ptr[c[i]].get();v->prev_in_context=i?ptr[c[i-1]].get():nullptr;
   v->next_in_context=i+1<c.size()?ptr[c[i+1]].get():nullptr;
  }
 }
};
int main(){
 std::mt19937 gen(0x4d554b45);uint64_t checks=0,visits=0;
 for(int n=0;n<4000;n++){
  Tree<A::ui_view_e,A::ui_group_e>a;Tree<B::ui_view_e,B::ui_group_e>b;
  int root=gen()%12;a.make(root,true);b.make(root,true);
  std::vector<int> depth{0};
  for(int i=0;i<(int)a.ptr.size();i++){
   if(depth[i]==4 || !dynamic_cast<A::ui_group_e*>(a.ptr[i].get()))continue;
   int k=gen()%9;
   for(int j=0;j<k;j++){int id=gen()%12;bool g=(depth[i]<3 && gen()%3==0);auto ix=a.ptr.size();
    a.make(id,g);b.make(id,g);a.children[i].push_back(ix);b.children[i].push_back(ix);depth.push_back(depth[i]+1);
   }
   a.relink(i);b.relink(i);
  }
  for(int phase=0;phase<3;phase++){
   if(phase==1){for(int j=0;j<(int)a.children.size();j++){auto&c=a.children[j];if(c.size()>1){std::swap(c.front(),c.back());b.children[j]=c;a.relink(j);b.relink(j);}}}
   if(phase==2){for(int j=0;j<(int)a.children.size();j++){auto&c=a.children[j];if(c.size()>1){auto old=c.back();c.pop_back();b.children[j]=c;a.relink(j);b.relink(j);a.ptr[old]->prev_in_context=nullptr;a.ptr[old]->next_in_context=nullptr;b.ptr[old]->prev_in_context=nullptr;b.ptr[old]->next_in_context=nullptr;}if(j%7==0)a.ptr[j]->id=b.ptr[j]->id=19;}}
   for(int q=-1;q<21;q++){
    A::visits.clear();B::visits.clear();auto ra=a.ptr[0]->find_view_by_id(q);auto rb=b.ptr[0]->find_view_by_id(q);
    assert((ra?ra->serial:-1)==(rb?rb->serial:-1));assert(A::visits==B::visits);checks++;visits+=A::visits.size();
   }
  }
 }
 std::cout<<"PASS exact extracted baseline and candidate methods: "<<checks<<" searches, "<<visits<<" matched virtual visits; duplicate/order/relink/remove/re-ID.\n";
}
'''
with tempfile.TemporaryDirectory() as tmp:
 d=pathlib.Path(tmp)
 (d/'host.cpp').write_text(code)
 for o in ['-O0','-O2']:
  p=d/('host'+o)
  subprocess.run([sys.argv[1] if len(sys.argv)>1 else 'c++','-std=c++17',o,'-Wall','-Wextra','-Werror',str(d/'host.cpp'),'-o',str(p)],check=True)
  subprocess.run([str(p)],check=True)
