#pragma once

#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <map>

// C 표준 라이브러리
#include <cstdio>  // perror, printf
#include <cstdlib> // malloc, free, exit
#include <cstring> // memset, memcpy, strcpy

// UNIX system
#include <unistd.h> // close, read, write, usleep
#include <errno.h>  // errno

// 파일/디렉터리
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/epoll.h>
#include <sys/eventfd.h>

// IPC (System V & POSIX)
#include <sys/ipc.h>
#include <sys/msg.h> // msgget, msgrcv, msgsnd
#include <mqueue.h>  // mq_open, mq_send, mq_receive

// Signals
#include <signal.h>

// 소켓 관련
#include <sys/types.h> // socket(), bind() 등에 필요
#include <sys/socket.h>
#include <netinet/in.h> // sockaddr_in
#include <arpa/inet.h>  // inet_addr, htons
#include <sys/sendfile.h>

using namespace std;

class RAII_nomal;
class RAII_soc;
class RAII_pipe;
class Wk;

class Sv
{
public:
  Sv();
  ~Sv();

  //================================================================
  void set_Sv_Life(bool set); // Recv loop ++ set_sv
  void set_RS_Life(bool set); // Recv loop ++ set_sv
  void recv_All();            //
  void send_File();           //
  void send_File_func();      //
  //================================================================

  //================================================================
  void set_Sv();
  //================================================================

  //================================================================
  void createTh_Recv_Send();
  static void *Recv_Send_EntryPoint(void *vp);
  void Recv_Send_Loop();
  //================================================================

private:
  //================================================================
  int Sv_Soc_Fd;       // 서버 fd // RAII
  int Sv_Event_Fd;     // 서버 꺠움 fd // RAII
  bool Sv_Life = true; //
  int Sv_Ep_Fd;        // 서버 ep // DELL // RAII
                       // ++ Sv_Soc_Fd ++ Sv_Event_Fd
  //================================================================

  //================================================================
  pthread_t RS_tid;    // join
  int RS_Ep_Fd;        // RAII
  bool RS_Life = true; //
  int RS_CliSoc_Fd;    // accept 생성 // RAII
  int RS_Event_Fd;     // RS loop 깸 // RAII
  //================================================================

  //================================================================
  int file_Fd;
  //================================================================

  //================================================================
  RAII_nomal *raii_Nomal;
  RAII_soc *raii_Soc;
  RAII_pipe *raii_Pipe;
  //================================================================
};