#include <cassert>
#include <cstdint>
#include <iostream>
#include <memory>
#include <utility>
#include <vector>

struct Shape {
 int kind=0,id=0,pathCount=0;
 void *child=nullptr,*next=nullptr;
 bool boundsReady=false;
};
struct List {
 void** data=nullptr;
 int64_t size=0;
 std::vector<void*> entries;
};
static int owned=0;
static int type(void* p){return static_cast<Shape*>(p)->kind;}
template<class T> static T& at(void* p,size_t offset) {
 auto* shape=static_cast<Shape*>(p);
 assert(offset==8||offset==0xe8);
 return offset==8?shape->next:shape->child;
}
static void* allocate(size_t size){return ::operator new(size);}
static void deleteShape(void* p) {
 if(!p)return;
 auto* shape=static_cast<Shape*>(p);
 for(void* child=shape->child;child;) {
  void* next=static_cast<Shape*>(child)->next;
  deleteShape(child);
  child=next;
 }
 delete shape;
 --owned;
}
static void releaseList(List& list){list.entries.clear();}
static void appendList(List* list,void* shape) {
 list->entries.push_back(shape);
 list->data=list->entries.data();
 list->size=static_cast<int64_t>(list->entries.size());
}
static void flattenLeaf(void* p,List* paths,float tolerance) {
 const auto* shape=static_cast<Shape*>(p);
 assert(shape->kind!=10&&tolerance==.01f);
 for(int i=0;i<shape->pathCount;++i) {
  appendList(paths,new Shape{0,shape->id*10+i});
  ++owned;
 }
}
static void* makeGroup(void* storage) {
 ++owned;
 return new(storage) Shape{10};
}
static void appendChild(void* p,void* child,bool updateBounds) {
 assert(!updateBounds);
 void** link=&static_cast<Shape*>(p)->child;
 while(*link)link=&static_cast<Shape*>(*link)->next;
 *link=child;
}
static void computeBounds(void* p) {
 auto& shape=*static_cast<Shape*>(p);
 assert(shape.child);
 for(auto* child=static_cast<Shape*>(shape.child);child;child=static_cast<Shape*>(child->next))
  assert(child->kind!=10||child->boundsReady);
 shape.boundsReady=true;
}
static const struct {
 decltype(&flattenLeaf) flatten;
 decltype(&makeGroup) makeGroupShape;
 decltype(&appendChild) appendGroupShape;
 decltype(&computeBounds) computeGroupBounds;
 decltype(&appendList) appendShapeList;
} bindings{flattenLeaf,makeGroup,appendChild,computeBounds,appendList};
static const auto* profile=&bindings;
template<class T,class F> static T fn(F function){return function;}
#include "../src/native_warp_groups.h"

int main() {
 Shape a{0,1,1},b{0,2,2},c{0,3,1},independent{0,4,1},empty{10};
 Shape nested{10,0,0,&b,&empty};
 a.next=&nested;
 b.next=&c;
 Shape parent{10,0,0,&a};
 List paths;
 const auto grouped=flattenForWarp(&parent,paths);
 const auto separate=flattenForWarp(&independent,paths);
 assert(paths.size==5&&grouped.children.size()==3&&separate.firstPath==4);
 WarpResults results;
 results.add(buildWarpShape(grouped,paths));
 results.add(buildWarpShape(separate,paths));
 assert(results.selection.size==2);
 auto* root=static_cast<Shape*>(results.selection.data[0]);
 auto* solo=static_cast<Shape*>(results.selection.data[1]);
 assert(root->kind==10&&root->boundsReady&&solo->id==40);
 auto* first=static_cast<Shape*>(root->child);
 auto* subgroup=static_cast<Shape*>(first->next);
 assert(first->id==10&&subgroup->kind==10&&subgroup->next==nullptr);
 auto* compound=static_cast<Shape*>(subgroup->child);
 assert(compound->kind==10&&static_cast<Shape*>(compound->next)->id==30);
 auto* piece=static_cast<Shape*>(compound->child);
 assert(piece->id==20&&static_cast<Shape*>(piece->next)->id==21);
 for(auto path:paths.entries)assert(path==nullptr);
 assert(parent.child==&a&&a.next==&nested&&nested.child==&b&&b.next==&c);
 results.transferToUndo();
 assert(owned==8);
 deleteShape(root);
 deleteShape(solo);
 assert(owned==0);
 std::cout<<"PASS: nested warp groups, compound objects, separate selection roots and ownership\n";
}
