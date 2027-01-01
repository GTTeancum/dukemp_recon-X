class controller {
public:
 owner_list<owned_pointer<skeleton> > Skeletons;
 controller();
 ~controller();
 bool Add(owned_pointer<skeleton>&);
 owned_pointer<skeleton> RemoveSkeleton(skeleton*);
 void Notify(void*,int kind,bool uncontrolled){ck(kind==0&&!uncontrolled);++notified;}
};
