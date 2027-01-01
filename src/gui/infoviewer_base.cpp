/*
	Neutrino-GUI  -   DBoxII-Project

	Copyright (C) 2001 Steffen Hehn 'McClean'
	Homepage: http://dbox.cyberphoria.org/

	Kommentar:

	Der gemeinsame Teil der Infobar: der Zustand, den beide Ausfuehrungen
	teilen, und die Wahl zwischen ihnen. Siehe infoviewer.h.

	License: GPL

	This program is free software; you can redistribute it and/or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation; either version 2 of the License, or
	(at your option) any later version.

	This program is distributed in the hope that it will be useful,
	but WITHOUT ANY WARRANTY; without even the implied warranty of
	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
	GNU General Public License for more details.

	You should have received a copy of the GNU General Public License
	along with this program; if not, write to the Free Software
	Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
*/

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif
#include "infoviewer_base.h"

#include "infoviewer.h"
#include "infoviewer_evo.h"

#include <global.h>

#include <string.h>

#include <daemonc/remotecontrol.h>
#include <driver/rcinput.h>
#include <eitd/sectionsd.h>
#include <neutrinoMessages.h>

extern CRemoteControl *g_RemoteControl; /* neutrino.cpp */

CInfoViewerBase::CInfoViewerBase()
{
	chanready = false;
	is_visible = false;
	stay_up = false;
	movie_up = false;
	aspectRatio = 0;
	sec_timer_id = 0;
	SDT_freq_update = false;

	BoxStartX = BoxStartY = BoxEndX = BoxEndY = ChanInfoX = 0;
	showButtonBar = false;
	isVolscale = false;

	md5_ecmInfo = "0";

	current_channel_id = 0;
	current_epg_id = 0;
	lcdUpdateTimer = 0;
	zap_mode = IV_MODE_DEFAULT;
}

CInfoViewerBase::~CInfoViewerBase()
{
}

/* The infobar is built once, at start, and lives as long as the program does;
   that is why the setting that picks it says a restart applies. */
CInfoViewerBase *CInfoViewerBase::create()
{
	if (g_settings.infobar_evo_infoviewer)
		return new CInfoViewerEvo();

	return new CInfoViewer();
}

/* no bar on the screen: the front display goes by the live channel */
void CInfoViewerBase::followLive()
{
	current_channel_id = g_RemoteControl->current_channel_id;
	current_epg_id = g_RemoteControl->currentEpgID();
	CEitManager::getInstance()->getCurrentNextServiceKey(current_epg_id, info_CurrentNext);
	showLcdPercentOver ();
}

void CInfoViewerBase::reportEPG(const bool only_known)
{
	// sectionsd does not follow a web channel, whose start asks for the PIN
	if (IS_WEBCHAN(g_RemoteControl->current_channel_id))
		return;

	const t_event_id current_key = live_info.current_uniqueKey;
	const t_event_id next_key = live_info.next_uniqueKey;
	CEitManager::getInstance()->getCurrentNextServiceKey(g_RemoteControl->currentEpgID(), live_info);
	if (!is_visible)
		followLive();

	neutrino_msg_t msg = NeutrinoMessages::EVT_NOEPG_YET;
	if (live_info.current_uniqueKey || live_info.next_uniqueKey) {
		if (live_info.current_uniqueKey == current_key && live_info.next_uniqueKey == next_key)
			return;
		if (live_info.flags & CSectionsdClient::epgflags::has_current)
			msg = NeutrinoMessages::EVT_CURRENTEPG;
		else if (live_info.flags & CSectionsdClient::epgflags::has_next)
			msg = NeutrinoMessages::EVT_NEXTEPG;
	}
	else if (only_known)
		return;
	// without an EPG a message as well, for the parental lock

	const t_channel_id service = g_RemoteControl->current_channel_id & 0xFFFFFFFFFFFFULL;
	char *p = new char[sizeof(t_channel_id)];
	memcpy(p, &service, sizeof(t_channel_id));
	g_RCInput->postMsg(msg, (neutrino_msg_data_t)p, false); // data is pointer to allocated memory
}

void CInfoViewerBase::forgetEPG()
{
	live_info = CSectionsdClient::CurrentNextInfo();
}
