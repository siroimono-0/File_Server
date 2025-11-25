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

using namespace std;

class RAII_nomal;
class RAII_soc;
class RAII_pipe;
class Wk;

class Cli
{
public:
  Cli();
  ~Cli();
  void set_Client();
  void set_Main_Life(bool set);
  void send_All(string &buf);
  void recv_File();

  //================================================================
  void createTh_Recv();
  static void *Recv_EntryPoint(void *vp);
  void Recv_Loop();
  void set_R_Life(bool set);
  //================================================================

private:
  int C_Soc_Fd; // RAII
  bool main_Life = true;
  //================================================================
  pthread_t recv_tid; // JOIN
  int R_Ep_Fd;        // RAII
  int R_Event_Fd;     // RAII
  bool R_Life = true;
  int R_File_Fd;
  //================================================================

  //================================================================
  RAII_nomal *raii_Nomal;
  RAII_soc *raii_Soc;
  RAII_pipe *raii_Pipe;
  //================================================================
};