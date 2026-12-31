# GameID+

A small taiHEN plugin that shows a bubble's **Title ID** on the PS Vita's own information screen, right under Name.

Highlight an app on the home screen, open **Information** from the Triangle menu, and the ID is there. No separate app and no ID database: it is read from the system for whichever bubble you opened.


## Previews

<table align="center">
  <tr>
    <td align="center"><img src="previews/vita-preview.jpg" alt="Title ID on a PS Vita game's information screen" width="100%"></td>
    <td align="center"><img src="previews/port-preview.jpg" alt="Title ID on a port's information screen" width="100%"></td>
    <td align="center"><img src="previews/homebrew-preview.jpg" alt="Title ID on a homebrew's information screen" width="100%"></td>
  </tr>
  <tr>
    <td align="center"><b>Vita</b></td>
    <td align="center"><b>Port</b></td>
    <td align="center"><b>Homebrew</b></td>
  </tr>
</table>


## Compatibility

**Firmware 3.65 only.** The plugin relies on addresses specific to that SceShell (module NID `5549BF1F`). On other versions it does nothing.

Tested on 3.65 with PS Vita, PSP and PS1 titles, ports and homebrew.

For Adrenaline bubbles the ID shown is the bubble's own, which may differ from the original disc's. If an ID can't be read, the row shows `-`.

## Install

1. Download `gameidplus.suprx` from the Releases page and copy it to `ur0:tai/`.
2. Back up your active `config.txt` (`ux0:tai/config.txt` if it exists, otherwise `ur0:tai/config.txt`).
3. Add the plugin under `*main`:

       *main
       ur0:tai/gameidplus.suprx

   If `*main` already exists, add only the path under it.
4. Reboot.

**Recovery:** if the home screen fails to load, hold **L** while booting to skip plugins, then remove the line.

**Uninstall:** remove the line, reboot, then delete `ur0:tai/gameidplus.suprx` and `ux0:data/gameidplus.log`.

## Troubleshooting

`ux0:data/gameidplus.log` records start-up. A normal boot adds:

    start, ready-signal hook 400.....
    label hook 400.....
    row hook 400.....
    list hook 400.....

A value starting with `8` or `9` is an error, and an `abort:` line names the check that failed. Please include the log, your firmware and your plugin list in bug reports.

## Building

You need [VitaSDK](https://vitasdk.org) with the taiHEN package.

    export VITASDK=/usr/local/vitasdk
    make
    make test    # PC tests of the pure logic

## How it works

| Step | Offset in SceShell 3.65 |
| --- | --- |
| Copy the screen's row list and add one row | `+0E005C` |
| Build that row, leaving all others to Sony's code | `+0E0406` |
| Create and fill Sony's own row widget | `+0DB96C`, `+0DB984` |
| Supply the "Title ID" label | PAF `GetText` import |
| Read the ID | `SceLsdb` `get_title_id` |

Before hooking, the plugin checks the module NID, the code at those offsets and the app database getter. Any mismatch aborts.

Supporting another firmware means finding these offsets in its SceShell and checking them on hardware. Please don't commit Sony binaries or dumps.

## Credits

- [taiHEN](https://github.com/yifanlu/taiHEN) by Yifan Lu, and [VitaSDK](https://vitasdk.org)
- `SceLsdb` NIDs from [devnoname120/livearea-search](https://github.com/devnoname120/livearea-search)
- PAF and AV NIDs as used by [psp2xmb](https://github.com/HammerD72/psp2xmb), [startscreenplus_vita](https://github.com/rodingley/startscreenplus_vita) and [engram-vita](https://github.com/chazzarchibald-ops/engram-vita)

## License

MIT. See [LICENSE](LICENSE). GameID+ is not affiliated with or endorsed by Sony.
