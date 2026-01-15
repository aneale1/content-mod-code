#ifndef INC_SHAREUTILS
#define INC_SHAREUTILS
#include <NTL/ZZ.h>
#include <NTL/ZZ_p.h>
#include <vector>
#include <NTL/ZZX.h>

struct SecretShare_ZZ{
  NTL::ZZ x;
  NTL::ZZ y;
};

//2-D array of NTL::ZZ
//each player shares its polynomial with each palyer
//so there will be an n x n matix for each player
//They will the accumulat their sum
struct Player {
  NTL::ZZ id;
  //PedVSS secrets;
  NTL::ZZ lambda_i;
  NTL::ZZ r_i;

  //storing and combining shares
  //std::vector<std::vector<NTL::ZZ>> gpoly;
  //std::vector<std::vector<NTL::ZZ>> ghatpoly;
  //std::vector<std::vector<NTL::ZZ>> hpoly;
  //std::vector<std::vector<NTL::ZZ>> hhatpoly;
  //std::vector<std::vector<NTL::ZZ>> ppoly;
  //std::vector<std::vector<NTL::ZZ>> phatpoly;

  //these will be the shares
  NTL::ZZ gi;
  NTL::ZZ g_hi;
  NTL::ZZ hi;
  NTL::ZZ h_hi;
  NTL::ZZ pi;
  NTL::ZZ p_hi;

  NTL::ZZ fi;
  NTL::ZZ f_hi;

  //NTL::ZZ Fj;

  NTL::ZZ di;
};

//public input for Prove-Correct
struct PublicInfoProveCorrect{
  NTL::ZZ e;
  NTL::ZZ_p G;
  NTL::ZZ_p H;
  NTL::ZZ M;
  NTL::ZZ F;
  NTL::ZZ_p A;
  NTL::ZZ_p B;
  NTL::ZZ_p C;
  NTL::ZZ_p D;
};

//private input for Prove-Correct
struct PrivateInfoProveCorrect{
  NTL::ZZ a;
  NTL::ZZ a_h;
  NTL::ZZ b;
  NTL::ZZ b_h;
  NTL::ZZ c;
  NTL::ZZ c_h;

  NTL::ZZ tau;

  NTL::ZZ alpha;
  NTL::ZZ alpha_h;
  NTL::ZZ beta;
  NTL::ZZ beta_h;
  NTL::ZZ gamma_h;
};

struct PrcProverAnswer {
  NTL::ZZ x;
  NTL::ZZ x_h;
  NTL::ZZ z;
  NTL::ZZ y_h;
  NTL::ZZ y;
};

struct PrcProverM {
  NTL::ZZ_p m1;
  NTL::ZZ_p m2;
  NTL::ZZ_p m3;
};

//bits detemines the number of bits in the modulus
//the result is the product of two safe primes
NTL::ZZ GenRSAModulus(long bits);

//polynomial over the integers
NTL::ZZX GenPedVSSPolynomial(NTL::ZZ constant, long unsigned t, NTL::ZZ bound);
NTL::ZZX GenPedVSSPolynomial(long unsigned t, NTL::ZZ bound);

//make my own ZZX eval
NTL::ZZ ZZXeval(const NTL::ZZX &f,const NTL::ZZ &a);


NTL::ZZ InterpolateZZXatZero(const std::vector<SecretShare_ZZ>& shares);

//get a random square from Z*m
NTL::ZZ GetRandomSquare(const NTL::ZZ& M);

NTL::ZZ RandIntNTL(const NTL::ZZ& M);

void PrCGenD(PublicInfoProveCorrect& pb, PrivateInfoProveCorrect& pr);

void PrCGen3M(PrcProverM& pm, const PublicInfoProveCorrect& pb, PrivateInfoProveCorrect& pr);

void PrCPanswers(PrcProverAnswer& pa, const NTL::ZZ& d,const PublicInfoProveCorrect& pb, PrivateInfoProveCorrect& pr);

bool PrCVerifyCheck(const NTL::ZZ& d, const PrcProverM& pm, const PrcProverAnswer& pa, PublicInfoProveCorrect& pb);

NTL::ZZ_p ChooseQRGenerator(NTL::ZZ &N, NTL::ZZ &QRorder, NTL::ZZ &pprime, NTL::ZZ &qprime);

#endif
