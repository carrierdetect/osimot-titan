/******************************************************************************
 * Copyright (c) 2000-2026 Ericsson Telecom AB
 * All rights reserved. This program and the accompanying materials
 * are made available under the terms of the Eclipse Public License v2.0
 * which accompanies this distribution, and is available at
 * https://www.eclipse.org/org/documents/epl-2.0/EPL-2.0.html
 *
 * Contributors:
 *   Botond, Baranyi
 *
 ******************************************************************************/

#include "P6.hh"
#include "PortTranslation.hh"

namespace PortTranslation {

P6_PROVIDER::P6_PROVIDER(const char *par_port_name)
	: PORT(par_port_name)
{

}

P6_PROVIDER::~P6_PROVIDER()
{

}

void P6_PROVIDER::set_parameter(const char * /*parameter_name*/,
	const char * /*parameter_value*/)
{

}

/*void P6_PROVIDER::Handle_Fd_Event(int fd, boolean is_readable,
	boolean is_writable, boolean is_error) {}*/

void P6_PROVIDER::Handle_Fd_Event_Error(int /*fd*/)
{

}

void P6_PROVIDER::Handle_Fd_Event_Writable(int /*fd*/)
{

}

void P6_PROVIDER::Handle_Fd_Event_Readable(int /*fd*/)
{

}

/*void P6_PROVIDER::Handle_Timeout(double time_since_last_call) {}*/

void P6_PROVIDER::user_map(const char * /*system_port*/, Map_Params& params)
{
  if (params.get_nof_params() != 1 || params.get_param(0) != c__map__param__log) {
    TTCN_Runtime::setverdict(FAIL, "Missing or invalid map parameters");
  }
}

void P6_PROVIDER::user_unmap(const char * /*system_port*/, Map_Params& /*params*/)
{

}

void P6_PROVIDER::user_start()
{

}

void P6_PROVIDER::user_stop()
{

}

void P6_PROVIDER::outgoing_send(const INTEGER& send_par,
	const BOOLEAN * destination_address)
{
  incoming_message(send_par, destination_address);
}

} /* end of namespace */

