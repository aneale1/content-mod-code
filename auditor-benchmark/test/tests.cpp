#include <catch2/catch_all.hpp>
#include <cstdint>
#include <NTL/ZZX.h>
#include "pedvss.hpp"
#include "sharingutils.hpp"
#include <chrono>

TEST_CASE("this is a test of test", "[setup]") {
  REQUIRE(true == true);
}


TEST_CASE("random polynomial setup 3-players", "[pedvss-math]") {
  long unsigned t = 3;
  NTL::ZZ lambda(42);
  NTL::ZZ bound(1000);
  NTL::ZZX f = GenPedVSSPolynomial(lambda, t, bound);
  //this line below does not work
  NTL::ZZ_p::init(NTL::ZZ((long)1000));
  NTL::ZZ_p test = NTL::eval(NTL::conv<NTL::ZZ_pX>(f), NTL::ZZ_p((long)7));
  REQUIRE(lambda == NTL::ConstTerm(f));
}

TEST_CASE("ZZX eval test", "[pedvss-math]") {

  NTL::ZZX f;
  f.SetLength((long) 3);
  NTL::SetCoeff(f, (long) 0, (long) 5);
  NTL::SetCoeff(f, (long) 1, (long) 3);
  NTL::SetCoeff(f, (long) 2, (long) 4);
  
  NTL::ZZ x((long) 11);

 //this is a sanity check for 4x^2 + 3x + 5
  NTL::ZZ exp(long(522));
  REQUIRE(exp == ZZXeval(f, x));
}


TEST_CASE("PedVSSCheck", "[pedvss-math]") {
  NTL::SetSeed(NTL::ZZ(42));
  long unsigned numplayers = 5;
  NTL::ZZ bound(long(1000));
NTL::ZZ N = GenRSAModulus(2048);
  NTL::ZZ secret((long) 42);
  long unsigned t = 2;
  NTL::ZZ G = GetRandomSquare(N);
  NTL::ZZ H = GetRandomSquare(N);

  //make sure that they are different
  while(G == H) {
    H = GetRandomSquare(N);
  }

  NTL::ZZ_p::init(N);

  std::vector<SecretShare_ZZ> shares;
  shares.reserve(numplayers);
  NTL::ZZ hhf_secret = NTL::RandomBnd(bound);

  // step 1
  NTL::ZZX hf = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZX hhf = GenPedVSSPolynomial(hhf_secret, t, bound); 
  std::vector<NTL::ZZ> hf_shares;
  std::vector<NTL::ZZ> hhf_shares;
  hf_shares.reserve(numplayers);
  hhf_shares.reserve(numplayers);

  // assign each player a share
  for(long unsigned i = 1; i <= numplayers; ++i)  {
    NTL::ZZ iZZ(i);
    hf_shares.push_back(ZZXeval(hf, iZZ));
    hhf_shares.push_back(ZZXeval(hhf, iZZ));
  }

  //make secret shares
  std::vector<SecretShare_ZZ> hf_check_shares;
  std::vector<SecretShare_ZZ> hhf_check_shares;

  for(long unsigned ii = 0; ii < hf_shares.size(); ++ii ) {
    hf_check_shares.push_back(SecretShare_ZZ{NTL::ZZ(ii+1), hf_shares[ii]});
    hhf_check_shares.push_back(SecretShare_ZZ{NTL::ZZ(ii+1), hhf_shares[ii]});
  }

  NTL::ZZ secret_test = InterpolateZZXatZero(hf_check_shares);
  NTL::ZZ hh_secret_test = InterpolateZZXatZero(hhf_check_shares);

  REQUIRE(secret == secret_test);
  REQUIRE(hhf_secret == hh_secret_test);

  std::vector<NTL::ZZ_p> commit;
  commit.reserve(t+1);
  
// for(long unsigned j = 0; j <= t; ++j) {
//    NTL::ZZ_p Gi(NTL::conv<NTL::ZZ_p>(G));
//    NTL::ZZ_p Hi(NTL::conv<NTL::ZZ_p>(H));
//
//    if( j == 0) {
//      Gi = NTL::power(Gi, secret);
//      Hi = NTL::power(Hi, hhf_secret);
//
//    }else {
//      NTL::ZZ gbi = NTL::coeff(hf, j);
//      NTL::ZZ hbi = NTL::coeff(hhf, j);
//
//      Gi = NTL::power(Gi, gbi);
//      Hi = NTL::power(Hi, hbi);
//    }

  for (long unsigned j = 0; j <= t; ++j) {
      NTL::ZZ_p Gi = power(NTL::conv<NTL::ZZ_p>(G),NTL::coeff(hf, j));
      NTL::ZZ_p Hi = power(NTL::conv<NTL::ZZ_p>(H),NTL::coeff(hhf, j));
      commit.push_back(Gi * Hi);
  }
  
  // step 2
  
  //check player 2 and player 2 only
  for(long unsigned i = 0; i < hf_shares.size(); ++i) {

   
    NTL::ZZ_p lhs =
        power(NTL::conv<NTL::ZZ_p>(G), hf_shares[i]) *
        power(NTL::conv<NTL::ZZ_p>(H), hhf_shares[i]);

    NTL::ZZ_p rhs(1);
    NTL::ZZ ij(1); 

    for (long unsigned j = 0; j < commit.size(); ++j) {
        rhs *= NTL::power(commit[j], ij);
        ij *= (i+1);
    }

    REQUIRE(lhs == rhs); 
  }
  //NTL::ZZ_p lhs =
  //    power(NTL::conv<NTL::ZZ_p>(G), hf_shares[1]) *
  //    power(NTL::conv<NTL::ZZ_p>(H), hhf_shares[1]);

  //NTL::ZZ_p rhs(1);
  //NTL::ZZ ij(1); 

  //for (long unsigned j = 0; j < commit.size(); ++j) {
  //    rhs *= NTL::power(commit[j], ij);
  //    ij *= 2;
  //}

  //REQUIRE(lhs == rhs); 
}

TEST_CASE("PedVSS", "[pedvss-math]") {
  //set some initial conditions
  //while the values are random, I don't want them to change in the test

  NTL::SetSeed(NTL::ZZ(42));
  long unsigned numplayers = 5;
  NTL::ZZ bound(long(1000));
  NTL::ZZ N = GenRSAModulus(2048);
  NTL::ZZ secret((long) 42);
  long unsigned t = 2;
  NTL::ZZ G = GetRandomSquare(N);
  NTL::ZZ H = GetRandomSquare(N);

  //make sure that they are different
  while(G == H) {
    H = GetRandomSquare(N);
  }

  std::vector<NTL::ZZ>  hf_shares;
  std::vector<NTL::ZZ>  hhf_shares;
  REQUIRE(RunPedVSS(numplayers, NTL::ZZ((long) 120), bound, N, secret, t, G, H, hf_shares, hhf_shares));

}

TEST_CASE("InterpolateZZXatZero test", "[pedvss-math]") {
    //each player does 3 rounds of perseron vss
    // Define quadratic: f(x) = 3x^2 + 2x + 7
    NTL::ZZ a((long) 3);
    NTL::ZZ b((long) 2);
    NTL::ZZ c((long) 7);

    // Choose 3 points for shares
    std::vector<SecretShare_ZZ> shares;
    for(long i = 1; i <= 3; ++i) {
        SecretShare_ZZ s;
        s.x = i;
        s.y = a*i*i + b*i + c;  // f(x)
        shares.push_back(s);
    }

    NTL::ZZ secret = InterpolateZZXatZero(shares);
    NTL::ZZ exp((long) 7);
    REQUIRE(exp == secret);
}

TEST_CASE("Robust Protocol Setup with Prove-Correct Benchmark n=7,", "[moreplayers][benchmark]") {
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 2;
  long unsigned n  = 7;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::power2_ZZ(1257787) - 1;
  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
  BENCHMARK("Prove-Correct Benchmark for |e|=1e6 and n=7") {
    // this value would normally be Fj, but the paper give us only a simplified version of the protocol
    // without the p(i) added at the end
 
    for(long unsigned j=0; j < n; ++j) {
      NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
      NTL::ZZ_p A;
      NTL::ZZ_p B;

      PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
      PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
      PrcProverAnswer pa;
      PrcProverM pm;
      pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
      pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
      pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

      //step 1
      PrCGenD(pb, pr);
      //
      ////step 2a)
      PrCGen3M(pm, pb, pr);

      ////step 2b)
      NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
      ////setp 2d)
      PrCPanswers(pa, Prc_d, pb, pr);

      ////step 2d)
      bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);
    }
  };

  //================================================================================
  //End Verification
  //================================================================================
}

TEST_CASE("Robust Protocol with Prove-Correct  n=7, t=2, |N|=2048, |e|=1e6,", "[moreplayers][Integration]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = pp*qq;
  //phi = phi/4;
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 2;
  long unsigned n  = 7;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::power2_ZZ(1257787) - 1;
  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  //================================================================================
  //Set up Players' private input
  //================================================================================

  //This is done explicitly so that I can debug each individual player
  //std::vector<Player*> players;
  //Player p1;
  //p1.id = NTL::ZZ(1);

  //Player p2;
  //p2.id = NTL::ZZ(2);

  //Player p3;
  //p3.id = NTL::ZZ(3);

  //Player p4;
  //p4.id = NTL::ZZ(4);

  //raw pointers so that I can iterate over the players a little easier
  //std::vector<Player*> players;
  //players.push_back(&p1);
  //players.push_back(&p2);
  //players.push_back(&p3);
  //players.push_back(&p4);

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  //REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Robust Protocol with Prove-Correct  n=4, t=1, |N|=2048, |e|=1e6,", "[Integration]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = pp*qq;
  //phi = phi/4;
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 1;
  long unsigned n  = 4;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::power2_ZZ(1257787) - 1;
  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  //================================================================================
  //Set up Players' private input
  //================================================================================

  //This is done explicitly so that I can debug each individual player
  //std::vector<Player*> players;
  //Player p1;
  //p1.id = NTL::ZZ(1);

  //Player p2;
  //p2.id = NTL::ZZ(2);

  //Player p3;
  //p3.id = NTL::ZZ(3);

  //Player p4;
  //p4.id = NTL::ZZ(4);

  //raw pointers so that I can iterate over the players a little easier
  //std::vector<Player*> players;
  //players.push_back(&p1);
  //players.push_back(&p2);
  //players.push_back(&p3);
  //players.push_back(&p4);

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  //REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Robust Protocol with Prove-Correct 2^20 element blocklist with 200bit elements n=4, t=1, |N|=2048 ", "[plot]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 1;
  long unsigned n  = 4;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 1048576; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  //================================================================================
  //Set up Players' private input
  //================================================================================

  //This is done explicitly so that I can debug each individual player
  //std::vector<Player*> players;
  //Player p1;
  //p1.id = NTL::ZZ(1);

  //Player p2;
  //p2.id = NTL::ZZ(2);

  //Player p3;
  //p3.id = NTL::ZZ(3);

  //Player p4;
  //p4.id = NTL::ZZ(4);

  //raw pointers so that I can iterate over the players a little easier
  //std::vector<Player*> players;
  //players.push_back(&p1);
  //players.push_back(&p2);
  //players.push_back(&p3);
  //players.push_back(&p4);

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Robust Protocol with Prove-Correct 2^20 element blocklist with 200bit elements n=7, t=2, |N|=2048 ", "[plot][2]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 2;
  long unsigned n  = 7;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 1048576; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  //================================================================================
  //Set up Players' private input
  //================================================================================

  //This is done explicitly so that I can debug each individual player
  //std::vector<Player*> players;
  //Player p1;
  //p1.id = NTL::ZZ(1);

  //Player p2;
  //p2.id = NTL::ZZ(2);

  //Player p3;
  //p3.id = NTL::ZZ(3);

  //Player p4;
  //p4.id = NTL::ZZ(4);

  //raw pointers so that I can iterate over the players a little easier
  //std::vector<Player*> players;
  //players.push_back(&p1);
  //players.push_back(&p2);
  //players.push_back(&p3);
  //players.push_back(&p4);

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Robust Protocol with Prove-Correct 2^20 element blocklist with 200bit elements n=10, t=3, |N|=2048 ", "[plot][3]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 3;
  long unsigned n  = 10;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 1048576; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  //================================================================================
  //Set up Players' private input
  //================================================================================

  //This is done explicitly so that I can debug each individual player
  //std::vector<Player*> players;
  //Player p1;
  //p1.id = NTL::ZZ(1);

  //Player p2;
  //p2.id = NTL::ZZ(2);

  //Player p3;
  //p3.id = NTL::ZZ(3);

  //Player p4;
  //p4.id = NTL::ZZ(4);

  //raw pointers so that I can iterate over the players a little easier
  //std::vector<Player*> players;
  //players.push_back(&p1);
  //players.push_back(&p2);
  //players.push_back(&p3);
  //players.push_back(&p4);

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Robust Protocol with Prove-Correct 2^19 element blocklist with 200bit elements n=4, t=1, |N|=2048 ", "[plot]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 1;
  long unsigned n  = 4;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 524288; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  //================================================================================
  //Set up Players' private input
  //================================================================================

  //This is done explicitly so that I can debug each individual player
  //std::vector<Player*> players;
  //Player p1;
  //p1.id = NTL::ZZ(1);

  //Player p2;
  //p2.id = NTL::ZZ(2);

  //Player p3;
  //p3.id = NTL::ZZ(3);

  //Player p4;
  //p4.id = NTL::ZZ(4);

  //raw pointers so that I can iterate over the players a little easier
  //std::vector<Player*> players;
  //players.push_back(&p1);
  //players.push_back(&p2);
  //players.push_back(&p3);
  //players.push_back(&p4);

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Robust Protocol with Prove-Correct 2^19 element blocklist with 200bit elements n=7, t=2, |N|=2048 ", "[plot][2]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 2;
  long unsigned n  = 7;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 524288; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  //================================================================================
  //Set up Players' private input
  //================================================================================

  //This is done explicitly so that I can debug each individual player
  //std::vector<Player*> players;
  //Player p1;
  //p1.id = NTL::ZZ(1);

  //Player p2;
  //p2.id = NTL::ZZ(2);

  //Player p3;
  //p3.id = NTL::ZZ(3);

  //Player p4;
  //p4.id = NTL::ZZ(4);

  //raw pointers so that I can iterate over the players a little easier
  //std::vector<Player*> players;
  //players.push_back(&p1);
  //players.push_back(&p2);
  //players.push_back(&p3);
  //players.push_back(&p4);

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Robust Protocol with Prove-Correct 2^19 element blocklist with 200bit elements n=10, t=3, |N|=2048 ", "[plot][3]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 3;
  long unsigned n  = 10;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 524288; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  //================================================================================
  //Set up Players' private input
  //================================================================================

  //This is done explicitly so that I can debug each individual player
  //std::vector<Player*> players;
  //Player p1;
  //p1.id = NTL::ZZ(1);

  //Player p2;
  //p2.id = NTL::ZZ(2);

  //Player p3;
  //p3.id = NTL::ZZ(3);

  //Player p4;
  //p4.id = NTL::ZZ(4);

  //raw pointers so that I can iterate over the players a little easier
  //std::vector<Player*> players;
  //players.push_back(&p1);
  //players.push_back(&p2);
  //players.push_back(&p3);
  //players.push_back(&p4);

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Robust Protocol with Prove-Correct 2^18 element blocklist with 200bit elements n=4, t=1, |N|=2048 ", "[plot]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 1;
  long unsigned n  = 4;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 262144; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  //================================================================================
  //Set up Players' private input
  //================================================================================

  //This is done explicitly so that I can debug each individual player
  //std::vector<Player*> players;
  //Player p1;
  //p1.id = NTL::ZZ(1);

  //Player p2;
  //p2.id = NTL::ZZ(2);

  //Player p3;
  //p3.id = NTL::ZZ(3);

  //Player p4;
  //p4.id = NTL::ZZ(4);

  //raw pointers so that I can iterate over the players a little easier
  //std::vector<Player*> players;
  //players.push_back(&p1);
  //players.push_back(&p2);
  //players.push_back(&p3);
  //players.push_back(&p4);

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Robust Protocol with Prove-Correct 2^18 element blocklist with 200bit elements n=7, t=2, |N|=2048 ", "[plot][2]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 2;
  long unsigned n  = 7;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 262144; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  //================================================================================
  //Set up Players' private input
  //================================================================================

  //This is done explicitly so that I can debug each individual player
  //std::vector<Player*> players;
  //Player p1;
  //p1.id = NTL::ZZ(1);

  //Player p2;
  //p2.id = NTL::ZZ(2);

  //Player p3;
  //p3.id = NTL::ZZ(3);

  //Player p4;
  //p4.id = NTL::ZZ(4);

  //raw pointers so that I can iterate over the players a little easier
  //std::vector<Player*> players;
  //players.push_back(&p1);
  //players.push_back(&p2);
  //players.push_back(&p3);
  //players.push_back(&p4);

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}


TEST_CASE("Robust Protocol with Prove-Correct 2^18 element blocklist with 200bit elements n=10, t=3, |N|=2048 ", "[plot][3]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 3;
  long unsigned n  = 10;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 262144; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  //================================================================================
  //Set up Players' private input
  //================================================================================

  //This is done explicitly so that I can debug each individual player
  //std::vector<Player*> players;
  //Player p1;
  //p1.id = NTL::ZZ(1);

  //Player p2;
  //p2.id = NTL::ZZ(2);

  //Player p3;
  //p3.id = NTL::ZZ(3);

  //Player p4;
  //p4.id = NTL::ZZ(4);

  //raw pointers so that I can iterate over the players a little easier
  //std::vector<Player*> players;
  //players.push_back(&p1);
  //players.push_back(&p2);
  //players.push_back(&p3);
  //players.push_back(&p4);

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Robust Protocol with Prove-Correct 2^17 element blocklist with 200bit elements n=4, t=1, |N|=2048 ", "[plot]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 1;
  long unsigned n  = 4;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 131072; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  //================================================================================
  //Set up Players' private input
  //================================================================================

  //This is done explicitly so that I can debug each individual player
  //std::vector<Player*> players;
  //Player p1;
  //p1.id = NTL::ZZ(1);

  //Player p2;
  //p2.id = NTL::ZZ(2);

  //Player p3;
  //p3.id = NTL::ZZ(3);

  //Player p4;
  //p4.id = NTL::ZZ(4);

  //raw pointers so that I can iterate over the players a little easier
  //std::vector<Player*> players;
  //players.push_back(&p1);
  //players.push_back(&p2);
  //players.push_back(&p3);
  //players.push_back(&p4);

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Robust Protocol with Prove-Correct 2^17 element blocklist with 200bit elements n=7, t=2, |N|=2048 ", "[plot][2]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 2;
  long unsigned n  = 7;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 131072; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  //================================================================================
  //Set up Players' private input
  //================================================================================

  //This is done explicitly so that I can debug each individual player
  //std::vector<Player*> players;
  //Player p1;
  //p1.id = NTL::ZZ(1);

  //Player p2;
  //p2.id = NTL::ZZ(2);

  //Player p3;
  //p3.id = NTL::ZZ(3);

  //Player p4;
  //p4.id = NTL::ZZ(4);

  //raw pointers so that I can iterate over the players a little easier
  //std::vector<Player*> players;
  //players.push_back(&p1);
  //players.push_back(&p2);
  //players.push_back(&p3);
  //players.push_back(&p4);

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Robust Protocol with Prove-Correct 2^17 element blocklist with 200bit elements n=10, t=3, |N|=2048 ", "[plot][3]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 3;
  long unsigned n  = 10;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 131072; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  //================================================================================
  //Set up Players' private input
  //================================================================================

  //This is done explicitly so that I can debug each individual player
  //std::vector<Player*> players;
  //Player p1;
  //p1.id = NTL::ZZ(1);

  //Player p2;
  //p2.id = NTL::ZZ(2);

  //Player p3;
  //p3.id = NTL::ZZ(3);

  //Player p4;
  //p4.id = NTL::ZZ(4);

  //raw pointers so that I can iterate over the players a little easier
  //std::vector<Player*> players;
  //players.push_back(&p1);
  //players.push_back(&p2);
  //players.push_back(&p3);
  //players.push_back(&p4);

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}
TEST_CASE("Robust Protocol with Prove-Correct 2^16 element blocklist with 200bit elements n=4, t=1, |N|=2048 ", "[plot]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 1;
  long unsigned n  = 4;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 65536; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  //================================================================================
  //Set up Players' private input
  //================================================================================

  //This is done explicitly so that I can debug each individual player
  //std::vector<Player*> players;
  //Player p1;
  //p1.id = NTL::ZZ(1);

  //Player p2;
  //p2.id = NTL::ZZ(2);

  //Player p3;
  //p3.id = NTL::ZZ(3);

  //Player p4;
  //p4.id = NTL::ZZ(4);

  //raw pointers so that I can iterate over the players a little easier
  //std::vector<Player*> players;
  //players.push_back(&p1);
  //players.push_back(&p2);
  //players.push_back(&p3);
  //players.push_back(&p4);

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Robust Protocol with Prove-Correct 2^16 element blocklist with 200bit elements n=7, t=2, |N|=2048 ", "[plot][2]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 2;
  long unsigned n  = 7;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 65536; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  //================================================================================
  //Set up Players' private input
  //================================================================================

  //This is done explicitly so that I can debug each individual player
  //std::vector<Player*> players;
  //Player p1;
  //p1.id = NTL::ZZ(1);

  //Player p2;
  //p2.id = NTL::ZZ(2);

  //Player p3;
  //p3.id = NTL::ZZ(3);

  //Player p4;
  //p4.id = NTL::ZZ(4);

  //raw pointers so that I can iterate over the players a little easier
  //std::vector<Player*> players;
  //players.push_back(&p1);
  //players.push_back(&p2);
  //players.push_back(&p3);
  //players.push_back(&p4);

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Robust Protocol with Prove-Correct 2^16 element blocklist with 200bit elements n=10, t=3, |N|=2048 ", "[plot][3]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 3;
  long unsigned n  = 10;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 65536; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  //================================================================================
  //Set up Players' private input
  //================================================================================

  //This is done explicitly so that I can debug each individual player
  //std::vector<Player*> players;
  //Player p1;
  //p1.id = NTL::ZZ(1);

  //Player p2;
  //p2.id = NTL::ZZ(2);

  //Player p3;
  //p3.id = NTL::ZZ(3);

  //Player p4;
  //p4.id = NTL::ZZ(4);

  //raw pointers so that I can iterate over the players a little easier
  //std::vector<Player*> players;
  //players.push_back(&p1);
  //players.push_back(&p2);
  //players.push_back(&p3);
  //players.push_back(&p4);

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Robust Protocol with Prove-Correct 2^15 element blocklist with 200bit elements n=4, t=1, |N|=2048 ", "[plot]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 1;
  long unsigned n  = 4;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 32768; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  //================================================================================
  //Set up Players' private input
  //================================================================================

  //This is done explicitly so that I can debug each individual player
  //std::vector<Player*> players;
  //Player p1;
  //p1.id = NTL::ZZ(1);

  //Player p2;
  //p2.id = NTL::ZZ(2);

  //Player p3;
  //p3.id = NTL::ZZ(3);

  //Player p4;
  //p4.id = NTL::ZZ(4);

  //raw pointers so that I can iterate over the players a little easier
  //std::vector<Player*> players;
  //players.push_back(&p1);
  //players.push_back(&p2);
  //players.push_back(&p3);
  //players.push_back(&p4);

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Robust Protocol with Prove-Correct 2^15 element blocklist with 200bit elements n=7, t=2, |N|=2048 ", "[plot][2]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 2;
  long unsigned n  = 7;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 32768; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  //================================================================================
  //Set up Players' private input
  //================================================================================

  //This is done explicitly so that I can debug each individual player
  //std::vector<Player*> players;
  //Player p1;
  //p1.id = NTL::ZZ(1);

  //Player p2;
  //p2.id = NTL::ZZ(2);

  //Player p3;
  //p3.id = NTL::ZZ(3);

  //Player p4;
  //p4.id = NTL::ZZ(4);

  //raw pointers so that I can iterate over the players a little easier
  //std::vector<Player*> players;
  //players.push_back(&p1);
  //players.push_back(&p2);
  //players.push_back(&p3);
  //players.push_back(&p4);

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Robust Protocol with Prove-Correct 2^15 element blocklist with 200bit elements n=10, t=3, |N|=2048 ", "[plot][3]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 3;
  long unsigned n  = 10;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 32768; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  //================================================================================
  //Set up Players' private input
  //================================================================================

  //This is done explicitly so that I can debug each individual player
  //std::vector<Player*> players;
  //Player p1;
  //p1.id = NTL::ZZ(1);

  //Player p2;
  //p2.id = NTL::ZZ(2);

  //Player p3;
  //p3.id = NTL::ZZ(3);

  //Player p4;
  //p4.id = NTL::ZZ(4);

  //raw pointers so that I can iterate over the players a little easier
  //std::vector<Player*> players;
  //players.push_back(&p1);
  //players.push_back(&p2);
  //players.push_back(&p3);
  //players.push_back(&p4);

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Robust Protocol with Prove-Correct 2^14 element blocklist with 200bit elements n=4, t=1, |N|=2048 ", "[plot]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 1;
  long unsigned n  = 4;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 16384; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  //================================================================================
  //Set up Players' private input
  //================================================================================

  //This is done explicitly so that I can debug each individual player
  //std::vector<Player*> players;
  //Player p1;
  //p1.id = NTL::ZZ(1);

  //Player p2;
  //p2.id = NTL::ZZ(2);

  //Player p3;
  //p3.id = NTL::ZZ(3);

  //Player p4;
  //p4.id = NTL::ZZ(4);

  //raw pointers so that I can iterate over the players a little easier
  //std::vector<Player*> players;
  //players.push_back(&p1);
  //players.push_back(&p2);
  //players.push_back(&p3);
  //players.push_back(&p4);

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Robust Protocol with Prove-Correct 2^14 element blocklist with 200bit elements n=7, t=2, |N|=2048 ", "[plot][2]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 2;
  long unsigned n  = 7;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 16384; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  //================================================================================
  //Set up Players' private input
  //================================================================================

  //This is done explicitly so that I can debug each individual player
  //std::vector<Player*> players;
  //Player p1;
  //p1.id = NTL::ZZ(1);

  //Player p2;
  //p2.id = NTL::ZZ(2);

  //Player p3;
  //p3.id = NTL::ZZ(3);

  //Player p4;
  //p4.id = NTL::ZZ(4);

  //raw pointers so that I can iterate over the players a little easier
  //std::vector<Player*> players;
  //players.push_back(&p1);
  //players.push_back(&p2);
  //players.push_back(&p3);
  //players.push_back(&p4);

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Robust Protocol with Prove-Correct 2^14 element blocklist with 200bit elements n=10, t=3, |N|=2048 ", "[plot][3]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 3;
  long unsigned n  = 10;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 16384; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  //================================================================================
  //Set up Players' private input
  //================================================================================

  //This is done explicitly so that I can debug each individual player
  //std::vector<Player*> players;
  //Player p1;
  //p1.id = NTL::ZZ(1);

  //Player p2;
  //p2.id = NTL::ZZ(2);

  //Player p3;
  //p3.id = NTL::ZZ(3);

  //Player p4;
  //p4.id = NTL::ZZ(4);

  //raw pointers so that I can iterate over the players a little easier
  //std::vector<Player*> players;
  //players.push_back(&p1);
  //players.push_back(&p2);
  //players.push_back(&p3);
  //players.push_back(&p4);

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Robust Protocol with Prove-Correct 2^13 element blocklist with 200bit elements n=4, t=1, |N|=2048 ", "[plot]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 1;
  long unsigned n  = 4;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 8192; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  //================================================================================
  //Set up Players' private input
  //================================================================================

  //This is done explicitly so that I can debug each individual player
  //std::vector<Player*> players;
  //Player p1;
  //p1.id = NTL::ZZ(1);

  //Player p2;
  //p2.id = NTL::ZZ(2);

  //Player p3;
  //p3.id = NTL::ZZ(3);

  //Player p4;
  //p4.id = NTL::ZZ(4);

  //raw pointers so that I can iterate over the players a little easier
  //std::vector<Player*> players;
  //players.push_back(&p1);
  //players.push_back(&p2);
  //players.push_back(&p3);
  //players.push_back(&p4);

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Robust Protocol with Prove-Correct 2^13 element blocklist with 200bit elements n=7, t=2, |N|=2048 ", "[plot][2]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 2;
  long unsigned n  = 7;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 8192; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  //================================================================================
  //Set up Players' private input
  //================================================================================

  //This is done explicitly so that I can debug each individual player
  //std::vector<Player*> players;
  //Player p1;
  //p1.id = NTL::ZZ(1);

  //Player p2;
  //p2.id = NTL::ZZ(2);

  //Player p3;
  //p3.id = NTL::ZZ(3);

  //Player p4;
  //p4.id = NTL::ZZ(4);

  //raw pointers so that I can iterate over the players a little easier
  //std::vector<Player*> players;
  //players.push_back(&p1);
  //players.push_back(&p2);
  //players.push_back(&p3);
  //players.push_back(&p4);

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Robust Protocol with Prove-Correct 2^13 element blocklist with 200bit elements n=10, t=3, |N|=2048 ", "[plot][3]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 3;
  long unsigned n  = 10;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 8192; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  //================================================================================
  //Set up Players' private input
  //================================================================================

  //This is done explicitly so that I can debug each individual player
  //std::vector<Player*> players;
  //Player p1;
  //p1.id = NTL::ZZ(1);

  //Player p2;
  //p2.id = NTL::ZZ(2);

  //Player p3;
  //p3.id = NTL::ZZ(3);

  //Player p4;
  //p4.id = NTL::ZZ(4);

  //raw pointers so that I can iterate over the players a little easier
  //std::vector<Player*> players;
  //players.push_back(&p1);
  //players.push_back(&p2);
  //players.push_back(&p3);
  //players.push_back(&p4);

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Robust Protocol with Prove-Correct 2^12 element blocklist with 200bit elements n=4, t=1, |N|=2048 ", "[plot]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 1;
  long unsigned n  = 4;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 4096; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  //================================================================================
  //Set up Players' private input
  //================================================================================

  //This is done explicitly so that I can debug each individual player
  //std::vector<Player*> players;
  //Player p1;
  //p1.id = NTL::ZZ(1);

  //Player p2;
  //p2.id = NTL::ZZ(2);

  //Player p3;
  //p3.id = NTL::ZZ(3);

  //Player p4;
  //p4.id = NTL::ZZ(4);

  //raw pointers so that I can iterate over the players a little easier
  //std::vector<Player*> players;
  //players.push_back(&p1);
  //players.push_back(&p2);
  //players.push_back(&p3);
  //players.push_back(&p4);

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Robust Protocol with Prove-Correct 2^12 element blocklist with 200bit elements n=7, t=2, |N|=2048 ", "[plot][2]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 2;
  long unsigned n  = 7;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 4096; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  //================================================================================
  //Set up Players' private input
  //================================================================================

  //This is done explicitly so that I can debug each individual player
  //std::vector<Player*> players;
  //Player p1;
  //p1.id = NTL::ZZ(1);

  //Player p2;
  //p2.id = NTL::ZZ(2);

  //Player p3;
  //p3.id = NTL::ZZ(3);

  //Player p4;
  //p4.id = NTL::ZZ(4);

  //raw pointers so that I can iterate over the players a little easier
  //std::vector<Player*> players;
  //players.push_back(&p1);
  //players.push_back(&p2);
  //players.push_back(&p3);
  //players.push_back(&p4);

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Robust Protocol with Prove-Correct 2^12 element blocklist with 200bit elements n=10, t=3, |N|=2048 ", "[plot][3]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 3;
  long unsigned n  = 10;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 4096; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  //================================================================================
  //Set up Players' private input
  //================================================================================

  //This is done explicitly so that I can debug each individual player
  //std::vector<Player*> players;
  //Player p1;
  //p1.id = NTL::ZZ(1);

  //Player p2;
  //p2.id = NTL::ZZ(2);

  //Player p3;
  //p3.id = NTL::ZZ(3);

  //Player p4;
  //p4.id = NTL::ZZ(4);

  //raw pointers so that I can iterate over the players a little easier
  //std::vector<Player*> players;
  //players.push_back(&p1);
  //players.push_back(&p2);
  //players.push_back(&p3);
  //players.push_back(&p4);

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Robust Protocol with Prove-Correct 2^11 element blocklist with 200bit elements n=4, t=1, |N|=2048 ", "[plot]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 1;
  long unsigned n  = 4;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 2048; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  //================================================================================
  //Set up Players' private input
  //================================================================================

  //This is done explicitly so that I can debug each individual player
  //std::vector<Player*> players;
  //Player p1;
  //p1.id = NTL::ZZ(1);

  //Player p2;
  //p2.id = NTL::ZZ(2);

  //Player p3;
  //p3.id = NTL::ZZ(3);

  //Player p4;
  //p4.id = NTL::ZZ(4);

  //raw pointers so that I can iterate over the players a little easier
  //std::vector<Player*> players;
  //players.push_back(&p1);
  //players.push_back(&p2);
  //players.push_back(&p3);
  //players.push_back(&p4);

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}


TEST_CASE("Robust Protocol with Prove-Correct 2^11 element blocklist with 200bit elements n=7, t=2, |N|=2048 ", "[plot][2]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 2;
  long unsigned n  = 7;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 2048; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  //================================================================================
  //Set up Players' private input
  //================================================================================

  //This is done explicitly so that I can debug each individual player
  //std::vector<Player*> players;
  //Player p1;
  //p1.id = NTL::ZZ(1);

  //Player p2;
  //p2.id = NTL::ZZ(2);

  //Player p3;
  //p3.id = NTL::ZZ(3);

  //Player p4;
  //p4.id = NTL::ZZ(4);

  //raw pointers so that I can iterate over the players a little easier
  //std::vector<Player*> players;
  //players.push_back(&p1);
  //players.push_back(&p2);
  //players.push_back(&p3);
  //players.push_back(&p4);

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}


TEST_CASE("Robust Protocol with Prove-Correct 2^11 element blocklist with 200bit elements n=10, t=3, |N|=2048 ", "[plot][3]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 3;
  long unsigned n  = 10;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 2048; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  //================================================================================
  //Set up Players' private input
  //================================================================================

  //This is done explicitly so that I can debug each individual player
  //std::vector<Player*> players;
  //Player p1;
  //p1.id = NTL::ZZ(1);

  //Player p2;
  //p2.id = NTL::ZZ(2);

  //Player p3;
  //p3.id = NTL::ZZ(3);

  //Player p4;
  //p4.id = NTL::ZZ(4);

  //raw pointers so that I can iterate over the players a little easier
  //std::vector<Player*> players;
  //players.push_back(&p1);
  //players.push_back(&p2);
  //players.push_back(&p3);
  //players.push_back(&p4);

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Robust Protocol with Prove-Correct 2^10 element blocklist with 200but elements n=4, t=1, |N|=2048 ", "[plot]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 1;
  long unsigned n  = 4;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 1024; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}


TEST_CASE("Robust Protocol with Prove-Correct 2^10 element blocklist with 200but elements n=7, t=2, |N|=2048 ", "[plot][2]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 2;
  long unsigned n  = 7;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 1024; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Robust Protocol with Prove-Correct 2^10 element blocklist with 200but elements n=10, t=3, |N|=2048 ", "[plot][3]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 3;
  long unsigned n  = 10;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 1024; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Robust Protocol with Prove-Correct 2^9 element blocklist with 200but elements n=4, t=1, |N|=2048 ", "[plot]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 1;
  long unsigned n  = 4;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 512; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Robust Protocol with Prove-Correct 2^9 element blocklist with 200but elements n=7, t=2, |N|=2048 ", "[plot][2]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 2;
  long unsigned n  = 7;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 512; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}


TEST_CASE("Robust Protocol with Prove-Correct 2^9 element blocklist with 200but elements n=10, t=3, |N|=2048 ", "[plot][3]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 3;
  long unsigned n  = 10;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 512; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Robust Protocol with Prove-Correct 2^8 element blocklist with 200bit elements n=4, t=1, |N|=2048 ", "[plot]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 1;
  long unsigned n  = 4;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 256; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  //================================================================================
  //Set up Players' private input
  //================================================================================

  //This is done explicitly so that I can debug each individual player
  //std::vector<Player*> players;
  //Player p1;
  //p1.id = NTL::ZZ(1);

  //Player p2;
  //p2.id = NTL::ZZ(2);

  //Player p3;
  //p3.id = NTL::ZZ(3);

  //Player p4;
  //p4.id = NTL::ZZ(4);

  //raw pointers so that I can iterate over the players a little easier
  //std::vector<Player*> players;
  //players.push_back(&p1);
  //players.push_back(&p2);
  //players.push_back(&p3);
  //players.push_back(&p4);

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Robust Protocol with Prove-Correct 2^8 element blocklist with 200bit elements n=7, t=2, |N|=2048 ", "[plot][2]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 2;
  long unsigned n  = 7;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 256; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  //================================================================================
  //Set up Players' private input
  //================================================================================

  //This is done explicitly so that I can debug each individual player
  //std::vector<Player*> players;
  //Player p1;
  //p1.id = NTL::ZZ(1);

  //Player p2;
  //p2.id = NTL::ZZ(2);

  //Player p3;
  //p3.id = NTL::ZZ(3);

  //Player p4;
  //p4.id = NTL::ZZ(4);

  //raw pointers so that I can iterate over the players a little easier
  //std::vector<Player*> players;
  //players.push_back(&p1);
  //players.push_back(&p2);
  //players.push_back(&p3);
  //players.push_back(&p4);

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Robust Protocol with Prove-Correct 2^8 element blocklist with 200bit elements n=7, t=2, |N|=2048 ", "[plot][3]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 3;
  long unsigned n  = 10;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 256; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  //================================================================================
  //Set up Players' private input
  //================================================================================

  //This is done explicitly so that I can debug each individual player
  //std::vector<Player*> players;
  //Player p1;
  //p1.id = NTL::ZZ(1);

  //Player p2;
  //p2.id = NTL::ZZ(2);

  //Player p3;
  //p3.id = NTL::ZZ(3);

  //Player p4;
  //p4.id = NTL::ZZ(4);

  //raw pointers so that I can iterate over the players a little easier
  //std::vector<Player*> players;
  //players.push_back(&p1);
  //players.push_back(&p2);
  //players.push_back(&p3);
  //players.push_back(&p4);

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Robust Protocol with Prove-Correct 2^7 element blocklist with 200bit elements n=4, t=1, |N|=2048 ", "[plot]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 1;
  long unsigned n  = 4;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 128; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Robust Protocol with Prove-Correct 2^7 element blocklist with 200bit elements n=7, t=2, |N|=2048 ", "[plot][2]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 2;
  long unsigned n  = 7;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 128; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Robust Protocol with Prove-Correct 2^7 element blocklist with 200bit elements n=10, t=3, |N|=2048 ", "[plot][3]") {
  std::chrono::high_resolution_clock::time_point start;
  std::chrono::high_resolution_clock::time_point end;
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 3;
  long unsigned n  = 10;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  //NTL::ZZ e((long) 29);
  //NTL::ZZ e = NTL::GenPrime_ZZ(100000, err);

  //Prime #34 found on https://t5k.org/mersenne/index.html#known
  //this is about million bits long
  //10300000 + 10158172 + 11011 · 10149998 + 10141828 + 1 is 300001 decimal digits long
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 128; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  start = std::chrono::high_resolution_clock::now();
  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);

  REQUIRE(secretordertest == secret);

  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  for(auto& pplayer : players) {
    //player 1-4 share
    //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
    test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    //assign each player their shares
    //this assumes no one complained and that every share is valid
    //accumulate the valid shares for each of the players
    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->gi += hf_shares[j];
      players[j]->g_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    //give each player their shares from the PedVSS
    test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->hi += hf_shares[j];
      players[j]->h_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();

    test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);
    REQUIRE(test);

    for(long unsigned j = 0; j < n; ++j)  {
      players[j]->pi += hf_shares[j];
      players[j]->p_hi += hhf_shares[j];
    }

    hf_shares.clear();
    hhf_shares.clear();
  }

  //================================================================================
  //Perform Verification
  //================================================================================
 // this value would normally be Fj, but the paper give us only a simplified version of the protocol
 // without the p(i) added at the end
 
 for(long unsigned j=0; j < n; ++j) {
   NTL::ZZ Fjtest = (players[j]->fi * players[j]->gi) + (e * players[j]->hi);
   NTL::ZZ_p A;
   NTL::ZZ_p B;

   PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
   PrivateInfoProveCorrect pr{players[j]->fi,players[j]->f_hi, players[j]->gi, players[j]->g_hi, players[j]->hi,players[j]->h_hi};
   PrcProverAnswer pa;
   PrcProverM pm;
   pb.A = NTL::power(pb_G, pr.a)*NTL::power(pb_H, pr.a_h);
   pb.B = NTL::power(pb_G, pr.b)*NTL::power(pb_H, pr.b_h);
   pb.C = NTL::power(pb_G, pr.c)*NTL::power(pb_H, pr.c_h);

   //step 1
   PrCGenD(pb, pr);
   //
   ////step 2a)
   PrCGen3M(pm, pb, pr);

   ////step 2b)
   NTL::ZZ Prc_d = NTL::RandomBnd(pb.M);
 
   ////setp 2d)
   PrCPanswers(pa, Prc_d, pb, pr);

   ////step 2d)
   bool Prc_test = PrCVerifyCheck(Prc_d, pm, pa, pb);

   REQUIRE(Prc_test == true);
 }

  //================================================================================
  //End Verification
  //================================================================================


  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);
  REQUIRE(Rhointerpolate == (long) 0);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  REQUIRE(Rinterpolate == rtest);
  REQUIRE(Lambdainterpolate == lambdatest);

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;
  for(auto& pplayer: players) {
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
    SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
    shares.push_back(sh);
  }

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);


  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  REQUIRE(F0 == F0test);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  NTL::XGCD(gcd, a, b, F0, e);

  // check that the GCD is indeed 1
  REQUIRE(gcd == NTL::ZZ((long) 1));

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  NTL::ZZ_p id = NTL::power(m, phi);
  //sanity check that the group order is correct
  REQUIRE(id == NTL::ZZ_p((long) 1));

  

  //dshares
  std::vector<SecretShare_ZZ> dshares;
  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
    dshares.push_back(di);
  }

  NTL::ZZ d = InterpolateZZXatZero(dshares);
 
  NTL::ZZ_p r = NTL::power(c, d);

  REQUIRE(r == m);

  end = std::chrono::high_resolution_clock::now();
  std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
}

TEST_CASE("Protocol benchmarks for n= 4, t=1, |e|=2047, |N|=2048", "[benchmark]") {
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 1;
  long unsigned n  = 4;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  NTL::ZZ e = NTL::GenPrime_ZZ(2047, err);
  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  //================================================================================
  //Set up Players' private input
  //================================================================================

  //This is done explicitly so that I can debug each individual player
  //Player p1;
  //p1.id = NTL::ZZ(1);

  //Player p2;
  //p2.id = NTL::ZZ(2);

  //Player p3;
  //p3.id = NTL::ZZ(3);

  //Player p4;
  //p4.id = NTL::ZZ(4);

  ////raw pointers so that I can iterate over the players a little easier
  //std::vector<Player*> players;
  //players.push_back(&p1);
  //players.push_back(&p2);
  //players.push_back(&p3);
  //players.push_back(&p4);

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);


  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  //Benchmark may mutate state, so make sure to clear/reset mutated values before
  //each run
  BENCHMARK("PedVSS time for n= 4, t=1, |e|=2048bits, |N|=2048bits") {
    //reset the player state becuase all the variables will change with each run of the benchmark
    for(auto& pplayer : players) {
      //init the rest of the Player Struct
      pplayer->gi = NTL::ZZ((long) 0);
      pplayer->g_hi = NTL::ZZ((long) 0);;
      pplayer->hi = NTL::ZZ((long) 0);
      pplayer->h_hi= NTL::ZZ((long) 0);
      pplayer->pi= NTL::ZZ((long) 0);
    }

    for(auto& pplayer : players) {
      //player 1-4 share
      //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
      test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);

      //assign each player their shares
      //this assumes no one complained and that every share is valid
      //accumulate the valid shares for each of the players
      for(long unsigned j = 0; j < n; ++j)  {
        players[j]->gi += hf_shares[j];
        players[j]->g_hi += hhf_shares[j];
      }

      hf_shares.clear();
      hhf_shares.clear();

      //give each player their shares from the PedVSS
      test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);

      for(long unsigned j = 0; j < n; ++j)  {
        players[j]->hi += hf_shares[j];
        players[j]->h_hi += hhf_shares[j];
      }

      hf_shares.clear();
      hhf_shares.clear();

      test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);

      for(long unsigned j = 0; j < n; ++j)  {
        players[j]->pi += hf_shares[j];
        players[j]->p_hi += hhf_shares[j];
      }

      hf_shares.clear();
      hhf_shares.clear();
    }
  };

  //================================================================================
  //Skip Verification
  //================================================================================
  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  //================================================================================
  //Sanity checking over, continue the protocol
  //================================================================================

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;


  BENCHMARK("Constructing and Broadcasting Fj to get F(0)") {
   //reset for benchmark
   shares.clear();
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    for(auto& pplayer : players) {
      Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
      SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
      shares.push_back(sh);
    }
  };

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);

  BENCHMARK("Interpolating F(0)") {
    NTL::ZZ benchmarktest = InterpolateZZXatZero(sub);
  };

  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  BENCHMARK("XGCD time") {
    NTL::XGCD(gcd, a, b, F0, e);
  };

  // check that the GCD is indeed 1

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  //sanity check that the group order is correct


  //dshares
  BENCHMARK("Reconstruction time") {
    std::vector<SecretShare_ZZ> dshares;
    for(long unsigned j = 0; j < t+1; ++j) {
      SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
      dshares.push_back(di);
    }

    NTL::ZZ d = InterpolateZZXatZero(dshares);
    NTL::ZZ_p r = NTL::power(c, d);
  };
}

TEST_CASE("Protocol benchmarks for n=4, t=1, |e|=1e6, |N|=2048", "[benchmark]") {
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 1;
  long unsigned n  = 4;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  NTL::ZZ e = NTL::power2_ZZ(1257787) - 1;
  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

    std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);


  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  //Benchmark may mutate state, so make sure to clear/reset mutated values before
  //each run
  BENCHMARK("PedVSS time for n= 4, t=1, |N|=2048bits") {
    //reset the player state becuase all the variables will change with each run of the benchmark
    for(auto& pplayer : players) {
      //init the rest of the Player Struct
      pplayer->gi = NTL::ZZ((long) 0);
      pplayer->g_hi = NTL::ZZ((long) 0);;
      pplayer->hi = NTL::ZZ((long) 0);
      pplayer->h_hi= NTL::ZZ((long) 0);
      pplayer->pi= NTL::ZZ((long) 0);
    }

    for(auto& pplayer : players) {
      //player 1-4 share
      //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
      test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);

      //assign each player their shares
      //this assumes no one complained and that every share is valid
      //accumulate the valid shares for each of the players
      for(long unsigned j = 0; j < n; ++j)  {
        players[j]->gi += hf_shares[j];
        players[j]->g_hi += hhf_shares[j];
      }

      hf_shares.clear();
      hhf_shares.clear();

      //give each player their shares from the PedVSS
      test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);

      for(long unsigned j = 0; j < n; ++j)  {
        players[j]->hi += hf_shares[j];
        players[j]->h_hi += hhf_shares[j];
      }

      hf_shares.clear();
      hhf_shares.clear();

      test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);

      for(long unsigned j = 0; j < n; ++j)  {
        players[j]->pi += hf_shares[j];
        players[j]->p_hi += hhf_shares[j];
      }

      hf_shares.clear();
      hhf_shares.clear();
    }
  };

  //================================================================================
  //This section is for sanity checking
  //================================================================================
  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  //================================================================================
  //Sanity checking over, continue the protocol
  //================================================================================

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;


  BENCHMARK("Constructing and Broadcasting Fj to get F(0)") {
   //reset for benchmark
   shares.clear();
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    for(auto& pplayer : players) {
      Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
      SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
      shares.push_back(sh);
    }
  };

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);

  BENCHMARK("Interpolating F(0)") {
    NTL::ZZ benchmarktest = InterpolateZZXatZero(sub);
  };

  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  BENCHMARK("XGCD time") {
    NTL::XGCD(gcd, a, b, F0, e);
  };

  // check that the GCD is indeed 1

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  //sanity check that the group order is correct


  //dshares
  BENCHMARK("Reconstruction time") {
    std::vector<SecretShare_ZZ> dshares;
    for(long unsigned j = 0; j < t+1; ++j) {
      SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
      dshares.push_back(di);
    }

    NTL::ZZ d = InterpolateZZXatZero(dshares);
    NTL::ZZ_p r = NTL::power(c, d);
  };
}

TEST_CASE("Protocol benchmarks for n=7, t=2, |e|=1e6, |N|=2048", "[benchmark]") {
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 2;
  long unsigned n  = 7;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 5040);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  NTL::ZZ e = NTL::power2_ZZ(1257787) - 1;
  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);


  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  //Benchmark may mutate state, so make sure to clear/reset mutated values before
  //each run
  BENCHMARK("PedVSS time for n= 7, t=2, |N|=2048bits") {
    //reset the player state becuase all the variables will change with each run of the benchmark
    for(auto& pplayer : players) {
      //init the rest of the Player Struct
      pplayer->gi = NTL::ZZ((long) 0);
      pplayer->g_hi = NTL::ZZ((long) 0);;
      pplayer->hi = NTL::ZZ((long) 0);
      pplayer->h_hi= NTL::ZZ((long) 0);
      pplayer->pi= NTL::ZZ((long) 0);
    }

    for(auto& pplayer : players) {
      //player 1-4 share
      //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
      test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);

      //assign each player their shares
      //this assumes no one complained and that every share is valid
      //accumulate the valid shares for each of the players
      for(long unsigned j = 0; j < n; ++j)  {
        players[j]->gi += hf_shares[j];
        players[j]->g_hi += hhf_shares[j];
      }

      hf_shares.clear();
      hhf_shares.clear();

      //give each player their shares from the PedVSS
      test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);

      for(long unsigned j = 0; j < n; ++j)  {
        players[j]->hi += hf_shares[j];
        players[j]->h_hi += hhf_shares[j];
      }

      hf_shares.clear();
      hhf_shares.clear();

      test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);

      for(long unsigned j = 0; j < n; ++j)  {
        players[j]->pi += hf_shares[j];
        players[j]->p_hi += hhf_shares[j];
      }

      hf_shares.clear();
      hhf_shares.clear();
    }
  };

  //================================================================================
  //This section is for sanity checking
  //================================================================================
  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  //================================================================================
  //Sanity checking over, continue the protocol
  //================================================================================

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;


  BENCHMARK("Constructing and Broadcasting Fj to get F(0)") {
   //reset for benchmark
   shares.clear();
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    for(auto& pplayer : players) {
      Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
      SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
      shares.push_back(sh);
    }
  };

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);

  BENCHMARK("Interpolating F(0)") {
    NTL::ZZ benchmarktest = InterpolateZZXatZero(sub);
  };

  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  BENCHMARK("XGCD time") {
    NTL::XGCD(gcd, a, b, F0, e);
  };

  // check that the GCD is indeed 1

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  //sanity check that the group order is correct


  //dshares
  BENCHMARK("Reconstruction time") {
    std::vector<SecretShare_ZZ> dshares;
    for(long unsigned j = 0; j < t+1; ++j) {
      SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
      dshares.push_back(di);
    }

    NTL::ZZ d = InterpolateZZXatZero(dshares);
    NTL::ZZ_p r = NTL::power(c, d);
  };
}

TEST_CASE("200*2^8 items n= 4, t=1, |N|=2048", "[lists][benchmark]") {
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 1;
  long unsigned n  = 4;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 256; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }


  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

    std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);


  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  //Benchmark may mutate state, so make sure to clear/reset mutated values before
  //each run
  BENCHMARK("PedVSS time for n= 4, t=1, |e|=2048bits, |N|=2048bits") {
    //reset the player state becuase all the variables will change with each run of the benchmark
    for(auto& pplayer : players) {
      //init the rest of the Player Struct
      pplayer->gi = NTL::ZZ((long) 0);
      pplayer->g_hi = NTL::ZZ((long) 0);;
      pplayer->hi = NTL::ZZ((long) 0);
      pplayer->h_hi= NTL::ZZ((long) 0);
      pplayer->pi= NTL::ZZ((long) 0);
    }

    for(auto& pplayer : players) {
      //player 1-4 share
      //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
      test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);

      //assign each player their shares
      //this assumes no one complained and that every share is valid
      //accumulate the valid shares for each of the players
      for(long unsigned j = 0; j < n; ++j)  {
        players[j]->gi += hf_shares[j];
        players[j]->g_hi += hhf_shares[j];
      }

      hf_shares.clear();
      hhf_shares.clear();

      //give each player their shares from the PedVSS
      test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);

      for(long unsigned j = 0; j < n; ++j)  {
        players[j]->hi += hf_shares[j];
        players[j]->h_hi += hhf_shares[j];
      }

      hf_shares.clear();
      hhf_shares.clear();

      test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);

      for(long unsigned j = 0; j < n; ++j)  {
        players[j]->pi += hf_shares[j];
        players[j]->p_hi += hhf_shares[j];
      }

      hf_shares.clear();
      hhf_shares.clear();
    }
  };

  //================================================================================
  //Perform Verification
  //================================================================================

  NTL::ZZ Fjtest = (players[0]->fi * players[0]->gi) + (e * players[0]->hi) + players[0]->pi;
  NTL::ZZ_p A;
  NTL::ZZ_p B;

  PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
  PrivateInfoProveCorrect pr{players[0]->gi,players[0]->g_hi, players[0]->hi, players[0]->h_hi, players[0]->pi,players[0]->p_hi};
  pb.A = NTL::power(pb_G, pr.a) *NTL::power(pb_H, pr.a_h);
  pb.B = NTL::power(pb_G, pr.b) *NTL::power(pb_H, pr.b_h);
  pb.C = NTL::power(pb_G, pr.c) *NTL::power(pb_H, pr.c_h);
  
  //step 1
  //PrCGenD(pb, pr);
  //
  ////step 2a)
  //PrCGen3M(pm, pb, pr);

  ////step 2b)
  //NTL::ZZ d = NTL::RandomBnd(pb.M);
 
  ////setp 2d)
  //PrCPanswers(pa, d, pb, pr);

  ////step 2d)
  //bool test = PrCVerifyCheck(d, pm, pa, pb);
  

  //================================================================================
  //This section is for sanity checking
  //================================================================================
  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  //================================================================================
  //Sanity checking over, continue the protocol
  //================================================================================

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;


  BENCHMARK("Constructing and Broadcasting Fj to get F(0)") {
   //reset for benchmark
   shares.clear();
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    for(auto& pplayer : players) {
      Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
      SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
      shares.push_back(sh);
    }
  };

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);

  BENCHMARK("Interpolating F(0)") {
    NTL::ZZ benchmarktest = InterpolateZZXatZero(sub);
  };

  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  BENCHMARK("XGCD time") {
    NTL::XGCD(gcd, a, b, F0, e);
  };

  // check that the GCD is indeed 1

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  //sanity check that the group order is correct

  NTL::ZZ_p r;
  //dshares
  BENCHMARK("Reconstruction time") {
    std::vector<SecretShare_ZZ> dshares;
    for(long unsigned j = 0; j < t+1; ++j) {
      SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
      dshares.push_back(di);
    }

    NTL::ZZ d = InterpolateZZXatZero(dshares);
    r = NTL::power(c, d);
  };

  REQUIRE(r == m);
}

TEST_CASE("200*2^9 items n= 4, t=1, |N|=2048", "[lists][benchmark]") {
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 1;
  long unsigned n  = 4;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 512; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }


  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;

  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);


  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  //Benchmark may mutate state, so make sure to clear/reset mutated values before
  //each run
  BENCHMARK("PedVSS time for n= 4, t=1, |e|=2048bits, |N|=2048bits") {
    //reset the player state becuase all the variables will change with each run of the benchmark
    for(auto& pplayer : players) {
      //init the rest of the Player Struct
      pplayer->gi = NTL::ZZ((long) 0);
      pplayer->g_hi = NTL::ZZ((long) 0);;
      pplayer->hi = NTL::ZZ((long) 0);
      pplayer->h_hi= NTL::ZZ((long) 0);
      pplayer->pi= NTL::ZZ((long) 0);
    }

    for(auto& pplayer : players) {
      //player 1-4 share
      //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
      test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);

      //assign each player their shares
      //this assumes no one complained and that every share is valid
      //accumulate the valid shares for each of the players
      for(long unsigned j = 0; j < n; ++j)  {
        players[j]->gi += hf_shares[j];
        players[j]->g_hi += hhf_shares[j];
      }

      hf_shares.clear();
      hhf_shares.clear();

      //give each player their shares from the PedVSS
      test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);

      for(long unsigned j = 0; j < n; ++j)  {
        players[j]->hi += hf_shares[j];
        players[j]->h_hi += hhf_shares[j];
      }

      hf_shares.clear();
      hhf_shares.clear();

      test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);

      for(long unsigned j = 0; j < n; ++j)  {
        players[j]->pi += hf_shares[j];
        players[j]->p_hi += hhf_shares[j];
      }

      hf_shares.clear();
      hhf_shares.clear();
    }
  };

  //================================================================================
  //Perform Verification
  //================================================================================

  NTL::ZZ Fjtest = (players[0]->fi * players[0]->gi) + (e * players[0]->hi) + players[0]->pi;
  NTL::ZZ_p A;
  NTL::ZZ_p B;

  PublicInfoProveCorrect pb{e, pb_G, pb_H, N, Fjtest};
  PrivateInfoProveCorrect pr{players[0]->gi,players[0]->g_hi, players[0]->hi, players[0]->h_hi, players[0]->pi,players[0]->p_hi};
  pb.A = NTL::power(pb_G, pr.a) *NTL::power(pb_H, pr.a_h);
  pb.B = NTL::power(pb_G, pr.b) *NTL::power(pb_H, pr.b_h);
  pb.C = NTL::power(pb_G, pr.c) *NTL::power(pb_H, pr.c_h);
  
  

  //================================================================================
  //This section is for sanity checking
  //================================================================================
  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  //================================================================================
  //Sanity checking over, continue the protocol
  //================================================================================

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;


  BENCHMARK("Constructing and Broadcasting Fj to get F(0)") {
   //reset for benchmark
   shares.clear();
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    for(auto& pplayer : players) {
      Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
      SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
      shares.push_back(sh);
    }
  };

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);

  BENCHMARK("Interpolating F(0)") {
    NTL::ZZ benchmarktest = InterpolateZZXatZero(sub);
  };

  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  BENCHMARK("XGCD time") {
    NTL::XGCD(gcd, a, b, F0, e);
  };

  // check that the GCD is indeed 1

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  //sanity check that the group order is correct

  NTL::ZZ_p r;
  //dshares
  BENCHMARK("Reconstruction time") {
    std::vector<SecretShare_ZZ> dshares;
    for(long unsigned j = 0; j < t+1; ++j) {
      SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
      dshares.push_back(di);
    }

    NTL::ZZ d = InterpolateZZXatZero(dshares);
    r = NTL::power(c, d);
  };

  REQUIRE(r == m);
}

TEST_CASE("200*2^10 items n= 4, t=1, |N|=2048", "[lists][benchmark]") {
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'

  //secret order
  NTL::ZZ phi = (p-1)*(q-1);
  NTL::ZZ N = p*q;

  NTL::ZZ_p::init(N);

  //in this case, t = 1 
  //n must be 4t -> n = 4
  long unsigned t = 1;
  long unsigned n  = 4;
  
  //L = 4!
  NTL::ZZ L = NTL::ZZ((long) 24);

  //NOTE:The L and N are public, but there are generated through the private information
  //and parts of the private information use public information to be generated

  //constant term
  NTL::ZZ secret = L * phi;
  // [-L^2*N, L^2*N]
  NTL::ZZ bound = L*L*N;

  NTL::ZZX fx = GenPedVSSPolynomial(secret, t, bound);
  NTL::ZZ a0 = NTL::RandomBnd(N);
  NTL::ZZX fxh = GenPedVSSPolynomial(a0, t, bound);
  
  //make commitments
  std::vector<NTL::ZZ_p> pb_commitments;

  NTL::ZZ_p pb_G = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));
  NTL::ZZ_p pb_H = NTL::conv<NTL::ZZ_p>(GetRandomSquare(N));

  for(long unsigned i  = 1; i <= t; ++i) {
    NTL::ZZ_p commitment = NTL::power(pb_G, NTL::coeff(fx, i)) * NTL::power(pb_H, NTL::coeff(fxh, i));
    pb_commitments.push_back(commitment);
  }

  //set the public prime e that we are trying to invert
NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 1024; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }


  NTL::ZZ N2 = N * N;
  NTL::ZZ N4 = N2 * N2;
  NTL::ZZ N6 = N4 * N2;


  std::vector<std::unique_ptr<Player>> players;
    
  for (unsigned long j = 1; j <= n; ++j) {
    auto p = std::make_unique<Player>();
    p->id = NTL::ZZ(j);
    players.push_back(std::move(p));
  }

  for(auto& pplayer : players) {
    //shares of f(x) and fhat(x)
    pplayer->fi = ZZXeval(fx, pplayer->id);
    pplayer->f_hi = ZZXeval(fxh, pplayer->id);

    //pedvss shares of lambda and r
    pplayer->lambda_i = NTL::RandomBnd(N2);
    pplayer->r_i = NTL::RandomBnd(N4);

    //init the rest of the Player Struct
    pplayer->gi = NTL::ZZ((long) 0);
    pplayer->g_hi = NTL::ZZ((long) 0);;
    pplayer->hi = NTL::ZZ((long) 0);
    pplayer->h_hi= NTL::ZZ((long) 0);
    pplayer->pi= NTL::ZZ((long) 0);
  }
  
  //================================================================================
  //Set up values to test later, will need to interpolate g(z) and h(z)
  //================================================================================

  //values to check against for R*L and lambda*L
  NTL::ZZ lambdatest = NTL::ZZ((long) 0 );
  NTL::ZZ rtest = NTL::ZZ((long) 0 );

  for(auto& pplayer : players) {
    lambdatest += pplayer->lambda_i;
    rtest += pplayer->r_i;
  }

  lambdatest *= L;
  rtest *= L;
  //================================================================================
  //Sanity check to make sure that t+1 secret shares of fi interpolate ot Lphi
  //================================================================================
  std::vector<SecretShare_ZZ> ordershares;

  for(long unsigned j = 0; j < (t+1); ++j) {
    SecretShare_ZZ sh = SecretShare_ZZ{players[j]->id, players[j]->fi};
    ordershares.push_back(sh);
  }

  NTL::ZZ secretordertest = InterpolateZZXatZero(ordershares);


  //================================================================================
  //Perform PedVSS sharing of all the palyers
  //================================================================================
  
  //store the shares for each player in these vectors
  std::vector<NTL::ZZ> hf_shares; 
  std::vector<NTL::ZZ> hhf_shares; 
  NTL::ZZ G = NTL::conv<NTL::ZZ>(pb_G);
  NTL::ZZ H = NTL::conv<NTL::ZZ>(pb_H);
  bool test;


  //Benchmark may mutate state, so make sure to clear/reset mutated values before
  //each run
  BENCHMARK("PedVSS time for n= 4, t=1, |e|=2048bits, |N|=2048bits") {
    //reset the player state becuase all the variables will change with each run of the benchmark
    for(auto& pplayer : players) {
      //init the rest of the Player Struct
      pplayer->gi = NTL::ZZ((long) 0);
      pplayer->g_hi = NTL::ZZ((long) 0);;
      pplayer->hi = NTL::ZZ((long) 0);
      pplayer->h_hi= NTL::ZZ((long) 0);
      pplayer->pi= NTL::ZZ((long) 0);
    }

    for(auto& pplayer : players) {
      //player 1-4 share
      //made a mistake onthe function signature. H and G should be ZZ_p but i originally just made them ZZs
      test = RunPedVSS(n, L, N2, N, pplayer->lambda_i, t, G, H, hf_shares, hhf_shares);

      //assign each player their shares
      //this assumes no one complained and that every share is valid
      //accumulate the valid shares for each of the players
      for(long unsigned j = 0; j < n; ++j)  {
        players[j]->gi += hf_shares[j];
        players[j]->g_hi += hhf_shares[j];
      }

      hf_shares.clear();
      hhf_shares.clear();

      //give each player their shares from the PedVSS
      test = RunPedVSS(n, L, N4,  N, pplayer->r_i, t, G, H, hf_shares, hhf_shares);

      for(long unsigned j = 0; j < n; ++j)  {
        players[j]->hi += hf_shares[j];
        players[j]->h_hi += hhf_shares[j];
      }

      hf_shares.clear();
      hhf_shares.clear();

      test = RunPedVSS(n, L, N6, N, NTL::ZZ(0), (t*2), G, H, hf_shares, hhf_shares);

      for(long unsigned j = 0; j < n; ++j)  {
        players[j]->pi += hf_shares[j];
        players[j]->p_hi += hhf_shares[j];
      }

      hf_shares.clear();
      hhf_shares.clear();
    }
  };

  //================================================================================
  //This section is for sanity checking
  //================================================================================
  std::vector<SecretShare_ZZ> lambdashares;
  std::vector<SecretShare_ZZ> rshares;
  std::vector<SecretShare_ZZ> rhoshares;

  for(long unsigned j = 0; j < t+1; ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ rho = SecretShare_ZZ{players[j]->id, players[j]->pi};
    rhoshares.push_back(rho);
  }

  NTL::ZZ Rinterpolate = InterpolateZZXatZero(rshares);
  NTL::ZZ Lambdainterpolate = InterpolateZZXatZero(lambdashares);
  NTL::ZZ Rhointerpolate = InterpolateZZXatZero(rhoshares);
  
  //sanity checking that the values don't change with more points to interpolate
  rshares.clear();
  lambdashares.clear();
  for(long unsigned j = 0; j < (2*t+1); ++j) {
    SecretShare_ZZ shl = SecretShare_ZZ{players[j]->id, players[j]->gi};
    SecretShare_ZZ shr = SecretShare_ZZ{players[j]->id, players[j]->hi};
    lambdashares.push_back(shl);
    rshares.push_back(shr);
  }

  Rinterpolate = InterpolateZZXatZero(rshares);
  Lambdainterpolate = InterpolateZZXatZero(lambdashares);

  //================================================================================
  //Sanity checking over, continue the protocol
  //================================================================================

  //Combine secrets here
  //calculate Fj
  std::vector<SecretShare_ZZ> shares;
  NTL::ZZ Fj;


  BENCHMARK("Constructing and Broadcasting Fj to get F(0)") {
   //reset for benchmark
   shares.clear();
   // Fj = (pplayer->fi * pplayer->hi) + (e * pplayer->gi) + pplayer->pi;
   // the paper says on things, but i think g(j) and h(j) are flipped
    for(auto& pplayer : players) {
      Fj = (pplayer->fi * pplayer->gi) + (e * pplayer->hi) + pplayer->pi;
      SecretShare_ZZ sh = SecretShare_ZZ{pplayer->id, Fj};
      shares.push_back(sh);
    }
  };

  //prove that this is correct

  //get 2*t+1 points to find F(0)
  auto first = std::begin(shares);
  auto last = std::begin(shares) + ((2*t)+1);

  std::vector<SecretShare_ZZ> sub(first,last);

  REQUIRE(sub.size() == (2*t + 1));
  NTL::ZZ F0 = InterpolateZZXatZero(sub);

  BENCHMARK("Interpolating F(0)") {
    NTL::ZZ benchmarktest = InterpolateZZXatZero(sub);
  };

  //make sure that F(0) = L^2*lambda*phi + LRe

  NTL::ZZ lambda = NTL::ZZ((long) 0);
  NTL::ZZ R = NTL::ZZ((long) 0);

  for (auto& pplayer : players) {
    lambda += pplayer->lambda_i;
    R += pplayer->r_i;
  }

  NTL::ZZ F0test = (L * Lambdainterpolate * phi) + (Rinterpolate  * e);

  //use XGCD to find a and b s.t. aF0 + be = 1;
  NTL::ZZ a; 
  NTL::ZZ b; 
  NTL::ZZ gcd;


  // void XGCD(ZZ& d, ZZ& s, ZZ& t, const ZZ& a, const ZZ& b);
  // d = gcd(a, b) = a*s + b*t.
  //
  // gcd == aF(0) + be
  BENCHMARK("XGCD time") {
    NTL::XGCD(gcd, a, b, F0, e);
  };

  // check that the GCD is indeed 1

  //each player can now calculate its private share
  //NTL::ZZ d = NTL::ZZ((long) 0);
  NTL::ZZ_p m = NTL::ZZ_p((long) 42);
  NTL::ZZ_p c = NTL::power(m, e);
  //sanity check that the group order is correct

  NTL::ZZ_p r;
  //dshares
  BENCHMARK("Reconstruction time") {
    std::vector<SecretShare_ZZ> dshares;
    for(long unsigned j = 0; j < t+1; ++j) {
      SecretShare_ZZ di = SecretShare_ZZ{players[j]->id, ((a*players[j]->hi) + b)};
      dshares.push_back(di);
    }

    NTL::ZZ d = InterpolateZZXatZero(dshares);
    r = NTL::power(c, d);
  };

  REQUIRE(r == m);
}

TEST_CASE("Benchmark for adding an element to an existing list of 200bits*2^10 elements   |N|=2048", "[sig-update][benchmark]") {
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long itemsize = 200;
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ N = p*q;
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'
  NTL::ZZ phi = (p-1)*(q-1);

  //choose a generator
  NTL::ZZ_p::init(N);
  NTL::ZZ qrorder = (phi/(long) 4);
  NTL::ZZ_p g = ChooseQRGenerator(N, qrorder, pp, qq);

  //create an exsisting signature
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 1024; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ a,einv,gcd,b;

  NTL::XGCD(gcd, a, einv, phi, e);
 
  REQUIRE(gcd == NTL::ZZ((long)1));
  
  //confirm that the inverse is correct
  REQUIRE(g == NTL::power(g, (einv*e)));
  
  NTL::ZZ update = NTL::GenGermainPrime_ZZ(itemsize,err);
  NTL::ZZ updateinv;
  NTL::XGCD(gcd, a, updateinv, phi, update);

  NTL::ZZ_p sig_s1 = NTL::power(g, einv);
  NTL::ZZ_p sig_s2 = NTL::power(g, updateinv);

  NTL::ZZ_p sig_union;

  BENCHMARK("combine signatures with 200bits per item") {
    NTL::XGCD(gcd, a, b, e, update);
    sig_union = NTL::power(sig_s1, b) * NTL::power(sig_s2, a); 
  };
 
  //verify that this is correct
  NTL::ZZ test = e*update;
  NTL::ZZ testinv;
  NTL::XGCD(gcd, a, testinv, phi, test);
  NTL::ZZ_p sig_test = NTL::power(g, testinv);

  REQUIRE(sig_test == sig_union);
}



TEST_CASE("Benchmark for adding multiple elements to an existing list of 200bits*2^10 elements   |N|=2048", "[updatesize]") {
  NTL::SetSeed(NTL::ZZ(42));

  //private inputs
  long itemsize = 200;
  long bits = 2048;
  long err = 80;
  NTL::ZZ p = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ q = NTL::GenGermainPrime_ZZ((bits/2), err);
  NTL::ZZ N = p*q;
  NTL::ZZ pp = (p-1)/2;  //p'
  NTL::ZZ qq = (q-1)/2;  //q'
  NTL::ZZ phi = (p-1)*(q-1);

  //choose a generator
  NTL::ZZ_p::init(N);
  NTL::ZZ qrorder = (phi/(long) 4);
  NTL::ZZ_p g = ChooseQRGenerator(N, qrorder, pp, qq);

  //create an exsisting signature
  NTL::ZZ e = NTL::ZZ(1);

  for(int i = 0; i < 1024; ++i) {
    e *= NTL::GenPrime_ZZ(200, err);
  }

  NTL::ZZ a,einv,gcd,b;

  NTL::XGCD(gcd, a, einv, phi, e);
 
  REQUIRE(gcd == NTL::ZZ((long)1));
  
  //confirm that the inverse is correct
  REQUIRE(g == NTL::power(g, (einv*e)));
 
  //this is the part we will redo agina and again
  for(int i = 50; i <= 1000;  i += 50) {
    std::chrono::high_resolution_clock::time_point start;
    std::chrono::high_resolution_clock::time_point end;

    NTL::ZZ update = NTL::GenGermainPrime_ZZ(itemsize,err);

    for(int ii = 1; ii < i; ++ii) {
      update *= NTL::GenGermainPrime_ZZ(itemsize,err);
    }

    NTL::ZZ updateinv;
    NTL::XGCD(gcd, a, updateinv, phi, update);

    NTL::ZZ_p sig_s1 = NTL::power(g, einv);
    NTL::ZZ_p sig_s2 = NTL::power(g, updateinv);

    NTL::ZZ_p sig_union;

    start = std::chrono::high_resolution_clock::now();

    NTL::XGCD(gcd, a, b, e, update);
    sig_union = NTL::power(sig_s1, b) * NTL::power(sig_s2, a); 
 
    end = std::chrono::high_resolution_clock::now();
    std::chrono::milliseconds time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

    std::cout << "number of update elements: " << i  << "    "; 
    std::cout << "Time taken:" << time_ms.count() << " ms" << std::endl; 
    //verify that this is correct
    NTL::ZZ test = e*update;
    NTL::ZZ testinv;
    NTL::XGCD(gcd, a, testinv, phi, test);
    NTL::ZZ_p sig_test = NTL::power(g, testinv);

    REQUIRE(sig_test == sig_union);
  }
}

