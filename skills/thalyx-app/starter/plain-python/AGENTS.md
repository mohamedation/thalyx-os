# Notes for AI agents

This is a CardputerZero app, made from the `thalyx-app` skill's
plain Python starter. It must run on M5's stock firmware and on Thalyx OS.

Before any change, read `<skills>/thalyx-app/SKILL.md` and follow it.
`<skills>` is the folder the skills sit in: `skills`, `.claude/skills`,
or where the user put them. To bring old code into line, read
`<skills>/thalyx-app-port/SKILL.md`; to review the app,
`<skills>/thalyx-app-audit/SKILL.md`.

- Ask the user what is theirs to decide: the app's name, keys, maintainer,
  licence, permissions. Don't invent them.
- Every package the app runs, links or reads a file from goes in
  `Depends:` in `DEBIAN/control`. Only Debian's Essential packages may be
  assumed.
- No sudo, no root, no service that starts at boot.
- This app draws every pixel itself and speaks the launcher's contract
  by hand (`thalyx-app/reference/contract.md`). Prefer the SDK starter
  unless it can't do the job.
- Run on a PC: `python3 app.py --fb /tmp/frame.raw --size 320x170 --once`,
  with Pillow from a venv outside this folder.
- Build: `./build-deb.sh`. Every file in this folder goes into the app.

Then check the folder and the `.deb`, and fix every error:

```sh
python3 <skills>/thalyx-app/tools/thalyx-app-check . <package>_<version>_<arch>.deb
```
