/*
	Neutrino-GUI  -   DBoxII-Project

	Copyright (C) 2001 Steffen Hehn 'McClean'
	Homepage: http://dbox.cyberphoria.org/

	Kommentar:

	Dies ist der gemeinsame Nenner der Infobar. Sie liegt in zwei
	Ausfuehrungen vor: der klassischen NI-Fassung (CInfoViewer) und der
	evo-Fassung (CInfoViewerEvo). Welche gebaut wird, sagt
	g_settings.infobar_evo_infoviewer, siehe create(). Alles ausserhalb
	spricht nur mit CInfoViewerBase.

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


#ifndef __infoview_base__
#define __infoview_base__

#include <sectionsdclient/sectionsdclient.h>

#include <driver/neutrino_msg_t.h>
#include <system/settings.h>
#include <string>
#include <zapit/channel.h>
#include <sigc++/signal.h>

class CFrameBuffer;
class Font;

/* What the two infobar implementations have in common: the state the rest of
   the program reads and writes, and the calls it makes. Everything outside
   holds a CInfoViewerBase and never asks which one it got. */
class CInfoViewerBase : public sigc::trackable
{
public:
	enum
	{
		IV_MODE_DEFAULT		= 0,
		IV_MODE_VIRTUAL_ZAP 	= 1,
		IV_MODE_NUMBER_ZAP	= 2
	};/*iv_switch_mode_t*/

	/* the state the outside reads and writes */
	bool     chanready;
	bool     is_visible;
	/* Set by the movie player while sound alone plays: showMovieTitle()
	   paints the bar and returns at once, without fading or sliding it in;
	   the bar stays up and the player keeps the keys. */
	bool     stay_up;
	/* That bar is up: the live channel's EPG events and the update timer
	   leave it alone until killTitle() or showTitle(). */
	bool     movie_up;

	char     aspectRatio;
	uint32_t sec_timer_id;
	bool     SDT_freq_update;

	int      BoxStartX;
	int      BoxStartY;
	int      BoxEndX;
	int      BoxEndY;
	int      ChanInfoX;
	bool     showButtonBar;
	bool     isVolscale;

	std::string	md5_ecmInfo;

	CInfoViewerBase();
	virtual ~CInfoViewerBase();

	/* Builds the infobar the settings ask for; the caller owns it. */
	static CInfoViewerBase *create();

	/* the calls the outside makes */
	virtual void	start() = 0;
	virtual void	showEpgInfo() = 0;
	virtual void	showTitle(CZapitChannel * channel, const bool calledFromNumZap = false, int epgpos = 0, bool forcePaintButtonBar = false) = 0;
	virtual void	showTitle(t_channel_id channel_id, const bool calledFromNumZap = false, int epgpos = 0, bool forcePaintButtonBar = false) = 0;
	virtual void	showMovieTitle(const int playState, const t_channel_id &channel_id, const std::string &title,
	                               const std::string &g_file_epg, const std::string &g_file_epg1,
	                               const int duration, const int curr_pos, const int repeat_mode, const int _zap_mode = IV_MODE_DEFAULT) = 0;
	virtual void	killTitle() = 0;
	/* the progress of what showMovieTitle() shows, the bar alone */
	virtual void	updateMovieProgress(int /*percent*/) {}
	virtual void	showSubchan() = 0;
	virtual int	handleMsg(const neutrino_msg_t msg, neutrino_msg_data_t data) = 0;
	virtual bool	hasTimeout() = 0;
	virtual void	changePB() = 0;
	virtual void	ResetModules(bool kill = false) = 0;
	virtual void	setUpdateTimer(uint64_t interval) = 0;

	/* Told by the caller that owns the screen for a while - the channel list.
	   The bar is behind it then, and the parts of it that hold screen area for
	   as long as they are up (the box it keeps for running recordings) are
	   taken down for that time; they come back with the bar's next update.
	   Nothing to do for the classic bar, which has no such part. */
	virtual void	setScreenCovered(bool /*covered*/) {}

	virtual void	ecmInfoBox_hide() = 0;
	virtual void	ecmInfoBox_show(const char * txt, int w, int h, Font * font) = 0;

	virtual void	showSNR() = 0;

	/* the small answers both give the same way */
	void	setSwitchMode(const int& mode)
	{
		zap_mode = mode;
	}
	int	getSwitchMode()
	{
		return zap_mode;
	}
	void    resetSwitchMode()
	{
		setSwitchMode(IV_MODE_DEFAULT);
	}

	/* Looks up the EPG of the live channel, whatever the bar shows, and sends
	   a message where it is not the one reported last. The message that there
	   is none stays out with only_known. */
	void	reportEPG(const bool only_known = false);
	/* the next EPG is reported in any case */
	void	forgetEPG();
	/* of the live channel, as reported last */
	CSectionsdClient::CurrentNextInfo getCurrentNextInfo() const { return live_info; }

	/* What the web channel that plays says about its stream: title and
	   data, empty while nothing is known. The displays ask from threads of
	   their own, so each caller gets copies. */
	virtual void	getLivestreamInfo(std::string &info1, std::string &info2) = 0;

	/* the bar is up and shows a file, not a channel */
	virtual bool	showsFile() const = 0;

	uint32_t getUpdateTimer(void)
	{
		return lcdUpdateTimer;
	}
	inline t_channel_id get_current_channel_id(void)
	{
		return current_channel_id;
	}

	sigc::signal<void> OnAfterKillTitle;
	sigc::signal<void> OnEnableRadiotext;

protected:
	void	followLive();
	virtual void	showLcdPercentOver() = 0;

	/* what the bar shows, and the front display with it; without a bar it is
	   the live channel */
	t_channel_id	current_channel_id;
	t_channel_id	current_epg_id;
	CSectionsdClient::CurrentNextInfo info_CurrentNext;
	/* the EPG of the live channel, see reportEPG() */
	CSectionsdClient::CurrentNextInfo live_info;
	uint32_t	lcdUpdateTimer;
	int		zap_mode;
};
#endif
