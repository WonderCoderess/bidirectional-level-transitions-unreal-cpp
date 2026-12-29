# Bidirectional Level Transitions | Unreal Engine 5 C++

A technical showcase of a portal-based level transition system I developed in C++ for **A Soul in Three**.

The idea was simple: the player should be able to move between levels in both directions and arrive at the correct portal, rather than always spawning at the default PlayerStart.

## Video showcase

[![Watch the bidirectional level transition showcase on YouTube](media/portal-showcase-thumbnail.png)](https://youtu.be/QzJipN2WK8M)

[Watch the full showcase on YouTube](https://youtu.be/QzJipN2WK8M)

The video demonstrates travel between three separate levels:

**Deer ↔ Pharaoh ↔ Fern**

The chambers were prepared as environments for a game jam project built around the keywords **Deer, Fern and Pharaoh**, as part of the **LABA IT – Full Stack Unreal Developer course (5th edition)**. Their purpose here is to make the level transitions easy to recognise. The focus of this showcase is the C++ system, not the environment design.

## Editor and Gameplay Preview

### Portal setup in Unreal Editor

![Portal actor configuration in Unreal Editor](screenshots/01-portal-configuration.jpg)

The selected portal exposes its trigger volume, arrival arrow and level transition settings in the editor.

### Arriving in Pharaoh

![Gameplay after the transition from Deer to Pharaoh](screenshots/02-pharaoh-arrival.jpg)

The first transition loads a separate level and places the player at the configured arrival point.

### Continuing from Pharaoh to Fern

![Second portal in the Pharaoh level](screenshots/03-pharaoh-to-fern.jpg)

Pharaoh acts as the middle level in the route, with separate portal connections to Deer and Fern.

### Arriving in Fern

![Gameplay in Fern after entering the second portal](screenshots/04-fern-arrival.jpg)

The next transition takes the player into Fern, using the same C++ transition system.

### Returning from Fern

![Green return portal in Fern](screenshots/05-fern-return-portal.jpg)

The player can use the return portal to travel back to Pharaoh and continue towards Deer.

### Back in Deer

![Original portal in Deer after travelling back through Pharaoh](screenshots/06-return-to-deer.jpg)

The reverse journey completes the route: Fern → Pharaoh → Deer.

### Behind the system — C++

![C++ portal actor declarations in the source editor](screenshots/07-cpp-portal-actor.jpg)

A look at the portal actor's overlap handler, transition timer, configurable fade duration and cancellation logic.

## What the system does

- Detects when the player enters a portal trigger.
- Uses configurable destination levels and portal IDs.
- Fades the camera to black before loading the next level.
- Temporarily disables movement and look input during the departure.
- Passes the destination portal ID across level loads using the Game Instance.
- Resolves the arrival portal and its spawn transform in the destination level.
- Supports return travel and multiple portals within a level.
- Prevents repeated overlap events from starting the same transition while it is in progress.
- Includes configuration checks, diagnostic logging and fallback handling for missing destinations and failed spawns.

## System architecture

```mermaid
flowchart TD
    A["ALevelExit<br/>Player overlap · Configuration checks<br/>Camera fade · Request level transition"]
    B["USoulGameInstance<br/>Preserve destination portal ID across levels"]
    C["AASoulInThreeGameMode<br/>Find destination portal · Resolve spawn<br/>Spawn player · Handle fallback"]
    D["Player arrives at the destination"]
    A --> B
    B --> C
    C --> D
```

| C++ class | Responsibility |
| --- | --- |
| `ALevelExit` | Handles the player overlap, departure configuration, transition lock, camera fade and level loading. Exposes the arrival spawn transform. |
| `USoulGameInstance` | Stores the pending destination portal ID while the current level is replaced. |
| `AASoulInThreeGameMode` | Resolves the destination portal, places or spawns the player at the appropriate transform, and handles fallback behaviour. |

The transition uses level loading, not teleportation within a single persistent map or seamless multiplayer travel.

## Portal configuration

The same portal actor can be configured differently for each placed instance in the editor.

| Property / component | Purpose |
| --- | --- |
| `PortalID` | Identifies this portal as an arrival point. |
| `NextLevel` | Soft world asset reference for the level to load. |
| `DestinationPortalID` | Identifies the arrival portal in the target level. |
| `SpawnPoint` | Arrow component defining the player's arrival position and orientation. |
| `ExitTrigger` | Box overlap volume that starts the transition. |
| `FadeDuration` | Time allowed for the departure camera fade. |
| `PortalMesh` / `PortalEffect` | Visual components, independent of the transition logic. |

For a two-way connection, both ends are configured with matching destination IDs. For example, a portal in Deer points to an arrival portal in Pharaoh, and that Pharaoh portal points back to Deer. A second pair connects Pharaoh and Fern.

The arrival point should be outside the receiving trigger volume and have enough room for the player's collision capsule. This is especially important when the player can immediately return through the portal.

## Testing and debugging

Getting a successful transition between two levels was only the first step. I also spent time checking the configuration and the less obvious cases, particularly where a portal could load the right level but place the player at the wrong location.

The development tests covered:

- Forward and return transitions.
- Multiple destination portals in one level.
- Restarting the current chamber.
- Missing destination portals.
- Failed spawn attempts with an obstructed arrival point.
- Integration with the project's save/load system.
- Level loading in a packaged executable, as well as in the editor.

The showcase demonstrates the normal route in both directions. The configuration and fallback tests were part of development, rather than a claim that every possible failure scenario is covered.

## Tools and project context

- Unreal Engine 5.8
- C++
- Blueprint-derived portal instances for editor configuration
- Niagara for portal visuals

This repository is a technical portfolio showcase for one system from **A Soul in Three**, rather than a complete playable Unreal Engine project or an asset pack. The full chamber environments and third-party assets are not included here.

## Author

**WonderCoderess**

[GitHub](https://github.com/WonderCoderess) · [YouTube showcase](https://youtu.be/QzJipN2WK8M)
