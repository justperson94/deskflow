# justperson94 Deskflow custom build

This fork stays protocol-compatible with upstream Deskflow and adds optional
macOS client reliability controls plus cross-platform clipboard safeguards and
Linux X11 image clipboard fixes.

## Custom options

Open **Client Configuration** on macOS to find **macOS Reliability**:

- **Restart client core after waking from sleep** waits two seconds after a
  macOS wake event, then restarts a running client core.
- **Restart client core when memory exceeds the limit** checks resident memory
  once per minute and restarts the client core at the configured limit. The
  default limit is 1024 MiB.

Both options are disabled by default. The memory restart briefly interrupts the
connection, so use it only as a workaround for the unresolved macOS client
memory growth issue.

The fork also releases the macOS Pasteboard reference when a client screen is
destroyed.

## Image clipboard reliability

The Linux X11 clipboard backend preserves complete V4/V5 DIB headers instead
of assuming every image has a 40-byte header. This fixes blank or corrupt
images copied from macOS. It also reads and advertises the `image/png` target,
so Linux applications that do not provide `image/bmp` can still exchange
copied images with macOS.

This synchronizes image pixels placed on the clipboard, such as screenshots or
an application's **Copy Image** command. It does not transfer image files.

Deskflow's server clipboard limit defaults to 3 MiB, while clipboard bitmaps
are often uncompressed. Increase **Configure Server > Advanced > Clipboard
size limit** when sharing large or high-DPI screenshots. Clients apply the
lower of that server limit and **Client Configuration > Clipboard > Maximum
receive size**, whose default safety ceiling is 100 MiB.

Clipboard data over the effective limit is drained without being retained in
memory and then ignored. It no longer disconnects the client, so mouse and
keyboard sharing continue even when an image is too large to synchronize.

## Linux tray icon

Linux builds default to the colorful Deskflow tray icon and send the embedded
SVG directly to the status notifier host. This avoids stale host-side icon
caches when Deskflow runs in a Flatpak sandbox and keeps the full three-wave
mark visible. The tray entry is registered automatically when the GUI starts;
the desktop still needs status notifier support, such as Ubuntu AppIndicators.

## Sync with upstream

The local checkout uses these remotes:

- `origin`: `https://github.com/justperson94/deskflow.git`
- `upstream`: `https://github.com/deskflow/deskflow.git`

Update the custom branch with:

```bash
git switch custom/macos-client-watchdog
git fetch upstream
git merge upstream/master
git push origin custom/macos-client-watchdog
```

Resolve and test any merge conflicts before pushing. The custom changes do not
alter Deskflow's network protocol, so an official Linux build can be used with
the custom macOS build.

## macOS package

The fork's pull-request CI builds separate DMG artifacts for Apple Silicon and
Intel macOS. Download the matching `package-deskflow-macos-*` artifact from the
GitHub Actions run, extract it, open the DMG, and copy `Deskflow.app` to
`/Applications`.

For an unnotarized CI build, macOS may require:

```bash
xattr -cr /Applications/Deskflow.app
```

Remove the previous Deskflow entries from **Privacy & Security > Accessibility**
and grant access to the new build again.
