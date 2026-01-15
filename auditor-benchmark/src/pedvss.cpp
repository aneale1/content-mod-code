#include <iostream>
#include <NTL/ZZ.h>
#include <cstdlib>
#include <stdexcept>
#include "pedvss.hpp"
#include "sharingutils.hpp"

void test() {
  NTL::ZZ x(25);
  std::cout << "Here is a number from the NTL: " << x << std::endl;
}

// n must be greater than 2t 
// See Lemma 1 of "Computing Inverse over a Shared Secret Modulus"
bool RunPedVSS(const long unsigned numplayers,
    const NTL::ZZ& L,
    const NTL::ZZ& bound,
    const NTL::ZZ& N,
    const NTL::ZZ& secret,
    const long unsigned t, 
    const NTL::ZZ& G, 
    const NTL::ZZ& H,
    std::vector<NTL::ZZ>&  hf_shares,
    std::vector<NTL::ZZ>&  hhf_shares) {

  NTL::ZZ_p::init(N);

  std::vector<SecretShare_ZZ> shares;
  shares.reserve(numplayers);

  NTL::ZZ hhf_secret = NTL::RandomBnd(bound);

  // step 1
  //NTL::ZZX hf = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZX hf = GenPedVSSPolynomial(L*secret, t, (L*L*N*bound));
  NTL::ZZX hhf = GenPedVSSPolynomial(L*hhf_secret, t,(L*L*N*bound)); 
  //std::vector<NTL::ZZ> hf_shares;
  //std::vector<NTL::ZZ> hhf_shares;
  hf_shares.reserve(numplayers);
  hhf_shares.reserve(numplayers);

  // assign each player a share
  for(long unsigned i = 1; i <= numplayers; ++i)  {
    NTL::ZZ iZZ(i);
    hf_shares.push_back(ZZXeval(hf, iZZ));
    hhf_shares.push_back(ZZXeval(hhf, iZZ));
  }


  std::vector<NTL::ZZ_p> commit;
  commit.reserve(t+1);
  
  for(long unsigned j = 0; j < t+1; ++j) {
    NTL::ZZ_p Gi(NTL::conv<NTL::ZZ_p>(G));
    NTL::ZZ_p Hi(NTL::conv<NTL::ZZ_p>(H));

    if( j == 0) {
      //Gi = NTL::power(Gi, secret);
      //Hi = NTL::power(Hi, hhf_secret);
      Gi = NTL::power(Gi, L*secret);
      Hi = NTL::power(Hi, L*hhf_secret);

    }else {
      NTL::ZZ gbi = NTL::coeff(hf, j);
      NTL::ZZ hbi = NTL::coeff(hhf, j);

      Gi = NTL::power(Gi, gbi);
      Hi = NTL::power(Hi, hbi);
    }

    commit.push_back((Hi*Gi));

  }
  
  // step 2
  std::vector<bool> checked;
  checked.reserve(numplayers);

  for(long unsigned i = 0; i < numplayers; ++i) {
    NTL::ZZ iZZ(i+1);
    checked.push_back(PedVSSCheck(commit, hf_shares[i], hhf_shares[i], iZZ, G, H));
  }

  for(bool b : checked) {
    if(!b) return false;
  }

  return true; 
}


bool PedVSSCheck(const std::vector<NTL::ZZ_p>& commit,
    const  NTL::ZZ& hi,
    const  NTL::ZZ& hhi,
    const NTL::ZZ& i,
    const NTL::ZZ& G,
    const NTL::ZZ& H) {

    NTL::ZZ_p lhs =
        power(NTL::conv<NTL::ZZ_p>(G), hi) *
        power(NTL::conv<NTL::ZZ_p>(H), hhi);

    NTL::ZZ_p rhs(1);
    NTL::ZZ ij(1); 

    for (long unsigned j = 0; j < commit.size(); ++j) {
        rhs *= NTL::power(commit[j], ij);
        ij *= i;
    }

    return lhs == rhs;
}
