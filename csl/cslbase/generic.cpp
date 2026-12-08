// generic.cpp                                  Copyright (C) 2026 Codemist

// $Id$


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

// This is for any extra out-of-line code I need as part of the scheme
// that dispatches on and handles numbers of many sorts.

#include "headers.h"

namespace CSL_LISP
{
using namespace arithlib_implementation;


LispObject gPlus::RR(LispObject p1, LispObject q1,
                     LispObject p2, LispObject q2)
{
// p1/q1 + p2/q2 will have denominator (q1*q2)/g where g = gcd(q1,q2) and
// numerator (p1*(q2/g) - p2*(q1/g) but reduced to lowest terms.
    LispObject g = G<gGcdn>(q1, q2);
    LispObject q1a = G<gQuotient>(q1, g);
    LispObject q2a = G<gQuotient>(q2, g);
    LispObject p = G<gDifference>(G<gTimes>(p1, q2a), G<gTimes>(p2, q1a));
    LispObject q = G<gTimes>(q1, q2a);
    g = G<gGcdn>(p, q);
    return make_ratio(G<gQuotient>(p, g), G<gQuotient>(q, g));
}

LispObject gDifference::RR(LispObject p1, LispObject q1,
                           LispObject p2, LispObject q2)
{
// p1/q1 + p2/q2 will have denominator (q1*q2)/g where g = gcd(q1,q2) and
// numerator (p1*(q2/g) + p2*(q1/g) but reduced to lowest terms.
    LispObject g = G<gGcdn>(q1, q2);
    LispObject q1a = G<gQuotient>(q1, g);
    LispObject q2a = G<gQuotient>(q2, g);
    LispObject p = G<gPlus>(G<gTimes>(p1, q2a), G<gTimes>(p2, q1a));
    LispObject q = G<gTimes>(q1, q2a);
    g = G<gGcdn>(p, q);
    return make_ratio(G<gQuotient>(p, g), G<gQuotient>(q, g));
}


LispObject gTimes::RR(LispObject p1, LispObject q1,
                      LispObject p2, LispObject q2)
{
// (p1/q1) * (p2/q2) => ((p1/g1)*(p2/g2)) / ((q1/g2)*(q2/g1))
// where g1=gcd(p1,q2) and g2=gcd(p2,q1)
    LispObject g1 = G<gGcdn>(p1, q2);
    LispObject g2 = G<gGcdn>(p2, q1);
    LispObject p = G<gTimes>(G<gQuotient>(p1, g1),
                             G<gQuotient>(p2, g2));
    LispObject q = G<gTimes>(G<gQuotient>(q1, g2),
                             G<gQuotient>(q2, g1));
    return make_ratio(p, q);
}

LispObject gExpt::RR(LispObject p1, LispObject q1,
                     LispObject p2, LispObject q2)
{   aerror("rational exponentiation not implemented yet");
}

LispObject gExpt::CC(LispObject r1, LispObject i1,
                     LispObject r2, LispObject i2)
{   aerror("complex exponentiation not implemented yet");
}

LispObject gQuotient::RR(LispObject p1, LispObject q1,
                         LispObject p2, LispObject q2)
{   if (G<gMinusp>(p2))
        return gTimes::RR(p1, q1, G<gMinus>(q2), G<gMinus>(p2));
    else return gTimes::RR(p1, q1, q2, p2);
}

LispObject gQuotient::CC(LispObject r1, LispObject i1,
                         LispObject r2, LispObject i2)
{
// (a+ib)/(c+id) can be calculated by multiplying numerator and
// denominator by (c-id) to get
//    ((a+ib)*(c-id)) / (c^2+d^2)
// Note that as for complex multiplication the numerator should be
// calculated using fused-multiply-add in floating point cases. Also
// if c or d are rather extreme values c^2+d^2 or the numerator may
// underfow or overflow prematurely, so a proper implementation
// will scale values early on.
// Also the code that dispatches will tend to pass values with
// zero imaginary part, so I deal with that specially here.
    if (G<gZerop>(i2))
        return make_complex(G<gQuotient>(r1, r2), G<gQuotient>(i1, r2));
    LispObject p = gTimes::CC(r1, i1, r2, G<gMinus>(i2));
    LispObject q = G<gPlus>(G<gTimes>(r1, r2), G<gTimes>(i1, i2));
    return make_complex(G<gQuotient>(real_part(p), q),
                        G<gQuotient>(imag_part(p), q));
}

LispObject gDivide::RR(LispObject p1, LispObject q1,
                       LispObject p2, LispObject q2)
{   if (G<gMinusp>(p2))
        return cons(gTimes::RR(p1, q1, G<gMinus>(q2), G<gMinus>(p2)),
                    fixnum_of_int(0));
    else return cons(gTimes::RR(p1, q1, q2, p2),
                     fixnum_of_int(0));
}

LispObject gDivide::CC(LispObject r1, LispObject i1,
                       LispObject r2, LispObject i2)
{   if (G<gZerop>(i2))
        return cons(make_complex(G<gQuotient>(r1, r2), G<gQuotient>(i1, r2)),
                    fixnum_of_int(0));
    LispObject p = gTimes::CC(r1, i1, r2, G<gMinus>(i2));
    LispObject q = G<gPlus>(G<gTimes>(r1, r2), G<gTimes>(i1, i2));
    return cons(make_complex(G<gQuotient>(real_part(p), q),
                        G<gQuotient>(imag_part(p), q)),
                fixnum_of_int(0));
}

LispObject gCLQuotient::RR(LispObject p1, LispObject q1,
                           LispObject p2, LispObject q2)
{   if (G<gMinusp>(p2))
        return gTimes::RR(p1, q1, G<gMinus>(q2), G<gMinus>(p2));
    else return gTimes::RR(p1, q1, q2, p2);
}

LispObject gCLQuotient::CC(LispObject r1, LispObject i1,
                           LispObject r2, LispObject i2)
{
    if (G<gZerop>(i2))
        return make_complex(G<gQuotient>(r1, r2), G<gQuotient>(i1, r2));
    LispObject p = gTimes::CC(r1, i1, r2, G<gMinus>(i2));
    LispObject q = G<gPlus>(G<gTimes>(r1, r2), G<gTimes>(i1, i2));
    return make_complex(G<gQuotient>(real_part(p), q),
                        G<gQuotient>(imag_part(p), q));
}

LispObject gRemainder::RR(LispObject p1, LispObject q1,
                                 LispObject p2, LispObject q2)
{   return fixnum_of_int(0);
}

LispObject gRemainder::CC(LispObject r1, LispObject i1,
                                 LispObject r2, LispObject i2)
{   return fixnum_of_int(0);
}

// Conversions between integers and floats are messy in both directions.
// I will first consider turning integers and rationals into floats with
// a choice between floor, round, truncate or ceiling.
//
// If the absolute value of a double is >= 2^53 then it denotes an
// exact integer so all the rounding modes are equivalent. If the
// absolute value is smaller then it is going to be safe to convert the
// float to an int64_t value. and indeed to a value that can be returned
// as a CSL fixnum.

//enum rounding_mode
//{   FIX_TRUNCATE,
//    FIX_ROUND,
//    FIX_FLOOR,
//    FIX_CEILING
//};
    

LispObject fix_double(double d, int round_mode=FIX_TRUNCATE)
{   if (d < 0x1.0p53 && d > -0x1.0p53)
    {   // Here I will be able to turn into a 64-bit integer safely.
        double d1, frac;
        int64_t i = 0;
        switch (round_mode)
        {
        case FIX_FLOOR:
            d1 = std::floor(d);
            i = d1;
            frac = d - d1;
            break;
        case FIX_ROUND:
            d1 = std:: round(d);
            i = d1;
// std::round() rounds half-way cases away from zero. Here I want half way
// cases to round to even.
            frac = d - d1;
            if (frac == -0.5 && (i & 1) != 0)
            {   i--;
                frac = 0.5;
            }
            if (frac == 0.5 && (i & 1) != 0)
            {   i++;
                frac = -0.5;
            }
            break;
        case FIX_TRUNCATE:
            d1 = std::trunc(d);
            i = d1;
            frac = d - d1;
            break;
        case FIX_CEILING:
            d = std::ceil(d);
            i = d1;
            frac = d - d1;
            break;
        }
        return fixnum_of_int(i);
    }
    else
    {   // Here the value will be precisely an integer.
        int x;
        d = std::frexp(d, &x);
        d = ldexp(d, 53);
        LispObject i = fixnum_of_int((int64_t)d);
        return gLeftShift::II(i, fixnum_of_int(x-53));
    }
}





LispObject gCeiling::RR(LispObject p1, LispObject q1,
                        LispObject p2, LispObject q2)
{   aerror("rational directed rounding not implemented yet");
}

LispObject gCeiling::CC(LispObject r1, LispObject i1,
                        LispObject r2, LispObject i2)
{   aerror("complex argument for ceiling");
}

LispObject gFceiling::RR(LispObject p1, LispObject q1,
                         LispObject p2, LispObject q2)
{   aerror("rational directed rounding not implemented yet");
}

LispObject gFceiling::CC(LispObject r1, LispObject i1,
                         LispObject r2, LispObject i2)
{   aerror("comple argument for fceiling");
}

LispObject gFfloor::RR(LispObject p1, LispObject q1,
                                 LispObject p2, LispObject q2)
{   aerror("rational directed rounding not implemented yet");
}

LispObject gFfloor::CC(LispObject r1, LispObject i1,
                       LispObject r2, LispObject i2)
{   aerror("complex argument for ffloor");
}

LispObject gFloor::RR(LispObject p1, LispObject q1,
                      LispObject p2, LispObject q2)
{   aerror("rational directed rounding not implemented yet");
}

LispObject gFloor::CC(LispObject r1, LispObject i1,
                      LispObject r2, LispObject i2)
{   aerror("comple argument for floor");
}

LispObject gFtruncate::RR(LispObject p1, LispObject q1,
                          LispObject p2, LispObject q2)
{   aerror("rational directed rounding not implemented yet");
}

LispObject gFtruncate::CC(LispObject r1, LispObject i1,
                          LispObject r2, LispObject i2)
{   aerror("comple argument for ftruncate");
}

LispObject gTruncate::RR(LispObject p1, LispObject q1,
                         LispObject p2, LispObject q2)
{   aerror("rational directed rounding not implemented yet");
}

LispObject gTruncate::CC(LispObject r1, LispObject i1,
                         LispObject r2, LispObject i2)
{   aerror("complex argument for truncate");
}

// The next two functions map floating point values onto either
// integers or rationals in an exact way. It must only be used if d
// is finite.

LispObject exact(double d)
{   if (d == 0.0) return fixnum_of_int(0);
    int x = 0;
    d = std::frexp(d, &x);
    d = ldexp(x, 53);
    x -= 53;
    int64_t i = (int64_t)d;
    while (i%2 == 0)
    {   i = i/2;
        x++;
    }
    LispObject p = fixnum_of_int(i);
    if (x == 0) return i;
    else if (x > 0) return gLeftShift::II(p, fixnum_of_int(i));
    else return make_ratio(p, gLeftShift::II(fixnum_of_int(1),
                                             fixnum_of_int(-x)));
}

LispObject exact(FLOAT_128 d)
{   if (d == LF_C(0.0)) return fixnum_of_int(0);
    int x = 0;
    d = frexp(d, x);
    d = ldexp(x, 113);
    x -= 53;
    int128_t i = (int128_t)d;
    while (i%2 == 0)
    {   i = i/2;
        x++;
    }
    LispObject p = make_lisp_integer128(i);
    if (x == 0) return i;
    else if (x > 0) return G<gLeftShift>(p, fixnum_of_int(i));
    else return make_ratio(p, gLeftShift::II(fixnum_of_int(1),
                                             fixnum_of_int(-x)));
}

// Converting from bignums with careful directed
// rounding is a bit jolly. Here are some helper functions..

// Given a bignum this with representation {d0, d1, ... dn} where n is the
// most significan digit and is signed, this wil return in r the value of
// (d_n<<64) | d_{n-1}) and return the value (n-2). So the original
// integer has value about result*2^(64*x). An extreme case is when the
// high words is all zero but in that case it is certain that the lower
// word will have a 1 as its top bit. So we know that there are (at least)
// 64 significant bits present.
// The input may only be a positive bignum.
 
int topTwoWords(LispObject a, uint128_t& r)
{   uint64_t* p = arithlib_bignum(a);
    int n = numberSize(p) - 1;
    if (n == 0)
    {   r = (uint128_t)p[0];
        return 0;
    }
    r = ((uint128_t)p[n])<<64 | p[n-1];
    return n - 1;
}

// Much the same but returning 192 bits so that there are at least 128
// significant bits.

int topThreeWords(LispObject a, uint64_t& hi, uint64_t& mid, uint64_t& lo)
{   uint64_t* p = arithlib_bignum(a);
    int n = numberSize(p) - 1;
    if (n == 0)
    {   lo = (uint64_t)p[0];
        mid = hi = 0;
        return 0;
    }
    if (n == 1)
    {   lo = (uint64_t)p[0];
        mid = (uint64_t)p[1];
        hi = 0;
        return 0;
    }
    lo = (uint64_t)p[n-2];
    mid = (uint64_t)p[n-1];
    hi = (uint64_t)p[n];
    return n - 2;
}

} // end of namespace


// end of generic.cpp

