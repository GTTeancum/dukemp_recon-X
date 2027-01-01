struct rst_affector{
 void*Object;bool Active,Uncontrolled;bone_binding Binding;
 rst_affector(void*p,bool unc):Object(p),Active(true),Uncontrolled(unc){}
 void SetActive(bool a){Active=a;}bool GetUncontrolled(){return Uncontrolled;}
 void Notify(void*,int);
 void HandleNotify(void*p,int k){if(Active)Notify(p,k);}
};
