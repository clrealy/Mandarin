// SPDX-License-Identifier: GPL-2.0-only
/* x86's feature queries from CPUID leaf 1, the leaf of every feature
 * asm/cpufeature.h names, read at each query: the answer is the running
 * processor's. */
#include <asm/cpufeature.h>

static void cpuid_1(u32 *ebx, u32 *ecx, u32 *edx)
{
	u32 eax = 1;

	*ecx = 0;
	asm volatile("cpuid" : "+a"(eax), "=b"(*ebx), "+c"(*ecx), "=d"(*edx));
}

bool mandarin_linux_cpu_has(unsigned int feature)
{
	u32 ebx, ecx, edx;

	cpuid_1(&ebx, &ecx, &edx);
	switch (feature / 32) {
	case 0:
		return edx & (1U << (feature % 32));
	case 4:
		return ecx & (1U << (feature % 32));
	default:
		/* asm/cpufeature.h names no feature of another word. */
		return false;
	}
}

unsigned int mandarin_linux_clflush_bytes(void)
{
	u32 ebx, ecx, edx;

	cpuid_1(&ebx, &ecx, &edx);
	return ((ebx >> 8) & 0xff) * 8;
}
