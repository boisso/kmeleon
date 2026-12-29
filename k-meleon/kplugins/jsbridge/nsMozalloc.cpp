/* -*- Mode: C++; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 *
 * Minimal provider for the frozen-string-API allocation hooks that the old
 * mozalloc.lib used to supply. Modern UXP no longer ships mozalloc.lib, and
 * the non-conflicting XPCOM glue (xpcomglue_s.lib) does not define these.
 *
 * mozilla/mozalloc.h guarantees that memory returned by the Mozilla allocator
 * may be released with free(), so the CRT allocation routines are a valid
 * backing implementation for plugin-local use (the external string API
 * allocates and frees within a single module).
 */

#include <stdlib.h>

extern "C" {

void* NS_Alloc(size_t size)
{
	return malloc(size);
}

void* NS_Realloc(void* ptr, size_t size)
{
	return realloc(ptr, size);
}

void NS_Free(void* ptr)
{
	free(ptr);
}

} // extern "C"
