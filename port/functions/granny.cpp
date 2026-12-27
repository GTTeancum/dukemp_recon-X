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

// unit: src/granny/mesh.cpp
// replaces: void mesh::Deform(mesh_binding const &Binding, array<mesh_point> &NewPoints, bool PointsWanted, array<mesh_point> &NewNormals, bool NormalsWanted, bool Normalized)
// Port: the matrices of the bones are worked out here, the points and normals by them perhaps in another thread (port_vertices). That one gets copies of the matrices, because the
// next model with this mesh writes over them.
struct deform_bone {
	matrix3 Matrix;
	vector3 Position;
	weight_word const *Weight;
	uint32 Size;
};

struct deform_job {
	bool Points, Normals, Rigid, Normalized;
	uint32 PointCount, WeightedCount, NormalCount, BoneCount;
	vector3 const *FromPoints, *FromNormals;
	vector3 *ToPoints, *ToNormals;
	weight_word const *Weights;
	uint32 const *Copies;
	weight_word const *const *NormalWeights;
};

static vector3 DeformOne(deform_bone const &Bone, vector3 const &From, bool Point)
{
	vector3 To;
	for (uint32 K = 0; K < 3; ++K) {
		To[K] = ((Bone.Matrix[K][0] * From[0]) + Bone.Matrix[K][1] * From[1]) + Bone.Matrix[K][2] * From[2];
		if (Point) {
			To[K] += Bone.Position[K];
		}
	}
	return To;
}

static vector3 DeformSum(deform_bone const *Bones, weight_word const *Weight, vector3 const &From, bool Point, weight_word const **End)
{
	vector3 Sum;
	Sum[0] = Sum[1] = Sum[2] = 0.0f;
	uint32 BoneCount = (Weight++)->Number;
	while (BoneCount--) {
		vector3 To = DeformOne(Bones[(Weight++)->Number], From, Point);
		real32 ThisWeight = (Weight++)->Weight;
		Sum[0] += To[0] * ThisWeight;
		Sum[1] += To[1] * ThisWeight;
		Sum[2] += To[2] * ThisWeight;
	}
	*End = Weight;
	return Sum;
}

static void DeformPlay(char *Values)
{
	deform_job const &Job = *(deform_job *)Values;
	deform_bone const *Bones = (deform_bone const *)(&Job + 1);
	uint32 Index;
	weight_word const *Weight;
	vector3 Nowhere;
	Nowhere[0] = Nowhere[1] = Nowhere[2] = 0.0f;
	if (Job.Points) {
		MemorySet(Job.ToPoints, 0, Job.PointCount * sizeof(vector3));
	}
	if (Job.Normals) {
		MemorySet(Job.ToNormals, 0, Job.PointCount * sizeof(vector3));
	}
	for (Index = 0; Index < Job.BoneCount; ++Index) {
		deform_bone const &Bone = Bones[Index];
		if (Bone.Size) {
			if (Job.Points) {
				AddWeighted(Bone.Position, Bone.Matrix, Bone.Weight, Job.FromPoints, Job.ToPoints, Bone.Size);
			}
			if (Job.Normals) {
				AddWeighted(Nowhere, Bone.Matrix, Bone.Weight, Job.FromNormals, Job.ToNormals, Bone.Size);
			}
		}
	}
	if (Job.Points) {
		if (Job.Rigid) {
			for (Index = 0; Index < Job.PointCount; ++Index) {
				Job.ToPoints[Index] = DeformOne(Bones[0], Job.FromPoints[Index], true);
			}
		} else if (Job.Weights) {
			Weight = Job.Weights;
			for (Index = 0; Index < Job.WeightedCount; ++Index) {
				Job.ToPoints[Index] = DeformSum(Bones, Weight, Job.FromPoints[Index], true, &Weight);
			}
			uint32 const *Copy = Job.Copies;
			for (Index = 0; Index < Job.WeightedCount; ++Index) {
				uint32 CopyCount = *Copy++;
				vector3 Point = Job.ToPoints[Index];
				while (CopyCount--) {
					Job.ToPoints[*Copy++ + Index] = Point;
				}
			}
		}
	}
	if (Job.Normals) {
		if (Job.Rigid) {
			for (Index = 0; Index < Job.NormalCount; ++Index) {
				Job.ToNormals[Index] = DeformOne(Bones[0], Job.FromNormals[Index], false);
			}
		} else if (Job.NormalWeights) {
			for (Index = 0; Index < Job.NormalCount; ++Index) {
				Job.ToNormals[Index] = DeformSum(Bones, Job.NormalWeights[Index], Job.FromNormals[Index], false, &Weight);
			}
		}
		if (Job.Normalized) {
			Normalize(Job.ToNormals, Job.PointCount);
		}
	}
}

void mesh::Deform(mesh_binding const &Binding, array<mesh_point> &NewPoints, bool PointsWanted, array<mesh_point> &NewNormals, bool NormalsWanted, bool Normalized)
{
	skeleton *Skeleton = Binding.Skeleton;
	uint32 PointCount = Points.GetCount();
	if (PointCount < 1) {
		PointsWanted = false;
		NormalsWanted = false;
	}
	if ((PointsWanted && PointCount > NewPoints.GetCount()) || (NormalsWanted && PointCount > NewNormals.GetCount())) {
		port_vertices_wait();
	}
	if (PointsWanted && PointCount > NewPoints.GetCount()) {
		NewPoints.Allocate(PointCount, false);
	}
	if (NormalsWanted && PointCount > NewNormals.GetCount()) {
		NewNormals.Allocate(PointCount, false);
	}
	uint32 Size = sizeof(deform_job) + Bones.GetCount() * sizeof(deform_bone);
	bool Wanted = PointsWanted || NormalsWanted;
	char *Later = Wanted ? port_vertices(DeformPlay, Size) : 0;
	char *Values = Later ? Later : (char *)_alloca(Size);
	deform_job &Job = *(deform_job *)Values;
	deform_bone *To = (deform_bone *)(&Job + 1);
	uint32 const *BoneIndex = Binding.BoneIndices.Begin();
	for (mesh_bone *Bone = Bones.Begin(); Bone != Bones.End(); ++Bone, ++BoneIndex, ++To) {
		bone *Source = Skeleton->GetBone(*BoneIndex);
		matrix_transform const &FromRest = Bone->FromRest;
		matrix_transform const &Current = Source->CurrentMatrix;
		MultiplyRows(Current.Matrix[0], FromRest.Matrix[0], (vector3 *)&Bone->Matrix);
		MultiplyColumn(Bone->Matrix[0], &FromRest.Position[0], &Bone->Position[0]);
		Bone->Position[0] += Current.Position[0];
		Bone->Position[1] += Current.Position[1];
		Bone->Position[2] += Current.Position[2];
		To->Matrix = Bone->Matrix;
		To->Position = Bone->Position;
		To->Weight = Bone->Weights.Begin();
		To->Size = Bone->Weights.GetCount();
	}
	if (!Wanted) {
		return;
	}
	Job.Points = PointsWanted;
	Job.Normals = NormalsWanted;
	Job.Rigid = IsRigid();
	Job.Normalized = Normalized;
	Job.PointCount = PointCount;
	Job.WeightedCount = WeightedCount;
	Job.NormalCount = Normals.GetCount();
	Job.BoneCount = Bones.GetCount();
	Job.FromPoints = Points.Begin();
	Job.FromNormals = Normals.Begin();
	Job.ToPoints = NewPoints.Begin();
	Job.ToNormals = NewNormals.Begin();
	Job.Weights = Weights.GetCount() ? Weights.Begin() : 0;
	Job.Copies = Copies.Begin();
	Job.NormalWeights = NormalWeights.GetCount() ? NormalWeights.Begin() : 0;
	if (!Later) {
		DeformPlay(Values);
		return;
	}
	if (PointsWanted) {
		port_vertices_writes(Job.ToPoints, PointCount * sizeof(vector3));
	}
	if (NormalsWanted) {
		port_vertices_writes(Job.ToNormals, PointCount * sizeof(vector3));
	}
}
