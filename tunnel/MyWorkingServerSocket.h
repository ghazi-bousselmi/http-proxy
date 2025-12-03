#pragma once
#include "MyServerSocket.h"
#include "MyClientSocket.h"

class CMyConnectionsHandler
{
public:
	CMyConnectionsHandler() {};
	~CMyConnectionsHandler() {};

	virtual void onConnexionReceived(CMyClientSocket * received)=0;
};

class CMyWorkingServerSocket :
	public CMyServerSocket
{
	CMyConnectionsHandler * m_h;
public:
	CMyWorkingServerSocket(void);
	~CMyWorkingServerSocket(void);

	void setHandler(CMyConnectionsHandler * h) { m_h = h; }
	virtual void onConnexionReceived(CMyClientSocket * received) { if (m_h) m_h->onConnexionReceived(received); else delete received; }
};
