// What the sysmodule is doing, for tsnx:ctl clients (the overlay), plus the
// user-facing side effects of state changes: config/tailscale-nx/login.txt
// and an Ultrahand toast while a login is needed, and the pause switch.
#pragma once
#include <stratosphere.hpp>

extern "C" {
#include "tsnx.h"
}
#include "tsnx_ctl.h"

namespace tsnx {
    class Runtime;
}

namespace ams::status {

    // Once the runtime exists. Starts paused if the user left it paused.
    // `connect_notice`: a 5 s toast with our address on the first connection
    // after boot (unless the overlay turned it off).
    void Initialize(::tsnx::Runtime &rt, u32 flags, bool connect_notice, bool exit_allow_lan, const char *exit_selector);

    // A newer release (version without the "v") is out: a toast saying so.
    void AnnounceUpdate(const char *latest);
    // Little system memory was left free during boot: a toast saying so.
    void AnnounceLowMemory(u32 free_kb);

    // The engine loop ran a round (engine thread); GetStatus reports how
    // long ago, so a stuck engine shows as such in the overlay.
    void EngineRan(u64 now_ns);
    // What the engine loop is busy with outside the engine (nullptr when
    // done), named in the log if it gets stuck there.
    void EngineStep(const char *what);
    // Whether the console has an internet connection (engine thread).
    void SetOffline(bool offline);

    // Engine events (engine thread, runtime lock held).
    void OnEvent(const TsnxEvent &ev);
    // The engine's recently used peers (engine thread, every round): n is
    // how many are active, of which up to TSNX_CTL_MAX_PEERS are in peers.
    void SetActivePeers(const TsnxActivePeer *peers, size_t n);
    // Exit-node candidates (engine thread, every round).
    void SetExitNodes(const TsnxExitNode *nodes, size_t n);

    TsnxCtlStatus Get();
    size_t GetLoginUrl(char *out, size_t cap);
    size_t GetLastError(char *out, size_t cap);
    // Up to max of them into out; returns how many are active.
    size_t GetActivePeers(TsnxCtlPeer *out, size_t max);
    // Up to max of them into out; returns how many there are (see tsnx_ctl.h
    // for the chosen-but-not-routing entry).
    size_t GetExitNodes(TsnxCtlExitNode *out, size_t max);
    // The overlay chose an exit node (empty: off). The engine loop applies
    // and persists it; false if the selector is unusable.
    bool RequestExitNode(const char *selector);
    // Engine loop: a pending choice into out (64 bytes), if any.
    bool TakeExitNodeRequest(char *out, size_t cap);

    // A Taildrop transfer ended: a short toast either way.
    void AnnounceFile(bool saved, const char *name, u64 bytes, const char *from, const char *why);

    // Pauses or resumes Tailscale (persisted). Not from the engine thread.
    void SetPaused(bool paused);
    bool IsPaused();
    // Joined the tailnet (not starting, logging in or paused).
    bool IsConnected();

    // Stopped from the overlay: TSNX_CTL_STOPPING from now on, and no login
    // prompt left behind for a process that is going away.
    void SetStopping();

}
