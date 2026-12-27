// unit: src/granny/lock_counter.h
// replaces: static __inline void lock_increment(long volatile *counter)
// Port: the inline assembly of the original (lock inc, lock dec, mul and div, fistp, rdtsc, rep stos) in C.
static __inline void lock_increment(long volatile *counter)
{
	__sync_fetch_and_add(counter, 1);
}
// unit: src/granny/lock_counter.h
// replaces: static __inline void lock_decrement(long volatile *counter)
static __inline void lock_decrement(long volatile *counter)
{
	__sync_fetch_and_sub(counter, 1);
}
// unit: src/granny/bink/bink_assembly.h
// replaces: static __inline unsigned int multiply_divide(unsigned int value, unsigned int multiplier, unsigned int divisor)
static __inline unsigned int multiply_divide(unsigned int value, unsigned int multiplier, unsigned int divisor)
{
	return (unsigned int)((unsigned long long)value * multiplier / divisor);
}
// unit: src/granny/text.cpp
// replaces: int32 TextToInteger(char const *Text)
// Port: rounds to the nearest number, a half to the even one, and gives the smallest number for a value that does not fit, as fistp does.
int32 TextToInteger(char const *Text)
{
	real64 Value = TextToReal(Text, false);
	if (!(Value >= -2147483648.5 && Value < 2147483647.5))
		return -2147483647 - 1;
	return (int32)rint(Value);
}
// unit: src/granny/bink/bink_blit_assembly.c
// replaces: unsigned int choose_lead(unsigned int head, unsigned int odd)    /* 0x47f00 */
// Port: the way of the original without a time stamp counter (test_time_stamp below). It never asks for a measurement (bit 4 of the state) then.
unsigned int choose_lead(unsigned int head, unsigned int odd)
{
	if (!blit_no_tuning && head != odd)
		return head;
	return *blit_state & 2 ? odd : head;
}

// unit: src/granny/bink/bink_blit_assembly.c
// replaces: void measure_lead(void)                                          /* 0x47f50 */
// Port: does nothing unless choose_lead has asked for a measurement.
void measure_lead(void)
{
}

// unit: src/granny/bink/bink_blit_assembly.c
// replaces: void end_mmx(void)                                               /* 0x47cb0 */
// Port: emms in the original; no MMX register is used here.
void end_mmx(void)
{
}

// unit: src/granny/bink/bink_blit_tables.c
// replaces: void test_time_stamp(void)
// Port: "no counter". The original executes rdtsc inside __try; the counter only chooses between two places to begin at, the picture is the same.
void test_time_stamp(void)
{
	blit_has_stamp = -1;
}

// unit: src/granny/mesh.cpp
// replaces: static void AddWeighted(vector3 const &Position, matrix3 const &Matrix, weight_word const *Weights, vector3 const *From, vector3 *To, uint32 Size)
// The same sums in the same order, on 32-bit ARM three at a time. Compilers leave numbers with a point alone there, because NEON has no denormal ones.
#if defined(__ARM_NEON) && !defined(__aarch64__)
#include <arm_neon.h>
#endif
static void AddWeighted(vector3 const &Position, matrix3 const &Matrix, weight_word const *Weights, vector3 const *From, vector3 *To, uint32 Size)
{
#if defined(__ARM_NEON) && !defined(__aarch64__)
	float32x4_t Columns[4];
	for (uint32 K = 0; K < 4; ++K) {
		real32 Column[4] = { K < 3 ? Matrix[0][K] : Position[0], K < 3 ? Matrix[1][K] : Position[1], K < 3 ? Matrix[2][K] : Position[2], 0.0f };
		Columns[K] = vld1q_f32(Column);
	}
#endif
	while (Size) {
		uint32 Gap = (Weights++)->Number;
		uint32 Count = (Weights++)->Number;
		Size -= Count + 2;
		From += Gap;
		To += Gap;
		while (Count--) {
#if defined(__ARM_NEON) && !defined(__aarch64__)
			real32 const *In = &(*From)[0];
			real32 *Out = &(*To)[0];
			float32x2_t XY = vld1_f32(In);
			float32x4_t Sum = vmulq_lane_f32(Columns[0], XY, 0);
			Sum = vmlaq_lane_f32(Sum, Columns[1], XY, 1);
			Sum = vmlaq_n_f32(Sum, Columns[2], In[2]);
			Sum = vaddq_f32(Sum, Columns[3]);
			float32x4_t Old = vcombine_f32(vld1_f32(Out), vld1_lane_f32(Out + 2, vdup_n_f32(0.0f), 0));
			Sum = vmlaq_n_f32(Old, Sum, Weights->Weight);
			vst1_f32(Out, vget_low_f32(Sum));
			vst1q_lane_f32(Out + 2, Sum, 2);
#else
			real32 X = (*From)[0];
			real32 Y = (*From)[1];
			real32 Z = (*From)[2];
			real32 Weight = Weights->Weight;
			(*To)[0] += (((Matrix[0][0] * X) + Matrix[0][1] * Y) + Matrix[0][2] * Z + Position[0]) * Weight;
			(*To)[1] += (((Matrix[1][0] * X) + Matrix[1][1] * Y) + Matrix[1][2] * Z + Position[1]) * Weight;
			(*To)[2] += (((Matrix[2][0] * X) + Matrix[2][1] * Y) + Matrix[2][2] * Z + Position[2]) * Weight;
#endif
			++From;
			++Weights;
			++To;
		}
	}
}

// The game asks for a model once for each of its shaders, and Granny works out all parts of the model again each time: twice as much as a frame needs. The last
// results stay here together with the bones they were made from; the same mesh with the same bones gives the same numbers.
struct mesh_pose {
	mesh const *Mesh;                            // 0: free
	mesh_binding const *Binding;
	uint32 Wanted;
	matrix_transform *Bones;                     // behind them the points and the normals
};
enum { POSES = 128 };                                // a crowded frame has about 60
static mesh_pose Poses[POSES];
static uint32 NextPose;

// To: 0 or the place for a result, which is made as large as it has to be
static void CopyPose(vector3 const *From, array<mesh_point> *To, uint32 Count)
{
	if (!To)
		return;
	if (Count > To->GetCount())
		To->Allocate(Count, false);
	memcpy(To->Begin(), From, Count * sizeof(vector3));
}

void DeformOnce(mesh &Mesh, mesh_binding const &Binding, array<mesh_point> &Points, bool PointsWanted, array<mesh_point> &Normals, bool NormalsWanted, bool Normalized)
{
	uint32 Count = Mesh.Points.GetCount(), BoneCount = Mesh.GetBoneCount(), Bone = 0;
	uint32 const *BoneIndex = Binding.BoneIndices.Begin();
	uint32 Wanted = PointsWanted | NormalsWanted << 1 | Normalized << 2;
	mesh_pose *Pose = Poses;
	while (Pose != Poses + POSES && !(Pose->Mesh == &Mesh && Pose->Binding == &Binding && Pose->Wanted == Wanted))
		++Pose;
	if (Pose != Poses + POSES) {
		while (Bone < BoneCount && !memcmp(&Pose->Bones[Bone], &Binding.Skeleton->GetBone(BoneIndex[Bone])->CurrentMatrix, sizeof(matrix_transform)))
			++Bone;
		if (Bone == BoneCount) {
			vector3 const *Made = (vector3 const *)(Pose->Bones + BoneCount);
			CopyPose(Made, PointsWanted ? &Points : 0, Count);
			CopyPose(Made + Count, NormalsWanted ? &Normals : 0, Count);
			return;
		}
	} else {
		Pose = &Poses[NextPose++ % POSES];
		free(Pose->Bones);
		Pose->Mesh = 0;
		Pose->Bones = (matrix_transform *)malloc(BoneCount * sizeof(matrix_transform) + Count * 2 * sizeof(vector3) + 1);
		if (Pose->Bones) {
			Pose->Mesh = &Mesh;
			Pose->Binding = &Binding;
			Pose->Wanted = Wanted;
		}
	}
	Mesh.Deform(Binding, Points, PointsWanted, Normals, NormalsWanted, Normalized);
	if (!Pose->Mesh)
		return;
	for (Bone = 0; Bone < BoneCount; ++Bone)
		memcpy(&Pose->Bones[Bone], &Binding.Skeleton->GetBone(BoneIndex[Bone])->CurrentMatrix, sizeof(matrix_transform));
	vector3 *Made = (vector3 *)(Pose->Bones + BoneCount);
	if (PointsWanted && Count)
		memcpy(Made, Points.Begin(), Count * sizeof(vector3));
	if (NormalsWanted && Count)
		memcpy(Made + Count, Normals.Begin(), Count * sizeof(vector3));
}

void ForgetPoses(mesh const *Mesh)
{
	for (mesh_pose *Pose = Poses; Pose != Poses + POSES; ++Pose)
		if (Pose->Mesh == Mesh)
			Pose->Mesh = 0;
}

// unit: src/granny/normals.cpp
// replaces: void Normalize(vector3 *Vector, uint32 Count)
// The root of a float, rounded to a float, is the same number whether it was worked out with 32 or 64 bits; the first is twice as fast.
void Normalize(vector3 *Vector, uint32 Count)
{
	while (Count--) {
		real32 Scale = 1.0f / __builtin_sqrtf(Vector->E[0] * Vector->E[0] + Vector->E[1] * Vector->E[1] + Vector->E[2] * Vector->E[2]);
		Vector->E[0] *= Scale;
		Vector->E[1] *= Scale;
		Vector->E[2] *= Scale;
		++Vector;
	}
}

// unit: src/granny/matrix_multiply.cpp
// replaces: bone *FindBone(skeleton &Skeleton, string const &Name)
// Port: every animation that begins looks for each of its bones three times; strcmp is several times faster than CompareText.
#include <string.h>
bone *FindBone(skeleton &Skeleton, string const &Name)
{
	char const *Text = Name.GetText();
	bone *Each = Skeleton.GetFirstBone();
	while (Each != Skeleton.GetEndBone() && strcmp(Each->Name.GetText(), Text))
		++Each;
	return Each;
}
