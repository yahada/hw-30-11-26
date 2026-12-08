
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <mswsock.h>

#include <iostream>

#pragma comment(lib, "Ws2_32.lib")
#pragma comment(lib, "Mswsock.lib")

int main(int argc, char *argv[])
{
  if (argc != 4)
  {
    std::cerr << "Usage: client <ip> <port> <input_file>\n";
    return 1;
  }

  WSADATA wsa{};

  if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
  {
    std::cerr << "WSAStartup failed\n";
    return 1;
  }

  HANDLE file = CreateFileA(
      argv[3],
      GENERIC_READ,
      FILE_SHARE_READ,
      nullptr,
      OPEN_EXISTING,
      FILE_ATTRIBUTE_NORMAL,
      nullptr);

  if (file == INVALID_HANDLE_VALUE)
  {
    std::cerr << "CreateFile failed: " << GetLastError() << '\n';
    WSACleanup();
    return 1;
  }

  addrinfo hints{};
  hints.ai_family = AF_INET;
  hints.ai_socktype = SOCK_STREAM;
  hints.ai_protocol = IPPROTO_TCP;

  addrinfo *result = nullptr;

  if (getaddrinfo(argv[1], argv[2], &hints, &result) != 0)
  {
    std::cerr << "getaddrinfo failed\n";
    CloseHandle(file);
    WSACleanup();
    return 1;
  }

  SOCKET client = INVALID_SOCKET;

  for (addrinfo *ptr = result; ptr != nullptr; ptr = ptr->ai_next)
  {
    client = WSASocketA(
        ptr->ai_family,
        ptr->ai_socktype,
        ptr->ai_protocol,
        nullptr,
        0,
        0);

    if (client == INVALID_SOCKET)
    {
      continue;
    }

    if (connect(
            client,
            ptr->ai_addr,
            static_cast<int>(ptr->ai_addrlen)) == 0)
    {
      break;
    }

    closesocket(client);
    client = INVALID_SOCKET;
  }

  freeaddrinfo(result);

  if (client == INVALID_SOCKET)
  {
    std::cerr << "Connection failed: " << WSAGetLastError() << '\n';
    CloseHandle(file);
    WSACleanup();
    return 1;
  }

  std::cout << "Connected to server\n";

  BOOL success = TransmitFile(client, file, 0, 0, nullptr, nullptr, 0);

  if (!success)
  {
    std::cerr << "TransmitFile failed: " << WSAGetLastError() << '\n';
  }
  else
  {
    std::cout << "File sent successfully!\n";
  }

  shutdown(client, SD_SEND);

  CloseHandle(file);
  closesocket(client);
  WSACleanup();

  return success ? 0 : 1;
}
