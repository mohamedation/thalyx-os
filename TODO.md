# TODO

Stuff for this fork. Mostly personal stuff

## P-0 Ship

- [ ] apt signing key in `os/repo/`  

- [ ] First image on `mohamedation/thalyx-os` releases  

- [ ] README: `deploy.sh` without a reflash  

## P-1 Updates without reflash

- [ ] Updates / Store talking to our Pages apt  
  Needs the P-0 key. Then debs install like normal apt.

## P-2 Open bugs

- [ ] Camera: photo can fail after long uptime (memory fragmentation)  
  Video still works. Restart clears it. Shouldn't need that.

- [ ] Recorder hangs if the mic grant is off  
  Should say so and quit, not sit forever.

- [ ] Shared disk ID on every flashed card  
  Each flash needs its own id.

- [ ] Hotspot knocks the device off its Wi-Fi  
  Soft AP takes wlan0.

- [ ] HDMI desktop still rough but not needed for now

## P-3 Thalyx work

- [ ] Built in script manager
  Thin UI, run bash scripts from a folder.

- [ ] Keyring: export / backup of entries  (not sure if fully needed for now)

- [ ] Clearer message when Media can't play a file

- [ ] Clearer message when an app needs root and fails  
  Point at Settings > Apps, not a silent close.

- [ ] Optional: thinner Media decode so the image stays smaller  
  ffmpeg pulls a lot. Less weight = more RAM free.

## P-4 Dev

- [ ] `bar_sim` under `--test-threads=1` (or serialize) so CI is reliable  
  Parallel runs flake. One thread passes.

- [ ] Actions stay manual until we care about minutes  
  `workflow_dispatch` only for now.

- [ ] Prefer `deploy.sh` on a device; full image builds when shipping  
  Don't burn an image build for every shell tweak.

## P-5 Later

- [ ] Port beyond CardputerZero (generic display / input) mainly for my DIY cyperdeck

