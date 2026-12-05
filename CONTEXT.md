# Sunshine (miv remote-desktop fork)

A fork of Sunshine for controlling a remote computer as a desktop, not only as a game-streaming target. It builds on the remote-desktop work from the fxgl forks and adapts it for Windows hosts.

## Language

### Participants

**Host**:
The machine that runs Sunshine and is being controlled. In this fork it is primarily Windows.
_Avoid_: server, PC, target

**Client**:
The Moonlight application that controls the host. In this fork it is miv/moonlight-qt running on macOS.
_Avoid_: viewer, receiver, player

### Protocol

**Remote-desktop extension**:
A capability beyond stock GameStream, such as clipboard sync, clipboard image sync, keyboard layout sync, adaptive quality, live display switching, active-window display, or video pause. It is active only when the host advertises it and the client supports it.
_Avoid_: feature (on its own), mod, hack

**Protocol fork**:
The miv/moonlight-common-c line that defines the wire format of the remote-desktop extensions. The host and the client must agree on it.
_Avoid_: common-c (on its own), submodule

**Focus interval**:
The time between the client window gaining and losing focus. Host clipboard changes made during a focus interval are sent to the client when it loses focus. Writes that came from the client itself are not counted.
_Avoid_: polling window, sync period

### Lineage

**Upstream**:
The original projects: LizardByte/Sunshine, moonlight-stream/moonlight-qt, and moonlight-stream/moonlight-common-c.
_Avoid_: origin, main repo

**fxgl line**:
The fxgl forks of Sunshine, moonlight-qt, and moonlight-common-c where the remote-desktop extensions originated. This fork tracks them as a second upstream.
_Avoid_: their fork, the other repo

**Integration line**:
The `master` branch of each miv fork. It combines upstream, the fxgl line, and this fork's own work, and every update from either upstream arrives on it as a merge.
_Avoid_: mirror, main fork branch
