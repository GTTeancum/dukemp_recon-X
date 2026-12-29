// Skinning of the models; a part of src/granny/mesh.cpp in the port.
#include "vectors.h"

// The game asks for a model once for each of its shaders, and Granny works out all parts of the model again each time: twice as much as a frame needs. The last
// results stay here together with the bones they were made from; the same mesh with the same bones gives the same numbers.
struct mesh_pose {
	mesh *Mesh;                                  // 0: free
	mesh_binding const *Binding;
	matrix_transform *Bones;                     // behind them the points and the normals
	bool Made, Wanted;
	uint32 Used;                                 // by which batch of what is drawn (platform/render_batch.h)
};
enum { POSES = 128, MOST_BONES = 64 };               // a crowded frame has about 60 poses, the largest model of the game 41 bones
static mesh_pose Poses[POSES];
static uint32 NextPose;

// Where the last results are: here, so that nobody has to copy them, or in the arrays of the session (0)
vector3 const *PosePoints, *PoseNormals;

static inline void PutPoint(float4 Point, float4 Normal, vector3 *NewPoint, vector3 *NewNormal)
{
	put3(&NewPoint->E[0], Point);
	float4 Square = Normal * Normal;
	put3(&NewNormal->E[0], Normal * (1.0f / __builtin_sqrtf(Square[0] + Square[1] + Square[2])));
}

// What mesh::Deform does, with the same sums in the same order, for a point and its normal at the same time.
static void DeformFast(mesh &Mesh, mesh_binding const &Binding, vector3 *NewPoints, vector3 *NewNormals)
{
	float4 Columns[MOST_BONES][4];
	uint32 BoneCount = Mesh.GetBoneCount(), Count = Mesh.Points.GetCount();
	vector3 const *Points = Mesh.Points.Begin(), *Normals = Mesh.Normals.Begin();

	for (uint32 Bone = 0; Bone < BoneCount; ++Bone) {
		matrix_transform const &Now = Binding.Skeleton->GetBone(Binding.BoneIndices[Bone])->CurrentMatrix, &FromRest = Mesh.Bones[Bone].FromRest;
		float4 Column[3];
		for (uint32 K = 0; K < 3; ++K) {
			float4 C = { Now.Matrix[0][K], Now.Matrix[1][K], Now.Matrix[2][K], 0.0f };
			Column[K] = C;
		}
		for (uint32 K = 0; K < 3; ++K)
			Columns[Bone][K] = Column[0] * FromRest.Matrix[0][K] + Column[1] * FromRest.Matrix[1][K] + Column[2] * FromRest.Matrix[2][K];
		Columns[Bone][3] = turn3(Columns[Bone], &FromRest.Position[0]) + get3(&Now.Position[0]);
	}
	if (Mesh.IsRigid()) {
		for (uint32 Point = 0; Point < Count; ++Point)
			PutPoint(turn3(Columns[0], &Points[Point][0]) + Columns[0][3], turn3(Columns[0], &Normals[Point][0]), &NewPoints[Point], &NewNormals[Point]);
		return;
	}
	memset(NewPoints, 0, Count * sizeof(vector3));  // a point without weights: Deform leaves it at 0, and its normal is no number
	memset(NewNormals, -1, Count * sizeof(vector3));
	weight_word const *Weight = Mesh.Weights.Begin();
	uint32 const *Copy = Mesh.Copies.Begin();
	for (uint32 Point = 0; Point < Mesh.WeightedCount; ++Point) {
		uint32 Bones = (Weight++)->Number;
		weight_word const *Next = Weight + 2 * Bones;
		float4 NewPoint = { 0.0f, 0.0f, 0.0f, 0.0f }, NewNormal = NewPoint, None = NewPoint;
		for (; Weight != Next; Weight += 2) {
			float4 const *Column = Columns[Weight->Number];
			NewPoint += (turn3(Column, &Points[Point][0]) + Column[3]) * Weight[1].Weight;
			NewNormal += turn3(Column, &Normals[Point][0]) * Weight[1].Weight;
		}
		PutPoint(NewPoint, NewNormal, &NewPoints[Point], &NewNormals[Point]);
		for (uint32 Copies = *Copy++; Copies; --Copies) {  // the same point with another normal
			uint32 Other = Point + *Copy++;
			NewNormal = None;
			for (Weight -= 2 * Bones; Weight != Next; Weight += 2)
				NewNormal += turn3(Columns[Weight->Number], &Normals[Other][0]) * Weight[1].Weight;
			PutPoint(NewPoint, NewNormal, &NewPoints[Other], &NewNormals[Other]);
		}
	}
}

// The points and normals of the pose for the bones as they are now, if they are not known yet
static vector3 const *Renew(mesh_pose &Pose)
{
	mesh &Mesh = *Pose.Mesh;
	mesh_binding const &Binding = *Pose.Binding;
	uint32 Count = Mesh.Points.GetCount(), BoneCount = Mesh.GetBoneCount();
	bool Same = Pose.Made;
	for (uint32 Bone = 0; Bone < BoneCount; ++Bone) {
		matrix_transform const &Now = Binding.Skeleton->GetBone(Binding.BoneIndices[Bone])->CurrentMatrix;
		if (!Same || memcmp(&Pose.Bones[Bone], &Now, sizeof(Now))) {
			Same = false;
			memcpy(&Pose.Bones[Bone], &Now, sizeof(Now));
		}
	}
	vector3 *Made = (vector3 *)(Pose.Bones + BoneCount);
	if (!Same)
		DeformFast(Mesh, Binding, Made, Made + Count);
	Pose.Made = true;
	return Made;
}

// Another thread may still draw what lies there.
static bool IsLent(mesh_pose const &Pose) { return Pose.Bones && (int32)(Pose.Used - port_batch_drawn) > 0; }

static bool IsAsBefore(mesh_pose const &Pose, uint32 BoneCount)
{
	for (uint32 Bone = 0; Bone < BoneCount; ++Bone)
		if (memcmp(&Pose.Bones[Bone], &Pose.Binding->Skeleton->GetBone(Pose.Binding->BoneIndices[Bone])->CurrentMatrix, sizeof(matrix_transform)))
			return false;
	return Pose.Made;
}

// Points and normals of the mesh for the bones as they are now
void DeformOnce(mesh &Mesh, mesh_binding const &Binding, array<mesh_point> &Points, bool PointsWanted, array<mesh_point> &Normals, bool NormalsWanted, bool Normalized)
{
	uint32 Count = Mesh.Points.GetCount(), BoneCount = Mesh.GetBoneCount();
	bool Fast = !port_plain && Count && BoneCount && BoneCount <= MOST_BONES && Mesh.Normals.GetCount() == Count && (Mesh.WeightedCount || Mesh.IsRigid()) && PointsWanted && NormalsWanted && Normalized;
	mesh_pose *Pose = Poses;
	PosePoints = PoseNormals = 0;
	while (Fast && Pose != Poses + POSES && !(Pose->Mesh == &Mesh && Pose->Binding == &Binding))
		++Pose;
	if (Fast && Pose != Poses + POSES && IsLent(*Pose) && !IsAsBefore(*Pose, BoneCount)) {
		Pose->Mesh = 0;  // it moves on in another place
		Pose = Poses + POSES;
	}
	if (Fast && Pose == Poses + POSES) {
		if (Mesh.WeightedCount)
			for (uint32 Each = 0; Each < BoneCount; ++Each)
				if (Mesh.Bones[Each].Weights.GetCount())  // weights of both kinds
					Fast = false;
		if (Fast) {
			for (uint32 Tried = 0; Tried < POSES && IsLent(Poses[NextPose % POSES]); ++Tried)
				++NextPose;
			Pose = &Poses[NextPose++ % POSES];
			Fast = !IsLent(*Pose);
		}
		if (Fast) {
			free(Pose->Bones);
			Pose->Bones = (matrix_transform *)malloc(BoneCount * sizeof(matrix_transform) + Count * 2 * sizeof(vector3));
			Pose->Mesh = Pose->Bones ? &Mesh : 0;
			Pose->Binding = &Binding;
			Pose->Made = false;
			Fast = Pose->Bones != 0;
		}
	}
	port_points_stay = Fast;
	if (!Fast) {
		Mesh.Deform(Binding, Points, PointsWanted, Normals, NormalsWanted, Normalized);
		return;
	}
	Pose->Wanted = true;
	Pose->Used = port_batch_number;
	PosePoints = Renew(*Pose);
	PoseNormals = PosePoints + Count;
}

// Beside the thread of the engine (platform/aside.cpp): the poses that were wanted since the last time, most likely wanted again. DeformOnce looks at the bones all the same.
void SkinAhead()
{
	for (mesh_pose *Pose = Poses; Pose != Poses + POSES; ++Pose)
		if (Pose->Mesh && Pose->Wanted) {
			Pose->Wanted = false;
			Renew(*Pose);
		}
}

// The mesh or the binding is gone
void ForgetPoses(void const *Gone)
{
	for (mesh_pose *Pose = Poses; Pose != Poses + POSES; ++Pose)
		if (Pose->Mesh == Gone || Pose->Binding == Gone)
			Pose->Mesh = 0;
}
