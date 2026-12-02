// the port's stand-in for blammo's social backend: the player's own profile and the roster of real friends (added
// by friend code, later also met over wi-fi or ad-hoc). no bots: everyone on the roster is a real player.
#pragma once

#include <string>
#include <vector>

namespace port::social {

struct Friend {
    std::string id;      // the play games style id, without the "gp_" prefix
    std::string name;    // the display name
    std::string account; // the character uuid the game posts its summary under
    std::string summary; // the "summary" json object the friend's game posted
};

// loads the roster from the files folder; called once at start.
void Load();

// the player: a stable id, a display name (the character's name once the game posts it) and the last summary.
std::string PlayerId();
std::string PlayerName();
// stores the game's own summary post (the body of char_summary/<account>/0).
void SetOwnSummary(const std::string& account, const std::string& body);
// the player as a roster entry (empty account before the first summary post).
Friend Self();

std::vector<Friend> Friends();
bool FindFriend(const std::string& id, Friend& out);

// a game message (text, help, gift, safehouse, quest) between players, as blNetMessenger carries it.
struct Message {
    int id = 0;          // local to the inbox or outbox that holds it
    int type = 0;        // msg_type
    std::string from;    // from_uuid (the sender's account)
    std::string to;      // recip_uuid
    std::string data;    // the msg_data json object
    int origin = 0;      // the sender's outbox id, so a message delivered twice is kept once
};

// the game sent a message to an account; kept until the transport hands it to that friend.
bool QueueOutgoing(const Message& message);
// messages for the player, until the game accepts them.
std::vector<Message> Inbox();
void AcceptInbox(const std::vector<int>& ids);
// for the transport: what waits for an account, its delivery, and messages that arrived.
std::vector<Message> Outbox(const std::string& account);
void Delivered(const std::string& account, const std::vector<int>& ids);
void AddIncoming(const Message& message);
// adds or updates a friend from a snapshot (a decoded code, or one received over the network).
bool AddFriend(const Friend& f);

// json forms the network link sends.
std::string FriendToJson(const Friend& f);
bool FriendFromJson(const std::string& text, Friend& f);
std::string MessagesToJson(const std::vector<Message>& messages);
std::vector<Message> MessagesFromJson(const std::string& text);

// a friend code: the player's id, name, account and summary, deflated and base64 encoded. empty before the game
// has posted a summary.
std::string MakeFriendCode();
// adds or updates the friend in a code; false for a bad code or the player's own.
bool AddFriendFromCode(const std::string& code, std::string* name);

}
