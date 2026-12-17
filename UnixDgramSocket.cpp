/*
 *   Copyright (C) 2019,2026 by Thomas Early N7TAE
 *
 *   This program is free software; you can redistribute it and/or modify
 *   it under the terms of the GNU General Public License as published by
 *   the Free Software Foundation; either version 2 of the License, or
 *   (at your option) any later version.
 *
 *   This program is distributed in the hope that it will be useful,
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *   GNU General Public License for more details.
 *
 *   You should have received a copy of the GNU General Public License
 *   along with this program; if not, write to the Free Software
 *   Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
 */

#include <iostream>
#include <thread>
#include <chrono>
#include <string.h>
#include <unistd.h>
#include <cstring>
#include <errno.h>
#include <sys/socket.h>

#include "UnixDgramSocket.h"

CUnixDgramReader::CUnixDgramReader() : m_fd(-1) {}

CUnixDgramReader::~CUnixDgramReader()
{
	Close();
}

bool CUnixDgramReader::Open(const std::string &name)	// returns true on failure
{
	m_fd = socket(AF_UNIX, SOCK_DGRAM, 0);
	if (m_fd < 0) {
		std::cerr << "ERROR opening " << name << ": " << strerror(errno) << std::endl;
		return true;
	}

	struct sockaddr_un addr;
	memset(&addr, 0, sizeof(addr));
	addr.sun_family = AF_UNIX;
	strncpy(addr.sun_path+1, name.c_str(), name.size());

	int rval = bind(m_fd, (struct sockaddr *)&addr, offsetof(sockaddr_un, sun_path) + 1 + name.size());
	if (rval < 0) {
		std::cerr << " ERROR binding " << name << ": " << strerror(errno) << std::endl;
		close(m_fd);
		m_fd = -1;
		return true;
	}
	m_name.assign(name);
	return false;
}

ssize_t CUnixDgramReader::Read(void *buf, size_t size)
{
	if (m_fd < 0)
		return -1;
	ssize_t len = read(m_fd, buf, size);
	if (len < 1) {
		if (0 == len)
			std::cerr << "ERROR reading " << m_name << " returned EOF" << std::endl;
		else
			std::cerr << "ERROR reading " << m_name << ": " << strerror(errno) << std::endl;
	}
	return len;
}

void CUnixDgramReader::Close()
{
	if (m_fd >= 0)
		close(m_fd);
	m_fd = -1;
}

int CUnixDgramReader::GetFD()
{
	return m_fd;
}

CUnixDgramWriter::CUnixDgramWriter() {}

CUnixDgramWriter::~CUnixDgramWriter() {}

void CUnixDgramWriter::SetUp(const std::string &name)	// returns true on failure
{
	// setup the socket address
	memset(&m_addr, 0, sizeof(m_addr));
	m_addr.sun_family = AF_UNIX;
	strncpy(m_addr.sun_path+1, name.c_str(), name.size());
	m_name.assign(name);
}

ssize_t CUnixDgramWriter::Write(const void *buf, size_t size) const
{
	// open the socket
	ssize_t written = 0;
	int fd = socket(AF_UNIX, SOCK_DGRAM, 0);
	if (fd < 0) {
		std::cerr << "ERROR opening " << m_name << ": " << strerror(errno) << std::endl;
	} else {
		// connect to the receiver
		int rval = connect(fd, (struct sockaddr *)&m_addr, offsetof(sockaddr_un, sun_path)+m_name.size()+1);
		if (rval < 0) {
			std::cerr << "connect() failed for " << m_name << ": " << strerror(errno) << std::endl;
		} else {
			written = write(fd, buf, size);
			if (written != ssize_t(size)) {
				std::cerr << "ERROR writing on " << m_name << ": ";
				if (written < 0)
					std::cerr << strerror(errno) << std::endl;
				else if (written == 0)
					std::cerr << " sent nothing" << std::endl;
				else
					std::cerr << " only wrote " << written << " bytes, should be " << size << std::endl;
			}
		}
		close(fd);
	}
	return written;
}
