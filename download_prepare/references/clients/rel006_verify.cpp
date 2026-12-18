#include <slikenet/peerinterface.h>
#include <slikenet/MessageIdentifiers.h>
#include <slikenet/BitStream.h>
#include <slikenet/GetTime.h>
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

struct FileInfo { std::string name; unsigned char sha1[20]; };
static std::vector<FileInfo> g_files;
static const char* OUT = "/develop/vcmp/game/.work/rel006_out";
static volatile int g_done = 0;
static int g_ok = 0, g_bad = 0;

struct CB : public FileListTransferCBInterface {
  bool OnFile(OnFileStruct* f) override {
    size_t len=(size_t)f->byteLengthOfThisFile;
    unsigned char d[20]; CSHA1 sha; sha.Reset(); sha.Update((const UINT_8*)f->fileData,(UINT_32)len); sha.Final(); sha.GetHash(d);
    bool match=false;
    for (auto& s: g_files) if (s.name==f->fileName) match = memcmp(d,s.sha1,20)==0;
    if (match) g_ok++; else g_bad++;
    printf("FILE %s len=%zu %s\n", f->fileName, len, match?"MATCH":"MISMATCH"); fflush(stdout);
    std::string p=std::string(OUT)+"/"+f->fileName;
    std::string dir=p.substr(0,p.find_last_of('/'));
    for(size_t i=1;i<=dir.size();i++) if(i==dir.size()||dir[i]=='/'){std::string x=dir.substr(0,i); mkdir(x.c_str(),0755);}
    FILE* fp=fopen(p.c_str(),"wb"); if(fp){fwrite(f->fileData,1,len,fp);fclose(fp);} else printf("open fail %s\n",p.c_str());
    return true;
  }
  void OnFileProgress(FileProgressStruct*) override {}
  bool OnDownloadComplete(DownloadCompleteStruct*) override { g_done=1; return false; }
};

static void build_join(RakPeerInterface* peer, const SystemAddress& server, const std::string& name, uint32_t ver){
  unsigned char id=0x98; BitStream bs; bs.WriteBits(&id,8,true);
  unsigned char hdr[9]={0x03,0x0d,0xc5,0x32,0x00,(unsigned char)(ver>>16),(unsigned char)(ver>>8),(unsigned char)ver,(unsigned char)name.size()};
  bs.WriteAlignedBytes(hdr,9);
  bs.WriteAlignedBytes((const unsigned char*)name.data(),(unsigned)name.size());
  unsigned char zero=0; bs.WriteBits(&zero,1,false);
  std::vector<unsigned char> block(91,0);
  int p=0; block[p++]=0x94; for(int i=0;i<40;i++) block[p++]=0x18; block[p++]=0xca; for(int i=0;i<40;i++) block[p++]=0x0c; block[p++]=0x00;
  bs.WriteAlignedBytes(block.data(), ver>0x10747?91:83);
  peer->Send(&bs, HIGH_PRIORITY, RELIABLE, 0, server, false);
}

int main(int argc, char** argv){
  const char* host=argc>1?argv[1]:"127.0.0.1"; unsigned short port=argc>2?(unsigned short)atoi(argv[2]):10013;
  const char* name=argc>3?argv[3]:"rel006verify"; uint32_t ver=argc>4?(uint32_t)strtoul(argv[4],nullptr,0):67400;
  const unsigned char store_id = argc>5?(unsigned char)strtoul(argv[5],nullptr,0):0xB9;
  mkdir(OUT,0755);
  RakPeerInterface* peer=RakPeerInterface::GetInstance(); SocketDescriptor sd; peer->Startup(1,&sd,1);
  CB* cb=new CB(); FileListTransfer* flt=new FileListTransfer(); peer->AttachPlugin(flt);
  std::string pw; pw.push_back('\0'); peer->Connect(host,port,pw.data(),1);
  unsigned long long end=GetTimeMS()+30000; bool joined=false;
  while(GetTimeMS()<end && !g_done){
    Packet* p=peer->Receive();
    if(!p){ usleep(5000); continue; }
    unsigned char id=p->data[0];
    if(id==ID_CONNECTION_REQUEST_ACCEPTED){ build_join(peer,p->systemAddress,name,ver); printf("join sent\n"); }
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
      flt->SetupReceive(cb,false,p->systemAddress);
      BitStream out; out.Write((MessageID)store_id); out.Write((uint8_t)nf); out.Write((uint8_t)0); out.Write((uint8_t)0);
      for(auto& f:g_files) out.WriteAlignedBytes(f.sha1,20);
      peer->Send(&out, IMMEDIATE_PRIORITY, RELIABLE_ORDERED, 0, p->systemAddress, false);
      joined=true; printf("requested %u files, store_id=0x%02X\n", nf, store_id);
    } else if(id==ID_DISCONNECTION_NOTIFICATION||id==ID_CONNECTION_LOST){ printf("disconnect 0x%02X\n",id); break; }
    else if(id==0xB0||id==0xB8||id==0xD9||id==0xC2||id==0xBC){ /* ignore */ }
    peer->DeallocatePacket(p);
  }
  printf("done joined=%d done=%d ok=%d bad=%d files=%zu\n", joined, g_done, g_ok, g_bad, g_files.size());
  peer->Shutdown(200);
  return (g_bad||!g_done)?1:0;
}
