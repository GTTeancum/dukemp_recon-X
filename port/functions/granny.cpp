// unit: src/granny/lock_counter.h
// replaces: static __inline void lock_increment(long volatile *counter)
// Port: the inline assembly of the original (lock inc, lock dec, mul and div, fistp, rdtsc, rep stos) in C. The counters are counted without a lock: only one
// thread at a time has Granny (platform/aside.cpp), and on ARM a locked count costs as much as dozens of instructions.
static __inline void lock_increment(long volatile *counter)
{
	++*counter;
}
// unit: src/granny/lock_counter.h
// replaces: static __inline void lock_decrement(long volatile *counter)
static __inline void lock_decrement(long volatile *counter)
{
	--*counter;
}
// unit: src/granny/bink/bink_assembly.h
// replaces: static __inline unsigned int multiply_divide(unsigned int value, unsigned int multiplier, unsigned int divisor)
static __inline unsigned int multiply_divide(unsigned int value, unsigned int multiplier, unsigned int divisor)
{
	return (unsigned int)((unsigned long long)value * multiplier / divisor);
}
// unit: src/granny/text.cpp
// replaces: void MemoryCopy(void *To, void const *From, uint32 Size)
// Port: the original copies byte by byte.
#include <string.h>
void MemoryCopy(void *To, void const *From, uint32 Size)
{
	memmove(To, From, Size);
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

// unit: src/granny/session.cpp
// replaces: granny_result session::AdvanceTime(real32 Time, call_log_entry &Call)
// Port: a thread beside that of the engine does it, if there is one, and then the meshes that will be asked for. The answer was always GrannyOK.
void SkinAhead();  // include/skinning.h
static controller *Advanced;
static real32 AdvancedBy;
static void Advance()
{
	try {
		Advanced->AddTime(AdvancedBy);
		SkinAhead();
	} catch (...) {
	}
}

granny_result session::AdvanceTime(real32 Time, call_log_entry &Call)
{
	Advanced = Controller.GetPointer();
	AdvancedBy = Time;
	if (port_aside && !port_plain)
		port_aside(Advance);
	else
		Advanced->AddTime(Time);
	return Call.End(GrannyOK);
}
