#include "Sv_File.h"
#include "Support.h"

Sv::Sv()
{
  this->raii_Nomal = new RAII_nomal;
  this->raii_Soc = new RAII_soc;
  this->raii_Pipe = new RAII_pipe;

  this->Sv_Event_Fd = eventfd(0, EFD_NONBLOCK);
  this->raii_Nomal->vec.push_back({this->Sv_Event_Fd, "Sv_Event_Fd"});

  this->RS_Event_Fd = eventfd(0, EFD_NONBLOCK);
  this->raii_Nomal->vec.push_back({this->RS_Event_Fd, "RS_Event_Fd"});
}

Sv::~Sv()
{
  delete this->raii_Nomal;
  delete this->raii_Soc;
  delete this->raii_Pipe;
}

void Sv::set_Sv()
{
  this->Sv_Soc_Fd = socket(AF_INET, SOCK_STREAM, 0);
  this->raii_Soc->vec.push_back({this->Sv_Soc_Fd, "Sv_Soc_Fd"});

  socklen_t opt = 1;
  socklen_t opt_Size = sizeof(opt);
  setsockopt(this->Sv_Soc_Fd, SOL_SOCKET, SO_REUSEADDR, nullptr, opt_Size);

  struct sockaddr_in st_addr = {};
  st_addr.sin_family = AF_INET;
  st_addr.sin_port = htons(12345);

  inet_pton(AF_INET, "192.168.37.131", &st_addr.sin_addr);

  socklen_t addr_Len = sizeof(st_addr);
  int ret_B = bind(this->Sv_Soc_Fd, (struct sockaddr *)&st_addr, addr_Len);
  check::ck_r(string(__func__) + " bind", ret_B, 0);

  listen(this->Sv_Soc_Fd, 10);

  //===============================epoll set===================================
  this->Sv_Ep_Fd = epoll_create1(0);
  this->raii_Nomal->vec.push_back({this->Sv_Ep_Fd, "Sv_Ep_Fd"});

  epoll_data_t ep_D_1 = {};
  ep_D_1.fd = this->Sv_Soc_Fd;

  struct epoll_event ep_E_1 = {};
  ep_E_1.events = EPOLLIN;
  ep_E_1.data = ep_D_1;

  epoll_ctl(this->Sv_Ep_Fd, EPOLL_CTL_ADD, this->Sv_Soc_Fd, &ep_E_1);

  epoll_data_t ep_D_2 = {};
  ep_D_2.fd = this->Sv_Event_Fd;

  struct epoll_event ep_E_2 = {};
  ep_E_2.events = EPOLLIN;
  ep_E_2.data = ep_D_2;

  epoll_ctl(this->Sv_Ep_Fd, EPOLL_CTL_ADD, this->Sv_Event_Fd, &ep_E_2);

  epoll_event ep_Arr[5];

  while (this->Sv_Life)
  {
    int ret_ep = epoll_wait(this->Sv_Ep_Fd, ep_Arr, 5, -1);

    for (int i = 0; i < ret_ep; i++)
    {
      if (ep_Arr[i].data.fd == this->Sv_Soc_Fd)
      {
        this->RS_CliSoc_Fd = accept(this->Sv_Soc_Fd, nullptr, nullptr);
        this->raii_Soc->vec.push_back({this->RS_CliSoc_Fd, "Sv_CliSoc_Fd"});
        this->createTh_Recv_Send();
      }
      else if (ep_Arr[i].data.fd == this->Sv_Event_Fd)
      {
        this->set_Sv_Life(false);
        this->set_RS_Life(false);
        uint64_t g;
        int ret_R = read(this->Sv_Event_Fd, &g, sizeof(g));
        check::ck(string(__func__) + " read", ret_R, -1);
      }
    }
  }

  epoll_ctl(this->Sv_Ep_Fd, EPOLL_CTL_DEL, this->Sv_Soc_Fd, nullptr);
  epoll_ctl(this->Sv_Ep_Fd, EPOLL_CTL_DEL, this->Sv_Event_Fd, nullptr);

  int ret_j = pthread_join(this->RS_tid, nullptr);
  check::ck_r(string(__func__) + " pthread_join", ret_j, 0);
  return;
}

void Sv::set_Sv_Life(bool set)
{
  this->Sv_Life = set;
}

void Sv::recv_All()
{
  int recv_Len = 0;
  int cmp_Recv_1 = 0;

  while (4 > cmp_Recv_1)
  {
    int ret_Recv =
        recv(this->RS_CliSoc_Fd,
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

  int cmp_Recv_2 = 0;
  char *buf = new char[recv_Len + 1];
  memset(buf, 0, recv_Len + 1);

  while (recv_Len > cmp_Recv_2)
  {
    int ret_Recv =
        recv(this->RS_CliSoc_Fd,
             buf + cmp_Recv_2, recv_Len - cmp_Recv_2, 0);

    if (ret_Recv <= 0)
    {
      delete[] buf;
      return;
    }

    cmp_Recv_2 += ret_Recv;
  }

  buf[recv_Len] = '\0';

  cout << buf << endl;
  cout << "File Send ... ... ...." << endl;

  delete[] buf;
  return;
}

void Sv::send_File()
{
  this->file_Fd = open("File_Send.zip", O_RDONLY);
  check::ck(string(__func__) + " open", this->file_Fd, -1);
  this->raii_Nomal->vec.push_back({this->file_Fd, "file_Fd"});

  off_t file_Size = lseek(this->file_Fd, 0, SEEK_END);
  cout << file_Size << endl;

  int send_Len = file_Size;
  lseek(this->file_Fd, 0, SEEK_SET);

  int cmp_Send_1 = 0;
  while (4 > cmp_Send_1)
  {
    int ret_Send =
        send(this->RS_CliSoc_Fd, (char *)&send_Len + cmp_Send_1,
             4 - cmp_Send_1, 0);
    check::ck(string(__func__) + " send", ret_Send, -1);
    if (ret_Send <= 0)
    {
      return;
    }
    cmp_Send_1 += ret_Send;
  }

  char buf_F[4096];
  memset(buf_F, 0, 4096);
  int total_send = 0;

  while (file_Size > total_send)
  {
    int cmp_Send_2 = 0;
    int ret_rd = read(this->file_Fd, buf_F, 4096);
    // check::ck(string(__func__) + " read", ret_rd, -1);

    if (ret_rd == -1)
    {
      check::ck(string(__func__) + " read", ret_rd, -1);
    }

    while (ret_rd > cmp_Send_2)
    {
      int ret_Send =
          send(this->RS_CliSoc_Fd, buf_F + cmp_Send_2,
               ret_rd - cmp_Send_2, 0);
      // check::ck(string(__func__) + " send", ret_Send, -1);
      if (ret_Send <= 0)
      {
        return;
      }
      cmp_Send_2 += ret_Send;
      total_send += ret_Send;
    }
  }

  cout << "File sned ok" << "\n";
  return;
}

void Sv::createTh_Recv_Send()
{
  int ret_P =
      pthread_create(&this->RS_tid, nullptr,
                     Recv_Send_EntryPoint, (void *)this);
  check::ck_r(string(__func__) + " pthread_create", ret_P, 0);

  // int ret_D = pthread_detach(tid);
  // check::ck_r(string(__func__) + " pthread_detach", ret_D, 0);
  return;
}

void *Sv::Recv_Send_EntryPoint(void *vp)
{
  Sv *p_this = (Sv *)vp;
  try
  {
    p_this->Recv_Send_Loop();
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

void Sv::Recv_Send_Loop()
{
  this->RS_Ep_Fd = epoll_create1(0);
  this->raii_Nomal->vec.push_back({this->RS_Ep_Fd, "RS_Ep_Fd"});

  epoll_data_t ep_D_1 = {};
  ep_D_1.fd = this->RS_CliSoc_Fd;

  struct epoll_event ep_E_1 = {};
  ep_E_1.events = EPOLLERR | EPOLLHUP | EPOLLRDHUP | EPOLLIN;
  ep_E_1.data = ep_D_1;

  epoll_ctl(this->RS_Ep_Fd, EPOLL_CTL_ADD, this->RS_CliSoc_Fd, &ep_E_1);

  epoll_data_t ep_D_2 = {};
  ep_D_2.fd = this->RS_Event_Fd;

  struct epoll_event ep_E_2 = {};
  ep_E_2.events = EPOLLIN;
  ep_E_2.data = ep_D_2;

  epoll_ctl(this->Sv_Ep_Fd, EPOLL_CTL_ADD, this->Sv_Event_Fd, &ep_E_2);

  epoll_event ep_Arr[5];

  while (this->RS_Life)
  {
    int ret_ep = epoll_wait(this->RS_Ep_Fd, ep_Arr, 5, -1);
    for (int i = 0; i < ret_ep; i++)
    {
      if (ep_Arr[i].data.fd == this->RS_CliSoc_Fd &&
          ep_Arr[i].events & (EPOLLERR | EPOLLHUP))
      {
        cout << "EPOLLERR | EPOLLHUP" << "\n";
        this->set_RS_Life(false);
        this->set_Sv_Life(false);
        uint64_t g = 1;
        int ret_W = write(this->Sv_Event_Fd, &g, sizeof(g));
        check::ck(string(__func__) + " write", ret_W, -1);
      }
      else if (ep_Arr[i].data.fd == this->RS_CliSoc_Fd &&
               ep_Arr[i].events & (EPOLLRDHUP))
      {
        cout << "EPOLLRDHUP" << "\n";
        this->set_RS_Life(false);
        this->set_Sv_Life(false);
        uint64_t g = 1;
        int ret_W = write(this->Sv_Event_Fd, &g, sizeof(g));
        check::ck(string(__func__) + " write", ret_W, -1);
      }
      else if (ep_Arr[i].data.fd == this->RS_CliSoc_Fd &&
               ep_Arr[i].events & (EPOLLIN))
      {
        cout << "EPOLLIN" << "\n";
        this->recv_All();
        // this->send_File();
        this->send_File_func();
      }
    }
  }
}

void Sv::set_RS_Life(bool set)
{
  this->RS_Life = set;
  return;
}

void Sv::send_File_func()
{
  this->file_Fd = open("File_Send.zip", O_RDONLY);
  check::ck(string(__func__) + " open", this->file_Fd, -1);
  this->raii_Nomal->vec.push_back({this->file_Fd, "file_Fd"});

  off_t file_Size = lseek(this->file_Fd, 0, SEEK_END);
  cout << file_Size << endl;

  int send_Len = file_Size;
  lseek(this->file_Fd, 0, SEEK_SET);

  int cmp_Send_1 = 0;
  while (4 > cmp_Send_1)
  {
    int ret_Send =
        send(this->RS_CliSoc_Fd, (char *)&send_Len + cmp_Send_1,
             4 - cmp_Send_1, 0);
    check::ck(string(__func__) + " send", ret_Send, -1);
    if (ret_Send <= 0)
    {
      return;
    }
    cmp_Send_1 += ret_Send;
  }

  int cmp_send_2 = 0;
  while (file_Size > cmp_send_2)
  {
    ssize_t ret_sf = sendfile(this->RS_CliSoc_Fd, this->file_Fd, NULL, file_Size - cmp_send_2);
    check::ck(string(__func__) + " sendfile", ret_sf, (ssize_t)-1);

    if (ret_sf == 0)
    {
      break;
    }

    cmp_send_2 += ret_sf;
  }
  cout << "File FUNC ok" << "\n";
}