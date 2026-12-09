// float128.h                                   Copyright (C) 2026 Codemist

#ifndef __header_float128_h
#define __header_float128_h 1

// $Id: float128.h 7327 2026-03-07 17:06:01Z arthurcnorman $


/**************************************************************************
 * Copyright (C) 2026, Codemist.                         A C Norman       *
 *                                                                        *
 * Redistribution and use in source and binary forms, with or without     *
 * modification, are permitted provided that the following conditions are *
 * met:                                                                   *
 *                                                                        *
 *     * Redistributions of source code must retain the relevant          *
 *       copyright notice, this list of conditions and the following      *
 *       disclaimer.                                                      *
 *     * Redistributions in binary form must reproduce the above          *
 *       copyright notice, this list of conditions and the following      *
 *       disclaimer in the documentation and/or other materials provided  *
 *       with the distribution.                                           *
 *                                                                        *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS    *
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT      *
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS      *
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE         *
 * COPYRIGHT OWNERS OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,   *
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING,   *
 * BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS  *
 * OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND *
 * ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR  *
 * TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF     *
 * THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH   *
 * DAMAGE.                                                                *
 *************************************************************************/


// STATUS:                                                    21 June 2026.
// When built either on an x86_64 using g++ where the quadmath library
// is available, or on aarch64 Linux where "long double" is a 128-bit type
// this should now support all the elementary functions I want both on real
// and on complex arguments.
// As of mid 2026 it seems that the Macintosh does not provide a 128-bit
// floating point type via Xcode and clang. (I see some suggestion that
// a version of g++ via homebrew may have quadmath.h present, but that is
// not a very comfortable path forward). Also the current Xcode does
// not provide <stdfloat> and thus the C++23 options... so I need to do
// EVERYTHING in software there!
// Windows/x86_64 is OK with quadmath. Windows/aarch64 awaits a build
// environment that I am happy using and that is stable! But the fallback
// to using software for everything means I can cope come what may.
//
// The potential build options that now work well in at least some cases
// but need finshing off are:
//   Use of the C++23 std::float128_t type which provides arithmetic but
//       does not come with a math library.
//   Compilation using clang where there is a type __float128 and
//       support for real but not complex elementary functions.
//   Configurations where all 128-bit floating point needs to be
//       implemented in software.
// These cases should get sorted out in order to have a fully portable
// rounded setup. The only one that at present is liable to be called
// for is use of clang on Windows on ARM where in some cases it may be
// that long double is just a 64-bit type. At the moment I am not yet
// supporting build there (for a range of other reasons) so this is not
// urgent.
//
// A current issue is that for numbers that are too small to be normalised
// in the usual way I do not round calculations properly. Just now now
// I will take the view that these numbers already suffer lower precision
// than other cases and few people will notuce if it is even worse than
// that> But when I get round to it I will wish to sort that out!

// OVERVIEW:
// This introduces types FLOAT_128 and COMPLEX_128. A literal for FLOAT_128
// should be presented as for instance LF_C(1.23245e67). The usual range
// of elementary functions should work on FLOAT_128 and COMPLEX_128 and the
// names used are sin, cos, exp, log and so on. Utility functions such
// as frexp and ldexp and tests for NaN and infinity values exist.
// Output via "std::cout <<" is possible but the level of control over
// the print format is limited. Input using "std::cin >>" has not been
// implemented.
// These types may not interact with other C++ numeric types as smoothly as
// you would ideally like - so sometimes you may need to insert explicit
// casts.

#if __has_include("config.h")
#include "config.h"
#endif

#if defined USE_LONG_DOUBLE
// On the Macintosh and sometimes when compiling for Windows the type
// "long double" is too narrow. In some of those cases if you try to
// run this with USE_LONG_DOUBLE set it will necessarily fail.
// Check for that here.
static_assert(((long double)1.0 + 1.0e-34) != 1.0,
              "long double is not a 128-bit IEEE float");
#endif

#include <cstdint>
#include <iostream>
#include <iomanip>
#include <cstring>
#include <cmath>
#include <cfloat>
#include <complex>
#include <cstdint>

#include "int128.h"  // for int128_t and uint128_t
#include "bitmaps.h" // for nlz()
#include "crfloat.h" // accurate 64-bit maths functions if available.

// I will defined classes FLOAT_128 and COMPLEX_128 and provide
// a range of elementary functions over them. Since my class differs
// from all built in types the functions can have the simple names
// sin. cos, exp, log etc.

// Here are the scenarios I support:
//  USE_LONG_DOUBLE     long double conforms to 128-bit IEEE, so std::sin.
//  USE_QUADMATH        __float128 is a suitable type, and functions sinq etc
//  USE_CLANG_FLOAT128  __float128, together with sinf128 but no complex fns
//  USE_CXX23_FLOAT128  std::float128_t for arithmetic but no library provided
//  USE_SOFT_FLOAT128   must do everything myself.
// and in general one of those symbols should be defined. If none are then I
// default to USE_SOFT_FLOAT128

// The first two of these cover important practical situations:
//    Linux on ARM can use USE_LONG_DOUBLE.
//    MacOS on ARM gas to use USE_SOFT_FLOAT128
//    Linux on Intel with g++ can use USE_QUADMATH.
//    MacOS on Intel is uncertain since the default compiler is clang.
//        but that platform is in the process of falling out of support!
//        However USE_SOFT_FLOAT128 should work.
//    Windows on Intel using the Mingw version of gcc is OK with USE_QUADMATH.
//    Windows on Intel using Cygwin ditto.
//    Windows on ARM is pending at the momemnt (June 2026).

// The main oddity is when one wished to use clang (which is very reasonable
// and may be the default with some operating systems).

// Support for USE_CLANG_FLOAT128 option is desirable even though I will
// probably not use it a lot. The USE_CXX_FLOAT23 is present with a view 
// to being future-proof, but it will really start to make sense when
// std::sin etc all have overfloads for std::float128_t and all that is
// widely available..
// USE_SOFT_FLOAT128 is there as an ultimate fallback!
//
// USE_CLANG_FLOAT128 has an issue that clang does not provide a complex
// library (at present?), so to fill that gap I need me own high precision
// set of complex floating point elementary functions.

#if !defined USE_LONG_DOUBLE && \
    !defined USE_QUADMATH && \
    !defined USE_CLANG_FLOAT128 && \
    !defined USE_CXX23_FLOAT128 && \
    !defined USE_SOFT_FLOAT128
#define USE_SOFT_FLOAT128 1
#endif

#if defined __has_include
#  if __has_include(<bit>)
#    include <bit>
#  endif
#endif

#ifdef __cpp_lib_bit_cast
using std::bit_cast;
#else

#ifndef CSL_BITCAST

// This version will not be constexpr and that is a nuisance. And the
// code here does not do any validity checks on its usage!

template<class S, class T>
S bit_cast(const T& src)
{   S r;
    std::memcpy(&r, &src, sizeof(r));
    return r;
}

#define CSL_BITCAST 1

#endif // CSL_BITCAST
#endif // __cpp_lib_bit_cast

using std::int32_t;
using std::uint32_t;
using std::int64_t;
using std::uint64_t;

// Sometimes I will have a 128-bit floating point datatype provided by the
// along with all the elementary functions I need. In other cases the
// datatype and basic arithmetic operations are in place but T will need
// my own elementary function library. And in the most extreme case
// I will have to implement floating point in software.
//
// I will set up the following symbols to guard the code I include:
//   NEED_FLOAT160         I implement my own working precision.
//   NEED_FLOAT128         Implement 128-bit floats and complex.
//   NEED_REAL_MATHLIB     sin, cos etc on FLOAT128.
//   NEED_COMPLEX_MATHLIB  sin, cos etc on COMPLEX_128.


// These booleans inform me if the type "long double" is an IEEE
// 128-bit float, or if it is at least an Intel-style 80-bit one.
// And failing that it is liable to be just ths same as plain double,
// ie 53-bits of mantissa.

inline constexpr bool longdouble128 = LDBL_MANT_DIG == 113;
inline constexpr bool longdouble80  = LDBL_MANT_DIG == 64;
inline constexpr bool longdouble64  = LDBL_MANT_DIG == 53;

#if defined USE_LONG_DOUBLE

using FLOAT128REP = long double;
#define LF_C(x) ((FLOAT_128)(x ## L))
// Everything provided by standard C++ libraries.

#elif defined USE_QUADMATH

#include <quadmath.h>
// Everything provided by "-quadmath" library
using FLOAT128REP = __float128;
#define LF_C(x) ((FLOAT_128)(x ## Q))

#elif defined USE_CLANG_FLOAT128

#include <cfloat>
// Real elementary functions provided as sinf128 etc, but complex ones needed
using FLOAT128REP = __float128;
#define LF_C(x) ((FLOAT_128)(x ## Q))
#define LLF_C(x) ((FLOAT160)(x ## _Q)
#define NEED_FLOAT160 1
#define NEED_COMPLEX_MATHLIB 1

#elif defined USE_CXX23_FLOAT128

#include <stdfloat>
// Basic arithmetic on std::float128_t present, but all libraries needed here.
using FLOAT128REP = std::float128_t;
#define LF_C(x) ((FLOAT_128)(x ## F128))
#define LLF_C(x) ((FLOAT160)(x ## _Q))
#define NEED_FLOAT160 1
#define NEED_REAL_MATHLIB
#define NEED_COMPLEX_MATHLIB 1

#else

// Everything must be done in software.
using FLOAT128REP = uint128_t;
#define LF_C(x) ((FLOAT_128)(x ## _Q))
#define LLF_C(x) ((FLOAT160)(x ## _Q))
#define NEED_FLOAT128 1
#define NEED_FLOAT160 1
#define NEED_REAL_MATHLIB
#define NEED_COMPLEX_MATHLIB 1

#endif // selection of representation for FLPAT128 etc.

// NOTE that at least __float128 as used with quadmath.h, and plausibly
// various other things that FLOAT128REP expands into can need 16 byte
// alignment.

class top32
{
};

class i128
{
};

class fromrep
{
};

class alignas(16) FLOAT_128
{
private:
    FLOAT128REP v;
public:
// Constuctors
    FLOAT_128();
// I am only providing constructors based on the known-width integer types.
    FLOAT_128(int32_t);
    FLOAT_128(int64_t);
    FLOAT_128(int128_t);
    FLOAT_128(uint32_t);
    FLOAT_128(uint64_t);
    FLOAT_128(uint128_t);
    FLOAT_128(double);
    FLOAT_128(long double);
    FLOAT_128(FLOAT_128 const&);
#if defined USE_QUADMATH || \
    defined USE_CLANG_FLOAT128 || \
    defined USE_CXX23_FLOAT128
// In these cases FLOAT128REP is a floating point type that is not double
// or long double, but it is set up by LF_C(...).
    FLOAT_128(FLOAT128REP a) : v(a)
    {
    }
#endif
// Accessing the representation
// In the next two constructors the final arguments are not used at
// run time but are there to disambiguate things.
    FLOAT_128(FLOAT128REP, [[maybe_unused]]fromrep y); // from a FLOAT128REP
    FLOAT128REP rep() const;
    FLOAT_128(uint128_t x, [[maybe_unused]]i128 y)  // Inject a bit pattern
    {   v = bit_cast<FLOAT128REP>(x);
    }
    FLOAT_128(uint32_t x, [[maybe_unused]]top32 y) // the top 32 bits
    {   v = bit_cast<FLOAT128REP>(((uint128_t)x)<<96);
    }
    FLOAT_128(uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
    {   uint128_t w = (uint128_t)a1;
        w = (w<<32) | a2;
        w = (w<<32) | a3;
        w = (w<<32) | a4;
        v = bit_cast<FLOAT128REP>(w);
    }
    void getbits(uint64_t& x, uint64_t& y) const // As bit-pattern
    {   uint128_t w = bit_cast<uint128_t>(v);
        x = (uint64_t)(w>>64);
        y = (uint64_t)w;
    }
    uint128_t getbits() const                    // ditto
    {   return bit_cast<uint128_t>(v);
    }
#if defined USE_QUADMATH || \
    defined USE_CLANG_FLOAT128 || \
    defined USE_CXX23_FLOAT128
// In these cases FLOAT128REP is a floating point type that is not double
// or long double, but converting to it using a cast feels nicer than
// needing to call rep().
    operator FLOAT128REP()
    {   return v;
    }
#endif
    uint128_t mantissa() const;
// Useful tests etc
    bool isinf() const;
    bool isnan() const;
    bool isfinite() const;
    bool isnormal() const;
    bool signbit() const;
    bool iszero() const;
// I will have some more specialist tests that I use internally
    bool isinfornan() const;
    FLOAT_128 ldexp(int x) const;
    FLOAT_128 frexp(int& x) const;
    FLOAT_128 modf(FLOAT_128& ipart) const;
    FLOAT_128 abs() const;
    FLOAT_128 maxabs(FLOAT_128) const;
// Casts
    operator int32_t() const;
    operator int64_t() const;
    operator int128_t() const;
    operator uint32_t() const;
    operator uint64_t() const;
    operator uint128_t() const;
    operator double() const;
    operator long double() const;
// Operators
    FLOAT_128 operator+() const;
    FLOAT_128 operator-() const;
    FLOAT_128 operator+(FLOAT_128) const;
    FLOAT_128 operator-(FLOAT_128) const;
    FLOAT_128 operator*(FLOAT_128) const;
    FLOAT_128 fma(FLOAT_128, FLOAT_128) const;
    FLOAT_128 operator/(FLOAT_128) const;
// Comparisons
    bool operator==(FLOAT_128 const&) const;
    bool operator!=(FLOAT_128 const&) const;
    bool operator>(FLOAT_128 const&) const;
    bool operator<(FLOAT_128 const&) const;
    bool operator>=(FLOAT_128 const&) const;
    bool operator<=(FLOAT_128 const&) const;

    friend std::ostream& operator<<(std::ostream& o, FLOAT_128 const& d);
    friend class NAN128;
    friend class PLUSINF128;
    friend class MINUSINF128;
    friend class ZERO128;
    friend class MINUSZERO128;
};

class NAN128 : public FLOAT_128
{
public:
    NAN128();
};

class PLUSINF128 : public FLOAT_128
{
public:
    PLUSINF128();
};

class MINUSINF128 : public FLOAT_128
{
public:
    MINUSINF128();
};

class ZERO128 : public FLOAT_128
{
public:
    ZERO128();
};

class MINUSZERO128 : public FLOAT_128
{
public:
    MINUSZERO128();
};

class COMPLEX_128
{
private:
    FLOAT_128 rr;
    FLOAT_128 ii;
public:
// Constuctors
    COMPLEX_128();
// I am only providing constructors based on the known-width integer types.
    COMPLEX_128(int32_t);
    COMPLEX_128(int64_t);
    COMPLEX_128(int128_t);
    COMPLEX_128(uint32_t);
    COMPLEX_128(uint64_t);
    COMPLEX_128(uint128_t);
    COMPLEX_128(double);
    COMPLEX_128(long double);
    COMPLEX_128(FLOAT_128);
    COMPLEX_128(FLOAT_128, FLOAT_128);
    COMPLEX_128(COMPLEX_128 const&);
// Useful functions
// Casts
    operator int32_t() const;
    operator int64_t() const;
    operator int128_t() const;
    operator uint32_t() const;
    operator uint64_t() const;
    operator uint128_t() const;
    operator double() const;
    operator long double() const;
    operator FLOAT_128() const;
// operators
    COMPLEX_128 operator+() const;
    COMPLEX_128 operator-() const;
    COMPLEX_128 operator+(COMPLEX_128) const;
    COMPLEX_128 operator-(COMPLEX_128) const;
    COMPLEX_128 operator*(COMPLEX_128) const;
    COMPLEX_128 operator/(COMPLEX_128) const;
// comparisons
    bool operator==(COMPLEX_128 const&) const;
    bool operator!=(COMPLEX_128 const&) const;
// specials for complex values
    FLOAT_128 real() const;
    FLOAT_128 imag() const;
    FLOAT_128 arg() const;
    FLOAT_128 abs() const;
    FLOAT_128 norm() const;
    COMPLEX_128 conj() const;

    static COMPLEX_128 NaN()
    {   return COMPLEX_128(NAN128(), NAN128());
    }

    friend std::ostream& operator<<(std::ostream& o, COMPLEX_128 const& d);
};


// Internal to the reading and printing code I do some work to 192 bits...
// The code is here in the header file for its use when the user-defined
// syntax "_Q" is used for the input of FLOAT160 literals.


// add a digit somewhere into the middle of a vector, propagating carries.

// I use this when multiplying two 3-digit numbers, and there can never
// be a carry beyond the 6 digits that the result can have.

inline void addin192(uint64_t n, uint64_t* c, int k)
{   while (n != 0)
    {   c[k] = c[k] + n;
        n = (c[k] < n) ? 1 : 0;
        k++;
    }
}

// {hi, mid, lo, x} = {hi1, mid1, lo1, x1) * {hi2, mid2, lo2, x2};

inline constexpr void multiply192(
    uint64_t hi1, uint64_t mid1, uint64_t lo1, int32_t x1,
    uint64_t hi2, uint64_t mid2, uint64_t lo2, int32_t x2,
    uint64_t& hi, uint64_t& mid, uint64_t& lo, int32_t& x)
{   if (x1 == INT32_MIN ||
        x2 == INT32_MIN)
    {   hi = mid = lo = 0;  // Special case if either input is zero
        x = INT32_MIN;
        return;
    }
    uint64_t a[3] = {lo1, mid1, hi1};
    uint64_t b[3] = {lo2, mid2, hi2};
    uint64_t c[6] = {0,0,0,0,0,0};
    for (int i=0; i<3; i++)
    {   for (int j=0; j<3; j++)
        {   int k = i+j;
            uint128_t w = ((uint128_t)a[i])*b[j];
            addin192((uint64_t)w, c, k);
            addin192((uint64_t)(w>>64), c, k+1);
        }
    }
    hi = c[5];
    mid = c[4];
    lo = c[3];
// The raw product could have its top bit clear. If that is so then
// shift left by 1 to normalise.
    if ((hi>>63) == 0)
    {   hi = (hi<<1) | (mid>>63);
        mid = (mid<<1) | (lo>>63);
        lo = (lo<<1) | (c[2]>>63);
        c[2] = (c[2]<<2);
        x1--;
    }
    if ((c[2]>>63) != 0)   // round up if necessary.
        if (++lo == 0)
            if (++mid == 0) hi++;
    x = x1 + x2;
}

// breakfunction is a function that does not do anything! It exists so I can
// put calls of it in while I am debugging and then set breakpoints on
// it. That is sometimes easier than finding the exact point where I
// want the break or breaks every time I start the debugger.

inline constexpr void breakfunction()
{
}

inline constexpr void power(
    uint64_t& hi, uint64_t& mid, uint64_t& lo, int32_t& x, int n)
{   uint64_t whi = hi, wmid=mid, wlo=lo;
    int32_t wx = x;
    hi = UINT64_C(0x8000000000000000);
    mid = 0;
    lo = 0;
    x = 1;
    while (n != 0)
    {   if (n%2 != 0) multiply192(hi, mid, lo, x,
                                  whi, wmid, wlo, wx,
                                  hi, mid, lo, x);
         multiply192(whi, wmid, wlo, wx,
                     whi, wmid, wlo, wx,
                     whi, wmid, wlo, wx);
         n = n/2;
    }
}

inline constexpr void power10(
    uint64_t& hi, uint64_t& mid, uint64_t& lo, int32_t& x, int n)
{   if (n == 0)
    {   hi=UINT64_C(0x8000000000000000);
        mid = lo = 0;
        x = 1;
        return;
    }
    else if (n > 0)
    {   hi=UINT64_C(0xa000000000000000);
        mid = lo = 0;
        x = 4;
    }
    else
    {   n = -n;
        hi = UINT64_C(0xcccccccccccccccc);
        mid = UINT64_C(0xcccccccccccccccc);
        lo = UINT64_C(0xcccccccccccccccd);
        x = -3;
    }
    power(hi, mid, lo, x, n);
}

// Add the integer n

inline constexpr void add192(
    uint64_t n,
    uint64_t& hi, uint64_t& mid, uint64_t& lo, int32_t& x)
{   if (n==0) return;     // add zero to anything does not change it
    uint64_t nhi=0, nmid=0, nlo=0;
    uint32_t nx=0;
    int shift = nlz(n);
    nhi = n << shift;
    nmid = 0;
    nlo = 0;
    nx = 64 - shift;
// Now n is in 192-bit notation.
    if (x == INT32_MIN) x = nx;
// Now I need to shift {nhi,nmid,nlo} right by x-nx places to align it.
    shift = x - nx;
    while (shift >= 64)
    {   nlo = nmid;
        nmid = nhi;
        nhi = 0;
        shift = shift - 64;
    }
    if (shift != 0)
    {   nlo = (nlo>>shift) | (nmid<<(64-shift));
        nmid = (nmid>>shift) | (nhi<<(64-shift));
        nhi = (nhi>>shift);
    }
    bool carry = false;
// Now I can do the addition.
    lo = lo + nlo;
    if (lo < nlo)
    {   mid++;
        if (mid == 0)
        {   hi++;
            if (hi == 0) carry = true;
        }
    }
    mid = mid + nmid;
    if (mid < nmid)
    {   hi++;
        if (hi == 0) carry = true;
    }
    hi = hi + nhi;
    if (hi < nhi) carry = true;
    if (carry)
    {   lo = (lo>>1) | (mid<<63);
        mid = (mid>>1) | (hi<<63);
        hi = (hi>>1) | UINT64_C(0x8000000000000000);
        x++;
    }
}

// Only valid if the integer part is less than 2^64.

inline constexpr uint64_t intpart192(uint64_t hi, int32_t x)
{   if (x<=0) return 0;
    else return hi>>(64-x);
}

// getting the fractional part is much more work that getting the
// integer part because in cases such as 3.0000001 when the integer is
// removed it becomes necessary to re-normalize the residue.

inline constexpr void fracpart192(
    uint64_t& hi, uint64_t& mid, uint64_t& lo, int32_t& x)
{
// When I call this I have just got the value to be such that its integer
// part fitted in uint64_t, and so I know that 0<x<64. Well that is apart
// from a case where (hi:mid:lo) has become zero, so let me filter that
// case out first!
// Also if the integer part was zero what I have is already correct.
    if (x<=0 || (hi==0 && mid==0 && lo==0)) return;
// Shift the bits up to discard an integer part.
    hi = (hi<<x) | (mid>>(64-x));
    mid = (mid<<x) | (lo>>(64-x));
    lo = (lo<<x);
    x = 0;
// There are various cases where the fractional part ends up zero
// or very very tiny.
    if (hi==0 && mid==0 && lo==0)
    {   x = INT32_MIN;   // Input had been exactly an integer.
        return;
    }
// Now I need to normalize.
    if (hi==0 && mid==0)
    {   hi = lo;
        lo = 0;
        x = -128;
    }
    else if (hi == 0)
    {   hi = mid;
        mid = lo;
        lo = 0;
        x = -64;
    }
// Now hi will be non-zero
    int shift = nlz(hi);
    if (shift != 0)
    {   hi = (hi<<shift) | (mid>>(64-shift));
        mid = (mid<<shift) | (lo>>(64-shift));
        lo = (lo<<shift);
        x -= shift;
    }
}

// The next few compares absolute values of a pair of 192-bit values.

inline constexpr bool gt192(
    uint64_t hi1, uint64_t mid1, uint64_t lo1, int32_t x1,
    uint64_t hi2, uint64_t mid2, uint64_t lo2, int32_t x2)
{   if (x1 > x2) return true;
    if (x1 < x2) return false;
    if (hi1 > hi2) return true;
    if (hi1 < hi2) return false;
    if (mid1 > mid2) return true;
    if (mid1 < mid2) return false;
    if (lo1 > lo2) return true;
    if (lo1 < lo2) return false;
    return false;
}

inline constexpr bool ge192(
    uint64_t hi1, uint64_t mid1, uint64_t lo1, int32_t x1,
    uint64_t hi2, uint64_t mid2, uint64_t lo2, int32_t x2)
{   if (x1 > x2) return true;
    if (x1 < x2) return false;
    if (hi1 > hi2) return true;
    if (hi1 < hi2) return false;
    if (mid1 > mid2) return true;
    if (mid1 < mid2) return false;
    if (lo1 > lo2) return true;
    if (lo1 < lo2) return false;
    return true;
}

inline constexpr bool lt192(
    uint64_t hi1, uint64_t mid1, uint64_t lo1, int32_t x1,
    uint64_t hi2, uint64_t mid2, uint64_t lo2, int32_t x2)
{   return !ge192(hi1, mid1, lo1, x1, hi2, mid2, lo2, x2);
}

inline constexpr bool le192(
    uint64_t hi1, uint64_t mid1, uint64_t lo1, int32_t x1,
    uint64_t hi2, uint64_t mid2, uint64_t lo2, int32_t x2)
{   return !gt192(hi1, mid1, lo1, x1, hi2, mid2, lo2, x2);
}

#ifdef NEED_FLOAT160

// This provides working precision with a 128-bit mantissa. If I have
// to implement 128-bit floats in software I often delegate to this for the
// actual arithmetic. For input/output conversions and for the elementary
// functions this is how I keep accuracy high.

// The representation used here thinks of the top bit of the mantissa
// as having weight "1", so that the mantissa denotes a value in the
// range [1,2) with a non-offset binary exponent. Thus the value
// {false, 0x8000_0000_0000_0000_0000_0000_0000_0000, 0} represents
// 1.0.

class FLOAT160
{
private:
    bool sign;
    int32_t x;
    uint128_t m;
public:
// Constuctors
    constexpr FLOAT160();
    constexpr FLOAT160(int64_t n):sign(),x(),m()
    {   if (n == 0)
        {   m = 0;
            x = INT32_MIN;
            sign = false;
            return;
        }
        m = (int128_t)n;
        if (n >= 0) sign = false;
        else m = -m, sign = true;
        int shift = nlz(m);
        m = m << shift;
        x = 128 - shift;
    }
    constexpr FLOAT160(int32_t x) : FLOAT160((int64_t)x)
    {
    }
    constexpr FLOAT160(int128_t);
    constexpr FLOAT160(uint32_t);
    constexpr FLOAT160(uint64_t);
    constexpr FLOAT160(uint128_t);
    constexpr FLOAT160(double);
    constexpr FLOAT160(long double);
    FLOAT160(FLOAT_128 const&);
    constexpr FLOAT160(FLOAT160 const& v):sign(),x(),m()
    {   sign = v.sign;
        x = v.x;
        m = v.m;
    }
// Accessing the representation
    constexpr FLOAT160(bool, int32_t, uint128_t);
    constexpr bool signbit() const;
    constexpr int32_t exponent() const;
    constexpr void mantissa(uint64_t&, uint64_t&) const;
    constexpr uint128_t mantissa() const
    {   return m;
    }
    constexpr bool iszero() const;
    constexpr void setsignbit(bool);
    constexpr void setexponent(int32_t xx)
    {   x = xx;
    }
    constexpr void setmantissa(uint64_t, uint64_t);
    constexpr void setmantissa(uint128_t mm)
    {   m = mm;
    }
// Useful operations
    FLOAT160 ldexp(int32_t x) const;
    FLOAT160 frexp(int32_t& x) const;
// Casts
    constexpr operator int32_t() const;
    constexpr operator int64_t() const;
    constexpr operator int128_t() const;
    constexpr operator uint32_t() const;
    constexpr operator uint64_t() const;
    constexpr operator uint128_t() const;
    constexpr operator double() const;
    constexpr operator long double() const;
    operator FLOAT_128() const;
// Operators
    constexpr FLOAT160 operator=(FLOAT160 const&);
    constexpr FLOAT160 operator=(FLOAT160&&);
    FLOAT160 operator+=(FLOAT160 const&);
    FLOAT160 operator-=(FLOAT160 const&);
    FLOAT160 operator*=(FLOAT160 const&);
    FLOAT160 operator/=(FLOAT160 const&);
    constexpr FLOAT160 operator+() const;
    constexpr FLOAT160 operator-() const;
    constexpr FLOAT160 operator+(FLOAT160 const&) const;
    constexpr FLOAT160 operator-(FLOAT160 const&) const;
    constexpr FLOAT160 operator*(FLOAT160 const&) const;
// The f128 flag will force rounding (once) to 128-bit floating point
// compatibility, so that a subsequent case to FLOAT_128 does not
// change the value further.
    constexpr FLOAT160 fma(const FLOAT160&, const FLOAT160&,
                           bool f128=false) const;
    constexpr FLOAT160 operator/(FLOAT160 const&) const;
    constexpr FLOAT160 abs() const;
    constexpr FLOAT160 maxabs(FLOAT160) const;
// Comparisons
    constexpr bool operator==(FLOAT160 const&) const;
    constexpr bool operator!=(FLOAT160 const&) const;
    constexpr bool operator>(FLOAT160 const&) const;
    constexpr bool operator<(FLOAT160 const&) const;
    constexpr bool operator>=(FLOAT160 const&) const;
    constexpr bool operator<=(FLOAT160 const&) const;

    friend std::ostream& operator<<(std::ostream& o, FLOAT160 const& d);
// f160tof128rep() returns a value as a uint128_t that is the bit-pattern
// required for an IEEE-style 128 bit floating point value.
    uint128_t f160tof128rep() const;
    friend class NAN160;
    friend class INF160;
};

class NAN160 : public FLOAT160
{
public:
    NAN160();
};

class INF160 : public FLOAT160
{
public:
    INF160();
};


class COMPLEX160
{
private:
    FLOAT160 rr;
    FLOAT160 ii;
public:
// Constuctors
    COMPLEX160()
    {   rr = (int32_t)0;
        ii = (int32_t)0;
    }
// I am only providing constructors based on the known-width integer types.
    COMPLEX160(int32_t);
    COMPLEX160(int64_t);
    COMPLEX160(int128_t);
    COMPLEX160(uint32_t);
    COMPLEX160(uint64_t);
    COMPLEX160(uint128_t);
    COMPLEX160(double);
    COMPLEX160(long double);
    COMPLEX160(FLOAT_128);
    COMPLEX160(FLOAT_128, FLOAT_128);
    COMPLEX160(COMPLEX_128 const&);
    COMPLEX160(FLOAT160);
    COMPLEX160(FLOAT160, FLOAT160);
    COMPLEX160(COMPLEX160 const&);
// Useful tests etc
// Casts
    operator int32_t() const;
    operator int64_t() const;
    operator int128_t() const;
    operator uint32_t() const;
    operator uint64_t() const;
    operator uint128_t() const;
    operator double() const;
    operator long double() const;
    operator FLOAT_128() const;
    operator FLOAT160() const;
    operator COMPLEX_128() const;
// Operators
    COMPLEX160 operator+() const;
    COMPLEX160 operator-() const;
    COMPLEX160 operator+(COMPLEX160) const;
    COMPLEX160 operator-(COMPLEX160) const;
    COMPLEX160 operator*(FLOAT160) const;
    COMPLEX160 operator*(COMPLEX160) const;
    COMPLEX160 operator/(COMPLEX160) const;
// Comparisons
    bool operator==(COMPLEX160 const&) const;
    bool operator!=(COMPLEX160 const&) const;
// Specials for complex values
    FLOAT160 real() const;
    FLOAT160 imag() const;
    FLOAT160 arg() const;
    FLOAT160 abs() const;
    FLOAT160 norm() const;
    COMPLEX160 conj() const;
    friend std::ostream& operator<<(std::ostream& o, COMPLEX160 const& d);
};

// The handling of the user-defined literals such as 1.2e3_Q and
// 0xabcdP22_Q are here in the header file so that the literals
// can be handled at compile-time.


// If I read the numbers in using 192-bits of precision I can be
// confident that the 128-bit version will be accurate. So I can
// work in a fairly naive way.

extern constexpr void string_to_160(const char* s,
    bool& sign, int32_t& exponent, uint128_t& mantissa);

constexpr inline FLOAT160 string_to_float160(const char* s)
{   bool sign = false;
    int32_t x = 0;
    uint128_t m = 0;
    string_to_160(s, sign, x, m);
    return FLOAT160(sign, x, m);
}

inline constexpr FLOAT160 operator ""_Q(const char* s)
{   return string_to_float160(s);
}

// I now include definitions of some things that get used by elem128.cpp
// where otherwise I get warnings about inline functions used but not
// defined.

// Here p={hi,lo} and q are values each with their top bit set. I
// want to set quot=p/q and rem=p%q. But note that it can be that
// hi>=q in which case the quotient would have 129 bits - so I return
// the top one as a boolean result.

#if 0
// The version here works bit by bit which is unduly slow. I could
// do a lot better using something like
//    uint128_t q1 = hi / ((q>>64)+1);
// to get a slight underestimate for the top 64-bits of the quotient!
// But that optimisation can come later when I have things working
// correctly!

constexpr bool divide128(uint128_t hi, uint128_t lo, uint128_t q,
                         uint128_t& quot, uint128_t rem)
{   quot = rem = 0;
    bool bit128 = (hi>=q);
    if (bit128) hi -= q;
    quot = 0;
// I want to replace this with a version that uses division of
// 128-bit values by 64-bit ones rather than working one bit at a time.
    for (int i=0; i<128; i++)
    {   if ((hi>>127) != 0)
        {   quot = (quot<<1) | 1;
            hi = (hi<<1 | lo>>127) - q;
            lo = lo << 1;
        }
        else
        {   hi = (hi<<1 | lo>>127);
            lo = lo << 1;
            quot = quot << 1;
            if (hi >= q)
            {   hi -= q;
                quot |= 1;
            }
        }
    }
    rem = hi;
    return bit128;
}

#else

constexpr uint128_t BASE = ((uint128_t)1) << 64;


// This is for division in a software floating point implementation where
// mantissas are 128-bit values which (when normalised) have their top
// bit set.
//
// So what I want starts with two 128-bit values u and v with
//     u >= 2^127
//     v >= 2^127
// If u < v I will want (2^128*u)/v, while if u >= v I will want
// (2^127*u)/v, and in each of these cases the quotient will fit within
// 128 bits.

// Consider (2^128*u)/v = q with remainder r. Then q is the integer
// part of the result and r/v is the fractional part. If r/v > 0.5 I
// will want to round up. If r/v = 0.5 I will round to even. Perhaps
// in some case if I round up I may risk overflow!
//
// So I want to test 2*r against v. It computing 2*r overflows I know
// it is bigger than v, so that is not a terrible nuisance!


constexpr void round_up64(uint64_t& q1, uint64_t& q0,
                          uint64_t& r1, uint64_t& r0,
                          uint64_t v1, uint64_t v0)
{   if (++q0 == 0) ++q1;
    if (r0 < v0) r1--;
    r0 -= v0;
    r1 -= v1;
}
 
constexpr bool divide128(uint128_t p, uint128_t q,
                         uint128_t& quot)
{   uint64_t u3 = p>>64;
    uint64_t u2 = p;
    uint64_t v1 = q>>64;
    uint64_t v0 = q;
    uint64_t q1 = 0;
    uint64_t q0 = 0;
    uint64_t r1 = 0;
    uint64_t r0 = 0;
    bool shifted = false;
// Check whether u >= v. If so shift it right be 1 bit.
    if (u3 > v1 ||
        (u3==v1 && u2>=v0))
    {   shifted = true;
        r1 = u2<<63;
        u2 = (u2>>1) | (u3<<63);
        u3 = u3 >> 1;
    }
    uint128_t numerator = (static_cast<uint128_t>(u3) << 64) | u2;
    uint128_t q_hat = numerator / v1;
    uint128_t r_hat = numerator % v1;

    while (q_hat >= BASE ||
           (q_hat * v0 > ((r_hat << 64) | r1)))
    {   q_hat--;
        r_hat += v1;
        if (r_hat >= BASE) break;
    }

    uint128_t borrow = 0;
    p = q_hat * v0;
    uint128_t sub = static_cast<uint128_t>(r1) - borrow - (uint64_t)p;
    r1 = static_cast<uint64_t>(sub);
    borrow = (p >> 64) - (((__int128_t)sub) >> 64);// Must be signed shift
    p = q_hat * v1;
    sub = static_cast<uint128_t>(u2) - borrow - (uint64_t)p;
    u2 = static_cast<uint64_t>(sub);
    borrow = (p >> 64) - (((__int128_t)sub) >> 64);
    sub = static_cast<uint128_t>(u3) - borrow;
    u3 = static_cast<uint64_t>(sub);
    q1 = static_cast<uint64_t>(q_hat);

    if ((__int128_t)sub < 0)
    {   q1--;                       // q1 had been too large
// The addition here is done by using __int128_t which is perhaps easy
// but it could be done using just 64-bit arithmetic and spotting a carry
// as in
//         a = a + b;
//         carry = (a < b);
// rather than
//         a = a + b;
//         carry = a>>64;
//         a = (uint64_t)a;
// but at least for now I will leave the code that uses extra width
// values and imagine that a "sufficiently clever compiler" will be able
// to generate good code come what may.
        uint128_t sum = static_cast<uint128_t>(r1) + v0;
        r1 = static_cast<uint64_t>(sum);
        uint128_t carry = sum >> 64;
        sum = static_cast<uint128_t>(u2) + v1 + carry;
        u2 = static_cast<uint64_t>(sum);
        u3 += static_cast<uint64_t>(sum >> 64);
    }

    numerator = (static_cast<uint128_t>(u2) << 64) | r1;
    q_hat = numerator / v1;
    r_hat = numerator % v1;

    while (q_hat >= BASE ||
           (q_hat * v0 > ((r_hat << 64) | r0)))
    {   q_hat--;
        r_hat += v1;
        if (r_hat >= BASE) break;
    }

    borrow = 0;
    p = q_hat * v0;
    sub = static_cast<uint128_t>(r0) - borrow - (uint64_t)p;
    r0 = static_cast<uint64_t>(sub);
    borrow = (p >> 64) - (((__int128_t)sub) >> 64);
    p = q_hat * v1;
    sub = static_cast<uint128_t>(r1) - borrow - (uint64_t)p;
    r1 = static_cast<uint64_t>(sub);
    borrow = (p >> 64) - (((__int128_t)sub) >> 64);
    sub = static_cast<uint128_t>(u2) - borrow;
    u2 = static_cast<uint64_t>(sub);
    q0 = static_cast<uint64_t>(q_hat);

    if ((__int128_t)sub < 0)
    {   q0--;
        uint128_t carry = 0;
        uint128_t sum = static_cast<uint128_t>(r0) + v0 + carry;
        r0 = static_cast<uint64_t>(sum);
        carry = sum >> 64;
        sum = static_cast<uint128_t>(r1) + v1 + carry;
        r1 = static_cast<uint64_t>(sum);
        carry = sum >> 64;
        u2 += static_cast<uint64_t>(carry);
    }
// Here the remainder will be in the range 0 to v-1 and so it fits
// in 2 words. If 2*remainder > v then (or equal and with q odd) I
// will round up the quotient. I assert that this rounding up can never
// force a change of exponent.
    if ((r1 >> 63) != 0) round_up64(q1, q0, r1, r0, v1, v0);
    else
    {   uint64_t xr1 = (r1<<1) | (r0>>63);
        uint64_t xr0 = r0<<1;
        if ((xr1>v1) || (xr1==v1 && xr0>v0))
            round_up64(q1, q0, r1, r0, v1, v0);
        else if (xr1==v1 && xr0==v0 && (q0&1)!=0)
            round_up64(q1, q0, r1, r0, v1, v0);
    }
    quot = ((uint128_t)q1)<<64 | q0;
    return shifted;
}

#endif

constexpr FLOAT160::operator long double() const
{
#ifdef __cpp_lib_constexpr_cmath
    long double r = std::ldexp((long double)m, x-128);
#else
    long double r = (long double)m;
    if (x-128 > 0) for (int i=0; i<x-128; i++) r = 2.0L*r;
    else for (int i=0; i<128-x; i++) r = 0.5L*r;
#endif
    return sign ? -r : r;
}

constexpr FLOAT160 FLOAT160::operator+(FLOAT160 const& b) const
{   if (iszero())
    {   if (b.iszero())     // Ha ha (-0.0) + (-0.0) should return (-0.0).
        {   if (signbit())  // other combinations of zeros give +0.0.
            {   if (b.signbit()) return *this;
                else return b;
            }
            else return *this;
        }
        else return b;
    }
    else if (b.iszero()) return *this;
    long double xx = (long double)*this;
    long double yy = (long double)b;
    long double rr = xx+yy;
    FLOAT160 a = *this;
// Ensure that |a| >= |b|. This is useful when I come to aligning the two
// values and also for subtraction.
    FLOAT160 bb = b;
    if (x < bb.x ||
        (x == bb.x && m < bb.m))
    {   FLOAT160 w = a;
        a = bb;
        bb = w;
    }
    bool subtract = false;
    bool negate = false;
// Now look at the signs.
    if (a.sign)
    {   negate = true;
        if (!bb.sign) subtract = true;
    }
    else if (bb.sign) subtract = true;
// I can now shift bb right by ax-bx bits. I keep whatever is shifted
// out in guard.
    uint128_t guard = 0;
    int shift = a.x - bb.x;
    if (shift > 128) bb.m = 0;
    else if (shift == 128)
    {   guard = bb.m;
        bb.m = 0;
    }
    else if (shift != 0)
    {   guard = bb.m << (128-shift);
        bb.m = bb.m >> shift;
    }
// Now bb has been shifted so is aligned with a and I can either add or
// subtract.
    if (!subtract)
    {   a.m = a.m + bb.m;
        if (a.m < bb.m) // overflowed
        {   guard = (guard>>1) | (a.m<<127);
            a.m = topbit128() | (a.m>>1);
            a.x++;
        }
    }
    else
    {   a.m = a.m - bb.m;
// If the two values started off equal then guard will be zero so if I
// subtract I will have a.m==0 and guard==0. In other cases I can need to
// shift left so I end up with a normalized value. I can only ever need to
// shift by up to 127 bits.
        int shift = nlz(a.m);
        if (shift != 0)
        {   a.m = (a.m<<shift) | (guard>>(128-shift));
            guard = guard<<shift;
            a.x -= shift;
        }        }
// I now want to round.
    if (guard > topbit128() ||
        (guard == topbit128() && (a.m&1) != 0))
    {   a.m++;
        if (a.m == 0)
        {   a.m = topbit128();
            a.x++;
        }
    }
    if (negate) a.sign = true;
    long double mine = (long double)a;
    if (std::abs((mine-rr)/rr) > 0.001L) breakfunction();
    return a;
}

constexpr FLOAT160 FLOAT160::operator*(FLOAT160 const& rhs) const
{   FLOAT160 r;
    r.sign = sign != rhs.sign;
    if (m == 0 || rhs.m == 0)
    {   r.m = 0;
        r.x = INT32_MIN;
        return r;
    }
    r.x = x + rhs.x;
    uint128_t ahi = m >> 64;
    uint128_t alo = m - (ahi<<64);
    uint128_t bhi = rhs.m >> 64;
    uint128_t blo = rhs.m - (bhi<<64);
    uint128_t hi = ahi * bhi;
    uint128_t mid1 = ahi * blo;
    uint128_t mid2 = alo * bhi;
    uint128_t lo = alo * blo;
    hi = hi + (mid1>>64) + (mid2>>64);
    mid1 = mid1 << 64;
    mid2 = mid2 << 64;
    lo = lo + mid1;
    if (lo < mid1) hi++;
    lo = lo + mid2;
    if (lo < mid2) hi++;
// Now (hi,lo) should be a full 256-bit product of the mantissas.
    if (!topbit128(hi))
    {   hi = (hi<<1) | (lo>>127);
        lo = lo << 1;
        r.x--;
    }
// Even if I round up here that can not cause the high part of the
// result to overflow.
    if (lo > topbit128() ||
        (lo == topbit128() && (hi&1) != 0)) hi++;
    r.m = hi;
    return r;
}

constexpr FLOAT160 FLOAT160::fma(FLOAT160 const& b, FLOAT160 const& c,
                                 bool f128) const
{
// 0*b + c => c
// a*0 + c => c;
    if (m == 0 || b.m == 0)
    {
// Here a and b are both zero. The result must be -0.0 if a*b is -0.0
// which happens if |a|==0 or |b|==0 and the signs of a and b differ,
// together with c = -0.0. So in a*b+c will yield c when a*b=0 except that
// if a*b=+0.0 and c=-0.0 we need to return +0.0. >Oh what fun!
        if ((sign == b.sign) && (c.sign && c.m == 0))
            return FLOAT160(true, INT32_MIN, 0);
        else return c;
    }
    uint128_t topbit = ((uint128_t)1)<<127;
// Now I will set up  a 256-bit version of a*b.
    bool rsign = (sign != b.sign);
    int32_t rx = x + b.x;
    uint128_t ahi = m >> 64;
    uint128_t alo = m - (ahi<<64);
    uint128_t bhi = b.m >> 64;
    uint128_t blo = b.m - (bhi<<64);
    uint128_t rmhi = ahi * bhi;
    uint128_t mid1 = ahi * blo;
    uint128_t mid2 = alo * bhi;
    uint128_t rmlo = alo * blo;
    rmhi = rmhi + (mid1>>64) + (mid2>>64);
    mid1 = mid1 << 64;
    mid2 = mid2 << 64;
    rmlo = rmlo + mid1;
    if (rmlo < mid1) rmhi++;
    rmlo = rmlo + mid2;
    if (rmlo < mid2) rmhi++;
    if (!topbit128(rmhi))
    {   rmhi = (rmhi<<1) | (rmlo>>127);
        rmlo = rmlo << 1;
        rx--;
    }
// Now (rsign, rx, rmhi:rmlo) should be a full 256-bit product a*b.
// So set up (csign, cx, cmhi:cmlo) for c.
    bool csign = c.sign;
    int32_t cx = c.x;
    uint128_t cmhi = c.m, cmlo = 0;
    uint128_t rmlolo = 0, cmlolo = 0;
// I do various things based on the signs of a*b and c, and on which is
// larger. In many cases I will need to shift one to align it with the other.
    if (rx == cx)                  // already aligned
    {   if (rsign == csign)       // add them.
        {   rmhi = rmhi + cmhi;
            if (rmhi < cmhi)
            {   rmlo = (rmlo>>1) | (rmhi<<127);
                rmhi = (rmhi>>1) | topbit;
                rx = rx + 1;
            }
// a*b and c aligned and needed adding.
        }
        else
        {   if (rmhi >= cmhi)
            {   rmhi = rmhi - cmhi;
                // rmlo unaltered
            }
            else
            {   rmlo = -rmlo;
                rmhi = cmhi - rmhi;
                if (rmlo != 0) rmhi = rmhi - 1; // borrow
                rsign = csign;
// Because rmhi < cmhi here this can not call for a borrow. It may
// leave amhi zero. 
            }
// Now rmhi:rmlo is the difference between a*b and c but there can have been
// leading digit cancellation, so I need to re-normalise.
            if (rmhi == 0)
            {   if (rmlo == 0) return FLOAT160(false, INT32_MIN, 0);
                rmhi = rmlo;
                rmlo = 0;
                rx = rx - 128;
            }
            int shift = nlz(rmhi);
            if (shift != 0)
            {   rmhi = (rmhi<<shift) | (rmlo>>(128-shift));
                rmlo = (rmlo<<shift);
                rx = rx - shift;
            }
        }
    }        // cases where a*b and c are aligned all covered.            
    else
    {
// I will now ensure that r has the larger magnitude and since the
// exponents differ that is easy to check.
        if (rx < cx)
        {   std::swap(rsign, csign);
            std::swap(rx, cx);
            std::swap(rmhi, cmhi);
            std::swap(rmlo, cmlo);
        }
// Shift c right to align. I will tag on an extra word for very low bits.
        int shift = rx - cx;
        if (shift >= 384)
        {   cmhi = 0;
            cmlo = 0;
// If I shift c by a huge distance I will make put 1 in the low extension
// to stand for the fact that it is not zero.
            cmlolo = 1;
        }
        else if (shift > 256)
        {
// Note that the top bit of cmhi will have been 1 so this will never set
// cmlolo to zero and lose all remains of c.
            cmlolo = cmhi>>(shift-256);
            cmlo = 0;
            cmhi = 0; 
        }
        else if (shift == 256)
        {   cmlolo = cmhi;
            cmlo = 0;
            cmhi = 0;
        }
        else if (shift > 128)
        {    cmlolo = (cmlo<<(256-shift));
             cmlo = (cmhi>>(shift-128));
             cmhi = 0;
        }
        else if (shift == 128)
        {   cmlolo = cmlo;
            cmlo = cmhi;
            cmhi = 0;
        }
        else
        {    cmlolo = (cmlo<<(128-shift));
             cmlo = (cmlo>>shift) | (cmhi<<(128-shift));
             cmhi = (cmhi>>shift);
        }
// Now depending on the signs I need to add or subtract.
        if (rsign == csign) // add.
        {   bool carry = false;
            rmlo = rmlo + cmlo;
            if (rmlo < cmlo)
            {   rmhi = rmhi + 1;
                if (rmhi == 0) carry = true;
            }
            rmhi = rmhi + cmhi;
            if (rmhi < cmhi) carry = true;
            if (carry)
            {
// When I shift rmlolo right by 1 I do not want it to end up zero unless
// it always was, so I preserve its bottom bit!
                rmlolo = (rmlolo&1) | (rmlolo>>1) | (rmlo<<127);
                rmlo = (rmlo>>1) | (rmhi<<127);
                rmhi = (rmhi>>1) | topbit;
                rx = rx + 1;
            } 
        }
        else   // subtraction needed. Can only lose 1 bit at top!
        {   // x - y == x + (~y) + 1
            cmlolo = ~cmlolo;
            cmlo = ~cmlo;
            cmhi = ~cmhi;
            rmlolo = rmlolo + 1;
            if (rmlolo == 0)
            {   rmlo = rmlo + 1;
                if (rmlo == 0) rmhi = rmhi + 1;
            }
            rmlolo = rmlolo + cmlolo;
            if (rmlolo < cmlolo)
            {   rmlo = rmlo + 1;
                if (rmlo == 0) rmhi = rmhi + 1;
            }
            rmlo = rmlo + cmlo;
            if (rmlo < cmlo) rmhi = rmhi + 1;
            rmhi = rmhi + cmhi;
// Because rx>cx here this subtraction must have left a positive result,
// but it can have lost one bit.
            if ((rmhi>>127)  == 0)
            {   rmhi = (rmhi<<1) | (rmlo>>127);
                rmlo = (rmlo<<1) | (rmlolo>>127);
                rmlolo = (rmlolo<<1);
                rx = rx - 1;
            }
        }
    }
// Hah - now I have a 3-word mantissa for my result, and this is where
// I need to round. I need to round to either 128 bits (is basically just
// keep rmhi) oe 113 bits for FLOAT_128 (and ideally to lower precisions
// if the FLOAT_128 version will end up denormalised.
    if (!f128) // The regular FLOAT160 case
    {   if (rmlo > topbit ||
            (rmlo == topbit &&
             (rmlolo != 0 || ((rmhi & 1) != 0))))
        {   rmhi = rmhi + 1;
            if (rmhi == 0)
            {   rmhi = topbit;
                rx = rx + 1;
            }
        }
    }
    else
    {   uint128_t rmxlo = (rmhi<<113)>>113;
        rmhi = (rmhi>>15)<<15;
        if (rmxlo > 0x4000 ||
            (rmxlo == 0x4000 &&
             (rmlo != 0 || rmlolo != 0 || ((rmhi & 0x8000) != 0))))
        {   rmhi = rmhi + 0x8000;
            if (rmhi == 0)
            {   rmhi = topbit;
                rx = rx + 1;
            }
        }
    }
    return FLOAT160(rsign, rx, rmhi);
}

constexpr FLOAT160 FLOAT160::operator/(FLOAT160 const& b) const
{   long double xx = (long double)*this;
    long double yy = (long double)b;
    long double rr = xx/yy;
    FLOAT160 r;
    bool negative = sign != b.sign;
    if (m == 0)
    {   r.m = 0;
        r.x = INT32_MIN;
        r.sign = sign != b.sign;
        return r;
    }
    if (b.m == 0)
    {   r.m = 0;
        r.x = INT32_MAX;
        r.sign = negative;
        return r;
    }
    uint128_t am = m, bm = b.m;
    int32_t ax = x, bx = b.x;
    r.sign = negative;
    r.x = ax - bx;
// Now I want r.m = (a.m<<128)/b.m with minor adjustment depending on where
// the top bit falls.
#if 0
    uint128_t remainder = 0;
    bool top = divide128(am, 0, bm, r.m, remainder);
    if (top)
    {   remainder = (r.m<<127) | (remainder>>1);
        r.m = topbit128() | (r.m>>1);
        r.x++;
    }
    if (remainder > bm/2 ||
        (remainder == bm/2 && (r.m&1) != 0)) r.m++;
#else
    if (divide128(am, bm, r.m)) r.x++;
#endif
    long double mine = (long double)r;
    if (std::abs((mine-rr)/rr) > 0.001L) breakfunction();
    return r;
}

constexpr bool FLOAT160::operator==(const FLOAT160& a) const
{   return sign==a.sign && x==a.x && m==a.m;
}

constexpr bool FLOAT160::operator!=(const FLOAT160& a) const
{   return sign!=a.sign || x!=a.x || m!=a.m;
}

constexpr bool FLOAT160::operator>(const FLOAT160& a) const
{   if (sign!=a.sign) return a.sign;
    if (x!=a.x) return x > a.x;
    return m > a.m;
}

constexpr bool FLOAT160::operator>=(const FLOAT160& a) const
{   if (sign!=a.sign) return a.sign;
    if (x!=a.x) return x > a.x;
    return m >= a.m;
}

constexpr bool FLOAT160::operator<(const FLOAT160& a) const
{   if (sign!=a.sign) return sign;
    if (x!=a.x) return x < a.x;
    return m < a.m;
}

constexpr bool FLOAT160::operator<=(const FLOAT160& a) const
{   if (sign!=a.sign) return sign;
    if (x!=a.x) return x < a.x;
    return m <= a.m;
}

constexpr FLOAT160 FLOAT160::operator-(FLOAT160 const& rhs) const
{   return operator+(-rhs);
}

constexpr FLOAT160 FLOAT160::operator-() const
{   FLOAT160 r;
    r.sign = !sign;
    r.x = x;
    r.m = m;
    return r;
}

constexpr FLOAT160 FLOAT160::abs() const
{   return FLOAT160(false, x, m);
}

constexpr bool FLOAT160::iszero() const
{   return m == 0;
}

constexpr FLOAT160::FLOAT160():sign(),x(),m()
{   m = 0;
    x = INT32_MIN;
    sign = false;
}

// Build a FLOAT160 by specifying exponent and mantissa.

constexpr FLOAT160::FLOAT160(bool ss, int32_t xx, uint128_t mm):
                             sign(ss),x(xx),m(mm)
{
}

constexpr FLOAT160::FLOAT160(long double f):sign(),x(),m()
{   sign = std::signbit(f); // So that signed zeros transfer properly.
    if (f == 0.0L)
    {   m = 0;
        x = INT32_MIN;
        return;
    }
    if (sign) f = -f;
    int xx = 0;
// Until C++23 frexp and ldexp are not constexpr, so until then I use
// code that should be portable but which may be slow.
#ifdef __cpp_lib_constexpr_cmath
// I will separate mantissa and exponent.
    long double f1 = std::frexp(f, &xx);
// Now if I multiply the mantissa by 2^64 its integer part should be the
// top 64 bits.
    long double f2 = std::ldexp(f1, 64);
    uint64_t hi = (uint64_t)f2;
// Subtract that integer part off and again multiply by 2^64 and then
// I get the next 64 bits. If long double is not terribly long this
// will consist mostly of zero bits. But the scheme used here should apply
// regardless of how narrow or how wide long double is.
    long double f3 = std::ldexp(f2 - (long double)hi, 64);
#else
    xx = 0;
    long double f1 = f;
    while (f1 >= 1.0L)
    {   f1 = 0.5L*f1;
        xx++;
    }
    while (f1 < 0.5L)
    {   f1 = 2.0L*f1;
        xx--;
    }
    for (int i=0; i<64; i++) f1 = 2.0L*f1;
    uint64_t hi = (uint64_t)f1;
    long double f3 = f1 - (long double)hi;
    for (int i=0; i<64; i++) f3 = 2.0L*f3;
#endif
    uint64_t lo = (uint64_t)f3;
// The versions of long double that might be in use have 53, 64 and 113
// mantissa bits (including the hidden bit). So in all these cases
// the 128-bit value {hi,lo} will have captured them all, and the
// way I have done things means that what used to be a hidden bit is
// now explicitly represented.
    m = ((uint128_t)hi)<<64 | lo;
// is not yet normalised, but we should have f = m*2^(xx-128);
    x = xx;
    int shift = nlz(m);
    m = m << shift;
    x = x - shift;
}

constexpr FLOAT160::FLOAT160(double x):FLOAT160((long double)x)
{
}

constexpr bool FLOAT160::signbit() const
{   return sign;
}

constexpr void FLOAT160::setsignbit(bool ss)
{   sign = ss;
}

constexpr FLOAT160 FLOAT160::operator=(FLOAT160 const& rhs)
{   m = rhs.m;
    x = rhs.x;
    sign = rhs.sign;
    return *this;
}

constexpr FLOAT160 FLOAT160::operator=(FLOAT160&& rhs)
{   m = rhs.m;
    x = rhs.x;
    sign = rhs.sign;
    return *this;
}

constexpr int32_t FLOAT160::exponent() const
{   return x;
}

// Note that the casts to unsigned integers ignore the sign of the
// floating point value. Well in such cases the value is outside the
// range of the integer type so such usage would give "undefined behaviour"
// so I do not worry too much. But I may rely on my own behaviour here
// in later parts of this code.

constexpr FLOAT160::operator uint64_t() const
{   if (x <= 0) return 0;
    else return (uint64_t)(m>>(128-x));
}

constexpr FLOAT160::operator double() const
{
#ifdef  __cpp_lib_constexpr_cmath
    double r = std::ldexp((double)m, x-128);
#else
    double r = (double)m;
    if (x-128 > 0) for (int i=0; i<x-128; i++) r = 2.0L*r;
    else for (int i=0; i<128-x; i++) r = 0.5L*r;
#endif
    return sign ? -r : r;
}

#endif // NEED_FLOAT160

// This converts to the bit-pattern that will be for a 128-bit float,
// handling infinities and denormalised values and rounding properly.

inline constexpr uint128_t f160tof128rep(bool sign, int32_t x, uint128_t m)   
// I will first handle some special values that have to convert into
// infinities or NaNs
{   if (x == INT32_MAX)
    {   if (m == 0)
        {   if (sign) return MINUSINF128();
            else return PLUSINF128();
        }
        else return NAN128();
    }
    uint128_t r = 0;
    if (m == 0) return r;
    int32_t xx = x + 0x3ffe;
    if (xx <= 0)
    {   if (xx >= -111)
        {   r |= m>>(16-xx);
// @@@ I need to round here I guess.
        }
        return r; // denorm or underflow
    }
    if (xx >= 0x7fff)
        return r | (((uint128_t)0x7fff)<<112); // infinity
    r = (m<<1)>>16;              // Mantissa with top bit hidden
    uint128_t guard = m<<(128-15);
    if (guard > topbit128() ||
        (guard == topbit128() && (r&1)!=0)) r++;
// Note that incrementing r could overflow out of the 112-bit mantissa
// field, but since I add in the exponent when this happens the (non-
// hidden) mantissa ends up as zero and the exponent increases. Including
// possibly to yield an infinity!
    if (sign) r |= topbit128();
    r += ((uint128_t)xx) << 112;
    return r;
}

constexpr void string_to_160(const char* s,
    bool& sign, int32_t& exponent, uint128_t& mantissa)
{   sign = false;
    exponent = 0;
    mantissa = 0;
// If the literal starts with "0x" or "0X" it is in hex notation.
    if (*s == '0' && (s[1] == 'x' || s[1] == 'X'))
    {   s += 2;
        int i = 32;
// For hex input the digits are put in from the most significant part
// of the mantissa downwards. The result is that if there are only a few
// digits given the value is effectively padded with zeros, while if
// there are more than 32 the excess ones are just discarded. The exponent
// is zero by default. Unless the value is given as zero its top bit
// will be forced to be a 1 so that it is properly normalised. Note that
// leading zeros are skipped.
// Thus:
//   0x0008_Q           gives 0.5
//   0x4_Q              is treated as if it has been 0xC_Q which is 0.75
//   0x9999..99999_Q    [with as many "9s" as you want where I have put
//                       the "..."] is 0.6, but it does not round the final
//                       stored "9" to an "a".
//   0x1234_5678_9abc_Q  illustrates underscores that may help legibility.
// For hex input I am taking the view that the user should not write
// more than 32 digits and then expect the excess ones to be used to
// round the main result. So
//     0x1111_1111_1111_1111_1111_1111_1111_11111_ffff_Q
// will still have a "1" in its least significant position.
        while (*s == '0') s++;
        for (;;)
        {   if (*s == '_') s++;  // One can put underscores as spacing.
            int c = *s;
            if ('0' <= c && c <= '9') s++, c = c - '0';
            else if ('a' <= c && c <= 'f') s++, c = 10 + c - 'a';
            else if ('A' <= c && c <= 'F') s++, c = 10 + c - 'A';
            else break;
            i--;
            if (i >= 0) mantissa = mantissa | (((uint128_t)c)<<(4*i));
        }
        if (mantissa == 0)
        {   exponent = 0;
            return;
        }
        mantissa = mantissa | (((uint128_t)1)<<127);
        if (*s == 'p' || *s == 'P')
        {   exponent = atoi(s+1);
        }
        return;
    }
// Now for decimal input.
    uint64_t hi=0, mid=0, lo=0;
    int32_t x = INT32_MIN;
    while (*s == '0') s++;
    int count = 0;
    int dx = 0;
    while ('0' <= *s && *s <= '9')
    {   multiply192(UINT64_C(0xa000000000000000), 0, 0, 4,
                    hi, mid, lo, x,
                    hi, mid, lo, x);
        add192(*s++ - '0', hi, mid, lo, x);
        count++;
    }
    if (*s == '.')
    {   s++;
        while ('0' <= *s && *s <= '9')
        {   if (count < 42)   // I ignore digits beyond this limit.
            {   multiply192(UINT64_C(0xa000000000000000), 0, 0, 4,
                            hi, mid, lo, x,
                            hi, mid, lo, x);
                add192(*s - '0', hi, mid, lo, x);
                dx--;
                count++;
            }
            s++;
        }
    }
    if (*s == 'e') dx += std::atoi(s+1);
    uint64_t hi1=0, mid1=0, lo1=0;
    int32_t x1=0;
    power10(hi1, mid1, lo1, x1, dx);
    multiply192(hi1, mid1, lo1, x1, hi, mid, lo, x, hi, mid, lo, x);
    uint128_t m = (((uint128_t)hi)<<64) | mid;
// Round.
    if ((lo == (UINT64_C(1)<<63) && (m&1)!=0) ||
        (lo > (UINT64_C(1)<<63)))
    {   m++;
        if (m == 0)
        {   m = ((uint128_t)1)<<127;
            x++;
        }
    }
    mantissa = m;
    exponent = x;
}

inline FLOAT_128 ldexp(const FLOAT_128 v, int x)
{   return v.ldexp(x);
}

inline FLOAT_128 frexp(const FLOAT_128 v, int& x)
{   return v.frexp(x);
}

inline FLOAT_128 modf(const FLOAT_128 v, FLOAT_128& ipart)
{   return v.modf(ipart);
}

inline bool isinf(FLOAT_128 v)
{   return v.isinf();
}

inline bool isfinite(FLOAT_128 v)
{   return v.isfinite();
}

inline bool isnan(FLOAT_128 v)
{   return v.isnan();
}

inline bool isnormal(FLOAT_128 v)
{   return v.isnormal();
}

inline bool signbit(FLOAT_128 v)
{   return v.signbit();
}

inline bool iszero(FLOAT_128 v)
{   return v.iszero();
}

extern int f160_sprint_G(char* r, int width, int precision,
                         bool sign, int32_t exponent, uint128_t mantissa);

extern void f128tof160(FLOAT_128 const& v,
                       bool& sign, int32_t& exponent, uint128_t& mantissa);


// I need to declare all the FLOAT_128 and COMPLEX_128 elementary functions
// so that people who #include this header will know about them. I declare
// versions that work on double and std::complex<double> too because that
// will be relevant for functions that are not part of the C++ standard but
// are ones I provide. Eg the trig functions that work in degrees rather
// than radians.


// Here I declare complex variants of a number of things that will not
// actually be needed. Notably the trig functions that work in degrees
// rather than radians. I view this as fairly harmless.

#define external_declaration(name)                               \
  extern double name(double);                                    \
  extern std::complex<double> name(const std::complex<double>&); \
  extern FLOAT_128 name(FLOAT_128);                                \
  extern COMPLEX_128 name(COMPLEX_128);

#define external_declaration_2(name)                       \
  extern double name(double, double);                      \
  extern std::complex<double> name(std::complex<double>&,  \
                                   std::complex<double>&); \
  extern FLOAT_128 name(FLOAT_128,FLOAT_128);                 \
  extern COMPLEX_128 name(COMPLEX_128,COMPLEX_128);

external_declaration(acos)
external_declaration(acosd)
external_declaration(acosh)
external_declaration(acot)
external_declaration(acotd)
external_declaration(acoth)
external_declaration(acsc)
external_declaration(acscd)
external_declaration(acsch)
external_declaration(asec)
external_declaration(asecd)
external_declaration(asech)
external_declaration(asin)
external_declaration(asind)
external_declaration(asinh)
external_declaration(atan)
external_declaration(atand)
external_declaration(atanh)
external_declaration(cbrt)
external_declaration(cos)
external_declaration(cosd)
external_declaration(cosh)
external_declaration(cot)
external_declaration(cotd)
external_declaration(coth)
external_declaration(csc)
external_declaration(cscd)
external_declaration(csch)
external_declaration(exp)
external_declaration(expm1)
external_declaration(ln)
external_declaration(log)
external_declaration(log10)
external_declaration(log1p)
external_declaration(log2)
external_declaration(sec)
external_declaration(secd)
external_declaration(sech)
external_declaration(sin)
external_declaration(sind)
external_declaration(sinh)
external_declaration(sqrt)
external_declaration(rsqrt)
external_declaration(tan)
external_declaration(tand)
external_declaration(tanh)

external_declaration_2(atan2)
external_declaration_2(atan2d)
external_declaration_2(expt)
external_declaration_2(hypot)

extern FLOAT_128 expt(FLOAT_128 a, int128_t n);


// This will be a floating point number using just 28 bits in a 32-bit
// word.

// The reprsentation will be:
//   Sign:1  exponent :8  mantissa:19   zero:4
// the mantissa will be 20 bits wide if you include the hidden bit.
// Infinties, NaNs and denormalised numbers are as for IEEE floats.
class SHORT_FLOAT
{
private:
    uint32_t v;
public:
// accessors.
    bool signbit() const
    {   return (v>>31) != 0;
    }
    void setsignbit(bool b)
    {   if (b) v |= 0x80000000;
        else v &= 0x7fffffff;
    }
    int exponent() const
    {   return (v >> 23) & 0xff;
    }
    void setexponent(int x)
    {   if (x > 0xff)
        {   v = (v & 0x80000000) | 0x7f800000;
            return;
        }
        else if (x < 0)
        {   v = v & 0x80000000;
            return;
        }
        else v = (v & 0x807fffff) | (x << 23);
    }
    int32_t mantissa() const
    {   int32_t m = v & 0x007ffff0;
        if (exponent() != 0) m |= 0x00800000;
        return m;
    }
    void setmantissa(int32_t m)
    {   v = (v & 0xff800000) | (m & 0x007ffff0);
    }
// Constuctors.
    SHORT_FLOAT()
    {   v = 0;
    }
// IF I delegated down in integer width rather than up I could lose
// information, so even thought int128_t is expensive I do things this way.
    SHORT_FLOAT(int32_t n) : SHORT_FLOAT((int128_t)n)
    {   
    }
    SHORT_FLOAT(int64_t n) : SHORT_FLOAT(n < 0 ? -(uint128_t)n : (uint128_t)n)
    {   if (n < 0) v |= 0x80000000;
    }
    SHORT_FLOAT(int128_t n) : SHORT_FLOAT((uint128_t)n)
    {
    }
    SHORT_FLOAT(uint32_t n) : SHORT_FLOAT((uint128_t)n)
    {
    }
    SHORT_FLOAT(uint64_t n) : SHORT_FLOAT((uint128_t)n)
    {
    }
    SHORT_FLOAT(uint128_t n)
    {   if (n == 0)
        {   v = 0;
            return;
        }
        int x = 0;
        while (n < 0x0080000)
        {   n = n<<1;
            x--;
        }
        int lostbits = 0;
        while (n >= 0x01000000)
        {   lostbits |= n & 1;
            n = n >> 1;
            x++;
        }

        if ((n & 0x1f) == 0x18 && lostbits == 0) lostbits = 1;
        n |= lostbits;
        if ((n & 0xf) >= 0x8)
        {   n += 0x10;
            if (n >= 0x01000000)
            {   n = n >> 1;
                x++;
            }
        }
        v = (((x - 0x80) & 0xff) << 23) |
            (n & 0x007ffff0);
    }
    SHORT_FLOAT(double d)
    {   if (std::isnan(d))
        {   v = 0x7fc00000;
            return;
        }
        float f = (float)d;
        if (std::isinf(f))
        {   v = 0x7f800000;
            if (d < 0.0) v |= 0x80000000;
            return;
        }
        double lostbits = d - (double)f;
        int i = bit_cast<uint32_t>(f);
        if (lostbits != 0.0) i |= 1;
// The rounding up here could yield an infinity. 
        if ((i & 0xf) > 0x8 || (i & 0x1f) == 0x18) i += 0x10;
         v = i & 0xfffffff0;
        return;
    }
    SHORT_FLOAT(FLOAT_128 d)
    {   if (d.isnan())
        {   v = 0x7fc00000;
            return;
        }
        float f = (float)(double)d;
        if (std::isinf(f))
        {   v = 0x7f800000;
            if (d < LF_C(0.0)) v |= 0x80000000;
            return;
        }
        FLOAT_128 lostbits = d - (FLOAT_128)f;
        int i = bit_cast<uint32_t>(f);
        if (lostbits != LF_C(0.0)) i |= 1;
        if ((i & 0xf) > 0x8 || (i & 0x1f) == 0x18) i += 0x10;
         v = i & 0xfffffff0;
        return;
    }
    SHORT_FLOAT(SHORT_FLOAT const& a)
    {   v = a.v;
    }
// Accessing the representation
    SHORT_FLOAT(uint32_t w, [[maybe_unused]]bool y)
    {   v = w;
    }
    uint32_t rep() const
    {   return v;
    }
// Useful tests etc
    static SHORT_FLOAT SCALE_TO_NORMALISE;
    bool isinf() const
    {   return (exponent()==0xff && mantissa()==0);
    }
    bool isnan() const
    {   return (exponent()==0xff && mantissa()!=0);
    }
    bool isfinite() const
    {   return exponent()!=0xff;
    }
    bool isnormal() const
    {   return exponent()!=0xff && exponent()!=0;
    }
//    bool signbit() const
//    {
//    }
    bool iszero() const
    {   return (v & 0x7fffffff) == 0;
    }
    SHORT_FLOAT ldexp(int x) const
    {   if (iszero()) return *this;
// denormalised numbers are a bit of a pain here. I cope by multiplying by
// a value large enough to turn the value into a normalised one and then I
// can use ldexp "safely". 
        if (exponent() == 0)
        {   SHORT_FLOAT w = operator *(SCALE_TO_NORMALISE);
            return w.ldexp(x-64);
        }
        SHORT_FLOAT r;
        int w = x + exponent();
        r.v = v;
        if (w > 0xff) w = 0xff;
// Using ldexp() might either utterly underflow or it could create a
// denormalised number.
        else if (w < -64)
        {   r.v = 0;
            x = 0;
            return r;
        }        
        else if (w <= 0)
        {   r.setexponent(w + 64);
            return r / SCALE_TO_NORMALISE;
        }
        r.setexponent(w);
        return r;
    }
    SHORT_FLOAT frexp(int& x) const
    {   if (iszero())
        {   x = 0;
            return *this;
        }
        SHORT_FLOAT r = *this;
        if (exponent() == 0)
        {   r = SCALE_TO_NORMALISE*r;
            x = r.exponent() - 0x80 - 64;
            r.setexponent(0x80);
            return r;
        }
        x = exponent() - 0x80;
        r.v = v;
        r.setexponent(0x80);
        return r;
    }
    SHORT_FLOAT modf(SHORT_FLOAT& ipart) const
    {
// If the floating point is large or a NaN or is infinite then I return
// itself as its integer part and zero as the remainder. Also the case of
// 0.0 can be treated this way!
        if (exponent() >= (0x80+20) || iszero())
        {   ipart = *this;
            return SHORT_FLOAT((int32_t)0);
        }
// If the value is < 1.0 its exponent will be < 0x80 and I can return
// zero as the integer part.
        if (exponent() < 0x80)
        {   ipart = SHORT_FLOAT((uint32_t)0);
            return *this;
        }
// Now I have a value in the range 1.0 <= v < 2^20.
        int32_t m = mantissa() >> 4; // sign not yet attached
        if (signbit()) m = -m;
        m >>= 20 - (exponent() - 0x80);
        ipart = (SHORT_FLOAT)m;
        return operator -(ipart);
    }
    SHORT_FLOAT abs() const
    {   SHORT_FLOAT r;
        r.v = v & 0x7fffffff;
        return r;
    }
// Casts
    operator int32_t() const
    {   return (int32_t)operator int128_t();
    }
    operator int64_t() const
    {   return (int64_t)operator int128_t();
    }
    operator int128_t() const
    {   uint128_t r = operator uint128_t();
        if (signbit()) r = -r;
        return (int128_t)r;
    }
    operator uint32_t() const
    {   return (uint32_t)operator uint128_t();
    }
    operator uint64_t() const
    {   return (uint64_t)operator uint128_t();
    }
    operator uint128_t() const
    {   // This will just ignore the sign bit. That is OK because if the
        // number is nagative converting to an unsigned value will be undefined
        // behaviour so I am allowed to do anything.
        uint128_t m = (uint128_t)mantissa();
        int x = exponent() - 0x80 - 20;
        if (x >= 0) return m << x;
        else return m >> (-x);
    }
// A case to beware of here is when the number is denormalised.
    operator double() const
    {   if (iszero()) return signbit() ? -0.0 : 0.0;
        if (exponent() == 0)
        {   SHORT_FLOAT r = operator *(SCALE_TO_NORMALISE);
            double d = r.operator double();
            return std::ldexp(d, -64); 
        }
        double d = (double)mantissa();
        return std::ldexp(d, exponent()-20);
    }
    operator FLOAT_128() const
    {   if (iszero()) return signbit() ? -LF_C(0.0) : LF_C(0.0);
        if (exponent() == 0)
        {   SHORT_FLOAT r = operator *(SCALE_TO_NORMALISE);
            FLOAT_128 d = r.operator FLOAT_128();
            return d.ldexp(-64); 
        }
        FLOAT_128 d = (FLOAT_128)mantissa();
        return d.ldexp(exponent()-20);
    }
// Operators
    SHORT_FLOAT operator+() const
    {   return *this;
    }
    SHORT_FLOAT operator-() const
    {   SHORT_FLOAT r;
        r.v = v ^ 0x80000000;
        return r;
    }
    SHORT_FLOAT operator+(SHORT_FLOAT a) const
    {   return (SHORT_FLOAT)(operator double() + (double)a);
    }
    SHORT_FLOAT operator-(SHORT_FLOAT a) const
    {   return (SHORT_FLOAT)(operator double() - (double)a);
    }
    SHORT_FLOAT operator*(SHORT_FLOAT a) const
    {   return (SHORT_FLOAT)(operator double() * (double)a);
    }
    SHORT_FLOAT fma(SHORT_FLOAT a, SHORT_FLOAT b) const
    {   return (SHORT_FLOAT)(operator double() * (double)a + (double)b);
    }
    SHORT_FLOAT operator/(SHORT_FLOAT a) const
    {   return (SHORT_FLOAT)(operator double() / (double)a);
    }
// Comparisons
    bool operator==(SHORT_FLOAT const& a) const
    {   return operator double() == (double)a;
    }
    bool operator!=(SHORT_FLOAT const& a) const
    {   return operator double() != (double)a;
    }
    bool operator>(SHORT_FLOAT const& a) const
    {   return operator double() > (double)a;
    }
    bool operator<(SHORT_FLOAT const& a) const
    {   return operator double() < (double)a;
    }
    bool operator>=(SHORT_FLOAT const& a) const
    {   return operator double() >= (double)a;
    }
    bool operator<=(SHORT_FLOAT const& a) const
    {   return operator double() <= (double)a;
    }
};

inline SHORT_FLOAT ldexp(SHORT_FLOAT v, int x)
{   return v.ldexp(x);
}

inline SHORT_FLOAT SHORT_FLOAT::SCALE_TO_NORMALISE =
    ((SHORT_FLOAT)1).ldexp(64);

inline SHORT_FLOAT frexp(const SHORT_FLOAT v, int& x)
{   return v.frexp(x);
}

inline SHORT_FLOAT modf(const SHORT_FLOAT v, SHORT_FLOAT& ipart)
{   return v.modf(ipart);
}

inline bool isinf(SHORT_FLOAT v)
{   return v.isinf();
}

inline bool isfinite(SHORT_FLOAT v)
{   return v.isfinite();
}

inline bool isnan(SHORT_FLOAT v)
{   return v.isinf();
}

inline bool isnormal(SHORT_FLOAT v)
{   return v.isnormal();
}

inline bool signbit(SHORT_FLOAT v)
{   return v.signbit();
}

inline bool iszero(SHORT_FLOAT v)
{   return v.iszero();
}


#endif // __header_float128_h

// end of float128.h
