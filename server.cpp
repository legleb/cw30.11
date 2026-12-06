#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include <cstdio>
#include <cstring>
#include <cstdlib>

const int PORT = 12345;

size_t rloop(int & e, SOCKET s, char * b, size_t k) {
  size_t r = 0;
  while (r < k) {
    e = recv(s, b + r, static_cast< int >(k - r), 0);
    if (e <= 0) {
      break;
    }
    r += static_cast< size_t >(e);
  }
  return r;
}

int main() {
  WSADATA wsa;
  int E = WSAStartup(MAKEWORD(2, 2), &wsa);
  if (E) {
    fprintf(stderr, "WSAStartup failed: %d\n", E);
    return 1;
  }

  SOCKET ht = socket(AF_INET, SOCK_STREAM, 0);
  if (ht == INVALID_SOCKET) {
    fprintf(stderr, "socket failed: %d\n", WSAGetLastError());
    WSACleanup();
    return 1;
  }

  sockaddr_in sr{};
  sr.sin_family = AF_INET;
  sr.sin_port = htons(PORT);
  sr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

  if (bind(ht, reinterpret_cast< sockaddr * >(&sr), sizeof(sr)) == SOCKET_ERROR) {
    fprintf(stderr, "bind failed: %d\n", WSAGetLastError());
    closesocket(ht);
    WSACleanup();
    return 1;
  }
  if (listen(ht, 100) == SOCKET_ERROR) {
    fprintf(stderr, "listen failed: %d\n", WSAGetLastError());
    closesocket(ht);
    WSACleanup();
    return 1;
  }

  while (true) {
    SOCKET cl = accept(ht, nullptr, nullptr);
    if (cl == INVALID_SOCKET) {
      break;
    }

    char bf[64] = {};
    auto dt = rloop(E, cl, bf, 63);
    if (dt != 63) {
      fprintf(stderr, "recv filename failed: %d\n", E);
      closesocket(cl);
      continue;
    }

    HANDLE hFile = CreateFileA(bf, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
      FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (hFile == INVALID_HANDLE_VALUE) {
      fprintf(stderr, "CreateFile failed for '%s': %lu\n", bf, GetLastError());
      closesocket(cl);
      continue;
    }

    BOOL ok = TransmitFile(cl, hFile, 0, 0, nullptr, nullptr, 0);
    if (!ok) {
      fprintf(stderr, "TransmitFile failed: %lu\n", GetLastError());
    }

    CloseHandle(hFile);
    closesocket(cl);
  }

  closesocket(ht);
  WSACleanup();
  return 0;
}