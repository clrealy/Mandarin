/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef MANDARIN_AIR_PERMUTATION_FIXTURE_H
#define MANDARIN_AIR_PERMUTATION_FIXTURE_H

/* Authored AIR-shaped IR, never Apple output. Unknown buffer input retains
 * each supported permutation independently; storing both avoids cancellation.
 * i8 byte swap has no valid LLVM contract and is deliberately not emitted.
 * Base alignment is four bytes, including every i64 scalar/vector access. */
#define MANDARIN_AIR_REVERSE_BODY(type, suffix, alignment) \
   "%input = load " type ", ptr addrspace(1) %out, align " alignment "\n" \
   "%reverse = call " type " @llvm.bitreverse." suffix "(" type " %input)\n" \
   "store " type " %reverse, ptr addrspace(1) %out, align " alignment "\n"
#define MANDARIN_AIR_SWAP_BODY(type, suffix, alignment) \
   "%swap = call " type " @llvm.bswap." suffix "(" type " %input)\n" \
   "%p = getelementptr i8, ptr addrspace(1) %out, i64 32\n" \
   "store " type " %swap, ptr addrspace(1) %p, align " alignment "\n"
#define MANDARIN_AIR_REVERSE_DECL(type, suffix) \
   "declare " type " @llvm.bitreverse." suffix "(" type ")\n"
#define MANDARIN_AIR_SWAP_DECL(type, suffix) \
   "declare " type " @llvm.bswap." suffix "(" type ")\n"

static const struct {
   const char *name, *body, *declarations;
} mandarin_air_permutation_fixtures[] = {
   {"integer-permutation8", MANDARIN_AIR_REVERSE_BODY("i8", "i8", "1") "ret void\n",
      MANDARIN_AIR_REVERSE_DECL("i8", "i8")},
   {"integer-permutation16", MANDARIN_AIR_REVERSE_BODY("i16", "i16", "2")
      MANDARIN_AIR_SWAP_BODY("i16", "i16", "2") "ret void\n",
      MANDARIN_AIR_REVERSE_DECL("i16", "i16") MANDARIN_AIR_SWAP_DECL("i16", "i16")},
   {"integer-permutation32", MANDARIN_AIR_REVERSE_BODY("i32", "i32", "4")
      MANDARIN_AIR_SWAP_BODY("i32", "i32", "4") "ret void\n",
      MANDARIN_AIR_REVERSE_DECL("i32", "i32") MANDARIN_AIR_SWAP_DECL("i32", "i32")},
   {"integer-permutation64", MANDARIN_AIR_REVERSE_BODY("i64", "i64", "4")
      MANDARIN_AIR_SWAP_BODY("i64", "i64", "4") "ret void\n",
      MANDARIN_AIR_REVERSE_DECL("i64", "i64") MANDARIN_AIR_SWAP_DECL("i64", "i64")},
   {"integer-permutation8x2", MANDARIN_AIR_REVERSE_BODY("<2 x i8>", "v2i8", "1") "ret void\n",
      MANDARIN_AIR_REVERSE_DECL("<2 x i8>", "v2i8")},
   {"integer-permutation16x3", MANDARIN_AIR_REVERSE_BODY("<3 x i16>", "v3i16", "2")
      MANDARIN_AIR_SWAP_BODY("<3 x i16>", "v3i16", "2") "ret void\n",
      MANDARIN_AIR_REVERSE_DECL("<3 x i16>", "v3i16") MANDARIN_AIR_SWAP_DECL("<3 x i16>", "v3i16")},
   {"integer-permutation32x4", MANDARIN_AIR_REVERSE_BODY("<4 x i32>", "v4i32", "4")
      MANDARIN_AIR_SWAP_BODY("<4 x i32>", "v4i32", "4") "ret void\n",
      MANDARIN_AIR_REVERSE_DECL("<4 x i32>", "v4i32") MANDARIN_AIR_SWAP_DECL("<4 x i32>", "v4i32")},
   {"integer-permutation64x3", MANDARIN_AIR_REVERSE_BODY("<3 x i64>", "v3i64", "4")
      MANDARIN_AIR_SWAP_BODY("<3 x i64>", "v3i64", "4") "ret void\n",
      MANDARIN_AIR_REVERSE_DECL("<3 x i64>", "v3i64") MANDARIN_AIR_SWAP_DECL("<3 x i64>", "v3i64")},
};

#undef MANDARIN_AIR_REVERSE_BODY
#undef MANDARIN_AIR_SWAP_BODY
#undef MANDARIN_AIR_REVERSE_DECL
#undef MANDARIN_AIR_SWAP_DECL
#endif
