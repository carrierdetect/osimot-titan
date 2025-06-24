/******************************************************************************
 * Copyright (c) 2000-2025 Ericsson Telecom AB
 * All rights reserved. This program and the accompanying materials
 * are made available under the terms of the Eclipse Public License v2.0
 * which accompanies this distribution, and is available at
 * https://www.eclipse.org/org/documents/epl-2.0/EPL-2.0.html
 *
 * Contributors:
 *   Botond, Baranyi
 *
 ******************************************************************************/

#include "PT5.hh"

namespace PortTranslation {

PT5::PT5(const char *par_port_name)
	: PT5_BASE(par_port_name)
{

}

PT5::~PT5()
{

}

void PT5::set_parameter(const char * /*parameter_name*/,
	const char * /*parameter_value*/)
{

}

/*void PT5::Handle_Fd_Event(int fd, boolean is_readable,
	boolean is_writable, boolean is_error) {}*/

void PT5::Handle_Fd_Event_Error(int /*fd*/)
{

}

void PT5::Handle_Fd_Event_Writable(int /*fd*/)
{

}

void PT5::Handle_Fd_Event_Readable(int /*fd*/)
{

}

/*void PT5::Handle_Timeout(double time_since_last_call) {}*/

void PT5::user_map(const char * /*system_port*/, Map_Params& /*params*/)
{

}

void PT5::user_unmap(const char * /*system_port*/, Map_Params& /*params*/)
{

}

void PT5::user_start()
{

}

void PT5::user_stop()
{

}

void PT5::outgoing_send(const CHARSTRING& /*send_par*/,
	const BOOLEAN * /*destination_address*/)
{

}

} /* end of namespace */

