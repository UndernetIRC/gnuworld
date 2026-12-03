/**
 * Events.h
 * This file defines the basic network and channel events that
 * the GNUWorld server may distribute to its services clients.
 * Hopefully most of these are pretty self explanatory.
 * This file was originally created by Orlando Bassotto.
 *
 * Copyright (C) 2002 Daniel Karrels <dan@karrels.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307,
 * USA.
 *
 * $Id: events.h,v 1.22 2010/09/05 17:26:35 denspike Exp $
 */

#ifndef __EVENTS_H
#define __EVENTS_H "$Id: events.h,v 1.22 2010/09/05 17:26:35 denspike Exp $"

#include <string>

namespace gnuworld {

/**
 * This is used to enumerate the possible network (non-channel)
 * events that gnuworld will track and deliver to registered
 * clients.
 */
enum {
    EVT_OPER,
    EVT_NETBREAK,
    EVT_NETJOIN,
    EVT_BURST_CMPLT,
    EVT_BURST_ACK,
    EVT_EA_SENT,
    EVT_GLINE,
    EVT_REMGLINE,
    EVT_JUPE,
    EVT_UNJUPE,
    EVT_QUIT,
    EVT_KILL,
    EVT_NICK,
    EVT_CHNICK,
    EVT_ACCOUNT,
    EVT_ACCOUNT_FLAGS,
    EVT_RAW,
    EVT_XQUERY,
    EVT_XREPLY,
    EVT_NETCONF,
    EVT_REMNETCONF,

    // EVT_NOOP must always be last
    EVT_NOOP
};

/**
 * The type used to represent network (non-channel) events.
 */
typedef int eventType;

/**
 * This enumerates the possible channel events that gnuworld will
 * track and deliver to registered clients.
 */
enum {
    EVT_JOIN = EVT_NOOP,
    EVT_PART,
    EVT_SERVERMODE, // when server performs modes.
    EVT_TOPIC,      // passed even if TRACK_TOPIC is disabled
    EVT_KICK,       // moved to xClient::OnNetworkKick()
    EVT_CREATE,
    EVT_BURST
};

/**
 * The type used to store possible channel events.
 */
typedef int channelEventType;

/**
 * Arguments for the various events:
 * EVT_KILL
 *  1) iClient* or iServer* - source, could be NULL
 *  2) iClient* - target
 *  3) string* - reason
 * EVT_QUIT
 *  1) iClient*
 *  2) const std::string* - quit reason (may be empty)
 *  3) const std::vector<std::string>* - names of channels the client was on
 *     (snapshot taken before the client is removed from its channels)
 * EVT_SQUIT
 *  1) iServer* - server being squit
 *  2) string* - source
 *  3) string* - reason
 * EVT_BURST_ACK
 *  1) iServer*
 * EVT_NICK
 *  1) iClient*
 * EVT_NETJOIN
 *  1) iServer* - newly joined server
 *  2) iServer* - newly joined server's uplink server
 * EVT_BURST_ACK
 *  1) iServer*
 * EVT_CHNICK
 *  1) iClient* (nick updated)
 *  2) string* (old nick)
 * EVT_GLINE
 *  1) Gline*
 * EVT_REMGLINE
 *  1) Gline*
 * EVT_ACCOUNT
 *  1) iClient*
 * EVT_XQUERY
 *  1) iServer* source (might add iClient* later)
 *  2) string* - routing
 *  3) string* - command
 * EVT_XREPLY
 *  1) iServer* source
 *  2) string* - routing
 *  3) string* - command
 * EVT_NETCONF
 *  1) iServer* source
 *  2) string* - key
 * EVT_REMNETCONF
 * 1) iServer* source
 * 2) string* - key
 *
 * Channel Events
 * --------------
 * EVT_CREATE
 *  1) iClient*
 * EVT_PART
 *  1) iClient*
 * EVT_KICK
 *  1) iClient*
 * EVT_JOIN
 *  1) iClient*
 *  2) ChannelUser*
 * EVT_BURST
 *  1) iClient*
 *  2) ChannelUser*
 */

const std::string eventNames[] = {
    "Oper Up",                /* EVT_OPER */
    "Net Break",              /* EVT_NETBREAK */
    "Net Join",               /* EVT_NETJOIN */
    "Burst Complete",         /* EVT_BURST_CMPLT */
    "Burst Acknowledge",      /* EVT_BURST_ACK */
    "Burst Acknowledge Sent", /* EVT_EA_SENT */
    "Gline Add",              /* EVT_GLINE */
    "Gline Remove",           /* EVT_REMGLINE */
    "Server Jupe",            /* EVT_JUPE */
    "Server UnJupe",          /* EVT_UNJUPE */
    "Client Quit",            /* EVT_QUIT */
    "Client Kill",            /* EVT_KILL */
    "Client Connect",         /* EVT_NICK */
    "Nick Change",            /* EVT_CHNICK */
    "Account Login",          /* EVT_ACCOUNT */
    "Account Flags",          /* EVT_ACCOUNT_FLAGS */
    "Raw",                    /* EVT_RAW */
    "XQuery",                 /* EVT_XQUERY */
    "XReply",                 /* EVT_XREPLY */
    "Netconf Add",            /* EVT_NETCONF */
    "Netconf Remove",         /* EVT_REMNETCONF */
    "Channel Join",           /* EVT_JOIN */
    "Channel Part",           /* EVT_PART */
    "Channel Mode By Server", /* EVT_SERVERMODE */
    "Channel Topic Change",   /* EVT_TOPIC */
    "Channel Kick",           /* EVT_KICK */
    "Channel Create",         /* EVT_CREATE */
    "Channel Burst"           /* EVT_BURST */
};

static_assert(sizeof(eventNames) / sizeof(eventNames[0]) == EVT_BURST + 1,
              "eventNames must have one entry for every network and channel event");

} // namespace gnuworld

#endif // __EVENTS_H
