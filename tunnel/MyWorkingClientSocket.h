#pragma once
#include "MyClientSocket.h"

class CMyDataHandler
{
public:
	CMyDataHandler(){};
	~CMyDataHandler(){};

	virtual void onDataRead(CMyClientSocket * s,size_t size,void * data)=0;
	virtual void onConnect(CMyClientSocket * s)=0;
	virtual void onDisconnect(CMyClientSocket * s)=0;
};

class CMyWorkingClientSocket :
	public CMyClientSocket
{
	CMyDataHandler * m_h;
public:
	CMyWorkingClientSocket(void);
	~CMyWorkingClientSocket(void);

	void setHandler(CMyDataHandler * h) { m_h=h; }
	virtual void onConnect()    { if (m_h) m_h->onConnect(this); };
	virtual void onDisconnect() { if (m_h) m_h->onDisconnect(this); };
	virtual void onDataRead(size_t size,void * data) { if (m_h) m_h->onDataRead(this,size,data); };
};
