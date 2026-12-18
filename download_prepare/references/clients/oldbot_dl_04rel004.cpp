#include <slikenet/peerinterface.h>
#include <slikenet/MessageIdentifiers.h>
#include <slikenet/BitStream.h>
#include <slikenet/GetTime.h>
#include <slikenet/types.h>
#include <slikenet/FileListTransfer.h>
#include <slikenet/FileListTransferCBInterface.h>
#include <slikenet/DR_SHA1.h>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>
#include <vector>
#include <unistd.h>
#include <sys/stat.h>
using namespace SLNet;

struct FileInfo { std::string name; unsigned char sha1[20]; unsigned char size_unknown=1; };
static std::vector<FileInfo> g_files;
static std::string OUT = "/develop/vcmp/game/.work/old_dl";
static volatile int g_done = 0;

struct CB : public FileListTransferCBInterface {
  bool OnFile(OnFileStruct* f) override {
    size_t len = (size_t)f->byteLengthOfThisFile;
    unsigned char digest[20]; CSHA1 sha; sha.Reset(); sha.Update((const UINT_8*)f->fileData,(UINT_32)len); sha.Final(); sha.GetHash(digest);
    bool match=false; std::string expect;
    for (auto& s : g_files) if (s.name == f->fileName) { match = memcmp(digest,s.sha1,20)==0; for(int i=0;i<20;i++){char b[3];snprintf(b,3,"%02x",s.sha1[i]);expect+=b;} }
    printf("FILE %s len=%zu %s expected=%s\n", f->fileName, len, match?"MATCH":"MISMATCH", expect.c_str()); fflush(stdout);
    std::string p = OUT + "/" + f->fileName; 
    for(size_t i=0;i<p.size();i++){} 
    std::string dir=p.substr(0,p.find_last_of('/'));
    for(size_t i=1;i<=dir.size();i++) if(i==dir.size()||dir[i]=='/') { std::string d=dir.substr(0,i); mkdir(d.c_str(),0755); }
    FILE* fp=fopen(p.c_str(),"wb"); if(fp){fwrite(f->fileData,1,len,fp);fclose(fp);} else printf("open fail %s\n",p.c_str());
    return true;
  }
  void OnFileProgress(FileProgressStruct*) override {}
  bool OnDownloadComplete(DownloadCompleteStruct*) override { printf("COMPLETE\n"); fflush(stdout); g_done=1; return false; }
};

static void build_old_join(RakPeerInterface* peer, const SystemAddress& server, const std::string& name, uint32_t ver){
  unsigned char id = 0x98; BitStream bs; bs.WriteBits(&id,8,true);
  unsigned char hdr[9] = {0x03,0x0d,0xc5,0x32,0x00,(unsigned char)((ver>>16)&0xff),(unsigned char)((ver>>8)&0xff),(unsigned char)(ver&0xff),(unsigned char)name.size()};
  bs.WriteAlignedBytes(hdr,9);
  bs.WriteAlignedBytes((const unsigned char*)name.data(), (unsigned)name.size());
  unsigned char zero=0; bs.WriteBits(&zero,1,false);
  unsigned char block[83]; int p=0; block[p++]=0x94;
  for(int i=0;i<40;i++) block[p++]=0x18;
  block[p++]=0xca;
  for(int i=0;i<40;i++) block[p++]=0x0c;
  block[p++]=0x00;
  bs.WriteAlignedBytes(block,83);
  peer->Send(&bs, HIGH_PRIORITY, RELIABLE, 0, server, false);
}

int main(int argc, char** argv){
  const char* host = argc>1?argv[1]:"114.66.10.206";
  unsigned short port = argc>2?(unsigned short)atoi(argv[2]):8100;
  const char* name = argc>3?argv[3]:"olddl";
  int nwant = argc>4?atoi(argv[4]):5;
  mkdir(OUT.c_str(),0755);
  RakPeerInterface* peer = RakPeerInterface::GetInstance();
  SocketDescriptor sd; peer->Startup(1,&sd,1);
  CB* cb = new CB(); FileListTransfer* flt = new FileListTransfer(); peer->AttachPlugin(flt);
  std::string pw; pw.push_back('\0'); peer->Connect(host, port, pw.data(), 1);
  unsigned long long end = GetTimeMS()+120000;
  bool joined=false;
  while(GetTimeMS()<end && !g_done){
    Packet* p = peer->Receive();
    if(!p){ usleep(5000); continue; }
    unsigned char id=p->data[0];
    if(id==ID_CONNECTION_REQUEST_ACCEPTED){ build_old_join(peer,p->systemAddress,name,67000); printf("join sent\n"); fflush(stdout); }
    else if(id==0xAF){
      BitStream bs((unsigned char*)p->data,p->length,false);
      bs.IgnoreBytes(1); bs.IgnoreBytes(3);
      unsigned char pid=0; bs.ReadAlignedBytes(&pid,1);
      float f[4]; for(int i=0;i<4;i++) bs.Read(f[i]);
      unsigned char hl=0; bs.ReadAlignedBytes(&hl,1); for(int i=0;i<hl;i++){unsigned char c;bs.ReadAlignedBytes(&c,1);}
      unsigned char nl=0; bs.ReadAlignedBytes(&nl,1); for(int i=0;i<nl;i++){unsigned char c;bs.ReadAlignedBytes(&c,1);}
      unsigned char nf=0; bs.ReadAlignedBytes(&nf,1);
      printf("JOIN files=%u\n", nf);
      for(unsigned i=0;i<nf;i++){
        FileInfo fi; bs.Read((char*)fi.sha1,20);
        unsigned char fl=0; bs.ReadAlignedBytes(&fl,1); fi.name.resize(fl); if(fl) bs.Read((char*)&fi.name[0],fl);
        g_files.push_back(fi);
      }
      std::vector<FileInfo> want;
      for (int i=0;i<(int)g_files.size() && (int)want.size()<nwant;i++) want.push_back(g_files[i]);
      for (auto& w: want) printf("want %s\n", w.name.c_str());
      flt->SetupReceive(cb,false,p->systemAddress);
      BitStream out; out.Write((MessageID)0xB8); out.Write((uint8_t)want.size()); out.Write((uint8_t)0); out.Write((uint8_t)0);
      for(auto& w:want) out.WriteAlignedBytes(w.sha1,20);
      peer->Send(&out, IMMEDIATE_PRIORITY, RELIABLE_ORDERED, 0, p->systemAddress, false);
      joined=true;
    } else if(id==ID_DISCONNECTION_NOTIFICATION || id==ID_CONNECTION_LOST){ printf("disconnect 0x%02X\n",id); break; }
    else printf("PKT 0x%02X len=%u\n", id, p->length);
    peer->DeallocatePacket(p);
  }
  printf("done joined=%d g_done=%d received=%zu\n", (int)joined, (int)g_done, g_files.size());
  peer->Shutdown(200);
  return 0;
}
