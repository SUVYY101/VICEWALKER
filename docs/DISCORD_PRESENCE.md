# Discord Rich Presence

ViceWalker sends optional activity information to the local Discord desktop client using the documented RPC IPC transport. Presence is disabled by default. The worker runs independently of rendering and retries when Discord becomes available. Activity changes are limited to one update per 15 seconds.

The official application is registered with public ID `1588421235631718443`. The candidate uses it by default. The original icon and the `vicewalker` Rich Presence asset have been uploaded.

## Register a separate application (optional)

1. Open the [Discord Developer Portal](https://discord.com/developers/applications) and create an application named **ViceWalker** under your own account or team.
2. Copy the **Application ID** from General Information. This is a public identifier. Do not copy the client secret or bot token.
3. Set the application icon to [the existing ViceWalker icon](images/discord/vicewalker.png). Under Rich Presence → Art Assets, upload the [512×512 artwork](images/discord/vicewalker-512.png) and set its asset key to **vicewalker**. The artwork preserves the original icon proportions.
4. Optionally upload your own workspace artwork with keys `world`, `project`, `interiors`, `vehicles`, `showroom`, `clothes`, `model`, `textures`, and `archives`. Enable **Use registered workspace icons** only after uploading the keys.
5. Start Discord desktop and sign in. In ViceWalker open **Settings → Discord Rich Presence**, enable presence. The Application ID field supports an optional alternate application.
6. Check the connection status. Confirm the artwork, workspace, version and elapsed timer on your profile. Ask another account to check both buttons. Discord does not show your own activity buttons to you.

No OAuth client secret or bot token is required for local RPC. Discord must permit activity sharing in its privacy settings. The local preferences are stored in `vicewalker_presence.ini` beside the executable. Indexed asset names are opt-in and are limited to simple alphanumeric names from the game browser; arbitrary paths, usernames and project names are never sent. Disable presence to clear the activity.

## Implementation and licensing

The transport is an independent implementation of the [Discord RPC protocol](https://discord.com/developers/docs/topics/rpc#rpc-over-ipc). Discord recommends the [Social SDK](https://docs.discord.com/developers/discord-social-sdk/overview) for new social integrations and documents [direct presence without authentication](https://docs.discord.com/developers/discord-social-sdk/development-guides/setting-rich-presence#rich-presence-without-authentication). This implementation uses only local RPC and does not bundle the proprietary SDK, the deprecated MIT-licensed [discord-rpc library](https://github.com/discord/discord-rpc), or any Discord binaries. Review the [Discord Developer Terms](https://discord.com/developers/docs/policies-and-agreements/developer-terms-of-service) before distributing an application integration.

The Windows pipe transport has bounded I/O waits and a separate worker. A Unix-domain socket implementation is provided for future native Linux builds. The application itself currently targets Windows. Cutscenes and a dedicated shader workspace are not implemented and are not advertised. Project and interior activities reflect the active world editing tools.

## Verification

The `discord_presence_tests` regression uses a simulated local IPC server to check activity payloads, workspace changes, reconnects, disabling and persisted preferences. A real Discord profile, registered image keys and buttons require the application setup above. The Windows candidate connected to the local Discord desktop client and ViceWalker appeared in the local activity status. The local RPC response resolved the registered 512×512 artwork. Full profile appearance and buttons still require verification from another account.

The Release regression run passed 19/19 suites. The isolated disabled-worker benchmark measured 0.00 seconds of process CPU over 5.01 seconds and a 4.54 MiB test-process working set. CPU time is quantized by Windows and the working set includes the test executable. Connected overhead and real Discord rendering remain unmeasured.
