# CantonWhisper

Hold a key to type Cantonese into the focused window. Left Alt is the default.

![CantonWhisper dashboard, with three transcripts and the record key](docs/screenshot.png)

CantonWhisper records while the chosen key is held, transcribes with a local
[Koelony Qwen3-ASR Cantonese](https://huggingface.co/koelony/Qwen3-ASR-1.7B-Cantonese-HK-GGUF)
model, and pastes Traditional Chinese into the window that was focused when
the hold began. English words stay in English. Right Alt is left for
Superwhisper. Any other key during the hold, such as Alt+Tab, cancels it.

An amber pill with a waveform sits on the bottom edge of that window while
you speak, then shows that it is transcribing until the text is pasted.

## Shortcuts

The icon in the bar opens the dashboard. It keeps the last three transcripts
for copying, chooses the record key, and shows where recordings are stored.
The default folder is `~/.cache/yue/clips`. When that folder passes the limit
you set, the oldest audio files are deleted. The three lines of text stay.

Right Alt, Shift, and Super cannot be the record key.

| Key | Action |
| --- | --- |
| Left Alt | Hold to speak, let go to type. Change it in the window |
| Space | Load or unload the model |
| ? | Show the shortcut overlay |
| Q | Quit CantonWhisper. Closing the window leaves the icon in the bar |

The Hong Kong bauhinia icon is used under the Flaticon free license, which
requires attribution. It is marked in the window:

Hong Kong icon from Flaticon, https://www.flaticon.com/free-icon/hong-kong_16317220

The white glyph is for a dark desktop and the black glyph is for a light one.
Follow the desktop, or pick white or black in the window. The same 128 px
artwork is scaled down for the tray and the launcher.

## Install

```sh
./bin/build
./bin/test
install -Dm755 build/yue ~/.local/bin/yue
install -Dm755 share/indicator ~/.local/lib/yue/indicator
```

`./bin/install` builds an Arch package with `makepkg -fsi` and adds CantonWhisper to
the launcher. The weights are not in the package. Fetch them once:

```sh
./share/fetch-model
```

That downloads the Q4_K_M weights and a Vulkan llama.cpp build into
`~/.local/share/koelony` when that directory already has the model, otherwise
`~/.local/share/yue`. Then load the model from the window, or:

```sh
yue asr start
yue status
```

Copy `share/hypr.lua` into `~/.config/hypr/bindings.lua`. It listens for the
key named in `~/.config/yue/hotkey` on the raw key stream, so chords keep
working. Left Alt is used when that file is missing.

## Commands

```text
yue open
yue press [--armed]
yue release [--no-paste]
yue cancel
yue status
yue asr start|stop|status
```

`yue status` prints JSON. `yue release --no-paste` prints the transcript
instead of typing it.

## 粵語

按住左邊 Alt 講，放手打入嗰陣聚焦嘅視窗。條琥珀色小條會跟住聲浪。右邊 Alt
仍然係 Superwhisper。右上角圖示開個面板，可以抄最近三句、改錄音鍵，同埋設定
錄音檔最多佔幾多空間。模型檔太大，唔會放上 GitHub；`share/fetch-model` 會下載。
