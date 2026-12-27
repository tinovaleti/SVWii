/* Archivo de DolphinDotNet, modificado para SVWii en diciembre de 2026. Ver CREDITOS.md. */
#ifdef GEKKO
#include "dnd_network.h"
#include "dnd_network_platform.h"
#include <gccore.h>
#include <network.h>
#include <ogc/lwp_watchdog.h>
#include <errno.h>
#include <unistd.h>
#include <string.h>
static volatile int state=-1;
static int error_code;
static lwp_t worker;
static unsigned char worker_stack[8192] __attribute__((aligned(32)));
static struct in_addr config_ip,config_mask,config_gateway;
static int config_dhcp;
static int result(int r){if(r>=0)return r;error_code=r < -1?-r:errno;return error_code==EAGAIN||error_code==EWOULDBLOCK||error_code==EINPROGRESS||error_code==EALREADY?DND_NET_WAIT:DND_NET_ERROR;}
/* La consola solo acepta direcciones de 8 bytes; la estructura de la biblioteca mide 16 y con ese largo rechaza el envio (EINVAL). Dolphin no lo controla. */
#define ADDRESS_BYTES 8
/* La consola de verdad limpia la cache por renglones de 32 bytes: la direccion va sola en el suyo, para no llevarse puesto lo de al lado. */
typedef union { struct sockaddr_in in; u8 all[32]; } Address ATTRIBUTE_ALIGN(32);
#define SA(a) ((struct sockaddr*)&(a).in)
static struct sockaddr_in addr(uint32_t ip,int port){struct sockaddr_in a;memset(&a,0,sizeof(a));a.sin_len=ADDRESS_BYTES;a.sin_family=AF_INET;a.sin_addr.s_addr=htonl(ip);a.sin_port=htons((uint16_t)port);return a;}
/* Encender la red de una consola real puede fallar o tardar: el Wi-Fi demora en asociarse. Se insiste un par de minutos y se cuenta cada intento. */
volatile int dnd_np_tries,dnd_np_try_error;
static void *configure(void *unused){(void)unused;int r=-1;u64 from=gettime();
 while(1){r=net_init();if(r>=0){u32 ip=net_gethostip();if(ip){config_ip.s_addr=ip;break;}r=-1;}
  dnd_np_try_error=r;__sync_synchronize();dnd_np_tries++;error_code=-r;
  if(ticks_to_secs(gettime()-from)>=150)break;usleep(500*1000);}
 __sync_synchronize();state=r<0?-2:1;return NULL;}
int dnd_np_start(uint32_t ip,uint32_t mask,uint32_t gateway,int dhcp){if(state==0)return DND_NET_WAIT;if(state==1)return 0;/* si antes fallo, se prueba de nuevo */if(state==-2)LWP_JoinThread(worker,NULL);config_ip.s_addr=htonl(ip);config_mask.s_addr=htonl(mask);config_gateway.s_addr=htonl(gateway);config_dhcp=dhcp;state=0;if(LWP_CreateThread(&worker,configure,NULL,worker_stack,sizeof(worker_stack),70)!=0){state=-2;return DND_NET_ERROR;}return 0;}
int dnd_np_status(void){__sync_synchronize();return state;}
int dnd_np_snapshot(uint32_t *ip,uint32_t *mask,uint32_t *gateway,int *dhcp){
 int snapshot=state;__sync_synchronize();
 *dhcp=config_dhcp;
 *ip=snapshot==1?ntohl(config_ip.s_addr):0;
 *mask=snapshot==1?ntohl(config_mask.s_addr):0;
 *gateway=snapshot==1?ntohl(config_gateway.s_addr):0;
 return snapshot;
}
uint32_t dnd_np_time(void){return (uint32_t)ticks_to_millisecs(gettime());}
int dnd_np_error(void){return error_code;}
static int nonblock(int fd){unsigned long value=1;int r=net_ioctl(fd,FIONBIO,&value);if(r<0){result(r);net_close(fd);return DND_NET_ERROR;}return fd;}
int dnd_np_open(int stream){int fd=net_socket(AF_INET,stream?SOCK_STREAM:SOCK_DGRAM,IPPROTO_IP);return fd<0?result(fd):nonblock(fd);}
int dnd_np_bind(int fd,uint32_t ip,int port){
 Address a;
 /* Sin puerto pedido se elige uno alto: no hay seguridad de que la consola reparta puertos sola. */
 if(!port)for(int i=0;i<8;i++){a.in=addr(ip,49152+(int)((ticks_to_millisecs(gettime())+i*977)%16000));if(net_bind(fd,SA(a),ADDRESS_BYTES)>=0)return 0;}
 a.in=addr(ip,port);return result(net_bind(fd,SA(a),ADDRESS_BYTES));}
int dnd_np_listen(int fd,int backlog){return result(net_listen(fd,backlog));}
int dnd_np_accept(int fd,uint32_t *ip,int *port){struct sockaddr_in a;memset(&a,0,sizeof(a));socklen_t n=ADDRESS_BYTES;int s=net_accept(fd,(struct sockaddr*)&a,&n);if(s<0)return result(s);*ip=ntohl(a.sin_addr.s_addr);*port=ntohs(a.sin_port);return nonblock(s);}
int dnd_np_connect(int fd,uint32_t ip,int port){struct sockaddr_in a=addr(ip,port);return result(net_connect(fd,(struct sockaddr*)&a,ADDRESS_BYTES));}
/* The pinned GameCube library declares net_poll but does not export it. */
int dnd_np_connected(int fd){if(fd<0||fd>=FD_SETSIZE){error_code=EINVAL;return DND_NET_ERROR;}fd_set writable,errors;FD_ZERO(&writable);FD_ZERO(&errors);FD_SET(fd,&writable);FD_SET(fd,&errors);struct timeval timeout={0,0};int r=net_select(fd+1,NULL,&writable,&errors,&timeout);if(r<0)return result(r);if(!r)return DND_NET_WAIT;int e=0;socklen_t n=sizeof(e);r=net_getsockopt(fd,SOL_SOCKET,SO_ERROR,&e,&n);if(r<0)return result(r);if(e){error_code=e;return DND_NET_ERROR;}return 0;}
int dnd_np_read(int fd,void *b,int count,int stream,uint32_t *ip,int *port){if(stream)return result(net_recv(fd,b,(size_t)count,0));Address a;memset(&a,0,sizeof(a));a.in.sin_len=ADDRESS_BYTES;a.in.sin_family=AF_INET;socklen_t n=ADDRESS_BYTES;if(count>4096)count=4096;int r=net_recvfrom(fd,b,(size_t)count,0,SA(a),&n);if(r>=0){*ip=ntohl(a.in.sin_addr.s_addr);*port=ntohs(a.in.sin_port);}return result(r);}
int dnd_np_write(int fd,const void *b,int count,int stream,uint32_t ip,int port){if(stream)return result(net_send(fd,b,(size_t)count,0));Address a;a.in=addr(ip,port);return result(net_sendto(fd,b,(size_t)count,0,SA(a),ADDRESS_BYTES));}
int dnd_np_endpoint(int fd,uint32_t *ip,int *port,int remote){Address a;memset(&a,0,sizeof(a));a.in.sin_len=ADDRESS_BYTES;a.in.sin_family=AF_INET;socklen_t n=ADDRESS_BYTES;int r=remote?net_getpeername(fd,SA(a),&n):net_getsockname(fd,SA(a),&n);if(r<0)return result(r);*ip=ntohl(a.in.sin_addr.s_addr);*port=ntohs(a.in.sin_port);return 0;}
int dnd_np_option(int fd,int opt,int value){return opt==0?result(net_setsockopt(fd,IPPROTO_TCP,TCP_NODELAY,&value,sizeof(value))):opt==1?result(net_setsockopt(fd,SOL_SOCKET,SO_BROADCAST,&value,sizeof(value))):DND_NET_ERROR;}
void dnd_np_close(int fd){net_close(fd);}
int dnd_np_monitor_open(void){int saved=error_code;int r=dnd_np_open(0);if(r>=0&&dnd_np_bind(r,0,0)<0){dnd_np_close(r);r=DND_NET_ERROR;}error_code=saved;return r;}
int dnd_np_monitor_read(int fd,void *buffer,int count,uint32_t *ip,int *port){int saved=error_code;int r=dnd_np_read(fd,buffer,count,0,ip,port);error_code=saved;return r;}
int dnd_np_monitor_write(int fd,const void *buffer,int count,uint32_t ip,int port){int saved=error_code;int r=dnd_np_write(fd,buffer,count,0,ip,port);error_code=saved;return r;}
#endif
