# Yue

Hold Left Alt to type Cantonese into the focused window.

![Yue, with the model running](docs/screenshot.png)

Yue records while Left Alt is held, transcribes with a local
[Koelony Qwen3-ASR Cantonese](https://huggingface.co/koelony/Qwen3-ASR-1.7B-Cantonese-HK-GGUF)
model, and pastes Traditional Chinese into the window that was focused when
the hold began. English words stay in English. Right Alt is left for
Superwhisper. Any other key during the hold, such as Alt+Tab, cancels it.

An amber pill with a waveform sits on the bottom edge of that window while
you speak, then shows that it is transcribing until the text is pasted.

## Shortcuts

| Key | Action |
| --- | --- |
| Left Alt | Hold to speak, let go to type |
| Space | Load or unload the model |
| ? | Show the shortcut overlay |
| Q | Quit the window |

## Install

```sh
./bin/build
./bin/test
install -Dm755 build/yue ~/.local/bin/yue
install -Dm755 share/indicator ~/.local/lib/yue/indicator
```

`./bin/install` builds an Arch package with `makepkg -fsi` and adds Yue to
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

Copy `share/hypr.lua` into `~/.config/hypr/bindings.lua`. It listens for a
lone Left Alt on the raw key stream, so Left Alt chords keep working.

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
仍然係 Superwhisper。模型檔太大，唔會放上 GitHub；`share/fetch-model` 會下載。
