#ifndef WINSIMPLE_NETWORK_HPP
#define WINSIMPLE_NETWORK_HPP

#include <winsock2.h>
#include <WS2tcpip.h>
#include <string>
#include <iostream>
#include <cstdint>

#pragma comment (lib, "ws2_32.lib")

namespace ws
{
	class WinsockInit 
	{
		public:
		WinsockInit(); 
		~WinsockInit(); 
		
		WinsockInit(const WinsockInit&) = delete;
		WinsockInit& operator=(const WinsockInit&) = delete;
	};

	
	class Socket
	{
		public:
		
		Socket(int family = AF_INET6);
		~Socket();
		explicit Socket(SOCKET s);
		
		Socket(Socket&& o) noexcept; 
		Socket& operator=(Socket&& o) noexcept; 
		Socket(const Socket&) = delete;
		Socket& operator=(const Socket&) = delete;

		enum class Event
		{
			Closed,
			Nothing,
			Connection,
			Data
		};
		
		enum class Role
		{None,Connection,Listener};
		
		
		Event pollEvent();
		bool isValid();
		Socket accept();
		SOCKET getHandle();
		
		
		bool setBlocking(bool on = true);
		bool listen(int maximumConnects = SOMAXCONN);
		bool bind(const std::string &ip,uint16_t port);
		bool connect(const std::string &ip,uint16_t port);
		
		int sendData(const void* data,int len);
		int getData(void* buf,int len);
		
		std::string getIP();
		std::string getPort();
		std::string getPeerIP();
		std::string getPeerPort();
		
		bool setIPV6Only(bool on = true);
		int getFamily();
		
		private:
		void close();

		static bool sockAddrInfo(SOCKET s, bool peer, sockaddr_storage& out,int& outLength)
		{
			outLength = sizeof(out);
			return (peer ? 
			::getpeername(s, reinterpret_cast<sockaddr*>(&out), &outLength)
			: 
			::getsockname(s, reinterpret_cast<sockaddr*>(&out), &outLength)) == 0;
		}
		
		//get the ip and port from the given ip string.
		static bool hostAndService(const sockaddr_storage& a, int len, std::string& host, std::string& port)
		{
			char h[NI_MAXHOST] = {};   // 1025 on windows
			char s[NI_MAXSERV] = {};   // 32
			int rc = ::getnameinfo(
				reinterpret_cast<const sockaddr*>(&a), len,
				h,sizeof(h),
				s,sizeof(s),
				NI_NUMERICHOST | NI_NUMERICSERV);
			if(rc != 0) return false;
			host = h;
			port = s;
			return true;
		}		

		
		int m_family = AF_INET6;
		Role m_role = Role::None;
		SOCKET m_sock = INVALID_SOCKET;
	};


	#ifdef WINSIMPLE_NETWORK_IMPL
	
	inline WinsockInit winsockInit;
	
	WinsockInit::WinsockInit() 
	{
		WSADATA d;
		if(WSAStartup(MAKEWORD(2, 2), &d) != 0)
			std::cerr << "\nWinsimple Error: WSAStartup failed\n";
	}
	
	WinsockInit::~WinsockInit() 
	{ WSACleanup(); }	
	
	
	Socket::Socket(int family) : m_family(family)
	{
		m_sock = ::socket(family,SOCK_STREAM,IPPROTO_TCP);
		if(m_sock == INVALID_SOCKET)
			std::cerr << "\nWinsimple Error: socket() failed: " << WSAGetLastError() << "\n";
		else			
			setIPV6Only(false);
	}	

	Socket::Socket(SOCKET s) : m_sock(s)
	{
		sockaddr_storage a{};
		int len = sizeof(a);
		//get the local address data of the socket.
		if(::getsockname(s, reinterpret_cast<sockaddr*>(&a), &len) == 0)
			m_family = a.ss_family;
	}
	
	Socket::~Socket()
	{close();}

	Socket::Socket(Socket&& o) noexcept : m_family(o.m_family),m_role(o.m_role),m_sock(o.m_sock)
	{ o.m_family = AF_INET6; o.m_role = Role::None; o.m_sock = INVALID_SOCKET;}

	Socket& Socket::operator=(Socket&& o) noexcept 
	{
		if(this != &o) 
		{ 
			close(); 
			m_sock = o.m_sock;
			m_role = o.m_role;
			m_family = o.m_family;
			o.m_family = AF_INET6;
			o.m_sock = INVALID_SOCKET;
			o.m_role = Role::None;
		}
		return *this;
	}
	
	
	
	bool Socket::bind(const std::string& host,uint16_t port)
	{
		addrinfo hints{};
		hints.ai_family = m_family;
		hints.ai_socktype = SOCK_STREAM;
		hints.ai_protocol = IPPROTO_TCP;
		hints.ai_flags = AI_PASSIVE; 
		
		addrinfo* res = nullptr;
		std::string p = std::to_string(port);
		
		if(::getaddrinfo(host.empty() ? nullptr : host.c_str(),p.c_str(),&hints,&res) != 0)
			return false;
		
		bool ok = false;
		for(addrinfo* a = res;a;a = a->ai_next)
		{
			if(::bind(m_sock,a->ai_addr,static_cast<int>(a->ai_addrlen)) == 0)
			{
				ok = true;
				break;
			}
		}
		freeaddrinfo(res);
		return ok;
	}
	
	bool Socket::connect(const std::string& host, uint16_t port)
	{
		addrinfo hints{};
		hints.ai_family = m_family;
		hints.ai_socktype = SOCK_STREAM;
		hints.ai_protocol = IPPROTO_TCP;

		addrinfo* res = nullptr;
		std::string p = std::to_string(port);
		if(::getaddrinfo(host.c_str(),p.c_str(),&hints,&res) != 0)
			return false;

		bool ok = false;
		for(addrinfo* a = res; a; a = a->ai_next) 
		{
			if(::connect(m_sock,a->ai_addr,static_cast<int>(a->ai_addrlen)) == 0) 
			{ 
				ok = true; 
				break; 
			}
		}
		freeaddrinfo(res);
		if(ok) m_role = Role::Connection;
		return ok;
	}
	
	bool Socket::listen(int maximumConnects)
	{
		//SOMAXCONN means SOCKET MAXIMUM CONNECTS.
		if(::listen(m_sock,maximumConnects) != 0) return false;
		m_role = Role::Listener;
		return true;
	}		
	
	bool Socket::isValid()
	{return m_sock != INVALID_SOCKET;}
	
	SOCKET Socket::getHandle()
	{return m_sock;}
	
	Socket Socket::accept()
	{
		SOCKET s = ::accept(m_sock,nullptr,nullptr);
		Socket result(s);
		if(result.isValid()) result.m_role = Role::Connection;
		return result;
	}
	
	bool Socket::setBlocking(bool on)
	{
		u_long v = on ? 0u : 1u;
		return ioctlsocket(m_sock,FIONBIO,&v) == 0;
	}

	int Socket::sendData(const void* data,int len)
	{return ::send(m_sock,static_cast<const char*>(data),len,0);}
	
	int Socket::getData(void* buf,int len)
	{return ::recv(m_sock,static_cast<char*>(buf),len,0);}
	
	void Socket::close()
	{
		if(isValid()) 
			::closesocket(m_sock); 
		m_sock = INVALID_SOCKET; 
		m_role = Role::None;
	}
	
	
	ws::Socket::Event Socket::pollEvent()
	{
		if(!isValid()) return Event::Closed;
		if(m_role == Role::None) return Event::Nothing;
		
		fd_set fd;
		FD_ZERO(&fd);
		FD_SET(m_sock,&fd);
		
		timeval timeout = {0,0};//return immediately
		int result = select(0,&fd,nullptr,nullptr,&timeout);
		
		if(result == SOCKET_ERROR) return Event::Closed;
		
		if(result <= 0 || !FD_ISSET(m_sock,&fd)) return Event::Nothing;
		
		if(m_role == Role::Listener) return Event::Connection;
		
		u_long avail = 0;
		if(ioctlsocket(m_sock,FIONREAD,&avail) == SOCKET_ERROR)
			return Event::Closed;
		return (avail > 0) ? Event::Data : Event::Closed;
	}
	
	std::string Socket::getIP()
	{
		sockaddr_storage a{}; int len = 0;
		std::string h,p;//h for host. p for port.
		return (sockAddrInfo(m_sock, false, a, len) && hostAndService(a, len, h, p)) ? h : std::string{};
	}

	std::string Socket::getPort()
	{
		sockaddr_storage a{}; int len = 0;
		std::string h, p;
		return (sockAddrInfo(m_sock, false, a, len) && hostAndService(a, len, h, p)) ? p : std::string{};
	}

	std::string Socket::getPeerIP()
	{
		sockaddr_storage a{}; int len = 0;
		std::string h, p;
		return (sockAddrInfo(m_sock, true, a, len) && hostAndService(a, len, h, p)) ? h : std::string{};
	}

	std::string Socket::getPeerPort()
	{
		sockaddr_storage a{}; int len = 0;
		std::string h, p;
		return (sockAddrInfo(m_sock, true, a, len) && hostAndService(a, len, h, p)) ? p : std::string{};
	}
	
	bool Socket::setIPV6Only(bool on)
	{
		if(m_sock == INVALID_SOCKET || m_family != AF_INET6)
			return false;
		
		BOOL v = on ? TRUE : FALSE;
		return ::setsockopt(m_sock, IPPROTO_IPV6, IPV6_V6ONLY,reinterpret_cast<const char*>(&v), sizeof(v)) == 0;
	}

	int Socket::getFamily()
	{return m_family;}
	

	
	#endif
}

#endif