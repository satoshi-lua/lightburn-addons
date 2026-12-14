#pragma once

// The same depth-first order as Shape::Flatten. Flattening individual leaves
// retains the full ancestor transform and lets us record which paths belong together.
struct WarpShape {
 bool grouped;
 int64_t firstPath, endPath;
 std::vector<WarpShape> children;
};

static WarpShape flattenForWarp(void* shape,List& paths) {
 WarpShape entry{type(shape)==10,paths.size,paths.size,{}};
 if(entry.grouped) {
  for(auto child=at<void*>(shape,0xe8);child;child=at<void*>(child,8))
   entry.children.push_back(flattenForWarp(child,paths));
 }else{
  fn<void(*)(void*,List*,float)>(profile->flatten)(shape,&paths,.01f);
 }
 entry.endPath=paths.size;
 return entry;
}

struct DeleteDetachedShape {
 void operator()(void* shape) const {deleteShape(shape);}
};
using DetachedShape=std::unique_ptr<void,DeleteDetachedShape>;

static void appendWarpChild(void* group,DetachedShape child) {
 // Warped vertices are already in document coordinates. The new group starts
 // with an identity transform, and AddShape sets the child's parent in place.
 fn<void(*)(void*,void*,bool)>(profile->appendGroupShape)(group,child.get(),false);
 child.release();
}

static DetachedShape buildWarpShape(const WarpShape& entry,List& paths) {
 if(entry.firstPath==entry.endPath)return {};
 if(!entry.grouped&&entry.endPath-entry.firstPath==1)
  return DetachedShape(std::exchange(paths.data[entry.firstPath],nullptr));

 DetachedShape group(fn<void*(*)(void*)>(profile->makeGroupShape)(allocate(0xf8)));
 if(entry.grouped) {
  for(const auto& entryChild:entry.children)
   if(auto child=buildWarpShape(entryChild,paths))appendWarpChild(group.get(),std::move(child));
 }else{
  // A compound source object can flatten into several paths. Keep those paths
  // selectable together, just like the original object.
  for(auto i=entry.firstPath;i<entry.endPath;++i)
   appendWarpChild(group.get(),DetachedShape(std::exchange(paths.data[i],nullptr)));
 }
 fn<void(*)(void*)>(profile->computeGroupBounds)(group.get());
 return group;
}

struct WarpResults {
 List selection{};
 std::vector<DetachedShape> roots;
 ~WarpResults(){releaseList(selection);}
 void add(DetachedShape shape) {
  if(!shape)return;
  fn<void(*)(List*,void*)>(profile->appendShapeList)(&selection,shape.get());
  roots.push_back(std::move(shape));
 }
 void transferToUndo() {for(auto& shape:roots)shape.release();}
};
