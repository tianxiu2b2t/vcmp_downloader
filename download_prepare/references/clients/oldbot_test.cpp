#include <slikenet/peerinterface.h>
#include <slikenet/MessageIdentifiers.h>
#include <slikenet/BitStream.h>
#include <slikenet/GetTime.h>
#include <slikenet/types.h>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>
#include <vector>
#include <unistd.h>
using namespace SLNet;

static void hexdump(const unsigned char* d, int n, int maxn=128){ for(int i=0;i<n && i<maxn;i++) printf(" %02x", d[i]); }

static void build_old_join(RakPeerInterface* peer, const SystemAddress& server, const std::string& name, uint32_t ver){
  unsigned char id = 0x98;
  BitStream bs;
  bs.WriteBits(&id, 8, true);
  unsigned char hdr[9] = {0x03,0x0d,0xc5,0x32,0x00,(unsigned char)((ver>>16)&0xff),(unsigned char)((ver>>8)&0xff),(unsigned char)(ver&0xff),(unsigned char)name.size()};
  bs.WriteAlignedBytes(hdr,9);
  bs.WriteAlignedBytes((const unsigned char*)name.data(), (unsigned)name.size());
  unsigned char zero = 0;
  bs.WriteBits(&zero, 1, false);
  unsigned char block[83];
  memset(block,0,sizeof(block));
  int p=0; block[p++]=0x94;
  for(int i=0;i<40;i++) block[p++]=0x18;
  block[p++]=0xca;
  for(int i=0;i<40;i++) block[p++]=0x0c;
  block[p++]=0x00;
  if(p!=83){ printf("bad block len %d\n", p); }
  bs.WriteAlignedBytes(block, 83);
  peer->Send(&bs, HIGH_PRIORITY, RELIABLE, 0, server, false);
  printf("sent old join id=0x98 len=%u bits=%u\n", (unsigned)bs.GetNumberOfBytesUsed(), (unsigned)bs.GetNumberOfBitsUsed());
}

int main(int argc, char** argv){
  const char* host = argc>1?argv[1]:"114.66.10.206";
  unsigned short port = argc>2?(unsigned short)atoi(argv[2]):8100;
  const char* name = argc>3?argv[3]:"oldbot";
  uint32_t ver = argc>4?(uint32_t)strtoul(argv[4],nullptr,0):67000;
  int seconds = argc>5?atoi(argv[5]):10;
  RakPeerInterface* peer = RakPeerInterface::GetInstance();
  SocketDescriptor sd; peer->Startup(1,&sd,1);
  std::string pw; pw.push_back('\0');
  peer->Connect(host, port, pw.data(), 1);
  printf("connecting to %s:%u as %s ver=%u\n", host, port, name, ver);
  unsigned long long end = GetTimeMS() + (unsigned long long)seconds*1000;
  while(GetTimeMS() < end){
    Packet* p = peer->Receive();
    if(!p){ usleep(5000); continue; }
    unsigned char id = p->data[0];
    printf("PKT id=0x%02X len=%u:", id, p->length); hexdump(p->data, p->length, 80); printf("\n"); fflush(stdout);
    if(id == ID_CONNECTION_REQUEST_ACCEPTED){
      build_old_join(peer, p->systemAddress, name, ver);
    } else if(id == 0xAF){
      BitStream bs((unsigned char*)p->data, p->length, false);
      bs.IgnoreBytes(1); bs.IgnoreBytes(3);
      unsigned char pid=0; bs.ReadAlignedBytes(&pid,1);
      float f[4]; for(int i=0;i<4;i++) bs.Read(f[i]);
      unsigned char hl=0; bs.ReadAlignedBytes(&hl,1); std::string hostn(hl,'\0'); if(hl) bs.ReadAlignedBytes((unsigned char*)&hostn[0],hl);
      unsigned char nl=0; bs.ReadAlignedBytes(&nl,1); std::string self(nl,'\0'); if(nl) bs.ReadAlignedBytes((unsigned char*)&self[0],nl);
      printf("JOIN parsed pid=%u host=[%s] self=[%s]\n", pid, hostn.c_str(), self.c_str());
      unsigned char nfiles=0; bs.ReadAlignedBytes(&nfiles,1);
      printf("files=%u\n", nfiles);
      for(unsigned i=0;i<nfiles;i++){
        unsigned char sha[20]; bs.Read((char*)sha,20);
        unsigned char fl=0; bs.ReadAlignedBytes(&fl,1);
        std::string fn(fl,'\0'); if(fl) bs.Read((char*)&fn[0],fl);
        printf("  %u %s sha=", i, fn.c_str()); for(int j=0;j<20;j++) printf("%02x", sha[j]); printf("\n");
      }
    } else if(id == ID_DISCONNECTION_NOTIFICATION || id == ID_CONNECTION_LOST || id == ID_CONNECTION_ATTEMPT_FAILED){
      printf("connection event 0x%02X\n", id);
    }
    peer->DeallocatePacket(p);
  }
  peer->Shutdown(200);
  return 0;
}
