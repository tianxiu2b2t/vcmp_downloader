#include <RakPeerInterface.h>
#include <RakNetTypes.h>
#include <MessageIdentifiers.h>
#include <GetTime.h>
#include <BitStream.h>
#include <cstdio>
#include <cstring>
#include <unistd.h>
#include <string>
#include <cstdlib>
#define ID_GAME_MESSAGE_PLAYER_CONNECTED 0x98
#include "npc32.h"
using namespace RakNet;
int main(int argc, char** argv){
  const char* host = argc>1?argv[1]:"114.66.10.206";
  unsigned short port = argc>2?(unsigned short)atoi(argv[2]):8100;
  const char* name = argc>3?argv[3]:"capbot";
  uint32_t ver = argc>4?(uint32_t)strtoul(argv[4],nullptr,0):REL004;
  RakPeerInterface* peer = RakPeerInterface::GetInstance();
  SocketDescriptor sd; peer->Startup(1,&sd,1);
  std::string pw; pw.push_back('\0');
  peer->Connect(host, port, pw.data(), 1);
  unsigned long long end = GetTimeMS()+8000;
  while(GetTimeMS()<end){
    Packet* p=peer->Receive();
    if(!p){ usleep(5000); continue; }
    printf("PKT 0x%02X len=%u\n", p->data[0], p->length); fflush(stdout);
    if(p->data[0]==ID_CONNECTION_REQUEST_ACCEPTED){
      ConnectAsVCMPClient(peer, name, (uint8_t)strlen(name), p->systemAddress, ver);
      printf("called ConnectAsVCMPClient ver=%u\n", ver); fflush(stdout);
    }
    peer->DeallocatePacket(p);
  }
  peer->Shutdown(200);
  return 0;
}
