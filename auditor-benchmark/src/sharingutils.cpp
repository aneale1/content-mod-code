
#include <NTL/ZZ.h>
#include <NTL/ZZ_p.h>
#include <NTL/ZZX.h>
#include <NTL/vec_ZZ.h>
#include "sharingutils.hpp"
#include <cstdio>


NTL::ZZ GenRSAModulus(long bits) {
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  return p*q;
}


//get random coeff
//use those random coeffs for the polynomial +/- intetgers
//lambda is the constant
NTL::ZZX GenPedVSSPolynomial(NTL::ZZ constant, long unsigned t, NTL::ZZ bound) {
  NTL::ZZX poly;
  poly.SetLength(t+1);
  NTL::SetCoeff(poly, 0, constant);

  //assign each coeff
  for(long unsigned i = 1; i <= t; ++i) {
    NTL::ZZ r = NTL::RandomBnd(bound);
    unsigned long pos = NTL::RandomBits_ulong(1);
    if(!pos) r = -r;
    NTL::SetCoeff(poly, i, r);
  }

  return poly;
}

NTL::ZZX GenPedVSSPolynomial(long unsigned t, NTL::ZZ bound) {
  NTL::ZZX poly;
  poly.SetLength(t+1);

  for(long unsigned i = 0; i <= t; ++i) {
    NTL::ZZ r = NTL::RandomBnd(bound);
    unsigned long pos = NTL::RandomBits_ulong(1);
    if(!pos) r = -r;
    NTL::SetCoeff(poly, i, r);
  }

  return poly;
}

//use horner's method for evaluating a polynomial
NTL::ZZ ZZXeval(const NTL::ZZX& f,const NTL::ZZ& a) {
    NTL::ZZ acc(0);
    for (long i = NTL::deg(f); i >= 0; --i) {
        acc *= a;
        acc += NTL::coeff(f, i);
    }
    return acc;
}


NTL::ZZ GetRandomSquare(const NTL::ZZ& M) {
  NTL::ZZ sq;
  
  do {
    sq = NTL::RandomBnd(M);
  } while(NTL::GCD(M,sq) != 1);

  return (sq * sq);

}


//this finds the secret at f(0) using lagrange interpolation 
NTL::ZZ InterpolateZZXatZero(const std::vector<SecretShare_ZZ>& shares) {

  //we only have to evaluate this polynomial at x = 0
  //this saves us a bit of a work since we don't have to store the polynomial
  //in any custom or exsiting types, we just need the to make sure we calculate
  //the numerator and denominator correctly
  

  // P(x) = \sum^{n}_{j=1}(P_j(x))
  // P_j(x) = y_j * \prod^{n}_{k=1}(\frac{x - x_k}{x_j-x_k})
  //in this case x = 0, so we can do this and calcuate the values directly
  
  std::vector<NTL::ZZ> nums;  
  std::vector<NTL::ZZ> denoms;  


  //calculate P_j
  for(const SecretShare_ZZ& sj: shares) {
    NTL::ZZ num_j(sj.y);
    NTL::ZZ denom_j(1);
    for(const SecretShare_ZZ& sk: shares)  {
      if (&sj == &sk) continue;
        num_j *= (sk.x * -1);
        denom_j *= (sj.x - sk.x);
    }
    nums.push_back(num_j);
    denoms.push_back(denom_j);
  }


  //must do the divide last
  //keep everything in rational form
  //if this was done correctly, we should recover an integer secret
  //despite working over the integers
  
  NTL::ZZ num_acc(0);
  //TODO: optimize this impolementation
  //this isn't effcient since we do O(n^2) multiplications
  //and we repeat a lot of work.
  //However, our n is small (<10) so it shouldn't be terrible
  for(long unsigned i = 0; i < nums.size(); ++i) {
    NTL::ZZ v(nums[i]);
    for(long unsigned j = 0; j < denoms.size(); ++j) {
      if(i == j) continue;
      v *= denoms[j];
    }
    num_acc += v;
  }

  NTL::ZZ denom_acc(1);
  for(const NTL::ZZ& v: denoms) {
    denom_acc *= v;
  }

  NTL::ZZ res = num_acc / denom_acc;

  return res;
}
//================================================================================
// this returns [-M,M] using the NTL's RandBnd
NTL::ZZ RandIntNTL(const NTL::ZZ& M) {
    NTL::ZZ r = NTL::RandomBnd(M);
    unsigned long pos = NTL::RandomBits_ulong(1);
    if(!pos) r = -r;
    return r;
}

//the prove correct algorithm for when 3t < n <= 4t
//Private a,a',b,b',c,c'
//Public M,G,H \in Z_M^*. A=G^aH^a',B=G^bH^b',C=G^cH^c' and F
//Goal: prove that F = ab+ec
void PrCGenD(PublicInfoProveCorrect& pb, PrivateInfoProveCorrect& pr) {
    NTL::ZZ tau = RandIntNTL(pb.M*pb.M);
    pr.tau = tau;
    pb.D = NTL::power(pb.G, (pr.a * pr.b)) * 
                NTL::power(pb.H, tau);
}

//Prover should call this for step 2a)
void PrCGen3M(PrcProverM& pm, const PublicInfoProveCorrect& pb, PrivateInfoProveCorrect& pr) {
  NTL::ZZ bound = NTL::power(pb.M, (long) 6);

  //set the random vals in step 2a
  pr.alpha = RandIntNTL(bound);
  pr.alpha_h = RandIntNTL(bound);
  pr.beta = RandIntNTL(bound);
  pr.beta_h = RandIntNTL(bound);
  pr.gamma_h = RandIntNTL(bound);

  NTL::ZZ_p m1 = NTL::power(pb.G, pr.alpha) * 
               NTL::power(pb.H, pr.alpha_h); 
  
  NTL::ZZ_p m2 = NTL::power(pb.G, pr.beta) * 
               NTL::power(pb.H, pr.beta_h); 

  NTL::ZZ_p m3 = NTL::power(pb.B, pr.alpha) * 
               NTL::power(pb.H, pr.gamma_h); 

  pm.m1 = m1;
  pm.m2 = m2;
  pm.m3 = m3;
}

//step 2b) is trivial, this step 2c)
//returns x, x_h, z, y, y_h as integers
void PrCPanswers(PrcProverAnswer& pa, const NTL::ZZ& d,
    const PublicInfoProveCorrect& pb, PrivateInfoProveCorrect& pr) {
  pa.x = pr.alpha + (d*pr.a);
  pa.x_h = pr.alpha_h + (d*pr.a_h);
  pa.z = pr.gamma_h + (d*(pr.tau - (pr.b_h * pr.a)));
  pa.y = pr.beta + (d*pr.b);
  pa.y_h = pr.beta_h + (d*pr.b_h);
}

//verifier checks
bool PrCVerifyCheck(const NTL::ZZ& d, const PrcProverM& pm,
    const PrcProverAnswer& pa, PublicInfoProveCorrect& pb) {
  bool m1;
  bool m2;
  bool m3;

  //check condition M1
  NTL::ZZ_p m1_lhs = NTL::power(pb.G, pa.x) * NTL::power(pb.H, pa.x_h);
  NTL::ZZ_p m1_rhs = pm.m1 * NTL::power(pb.A, d);
  m1 = m1_lhs == m1_rhs;
  
  //check condition M2
  NTL::ZZ_p m2_lhs = NTL::power(pb.B, pa.x) * NTL::power(pb.H, pa.z);
  NTL::ZZ_p m2_rhs = pm.m3 * NTL::power(pb.D, d);
  m2 = m2_lhs == m2_rhs;

  //check condition M3
  NTL::ZZ_p m3_lhs = NTL::power(pb.G, pa.y) * NTL::power(pb.H, pa.y_h);
  NTL::ZZ_p m3_rhs = pm.m2 * NTL::power(pb.B, d);
  m3 = m3_lhs == m3_rhs;

  return (m1 && m2 && m3);
}

// figure out a generator:
// https://cacr.uwaterloo.ca/hac/about/chap4.pdf pg 163
// find a generator mod N, and then square it.
// a number is a generator if it is co
// Phi(N)/2 = p' * q' * 2 so we have the prime factorization
NTL::ZZ_p ChooseQRGenerator(NTL::ZZ &N, NTL::ZZ &QRorder, NTL::ZZ &pprime, NTL::ZZ &qprime) {
  // ZZ_p::init(N);
  NTL::ZZ_pPush push(QRorder);
  NTL::ZZ_p a, b;

  int testcount = 1;
  while (testcount > 0) {
    testcount = 0;
    a = NTL::random_ZZ_p();

    NTL::ZZ test1 = QRorder / pprime;
    NTL::ZZ test2 = QRorder / qprime;
    NTL::ZZ test3 = QRorder / 2;

    NTL::power(b, a, test1);
    if (b == NTL::ZZ_p(1)) {
      testcount++;
    }
    NTL::power(b, a, test2);
    if (b == NTL::ZZ_p(1)) {
      testcount++;
    }
    NTL::power(b, a, test3);
    if (b == NTL::ZZ_p(1)) {
      testcount++;
    }
  }

  return a;
}


