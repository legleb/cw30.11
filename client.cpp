#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include <cstdio>
#include <cstring>
#include <cstdlib>

const int PORT = 12345;

int main(int ac, char ** av) {
  if (ac != 2) {
    fprintf(stderr, "usage: %s <file_path>\n", av[0]);
    return 1;
  }

  WSADATA wsa;
  int E = WSAStartup(MAKEWORD(2, 2), &wsa);
  if (E) {
    fprintf(stderr, "WSAStartup failed: %d\n", E);
    return 1;
  }

  SOCKET cl = socket(AF_INET, SOCK_STREAM, 0);
  if (cl == INVALID_SOCKET) {
    fprintf(stderr, "socket failed: %d\n", WSAGetLastError());
    WSACleanup();
    return 1;
  }

  sockaddr_in sr{};
  sr.sin_family = AF_INET;
  sr.sin_port = htons(PORT);
  sr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

  if (connect(cl, reinterpret_cast< sockaddr * >(&sr), sizeof(sr)) == SOCKET_ERROR) {
    fprintf(stderr, "connect failed: %d\n", WSAGetLastError());
    closesocket(cl);
    WSACleanup();
    return 1;
  }

  char nm[64] = {};
  strncpy(nm, av[1], 63);

  size_t sent = 0;
  while (sent < 63) {
    int n = send(cl, nm + sent, static_cast< int >(63 - sent), 0);
    if (n <= 0) {
      fprintf(stderr, "send failed: %d\n", WSAGetLastError());
      closesocket(cl);
      WSACleanup();
      return 1;
    }
    sent += static_cast< size_t >(n);
  }

  closesocket(cl);
  WSACleanup();
  return 0;
}