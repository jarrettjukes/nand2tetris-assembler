#ifndef MAIN_H
#define MAIN_H

#define internal static
#define global static
#define local static

typedef uint64_t u64;
typedef uint32_t u32;
typedef uint16_t u16;
typedef uint8_t u8;

typedef int64_t s64;
typedef int32_t s32;
typedef int16_t s16;
typedef int8_t s8;

#define ArrayCount(a) (sizeof(a) / sizeof((a)[0]))
#define Assert(expr) do { if(!(expr)) (*(int *)0 = 1;) } while(0)

typedef struct memory_arena
{
	size_t size;
	size_t used;
	size_t previousUsed;

	u8 *base;
} memory_arena;

internal memory_arena initializeArena(size_t size, u8 *base)
{
	memory_arena result = {0};
	result.size = size;
	result.base = base;
	return(result);
}

#define pushStruct(arena, type) (type *)pushStruct_(arena, sizeof(type))
#define pushArray(arena, type, count) (type *)pushStruct_(arena, sizeof(type) * count)
internal void *pushStruct_(memory_arena *arena, size_t size)
{
	void *result = arena->base + arena->used;
	if((arena->used + size) <= arena->size)
	{
		arena->previousUsed = arena->used;
		arena->used += size;
		return(result);
	}

	return(0);
}

#endif
