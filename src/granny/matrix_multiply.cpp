// granny.dll 0x15240-0x16de0: the skeleton and the product of two matrices. File and function names are ours.
#include "granny/vector_types.h"
#include "granny/skeleton.h"
#include "granny/controller.h"

uint32 skeleton::GetBoneCount() const { return Bones.GetCount(); }

skeleton_mesh *skeleton::GetFirstMesh()
{
	return Meshes.Begin();
}

skeleton_mesh *skeleton::GetEndMesh()
{
	return Meshes.End();
}

bone *skeleton::GetFirstBone()
{
	return Bones.Begin();
}

bone *skeleton::GetEndBone()
{
	return Bones.End();
}

bool skeleton::FindBone(char const *Name, uint32 &Index)
{
	bool Found = false;
	Index = 0;
	for (uint32 Each = 0; Each < GetBoneCount() && !Found; ++Each) {
		bone const *Bone = GetBone(Each);
		if (Bone->Name.Compare(Name) == 0) {
			Index = Each;
			Found = true;
		}
	}
	return Found;
}

bone *skeleton::GetBone(uint32 Index)
{
	return &Bones[Index];
}

void skeleton::Forget(controller &Controller, skeleton *Other)
{
	if (this != Other) {
		if (binding_master == Other) {
			SetMaster(Controller, this);
		}
		if (attachment_parent == Other) {
			Detach(Controller);
		}
	}
}

bool skeleton::SetMaster(controller &Controller, skeleton *Master)
{
	binding_master = Master;
	for (skeleton_mesh *Mesh = GetFirstMesh(); Mesh != GetEndMesh(); ++Mesh) {
		if (Mesh) {
			read_lock<mesh> Lock(Mesh->Mesh);
			Mesh->Binding.Build(*Lock.GetObject(), binding_master);
		}
	}
	return true;
}

bool skeleton::Attach(controller &Controller, skeleton *Other, uint32 OtherBone, uint32 OwnBone, uint32 Keep, uint32 Unused)
{
	bool Circle = false;
	for (skeleton *Each = Other; Each && !Circle; Each = Each->attachment_parent) {
		if (Each == this) {
			Circle = true;
		}
	}
	if (!Circle) {
		bone *Parent = Other->GetBone(OtherBone);
		transform Offset = IdentityTransform();
		GetRoot()->Current = IdentityTransform();
		Offset = GetBone(OwnBone)->GetTransformFrom(GetRoot());
		Offset.Clear(Keep);
		Offset = Inverse(Offset);
		GetRoot()->Current = Offset;
		GetRoot()->Parent = Parent;
		Placement = GetRoot()->Current;
		attachment_parent = Other;
	}
	return attachment_parent == Other;
}

bool skeleton::Detach(controller &Controller)
{
	if (Bones.GetCount()) {
		if (GetRoot()->Parent) {
			bone const *From = GetRoot();
			bone *To = GetRoot();
			To->Current = From->GetTransformFrom(0);
			Placement = GetRoot()->GetCurrent();
			GetRoot()->Parent = 0;
		}
		attachment_parent = 0;
	}
	return attachment_parent == 0;
}

void skeleton::SetPosition(vector3 const &Position)
{
	if (Bones.GetCount()) {
		GetBone(RootIndex)->Current.SetPosition(Position);
		Placement.SetPosition(Position);
	}
}

void skeleton::Update(controller &Controller, frame_scope &Scope)
{
	if (Switches.Enabled && last_update_frame != FrameNumber) {
		last_update_frame = FrameNumber;
		if (attachment_parent) {
			attachment_parent->Update(Controller, Scope);
		}
		for (bone *Bone = GetFirstBone(); Bone != GetEndBone(); ++Bone) {
			Bone->UpdateMatrix();
		}
	}
}

// The initialisers from Placement on hold two small inline calls, IdentityTransform() and the constructor of Switches: the budget for inline functions shows it.
skeleton::skeleton() : RootIndex(0), Bones(1, bone()), Placement(IdentityTransform()), triangle_list_count(0), binding_master(this), attachment_parent(0), last_update_frame(FrameNumber - 1), source_origin(Zero), file_axes(Identity)
{
}

skeleton::~skeleton()
{
}

owned_pointer<skeleton> skeleton::Copy(controller &Controller)
{
	owned_pointer<skeleton> Result(true, false, new skeleton);
	Result.GetPointer()->Bones = Bones;
	Result.GetPointer()->triangle_list_count = triangle_list_count;
	Result.GetPointer()->Meshes = Meshes;
	Result.GetPointer()->Relink();
	return Result;
}

void skeleton::Relink()
{
	for (uint32 Index = 0; Index < Bones.GetCount(); ++Index) {
		if (Bones[Index].Parent) {
			Bones[Index].Parent = &Bones[Bones[Index].ParentIndex];
		}
	}
	triangle_list_count = 0;
	for (uint32 Each = 0; Each < Meshes.GetCount(); ++Each) {
		lock<mesh> Lock(Meshes[Each].Mesh);
		mesh *Mesh = Lock.GetObject();
		Meshes[Each].Binding.Build(*Mesh, this);
		triangle_list_count += Mesh->Triangles.GetCount();
	}
}

bone *FindBone(skeleton &Skeleton, string const &Name)
{
	bone *Found = Skeleton.GetEndBone();
	for (bone *Each = Skeleton.GetFirstBone(); Each != Skeleton.GetEndBone() && Found == Skeleton.GetEndBone(); ++Each) {
		if (Each->Name.Compare(Name) == 0) {
			Found = Each;
		}
	}
	return Found;
}
