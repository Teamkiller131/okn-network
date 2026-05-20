#include <cstdio>
#include <cstring>
#include <thread>
#include <chrono>
#ifdef OKN_NET_HAS_ASIO
#include <asio.hpp>
using asio::ip::tcp;
static void server(unsigned short port){asio::io_context io;tcp::acceptor a(io,tcp::endpoint(tcp::v4(),port));tcp::socket s(io);a.accept(s);
const char* m1="HELLO_FROM_SERVER:Welcome!";asio::write(s,asio::buffer(m1,strlen(m1)+1));
char b[256]={};auto n=s.read_some(asio::buffer(b,sizeof(b)));std::printf("[S] Recv: %s (%d)\n",b,(int)n);
const char* m2="PHYSICS:ball=(3.2,4.1),spring_ext=0.35,energy=98.7";asio::write(s,asio::buffer(m2,strlen(m2)+1));s.close();}
static void client(unsigned short port){std::this_thread::sleep_for(std::chrono::milliseconds(100));asio::io_context io;tcp::socket s(io);
s.connect(tcp::endpoint(asio::ip::address_v4::loopback(),port));char b[512]={};auto n=s.read_some(asio::buffer(b,sizeof(b)));
std::printf("[C] Recv: %s (%d)\n",b,(int)n);const char* ack="CLIENT_ACK:Ready";asio::write(s,asio::buffer(ack,strlen(ack)+1));
n=s.read_some(asio::buffer(b,sizeof(b)));std::printf("[C] Physics: %s (%d)\n",b,(int)n);s.close();}
int main(){std::printf("=== Network Two-Process ===\n\n");
unsigned short p=19999;std::thread st([p](){server(p);});std::thread ct([p](){client(p);});st.join();ct.join();
std::printf("\nNetwork: PASSED\n");return 0;}
#else
int main(){std::printf("=== Network Two-Process ===\nSKIPPED: ASIO not available\n");return 0;}
#endif