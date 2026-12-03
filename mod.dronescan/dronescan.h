/**
 * dronescan.h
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
 */

#ifndef DRONESCAN_H
#define DRONESCAN_H "$Id: dronescan.h,v 1.38 2009/05/28 10:37:31 hidden1 Exp $"

#include <deque>
#include <list>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "client.h"

#include "clientData.h"
#include "jfChannel.h"
#include "dbHandle.h"
#include "sqlSpamEvent.h"
#include "sqlSpamRule.h"
#include "sqlSpamAction.h"
#include "sqlSpamRuleAction.h"
#include "sqlSpamExclusion.h"
#include "sqlSpyClient.h"
#include "sqlMonitoredChannel.h"
#include "glineData.h"

// PCRE2 for regex-based spam event matching
#define PCRE2_CODE_UNIT_WIDTH 8
#include <pcre2.h>

#ifdef ENABLE_LOG4CPLUS
#include <log4cplus/loglevel.h>
#include <log4cplus/configurator.h>
#include <iomanip>

#define JF_GLINED "gnuworld.ds.jf.glined"
#define JF_CSERVICE "gnuworld.ds.jf.cservice"
#define SPAM_ACTION "gnuworld.ds.spam.action"
#define DS_EVENT "gnuworld.ds.event"

#endif
#define RecentlyGlinedIpsSize 150

namespace gnuworld {

class EConfig;
class Timer;

namespace ds {

class activeChannel;
class Command;
class sqlFakeClient;
class sqlUser;
class sqlSpamEvent;
class sqlSpamRule;
class sqlSpamAction;
class sqlSpamRuleAction;
class sqlSpamExclusion;
class sqlSpyClient;
class sqlMonitoredChannel;
class Test;

enum DS_STATE { BURST, RUN };

enum LOG_TYPE { DBG, INFO, WARN, ERR };

struct JCFLOODCLIENTS {
    std::list<std::string> log;
    std::list<std::string> chans;
    std::list<std::string> nicks;
    int count;
    int ctime;
};

class dronescan : public xClient {
  public:
    /** Constructor receives a configuration file name. */
    dronescan(const std::string&);

    /** Destructor to clean up after ourselves. */
    inline virtual ~dronescan();

    /***********************************************************
     ** O V E R R I D E N   X C L I E N T   F U N C T I O N S **
     ***********************************************************/

    /** This method is called when we have attached to the xServer. */
    virtual void OnAttach();

    /** This method is called after server connection. */
    virtual void BurstChannels();

    /** This is called when we receive a CTCP */
    virtual void OnCTCP(iClient*, const std::string&, const std::string&, bool);

    /** This is called when a fake client receives a CTCP */
    virtual void OnFakeCTCP(iClient* Sender, iClient* Target, const std::string& CTCP,
                            const std::string& Message, bool Secure);

    /** This is called when we receive a channel CTCP */
    virtual void OnChannelCTCP(iClient* Sender, Channel* theChan, const std::string& CTCPCommand,
                               const std::string& Message);

    /** This is called when a fake client receives a channel CTCP */
    virtual void OnFakeChannelCTCP(iClient* Sender, iClient* Target, Channel* theChan,
                                   const std::string& CTCPCommand, const std::string& Message);

    /** Receive network events. */
    virtual void OnEvent(const eventType&, void*, void*, void*, void*);

    /** Receive channel events. */
    virtual void OnChannelEvent(const channelEventType&, Channel*, void*, void*, void*, void*);

    /** Receive channel messages (PRIVMSG to a channel, main service client only). */
    virtual void OnChannelMessage(iClient* Sender, Channel* theChan, const std::string& Message);

    /** Receive fake channel messages (PRIVMSG to a channel caught by a fake client). */
    virtual void OnFakeChannelMessage(iClient* Sender, iClient* Target, Channel* theChan,
                                      const std::string& Message);

    /** Receive channel notices (NOTICE to a channel). */
    virtual void OnChannelNotice(iClient* Sender, Channel* theChan, const std::string& Message);

    /** Receive fake channel notices (NOTICE to a channel caught by a fake client). */
    virtual void OnFakeChannelNotice(iClient* Sender, iClient* Target, Channel* theChan,
                                     const std::string& Message);

    /** Receive private messages. */
    virtual void OnPrivateMessage(iClient*, const std::string&, bool);

    /** Receive fake private messages (PRIVMSG caught by a fake client). */
    virtual void OnFakePrivateMessage(iClient* Sender, iClient* Target, const std::string& Message,
                                      bool secure);

    /** Receive private notices (NOTICE directly to the bot). */
    virtual void OnPrivateNotice(iClient*, const std::string&, bool);

    /** Receive fake private notices (NOTICE caught by a fake client). */
    virtual void OnFakePrivateNotice(iClient* Sender, iClient* Target, const std::string& Message,
                                     bool secure);

    /** Handle kick events for spy client re-join logic. */
    virtual void OnNetworkKick(Channel* theChan, iClient* srcClient, iClient* destClient,
                               const std::string& kickMessage, bool authoritative);

    /** Append channel list and idle/signon time to WHOIS replies. */
    virtual void OnWhois(iClient* sourceClient, iClient* targetClient);

    /** When we are being detached by the xServer */
    virtual void OnDetach(const std::string& = std::string("Server Shutdown"));

    /** When the xServer is processing a real shutdown */
    virtual void OnShutdown(const std::string& reason);

    /** Receive our own timed events. */
    virtual void OnTimer(const xServer::timerID&, void*);

    /*****************************************
     ** D R O N E S C A N   T Y P E D E F S **
     *****************************************/

    typedef unsigned short int testEnabledType;

    typedef std::map<std::string, sqlUser*, noCaseCompare> userMapType;
    typedef std::map<unsigned int, sqlFakeClient*> fcMapType;
    typedef std::map<std::string, unsigned int> clientsIPMapType;
    typedef struct JCFLOODCLIENTS jcFloodClients;
    typedef std::map<std::string, jcFloodClients*> clientsIPFloodMapType;
    typedef std::list<std::string> IPJQueueType;
    typedef std::list<glineData*> glineQueueType;
    typedef std::list<std::pair<std::string, int>> recentlyGlinedIpsType;

    /*******************************************
     ** D R O N E S C A N   F U N C T I O N S **
     *******************************************/

    /** Process the join / part floods */
    void processJoinPartChannels();

    /** Process the gline queue */
    void processGlineQueue();

    /** Report a SQL error to the appropriate places. */
    void doSqlError(const std::string&, const std::string&);

    /** Log a dispatched command to the comlog table (read back by LASTCOM). */
    void logCommandMessage(const iClient* theClient, const std::string& Message);

    /** Change the current state. */
    void changeState(DS_STATE);

    /** Update the state according to the current network state */
    void updateState();

    /** handles a channel join */
    void handleChannelJoin(Channel*, iClient*);

    /** handles a channel part */
    void handleChannelPart(Channel*, iClient*);

    /** get rounded unix time */
    time_t getRoundedUnixTime(time_t, unsigned int);

    /** addJoin() method */
    void addJoin(jfChannel*, iClient*, unsigned int);

    /** This function handles new clients as they connect. */
    void handleNewClient(iClient*);

    /** This function handles nick changes. */
    void handleNickChange(iClient*);

    /** Calculate global entropy and store it. */
    void calculateEntropy();

    /** Set states on global nicks. */
    void setNickStates();

    /** Convenience function to reset states and check channels. */
    inline void resetAndCheck() {
        setConsoleTopic();
        setNickStates();
        checkChannels();
    }

    /**
     * Check global channels for drones. This is a convenience wrapper
     * for isAbnormal( Channel* ).
     */
    void checkChannels();
    bool checkChannel(const Channel*, const iClient* = 0);

    /** Calculate the entropy of a given string. */
    double calculateEntropy(const std::string&);

    /** Return the entropy of a given client. */
    double calculateEntropy(const iClient*);

    /** Check if a channel is normal. */
    /** Check if an iClient's nick is normal. */
    bool isNormal(const iClient*);

    /** Set a clientData's state depending on the iClient. */
    CLIENT_STATE setClientState(iClient*);

    /** Log a message. */
    void log(LOG_TYPE, const char*, ...);

#ifdef ENABLE_LOG4CPLUS
    void log(const char*, const char*, ...);

    /** Log a pre-built message with no fixed-size buffer, so long
     * (untruncated) messages - e.g. full SPAM trigger text - are never
     * cut off. */
    void log(const char* cat, const std::string& message);
#endif

    /** Set the topic of the console channel. */
    void setConsoleTopic();

    /** Reply to a given iClient. */
    void Reply(const iClient*, const char*, ...);

    /** Return a users access */
    sqlUser* getSqlUser(const std::string&);

    /* Preloaders */
    bool updateDue(std::string);
    void preloadFakeClientCache();
    void preloadUserCache();
    bool preloadExceptionalChannels();

    /* Spam detection cache loaders */
    void preloadSpamEvents();
    void preloadSpamRules();
    void preloadSpamActions();
    void preloadSpamRuleEvents();
    void preloadSpamRuleActions();
    void preloadSpamExclusions();
    void preloadSpyClients();
    void preloadMonitoredChannels();
    void preloadSpamRuleChannels();
    void preloadMonitoredChannelSpyClients();
    void refreshSpamCaches();

    /* PCRE2 compile lifecycle: called on load, create (EVENT ADD) and
     * modify (EVENT SET) so a spam event's regex is always compiled from
     * its current param (compileEventRegex) or
     * repeat_exclusion_regex/case_sensitive (compileRepeatExclusionRegex)
     * state. */
    void compileEventRegex(sqlSpamEvent* ev);
    void compileRepeatExclusionRegex(sqlSpamEvent* ev);
    void freeEventRegexes(int event_id);

    /* Rebuild the pointer-linked spam object graph (sqlSpamEvent::getRules(),
     * sqlSpamRule::getEvents()/getActions(), spamEventsList) from the
     * currently loaded spamEventsMap/spamRulesMap/spamActionsMap/
     * spamRuleEventsMap/spamRuleActionsMap. Must be called after any
     * structural change: load, EVENT/RULE/ACTION ADD or DEL, or
     * ADDEVENT/REMEVENT/ADDACTION/REMACTION. Not needed for SET enabled -
     * isEnabled() is checked live by callers, not baked into the links. */
    void relinkSpamGraph();

    /* Spam detection processing helpers */
    // Lightweight snapshot of a client's identity, captured at the moment
    // traffic is observed so that scoring/actions (report, GLINE) still work
    // even if the client has since quit (needed for crossuser TEXT_REPEAT).
    struct SpamActor {
        std::string numeric; // YYXXX
        std::string ip;      // numeric IP string
        std::string nick;
        std::string user;
        std::string host; // real host (not the +x hidden host)
        SpamActor() {}
    };
    SpamActor makeActor(iClient* theClient) const;

    // A resolved action (type/reason/duration already computed from its
    // spam_action template + any spam_rule_action overrides) waiting for its
    // delay/jitter timer to fire. Captured entirely by value - no pointers
    // into sqlSpamRule/sqlSpamAction - so a RULE/ACTION DEL while a timer is
    // in flight cannot leave a dangling reference (same principle as the
    // already-queued glineQueue entries).
    struct PendingSpamAction {
        std::string actionType;
        std::string reason;
        int duration;
        bool prefixAuto;
        SpamActor actor;
        std::string ruleName;
        std::string detectorNick;
        PendingSpamAction() : duration(-1), prefixAuto(true) {}
    };

    // spyTarget: the spy client iClient* that directly received this event
    // (set only by the OnFake* handlers, when a client messaged/CTCP'd a spy
    // client rather than the real bot), used so report_source=SPYCLIENT can
    // attribute the report to it even when channel_name is empty (direct
    // PRIVMSG/NOTICE/CTCP). Null when the event has no such direct spy
    // client (e.g. the real bot itself received it).
    void processSpamText(iClient* theClient, const std::string& text, int target_bit,
                         const std::string& channel_name, iClient* spyTarget);
    void scoreEvent(sqlSpamEvent* ev, const SpamActor& actor, const std::string& channel_name,
                    time_t now, const std::string& text);
    void processRepeatEvent(sqlSpamEvent* ev, const SpamActor& actor, const std::string& text,
                            const std::string& channel_name, time_t now,
                            std::map<std::string, SpamActor>& actorsToEvaluate);
    void evaluateSpamRules(const SpamActor& actor, const std::string& channel_name,
                           const std::string& displayChannels, iClient* spyTarget);
    // Resolves each linked action's reason/duration/delay, builds and (unless
    // the rule is silent with no GLINE/KILL actions) prints the single
    // combined "[S] ..." console report line synchronously, then either runs
    // each action immediately (executeSpamAction) or, if delay+jitter > 0,
    // schedules a one-shot timer (see pendingSpamActionTimers) to run it
    // later. Delayed actions are reported here, at schedule time - not when
    // their timer actually fires.
    void fireRuleActions(sqlSpamRule* rule, const SpamActor& actor, const std::string& channel_name,
                         const std::string& displayChannels, const std::string& triggerText,
                         iClient* spyTarget);
    // Runs a single already-resolved action (GLINE/KILL only - REPORT was
    // removed). Called either directly from fireRuleActions (no delay) or
    // from OnTimer, once a PendingSpamAction's timer fires. Never prints to
    // console (that happens once, up front, in fireRuleActions); only queues
    // the GLINE / calls Kill() and writes the log4cplus audit line.
    void executeSpamAction(const std::string& actionType, const std::string& reason, int duration,
                           bool prefixAuto, const SpamActor& actor, const std::string& ruleName,
                           const std::string& detectorNick);
    // Scoring key: rule_id.channel_or_privmsg.unit, or rule_id.unit when
    // rule->isScoreGlobally() is true (channel segment omitted). unit is the
    // client's numeric nick, or its IP when rule->getPointsPer() == "IP".
    std::string buildScoringKey(sqlSpamRule* rule, const SpamActor& actor,
                                const std::string& channel_name) const;
    // Comma-separated list of monitored channels the client currently sits in
    // (original-case names), for use in reports about events with no channel
    // context of their own (i.e. direct PRIVMSG to the bot/spy client). Empty
    // if the client is on no monitored channel.
    std::string monitoredChannelNamesForClient(iClient* theClient) const;
    // True if the actor/channel combination matches any row in
    // spam_exclusions, meaning all spam detection should be bypassed for
    // this event entirely. CHAN is matched against channel_name (skipped if
    // empty), NICK/IP against the actor's nick/ip, and OPER against the
    // actor's nick but only when isOper is true. All matches are glob masks
    // (see gnuworld::match()), case-insensitive.
    bool isSpamExcluded(const SpamActor& actor, const std::string& channel_name, bool isOper) const;
    // True if ip matches a spam_exclusions row of type GATEWAYIP (glob or
    // CIDR mask, IPv4/IPv6 - see gnuworld::match()). Such IPs are known
    // shared IRC gateways (e.g. irccloud, mibbit): a GLINE against them
    // must use user@ip instead of the usual *@ip wildcard mask, or it
    // collateral-damages every unrelated user behind the gateway.
    bool glineNeedsIdent(const std::string& ip) const;

    /* Spy client live management */

    /** Introduce all enabled spy clients to the network. */
    void introduceAllSpyClients();

    /**
     * Introduce a single spy client to the network.
     * Returns the iClient* on success, nullptr on failure.
     * If the desired nick is taken, tries other spy clients first,
     * then falls back to nick + random suffix.
     */
    iClient* introduceSpyClient(sqlSpyClient* sc);

    /** Detach a live spy client from the network and clean up maps. */
    void detachSpyClient(int scId);

    /**
     * Core spy client selection. If forcejoin is false, skips channels that
     * are +i, +k, +l(full), +r (with no spy client account), or where the
     * spy client host matches a ban. If requireIdle is true, only a spy
     * client covering no channels at all is accepted (no busy fallback).
     * excludeId (or -1) is never returned - used to keep a 2nd spy client
     * distinct from the channel's primary. Also skips any candidate still
     * under its per-(channel, spyclient) rejoin cooldown for this channel.
     *
     * If the channel has a dedicated spy-client list
     * (monitored_channel_spyclients via monitoredChannelSpyClientsMap),
     * those id(s) are tried first (starting at a random position, same as
     * before). If none of them are eligible right now, selection falls
     * back to the general pool - excluding every id that is some (any)
     * channel's dedicated assignment, so a client someone else depends on
     * exclusively is never soaked up by a fallback/unrestricted selection.
     *
     * On failure (-1), lastSpyClientSelectionDiagnostic is set to a short
     * breakdown of why every candidate in the pool that was actually
     * consulted was rejected (disabled / not live / on cooldown / blocked
     * by channel mode or ban), for callers to log.
     *
     * Returns spy client id or -1 if none eligible.
     */
    int selectSpyClient(const std::string& chanName, bool forcejoin, bool requireIdle,
                        int excludeId);

    // Tally of why selectFromCandidates() rejected each candidate it
    // walked past, used to build lastSpyClientSelectionDiagnostic.
    struct SpyClientRejectionTally {
        int disabled;
        int notLive;
        int cooldown;
        int modeOrBan;
        SpyClientRejectionTally() : disabled(0), notLive(0), cooldown(0), modeOrBan(0) {}
    };

    /**
     * Runs the eligibility loop (stale-id/disabled/not-live/cooldown/
     * channel-mode-or-ban checks, then idle-or-least-busy selection) against
     * exactly the given candidate id list. Shared by selectSpyClient()'s
     * own-dedicated-list pass and its general-pool fallback pass. Tallies
     * rejection reasons into *tally if non-null.
     */
    int selectFromCandidates(const std::vector<int>& candidateIds, const std::string& chanKey,
                             Channel* theChan, bool forcejoin, bool requireIdle, int excludeId,
                             SpyClientRejectionTally* tally);

    // Diagnostic set by selectSpyClient() on failure - see its doc comment.
    std::string lastSpyClientSelectionDiagnostic;

    /**
     * Find the best available spy client for the given channel.
     * If forcejoin is false, skips channels that are +i, +k, +l(full),
     * +r (with no spy client account), or where the spy client host
     * matches a ban.
     * Returns spy client id or -1 if none available.
     */
    int findBestSpyClient(const std::string& chanName, bool forcejoin);

    /**
     * Select the best spy client for the given channel and make it join
     * immediately. Selection happens here (not at schedule time) so it
     * always sees up-to-date per-client channel load.
     */
    void doSpyClientJoin(const std::string& chanName, bool forcejoin);

    /**
     * Schedule a spy client join with a random delay in [minDelay, maxDelay] seconds.
     * minDelay=0, maxDelay=300 for new channels; 300/1500 after a kick.
     */
    void scheduleSpyClientJoin(const std::string& chanName, bool forcejoin, int minDelay,
                               int maxDelay);

    /** Cancel any pending spy-client-join timer(s) scheduled for the given channel. */
    void cancelPendingJoinTimers(const std::string& chanName);

    /** Op a client in the console channel. */
    void opInConsole(iClient* ic);

    /** Returns true if the given iClient is one of our live spy clients. */
    bool isSpyClient(const iClient* ic) const;

    /** Returns the spy client id for the given iClient, or -1. */
    int getSpyClientId(const iClient* ic) const;

    /**
     * Returns true if Target is the primary spy client covering chanName
     * (chanActiveSpyMap), or if no primary is on record (fails open so a
     * bookkeeping gap doesn't silently suppress detection). Used to make
     * sure that when a channel has temporary dual spy coverage, only the
     * primary spy's witnessed copy of a channel broadcast feeds spam
     * detection - the 2nd spy sees the exact same broadcast and would
     * otherwise double-count it.
     */
    bool isPrimarySpyClient(const iClient* Target, const std::string& chanName) const;

    /** Part a spy client from a monitored channel and update tracking maps. */
    void partSpyClientFromChannel(int scId, const std::string& chanName);

    /**
     * Resync live spy clients against the DB caches:
     * - detach clients that were removed from the DB
     * - introduce newly added / re-enabled clients
     * - if a removed/disabled client was monitoring a channel,
     *   schedule another client to take over
     */
    void resyncSpyClients();

    /**
     * Removes scId's association with chanKey, whether it was covering it
     * as the primary or as a temporary 2nd visitor. If it was the primary
     * and a 2nd visitor is present, the visitor is promoted to primary
     * (returns true). Otherwise a per-(channel, spyclient) rejoin cooldown
     * is recorded and, if scheduleReplacement is true, a replacement join
     * is scheduled via scheduleSpyClientJoin() using randRejoinMinSec/Max.
     */
    bool removeSpyClientFromChannelTracking(int scId, const std::string& chanKey,
                                            bool scheduleReplacement, bool forcejoin);

    /** Returns a random realistic quit/part reason from a fixed pool. */
    std::string randomQuitReason() const;

    /** Arms scId's next spontaneous QUIT, in [spyClientQuitMinSec, spyClientQuitMaxSec]. */
    void scheduleSpyClientPersonalQuit(int scId);

    /** Cancels scId's pending spontaneous-quit timer, if any. */
    void cancelSpyClientPersonalQuit(int scId);

    /**
     * Fired when a spy client's personal quit timer expires: QUITs it from
     * the network with a random reason, frees/reschedules the channels it
     * covered, then reconnects it (idle) and re-arms its next quit cycle.
     */
    void handleSpyClientPersonalQuit(int scId);

    /**
     * Common cleanup for a live spy client that is no longer on the
     * network, whether it left voluntarily (handleSpyClientPersonalQuit())
     * or involuntarily (killed/G-lined/K-lined/timed out - see OnEvent()'s
     * EVT_KILL/EVT_QUIT handling). Drops scId from every live-tracking map,
     * scheduling a replacement join for each channel it was covering, then
     * schedules it to be reintroduced on the next tick (see
     * pendingSpyReintroduceTimers) rather than calling introduceSpyClient()
     * inline - this can run nested inside in-progress EVT_KILL/EVT_QUIT
     * processing, before the departing client is fully removed from the
     * network's own tables, so introducing a replacement synchronously
     * here is not safe.
     */
    void retireAndReplaceSpyClient(int scId);

    /**
     * Periodic sweep (every 60s): for monitored channels with a primary
     * spy client but no 2nd visitor yet, checks whether the channel's
     * (per-channel or global default) 2nd-join interval has elapsed and,
     * if so, brings in another idle spy client for temporary double
     * coverage.
     */
    void checkSecondSpyJoins();

    /**
     * Periodic sweep (every 60s, paced per-channel): retries
     * doSpyClientJoin() for any enabled, non-joinAsService monitored
     * channel that currently has no live primary spy client. Catches any
     * channel whose join was never attempted or never retried by one of
     * the event-driven triggers (burst, kick replacement, resync, personal
     * quit) - e.g. a channel added/enabled while its only eligible spy
     * client happened to be briefly unavailable.
     */
    void checkMissingSpyJoins();

    /**
     * Called on module shutdown/reload and on real process shutdown:
     * every live spy client QUITs directly with a random realistic
     * reason, with no PART first.
     */
    void quitAllSpyClientsForShutdown();

    /* Allow commands access to the database pointer */
    inline dbHandle* getSqlDb() { return SQLDb; }

    inline DS_STATE getCurrentState() { return currentState; }

    inline int GetGlineQueueSize() { return glineQueue.size(); }

    inline bool isHelloEnabled() { return enableHello; }

    /** Internal variables */
    userMapType userMap;
    fcMapType fakeClients;

    /* Spam detection caches */
    typedef std::map<int, sqlSpamEvent*> spamEventsMapType;
    typedef std::map<int, sqlSpamRule*> spamRulesMapType;
    typedef std::map<int, sqlSpamAction*> spamActionsMapType;
    // rule_id -> list of (event_id, points_override); -1 points_override means use event default.
    // Backing store for relinkSpamGraph() and for SPAMCommand.cc's admin
    // display/mutation logic; the hot path reads the resolved pointer graph
    // (sqlSpamEvent::getRules(), sqlSpamRule::getEvents()) instead.
    typedef std::map<int, std::vector<std::pair<int, int>>> spamRuleEventsMapType;
    // rule_id -> list of bound rule-actions
    typedef std::map<int, std::vector<sqlSpamRuleAction*>> spamRuleActionsMapType;
    typedef std::list<sqlSpamExclusion*> spamExclusionsListType;
    // spyclients: id -> sqlSpyClient*
    typedef std::map<int, sqlSpyClient*> spyClientsMapType;
    // monitored_channels: lowercase channel name -> sqlMonitoredChannel*
    typedef std::map<std::string, sqlMonitoredChannel*> monitoredChannelsMapType;
    // spam_rule_channels: rule_id -> list of channel names
    typedef std::map<int, std::vector<std::string>> spamRuleChannelsMapType;
    // monitored_channel_spyclients: monitored channel id -> list of allowed spyclient ids
    typedef std::map<int, std::vector<int>> monitoredChannelSpyClientsMapType;

    // Flat vector of every loaded event, rebuilt by relinkSpamGraph();
    // used for hot-path iteration instead of walking spamEventsMap's nodes.
    std::vector<sqlSpamEvent*> spamEventsList;

    spamEventsMapType spamEventsMap;
    spamRulesMapType spamRulesMap;
    spamActionsMapType spamActionsMap;
    spamRuleEventsMapType spamRuleEventsMap;
    spamRuleActionsMapType spamRuleActionsMap;
    spamExclusionsListType spamExclusionsList;
    spyClientsMapType spyClientsMap;
    monitoredChannelsMapType monitoredChannelsMap;
    spamRuleChannelsMapType spamRuleChannelsMap;
    monitoredChannelSpyClientsMapType monitoredChannelSpyClientsMap;

    /* Live spy client state */

    // spy client id -> live iClient* on the network
    typedef std::map<int, iClient*> liveSpyClientsMapType;
    liveSpyClientsMapType liveSpyClientsMap;

    // lowercase channel name -> spy client id currently assigned to it
    typedef std::map<std::string, int> chanActiveSpyMapType;
    chanActiveSpyMapType chanActiveSpyMap;

    // reverse map: spy client id -> set of lowercase channel names it currently
    // covers (absent or empty = idle). A spy client may cover more than one
    // channel once the pool of idle spy clients is exhausted.
    typedef std::map<int, std::set<std::string>> spyClientChanMapType;
    spyClientChanMapType spyClientChanMap;

    // Per-channel kick tracking: how many spy client kicks happened within 24h
    struct ChanKickTrack {
        int count;
        time_t firstKickTime;
        ChanKickTrack() : count(0), firstKickTime(0) {}
    };
    typedef std::map<std::string, ChanKickTrack> chanKickTrackMapType;
    chanKickTrackMapType chanKickTrackMap;

    // Channels where monitoring has been stopped due to repeated kicks
    typedef std::set<std::string> kickStoppedChannelsType;
    kickStoppedChannelsType kickStoppedChannels;

    // Pending join timers: timerID -> {forcejoin, channel name}
    typedef std::map<xServer::timerID, std::pair<bool, std::string>> pendingJoinTimersType;
    pendingJoinTimersType pendingJoinTimers;

    // Pending spy client personal-quit timers: timerID -> spy client id
    typedef std::map<xServer::timerID, int> pendingSpyQuitTimersType;
    pendingSpyQuitTimersType pendingSpyQuitTimers;

    // Pending deferred spy client reintroductions: timerID -> spy client
    // id. retireAndReplaceSpyClient() schedules these instead of calling
    // introduceSpyClient() inline, since it can run nested inside
    // in-progress network event processing (EVT_KILL/EVT_QUIT) where the
    // departing client isn't fully removed from the network's own tables
    // yet - reintroducing synchronously there risks corrupting our own
    // tracking maps. See OnTimer()'s handling of this map.
    typedef std::map<xServer::timerID, int> pendingSpyReintroduceTimersType;
    pendingSpyReintroduceTimersType pendingSpyReintroduceTimers;

    // (spy client id, lowercase channel) -> earliest time it may cover that
    // channel again; set when it voluntarily quits/leaves it.
    typedef std::map<std::pair<int, std::string>, time_t> spyClientChanCooldownType;
    spyClientChanCooldownType spyClientChanCooldown;

    // lowercase channel name -> id of the temporary "2nd visitor" spy
    // client currently covering it in addition to the primary, if any.
    typedef std::map<std::string, int> chanSecondSpyMapType;
    chanSecondSpyMapType chanSecondSpyMap;

    // lowercase channel name -> last time a 2nd-join attempt was made,
    // used to pace checkSecondSpyJoins() to roughly once per interval.
    typedef std::map<std::string, time_t> chanSecondJoinLastMapType;
    chanSecondJoinLastMapType chanSecondJoinLastMap;

    // lowercase channel name -> last time checkMissingSpyJoins() retried a
    // join for it, used to pace retries to roughly once per interval.
    typedef std::map<std::string, time_t> chanSpyJoinRetryLastMapType;
    chanSpyJoinRetryLastMapType chanSpyJoinRetryLastMap;

    // Spam actions waiting for their delay/jitter timer to fire; see
    // fireRuleActions()/executeSpamAction()/PendingSpamAction.
    typedef std::map<xServer::timerID, PendingSpamAction> pendingSpamActionTimersType;
    pendingSpamActionTimersType pendingSpamActionTimers;

    /* PCRE2 regex cache: event_id -> compiled regex (TEXT events only) */
    typedef std::map<int, pcre2_code*> spamRegexCacheType;
    spamRegexCacheType spamRegexCache;

    /* PCRE2 cache for repeat_exclusion_regex: event_id -> compiled regex
     * (TEXT_REPEAT events only). Text matching this is never tracked. */
    spamRegexCacheType spamRepeatExclusionCache;

    /* In-memory spam scoring: scoringKey -> (event_id -> SpamScore).
     * occurrences holds a true sliding window: match timestamps, oldest
     * first, evicted once they age out of the event's point_expiry. */
    struct SpamScore {
        std::deque<time_t> occurrences; // timestamps of matches still in-window
        std::string last_text;          // text of the most recent match that
                                        // contributed to this event's count
        time_t last_text_ts;            // wall-clock time last_text was set
        SpamScore() : last_text_ts(0) {}
    };
    typedef std::map<std::string, std::map<int, SpamScore>> spamScoreMapType;
    spamScoreMapType spamScoreMap;

    /* In-memory TEXT_REPEAT tracking. The key encodes the channel scope, so
     * repeats are inherently per-channel/per-target (same text in two
     * channels => two entries). Key layout (\x1f-separated):
     *   crossuser : eventId + scope + cmpText
     *   self-only : eventId + scope + numeric + cmpText
     * where scope = lower(channel) or "privmsg", cmpText = text lowercased
     * unless the event is case_sensitive. An entry is NOT erased when it
     * fires; it persists for its window so later repeaters keep matching.
     * occurrences is a true sliding window: one entry per matching message,
     * oldest first, evicted once it ages out of point_expiry. */
    struct RepeatEntry {
        struct Occurrence {
            time_t ts;
            SpamActor actor;
        };
        std::deque<Occurrence> occurrences;
        time_t expires_at; // most recent occurrence + event point_expiry; for GC
        RepeatEntry() : expires_at(0) {}
    };
    typedef std::map<std::string, RepeatEntry> repeatTrackMapType;
    repeatTrackMapType repeatTrackMap;
    clientsIPMapType clientsIPMap;
    clientsIPFloodMapType clientsIPFloodMap;
    int lastBurstTime;
    int lastSplitTime;

    /** Typedef of currently seen drone channels */
    typedef std::map<std::string, activeChannel*> droneChannelsType;
    droneChannelsType droneChannels;

    /** Typedef of channels which are not checked for join/part floods */
    typedef std::list<std::string> exceptionalChannelsType;
    exceptionalChannelsType exceptionalChannels;

    /** The gline queue */
    glineQueueType glineQueue;
    IPJQueueType IPJQueue;
    recentlyGlinedIpsType recentlyGlinedIps;

    bool isExceptionalChannel(const std::string&);

    bool addExceptionalChannel(const std::string&);

    bool remExceptionalChannel(const std::string&);

    virtual char* Ago(long);
    virtual char* Duration(long);

    /** Join counter config options */
    unsigned int jcInterval;
    unsigned int jcCutoff;
    unsigned int jcGracePeriodBurstOrSplit;
    unsigned int jcMinJoinToGline;
    unsigned int jcMinJoinToGlineJOnly;
    unsigned int jcMinJoinsPerIPToGline;
    unsigned int jcJoinsPerIPTime;
    unsigned int jcMinJFSizeToGline;
    unsigned int jcMinJFJOnlySizeToGline;
    unsigned int jcIgnoreJoinFloodLag;
    unsigned int jcIgnoreJoinFloodLagTS;
    bool jcGlineEnable;
    bool jcGlineEnableConf;
    std::string jcGlineReason;
    unsigned int jcGlineLength;
    unsigned int pcCutoff;
    unsigned int ncInterval;
    unsigned int ncCutoff;
    typedef std::map<std::string, jfChannel*, noCaseCompare> jcChanMapType;
    typedef jcChanMapType::const_iterator jcChanMapIterator;
    jcChanMapType jcChanMap;
    typedef std::map<std::string, unsigned int, noCaseCompare> ncChanMapType;
    ncChanMapType ncChanMap;

    /** Gline queue config options */
    unsigned int gbCount;
    unsigned int gbInterval;

    /* Test control */
    /** Test map type. */
    typedef std::map<std::string, Test*> testMapType;
    typedef testMapType::value_type testPairType;
    bool RegisterTest(Test*);
    bool UnRegisterTest(const std::string&);

    /** Tests map */
    testMapType testMap;

    /** Set a variable in one of the tests. */
    Test* setTestVariable(const std::string&, const std::string&);

    /* Configuration variables used by tests. */

    /** Global options */
    unsigned int voteCutoff;

    /** Abnormals options */
    double channelMargin;

  protected:
    void outputNames(const std::string&, std::stringstream&, bool, bool);
    /** Configuration file. */
    EConfig* dronescanConfig;

    /** Our database instance */
    dbHandle* SQLDb;

    /** Configuration variables. */
    std::string consoleChannel;
    std::string consoleChannelModes;
    // Optional: channel spy clients join on introduction. Empty (unset in
    // the config) means spy clients don't join any channel at introduction.
    std::string spyClientsChannel;
    // Optional: if true, spy clients also join consoleChannel on
    // introduction. Off by default (unset in the config).
    bool spyClientsJoinConsole;

    /** Spy client periodic quit / rejoin cooldown / 2nd-client join config. */
    int spyClientQuitMinSec;
    int spyClientQuitMaxSec;
    int randRejoinMinSec;
    int randRejoinMaxSec;
    int secondSpyJoinIntervalMinDefault; // minutes; <= 0 disables globally

    /** State variable. */
    DS_STATE currentState;

    /** Character occurance frequencies. */
    typedef std::map<char, double> charMapType;
    charMapType charMap;

    /** Average nickname entropy. */
    double averageEntropy;
    unsigned int totalNicks;

    /** Margins. */
    double nickMargin;
    unsigned int channelCutoff;

    /** How often to show drone channels on join test */
    unsigned int dcInterval;
    xServer::timerID tidClearActiveList = 0;

    /** What level to log to the console. */
    int consoleLevel;

    /** Stats. */
    int customDataCounter;

    /** Internally used timer. */
    Timer* theTimer;

    /** Timers for GNUWorld triggered events. */
    xServer::timerID tidClearJoinCounter = 0;
    xServer::timerID tidClearNickCounter = 0;
    xServer::timerID tidGlineQueue = 0;
    xServer::timerID tidRepeatGC = 0;       // periodic sweep of expired repeat entries
    xServer::timerID tidSecondSpyCheck = 0; // periodic sweep for 2nd-spy-client joins
    xServer::timerID tidSpyJoinRetry = 0;   // periodic sweep for missing primary spy-client joins

    /** Command map type. */
    typedef std::map<std::string, Command*, noCaseCompare> commandMapType;
    typedef commandMapType::value_type commandPairType;
    commandMapType commandMap;

    friend class HELPCommand;

    /** Command configuration options */
    bool enableHello;
    bool RegisterCommand(Command*);

    /** Time of the last cache. */
    std::map<std::string, time_t> lastUpdated;

    /** Fake sqlUser record for opered clients without accounts. */
    sqlUser* fakeOperUser;

}; // class dronescan

} // namespace ds

} // namespace gnuworld

#endif
