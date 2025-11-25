#include "Cli_File.h"
#include "Support.h"

#define FUNC (string__func__);

Cli::Cli()
{
  this->raii_Nomal = new RAII_nomal;
  this->raii_Soc = new RAII_soc;
  this->raii_Pipe = new RAII_pipe;

  this->R_Event_Fd = eventfd(0, EFD_NONBLOCK);
  this->raii_Nomal->vec.push_back({this->R_Event_Fd, "R_Event_Fd"});
  return;
}

Cli::~Cli()
{
  delete this->raii_Nomal;
  delete this->raii_Soc;
  delete this->raii_Pipe;
  return;
}

void Cli::set_Client()
{
  this->C_Soc_Fd = socket(AF_INET, SOCK_STREAM, 0);
  this->raii_Soc->vec.push_back({this->C_Soc_Fd, "C_Soc_Fd"});

  struct sockaddr_in st_addr = {};
  st_addr.sin_family = AF_INET;
  st_addr.sin_port = htons(12345);

  inet_pton(AF_INET, "192.168.37.131", &st_addr.sin_addr);
  socklen_t addr_Len = sizeof(st_addr);

  int ret_C = connect(this->C_Soc_Fd, (struct sockaddr *)&st_addr, addr_Len);
  check::ck(string(__func__) + " connect", ret_C, -1);

  this->createTh_Recv();

  while (this->main_Life)
  {
    string buf;
    getline(cin, buf);
    if (buf == "Exit")
    {
      this->set_Main_Life(false);
      uint64_t wakeUp = 1;
      int ret_w = write(this->R_Event_Fd, &wakeUp, sizeof(wakeUp));
      check::ck(string(__func__) + " write", ret_w, -1);
      continue;
    }
    send_All(buf);
  }

  int ret_J = pthread_join(this->recv_tid, nullptr);
  check::ck(string(__func__) + " pthread_join", ret_J, -1);
}

void Cli::set_Main_Life(bool set)
{
  this->main_Life = set;
}

void Cli::send_All(string &buf)
{
  int send_Len = buf.size();
  int cmp_Send_1 = 0;

  while (4 > cmp_Send_1)
  {
    int ret_Send =
        send(this->C_Soc_Fd, (char *)&send_Len + cmp_Send_1,
             4 - cmp_Send_1, 0);
    if (ret_Send <= 0)
    {
      return;
    }
    cmp_Send_1 += ret_Send;
  }

  int cmp_Send_2 = 0;
  while (send_Len > cmp_Send_2)
  {
    int ret_Send =
        send(this->C_Soc_Fd, buf.c_str() + cmp_Send_2,
             send_Len - cmp_Send_2, 0);
    if (ret_Send <= 0)
    {
      return;
    }
    cmp_Send_2 += ret_Send;
  }
  return;
}

void Cli::createTh_Recv()
{
  int ret_P =
      pthread_create(&this->recv_tid, nullptr,
                     Recv_EntryPoint, (void *)this);
  check::ck_r(string(__func__) + " pthread_create", ret_P, 0);

  // int ret_D = pthread_detach(tid);
  // check::ck_r(string(__func__) + " pthread_detach", ret_D, 0);
  return;
}
void *Cli::Recv_EntryPoint(void *vp)
{
  Cli *p_this = (Cli *)vp;
  try
  {
    p_this->Recv_Loop();
  }
  catch (Exception err)
  {
    int err_code = err.get_err_code();
    string err_name = err.get_err_name();
    string name = err.get_name();
    printf("ERR\nname     :: %s\nerr type :: %s\nerr code :: %d\n",
           name.c_str(), err_name.c_str(), err_code);
    return nullptr;
  }
  return nullptr;
}
void Cli::Recv_Loop()
{
  this->R_Ep_Fd = epoll_create1(0);
  this->raii_Nomal->vec.push_back({this->R_Ep_Fd, "R_Ep_Fd"});

  epoll_data_t ep_D_1 = {};
  ep_D_1.fd = this->C_Soc_Fd;

  struct epoll_event ep_E_1 = {};
  ep_E_1.events = EPOLLERR | EPOLLHUP | EPOLLRDHUP | EPOLLIN;
  ep_E_1.data = ep_D_1;

  epoll_ctl(this->R_Ep_Fd, EPOLL_CTL_ADD, this->C_Soc_Fd, &ep_E_1);

  epoll_data_t ep_D_2 = {};
  ep_D_2.fd = this->R_Event_Fd;

  struct epoll_event ep_E_2 = {};
  ep_E_2.events = EPOLLIN;
  ep_E_2.data = ep_D_2;

  epoll_ctl(this->R_Ep_Fd, EPOLL_CTL_ADD, this->R_Event_Fd, &ep_E_2);

  epoll_event ep_Arr[5];

  while (this->R_Life)
  {
    int ret_ep = epoll_wait(this->R_Ep_Fd, ep_Arr, 5, -1);
    for (int i = 0; i < ret_ep; i++)
    {
      if (ep_Arr[i].data.fd == this->C_Soc_Fd &&
          ep_Arr[i].events & (EPOLLERR | EPOLLHUP))
      {
        this->set_R_Life(false);
        uint64_t g = 1;
        int ret_W = write(this->R_Event_Fd, &g, sizeof(g));
        check::ck(string(__func__) + " write", ret_W, -1);
      }
      else if (ep_Arr[i].data.fd == this->C_Soc_Fd &&
               ep_Arr[i].events & (EPOLLRDHUP))
      {
        this->set_R_Life(false);
        uint64_t g = 1;
        int ret_W = write(this->R_Event_Fd, &g, sizeof(g));
        check::ck(string(__func__) + " write", ret_W, -1);
      }
      else if (ep_Arr[i].data.fd == this->C_Soc_Fd &&
               ep_Arr[i].events & (EPOLLIN))
      {
        cout << " EPOLLIN" << "\n";
        this->recv_File();
      }
      else if (ep_Arr[i].data.fd == this->R_Event_Fd &&
               ep_Arr[i].events & (EPOLLIN))
      {
        cout << "Event Fd EPOLLIN" << "\n";
        this->set_R_Life(false);
        uint64_t g;
        int ret_R = read(this->R_Event_Fd, &g, sizeof(g));
        check::ck(string(__func__) + " read", ret_R, -1);
      }
    }
  }
}

void Cli::set_R_Life(bool set)
{
  this->R_Life = set;
}

void Cli::recv_File()
{
  int recv_Len = 0;
  int cmp_Recv_1 = 0;

  while (4 > cmp_Recv_1)
  {
    int ret_Recv =
        recv(this->C_Soc_Fd,
             (char *)&recv_Len + cmp_Recv_1, 4 - cmp_Recv_1, 0);

    if (ret_Recv <= 0)
    {
      return;
    }

    cmp_Recv_1 += ret_Recv;
  }

  if (recv_Len <= 0)
  {
    return;
  }

  this->R_File_Fd = open("recv_out.zip", O_CREAT | O_TRUNC | O_WRONLY, 0755);
  check::ck(string(__func__) + " open", this->R_File_Fd, -1);

  char buf[4096];
  int total_recv = 0;

  memset(buf, 0, 4096);

  while (total_recv < recv_Len)
  {
    int getSize = min(4096, recv_Len - total_recv);
    int cmp_Recv_2 = 0;
    while (cmp_Recv_2 < getSize)
    {
      int ret_Recv =
          recv(this->C_Soc_Fd,
               buf + cmp_Recv_2, getSize - cmp_Recv_2, 0);

      if (ret_Recv <= 0)
      {
        cout << "Err" << "\n";
        return;
      }

      cmp_Recv_2 += ret_Recv;
      total_recv += ret_Recv;
    }
    int ret_W = write(this->R_File_Fd, buf, getSize);
    if (ret_W == -1)
    {
      check::ck(string(__func__) + " write", ret_W, -1);
    }
  }

  cout << "File Recv ok" << endl;

  return;
}