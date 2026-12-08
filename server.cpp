
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>

#include <iostream>

#pragma comment(lib, "Ws2_32.lib")

int main(int argc, char *argv[])
{
  if (argc != 3)
  {
    std::cerr << "Usage: server <port> <output_file>\n";
    return 1;
  }

  WSADATA wsa{};
  if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
  {
    std::cerr << "WSAStartup failed\n";
    return 1;
  }

  addrinfo hints{};
  hints.ai_family = AF_INET;
  hints.ai_socktype = SOCK_STREAM;
  hints.ai_protocol = IPPROTO_TCP;
  hints.ai_flags = AI_PASSIVE;

  addrinfo *result = nullptr;

  if (getaddrinfo(nullptr, argv[1], &hints, &result) != 0)
  {
    std::cerr << "getaddrinfo failed\n";
    WSACleanup();
    return 1;
  }

  SOCKET server = socket(
      result->ai_family,
      result->ai_socktype,
      result->ai_protocol);

  if (server == INVALID_SOCKET)
  {
    std::cerr << "socket failed\n";
    freeaddrinfo(result);
    WSACleanup();
    return 1;
  }

  if (bind(server, result->ai_addr, static_cast<int>(result->ai_addrlen)) == SOCKET_ERROR)
  {
    std::cerr << "bind failed\n";
    closesocket(server);
    freeaddrinfo(result);
    WSACleanup();
    return 1;
  }

  freeaddrinfo(result);

  if (listen(server, SOMAXCONN) == SOCKET_ERROR)
  {
    std::cerr << "listen failed\n";
    closesocket(server);
    WSACleanup();
    return 1;
  }

  std::cout << "Waiting for connection...\n";

  SOCKET client = accept(server, nullptr, nullptr);

  if (client == INVALID_SOCKET)
  {
    std::cerr << "accept failed\n";
    closesocket(server);
    WSACleanup();
    return 1;
  }

  HANDLE output = CreateFileA(
      argv[2],
      GENERIC_WRITE,
      0,
      nullptr,
      CREATE_ALWAYS,
      FILE_ATTRIBUTE_NORMAL,
      nullptr);

  if (output == INVALID_HANDLE_VALUE)
  {
    std::cerr << "CreateFile failed: " << GetLastError() << '\n';
    closesocket(client);
    closesocket(server);
    WSACleanup();
    return 1;
  }

  char buffer[65536];
  int received = 0;
  bool success = true;

  while ((received = recv(client, buffer, sizeof(buffer), 0)) > 0)
  {
    DWORD offset = 0;

    while (offset < static_cast< DWORD >(received))
    {
      DWORD written = 0;

      if (!WriteFile(
              output,
              buffer + offset,
              received - offset,
              &written,
              nullptr) ||
          written == 0)
      {
        std::cerr << "WriteFile failed\n";
        success = false;
        break;
      }

      offset += written;
    }

    if (!success)
    {
      break;
    }
  }

  if (received == SOCKET_ERROR)
  {
    std::cerr << "recv failed: " << WSAGetLastError() << '\n';
    success = false;
  }

  CloseHandle(output);
  closesocket(client);
  closesocket(server);
  WSACleanup();

  if (success)
  {
    std::cout << "File received successfully!\n";
  }

  return success ? 0 : 1;
}
