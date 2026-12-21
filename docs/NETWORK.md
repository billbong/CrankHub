# Wi-Fi downloads · 0.16.0

Install [CrankHub-0.16.0.zip](https://github.com/billbong/CrankHub/releases/download/v0.16.0/CrankHub-0.16.0.zip) once via [Playdate Sideload](https://play.date/account/sideload/). Open the library, press **Up** and choose a source with **A**. Allow access on the system prompt. Choose **Ricochet** and press **A** to install. When its cabinet appears, undock the crank, press **A** to play and **A** again to serve. Turn the crank or press Left or Right to move. **B** returns home. Quit, disable Wi-Fi and relaunch to verify offline play.

## Sources

- **GitHub** reads [catalog/feed/index.txt](https://raw.githubusercontent.com/billbong/CrankHub/catalog/feed/index.txt) on each explicit connection. Games come from the same branch over HTTPS without credentials. GitHub caching may delay changes. Reopen GitHub to retry. Older 0.7.0 clients still read the original tag. Old Docker mirrors may show their prior publisher fingerprint.
- **Docker** reads a LAN mirror or a custom catalog on a private IPv4 address over HTTP on port 8080. Both sources use the same signed format. The server sees the client's IP and requested files. LAN traffic is visible to the network. Only use a trusted network.

Opening the menu does not contact either server. B cancels a transfer. Review each offered revision and its status before pressing A. Up to six external games fit, including USB games. Free slots from the [library](HUB.md#removing-a-cartridge) or inspect skipped .crank files via Data Disk. The hub never intentionally replaces an existing revision. New revisions get distinct files. The Hub retains best scores and optional stage unlocks for verified official games. Removing a cartridge via Data Disk leaves Saves intact. Automatic updates and rollback protection are pending.

## Catalog revisions

The Hub compares each signed listing with the external cabinets discovered in the library, including USB files. It uses the exact game ID and numeric revision. This is a file comparison only. Publisher approval and protected save access still require independent verification.

| Row | Meaning |
| --- | --- |
| GET | No installed cabinet matches this ID. |
| UPDATE | The offered revision is higher than every local revision of this ID. Installing uses another slot and leaves older copies in place. |
| INSTALLED | This revision is present, even if another one is newer. A does not start another download. |
| OLDER | A higher revision is installed and this one is absent. A can still install this separate copy. Newer saves remain protected from older builds. |

Opening a catalog fetches its index. The Hub selects the first GET or UPDATE when available. No game is fetched without an explicit A press. Skipped files and full slots still block new installations.

## Interrupted downloads

Press **B** during a transfer to cancel and return to the library. Installed games remain playable offline. To try again after cancelling or quitting, open Downloads and select the game again.

When a game transfer stalls for the request timeout, closes early or encounters a connection or read failure, the Hub shows the title and revision. **A** retries that game from byte zero against the same signed listing. **B** returns to the library. There is no background request. To refresh the listing, leave with B and reconnect from Downloads. Catalog errors, access denials, HTTP status errors, failed verification and storage problems keep their separate messages and **A** returns to Sources.

## Download space

Press B in the library to see game usage in Options. The line reports whole KiB used, rounded down, against 32 MiB and the number of occupied external slots out of six. Less than 1 KiB, over-limit and unreadable inventories have distinct labels. The count covers Cartridges including nested assets and partial downloads, plus the temporary index. Committed evidence, saves and backups are excluded. The display cannot tell how much physical disk space is free.

Build 14 checks the shared game allowance before fetching a package and again before writing. Exactly 32 MiB is allowed. Keep game assets under Cartridges and backups outside it. The Hub never automatically removes installed games to make room.

| Message | What to check |
| --- | --- |
| 32 MIB GAME LIMIT | Remove an unneeded cartridge from the library or move it via Data Disk. Temporary downloads need space too. Keep Saves and backups intact. |
| ALL 6 GAME SLOTS FULL | Select an external cabinet and press Down to review removal. Old revisions and USB games each occupy a slot. |
| CHECK SKIPPED CARTRIDGES | Inspect unrecognized or unreadable .crank files. |
| CANNOT CHECK GAME STORAGE | Check Cartridges and Evidence for unreadable entries or excessive path depth. |
| CHECK STORAGE OR FILE | Check free space on the device and possible filename conflicts, then retry. |

## Run the sample mirror

Use a host with Git, Docker Engine and Compose v2 on the same LAN as the Playdate. No Playdate SDK is needed. From a new checkout run

```sh
git clone --branch v0.16.0 --depth 1 https://github.com/billbong/CrankHub.git
cd CrankHub
docker compose up -d --build --wait
curl -fsS http://127.0.0.1:8080/feed/index.txt
```

By default Compose publishes port 8080 on all IPv4 interfaces. Restrict access to your LAN. Do not forward this port on your router. Set CRANK_BIND to the host's private LAN IP before starting to bind only that address, and use that IP for curl too. Keep the host awake and the Docker service running. The CI smoke test has no persistent endpoint. Stop with `docker compose down`.

Enter the host's LAN IP on the console using Left/Right for the field, crank for rapid changes and Up/Down for single steps. A connects. Use 10.x.x.x, 172.16–31.x.x or 192.168.x.x. Check firewall rules and Wi-Fi client isolation if the request times out. Test the URL from a second device. The address lasts until app exit. A stock mirror serves the same files as GitHub, so use a different uninstalled title to test a second download.

## Publish new games on the LAN

Only sign projects you trust. Build the [cartridges](CARTRIDGES.md) and edit PROJECTS in scripts/cartridge.py in a local working copy. Give changed games new revisions. Use Python 3 and OpenSSL 3. Generate an Ed25519 key once in a **private directory outside the checkout**. Keep it offline and backed up. Run the following in the project root, with the sample server stopped.

```sh
(umask 077 && test ! -e ../publisher.pem && openssl genpkey -algorithm ED25519 -out ../publisher.pem)
python3 scripts/feed.py --sign ../publisher.pem --output ../custom-feed
docker build -t crankhub-mirror .
docker run --rm --read-only --cap-drop ALL -p 8080:8080 \
  --mount type=bind,src="$(realpath ../custom-feed)",dst=/app/feed,readonly crankhub-mirror
```

Make only the public feed directory and files readable by container UID 65534. The key must never be mounted or committed. Compare all **24 hexadecimal characters** on the Playdate with the fingerprint printed by the offline signing command before accepting a custom publisher. Cancel on any mismatch. Repeat on each new custom catalog load. To add games, repeat signing with the same key. No PDX rebuild is required. Do not use --pin for a private server.

## Implementation and checks

[feed.py](../scripts/feed.py) produces index.txt with a lowercase hex public key, Ed25519 signature and the signed body starting at CRANKHUB1. Each LF-terminated row carries the filename, title, size and SHA-512 digest separated by pipes. The fingerprint is the first 12 bytes of SHA-512 of the 64 lowercase ASCII public-key characters. The 0.7.0 demo key was disposable. The new branch uses a dedicated Ed25519 key pinned in 0.8.0. Rotation requires a new client.

## Update the GitHub catalog independently

Use a separate checkout via `git clone -b catalog --single-branch https://github.com/billbong/CrankHub.git ../catalog`. Review and test compatible game sources in the app checkout. Update PROJECTS there, keeping at most six entries. Give changed packages new revisions. With the existing private catalog key outside both checkouts, run `python3 scripts/feed.py --sign /private/path/catalog.pem --output ../catalog/feed`. Check the fingerprint against the pinned publisher (`428D08856ED1D64FB691284C`). Never use --pin for a content update.

Review the diff, preserve prior payload files for cached indexes, and commit only the signed index and new payloads together on catalog. Push normally to origin catalog. Check the public raw files against local bytes after cache propagation. Do not change app metadata or tags. Keep the private key backed up offline. No background installation or rollback protection is implied.

[The client](../device/download.c) asks for access before HTTP, accepts status 200, caps the index at 1,400 bytes and reads at most 2,048 bytes per frame. [Verification](../src/feed.c) checks the signature and requires the embedded key for GitHub. Payloads are single-line base64 with a final LF. The 22,026-byte static buffer doubles as game storage. After decoding it checks the signed hash, name, size, title, format and CRC. It closes and rechecks Cartridges/.crankhub.part before renaming. Stale partial files count toward peak usage and are never launched. The normal launcher starts Lua only on A. Integrity on subsequent launches assumes trusted local storage. A USB writer can replace local files. A valid signature alone cannot establish that the game is safe.

- `make test` rebuilds and compares the sample feed and checks tampering. `make download-test` uses SDK headers with mocked network and storage callbacks. See [device setup](../device/README.md).
- `make docker-test` uses port 8080 on loopback and an isolated Compose project. It checks every served file byte for byte and rejects a request for server.py before tearing down the container. Run on a free port 8080 host.
- The Python base image is pinned by digest. [Monocypher 4.0.3](https://monocypher.org/download/monocypher-4.0.3.tar.gz) supplies SHA-512 and Ed25519 under its [CC0 option](../third_party/monocypher/LICENCE.md). Source archive SHA-256 `8cc9bc341a66249016db9bd70e9142d8d0aef9945973744b1ac05dbc55d8ee66`. The core and optional Ed25519 C and header files are vendored unchanged.
