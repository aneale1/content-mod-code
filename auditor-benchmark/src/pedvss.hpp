#ifndef INC_PEDVSS
#define INC_PEDVSS
#include <NTL/ZZ.h>
#include <NTL/ZZ_p.h>
#include <cstdlib>
#include <vector>
#include <memory>

void test();
class VssPlayer;
//using uint = std::uint32_t;

class PublicInfo {
  public:
    PublicInfo(NTL::ZZ N);
    NTL::ZZ GetMod();

  private:
    NTL::ZZ m_N; // shared modulus
};

class VssPublicInfo : public PublicInfo {
  public:
    VssPublicInfo(NTL::ZZ B, NTL::ZZ N);
    void SetRandomSquares();
    NTL::ZZ GetH();
    NTL::ZZ GetG();

  private:
    NTL::ZZ m_B; // bound
    NTL::ZZ m_G; // random square
    NTL::ZZ m_H; // random square
};

//bool RunPedVSS(const long unsigned numplayers,
//    const NTL::ZZ bound,
//    const NTL::ZZ& N,
//    const NTL::ZZ& secret,
//    const long unsigned t, 
//    const NTL::ZZ G, 
//    const NTL::ZZ H);

bool RunPedVSS(const long unsigned numplayers,
    const NTL::ZZ& L,
    const NTL::ZZ& bound,
    const NTL::ZZ& N,
    const NTL::ZZ& secret,
    const long unsigned t, 
    const NTL::ZZ& G, 
    const NTL::ZZ& H,
    std::vector<NTL::ZZ>&  hf_shares,
    std::vector<NTL::ZZ>&  hhf_shares);

bool PedVSSCheck(const std::vector<NTL::ZZ_p>& commit,
    const  NTL::ZZ& hi,
    const  NTL::ZZ& hhi,
    const NTL::ZZ& i,
    const NTL::ZZ& G,
    const NTL::ZZ& H);


// This was an old idea and was far too compliacated for what I'm actually doing
//class IVssServ {
//  public:
//    //for simplicity and sanity, I'm not going to implement this over a network
//    //i will try to get this working in local memory as a simulation
//    //TODO: Remove dependence on VssPlayer pointers
//    virtual void RegisterPlayer(VssPlayer& p) = 0;
//    virtual NTL::ZZ GetMod() const = 0;
//    virtual void BroadCast(VssPlayer& from, NTL::ZZ_p& value) = 0;
//    virtual void BroadCast(NTL::ZZ_p& value) = 0;
//    virtual VssPublicInfo& GetPublicInfo() const = 0;
//    virtual void Send(VssPlayer& to, VssPlayer& from) = 0;
//    virtual bool Dealer(VssPlayer& p);
//    virtual bool Reconstruct();
//    virtual ~IVssServ() = default;
//};
//
//
//class LocalVssServ : public IVssServ {
//  public:
//    void RegisterPlayer(VssPlayer& p) override;
//    NTL::ZZ GetMod() const override;
//    void BroadCast(VssPlayer& from, NTL::ZZ_p& value) override;
//    void BroadCast(NTL::ZZ_p& value) override;
//    VssPublicInfo& GetPublicInfo() const override;
//    void Send(VssPlayer& to, VssPlayer& from) override;
//
//  private:
//    std::vector<VssPlayer*> players; 
//    std::unique_ptr<VssPublicInfo> pubinfo;
//};
//
////this should be managed through a std::unique ptr
//class VssPlayer {
//public:
//  VssPlayer(IVssServ& serv);// : m_serv(serv){};
//
//
//  //VssPlayer(VssPlayer &&) = delete;
//  //VssPlayer(const VssPlayer &) = delete;
//  //VssPlayer &operator=(VssPlayer &&) = delete;
//  //VssPlayer &operator=(const VssPlayer &) = delete;
//  //~VssPlayer() = default;
//  void BroadCast(NTL::ZZ_p value);
//  void Recieve(NTL::ZZ_p, VssPlayer& s);
//  void AssignId(long unsigned id);
//  long unsigned GetId();
//
//private:
//  //std::vector<SecretShare> m_shares;
//  IVssServ& m_serv;
//  long unsigned m_id;
//};

#endif 
