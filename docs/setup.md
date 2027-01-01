# Środowisko deweloperskie

Instrukcja dla Ubuntu 22.04. Po każdym kroku sprawdź stan skryptem:

```bash
scripts/check-env.sh
```

## Maszyna referencyjna

| | |
|---|---|
| CPU / RAM | Lenovo IdeaPad Slim 3, Intel Core i5-12450H (8C/12T), 16 GB |
| System | Ubuntu 22.04.5 LTS, jądro 6.8.0-149-generic (`PREEMPT_DYNAMIC`, bez `PREEMPT_RT`) |
| Audio | PipeWire 0.3.48 + pipewire-pulse + WirePlumber 0.4.8, wbudowany mikrofon i głośniki |
| Kompilator | gcc 11.4, GNU make, pkg-config |

## 1. Pakiety

```bash
sudo apt install build-essential pkg-config libpipewire-0.3-dev rt-tests stress-ng
```

| Pakiet | Do czego |
|---|---|
| `build-essential`, `pkg-config` | kompilator, make, flagi bibliotek |
| `libpipewire-0.3-dev` | nagłówki i `.pc` do budowania klientów PipeWire |
| `rt-tests` | `cyclictest`: pomiar opóźnień wybudzeń |
| `stress-ng` | sztuczne obciążenie CPU i pamięci |

Narzędzia PipeWire (`pw-record`, `pw-cli`, `pw-top`) są w systemie domyślnie (pakiet `pipewire-bin`).

## 2. Przełączenie dźwięku na PipeWire

W Ubuntu 22.04 mikrofon i głośniki obsługuje PulseAudio, więc PipeWire ich nie widzi. Przełączenie zmienia serwer dźwięku dla całego systemu:

```bash
sudo apt install pipewire-pulse wireplumber libspa-0.2-bluetooth
systemctl --user disable --now pulseaudio.service pulseaudio.socket
systemctl --user mask pulseaudio.service pulseaudio.socket
systemctl --user enable --now wireplumber.service pipewire-pulse.service pipewire-pulse.socket
```

Uruchom komputer ponownie. Sprawdź:

```bash
pactl info | grep 'Server Name'    # PulseAudio (on PipeWire 0.3.48)
```

Powrót do PulseAudio:

```bash
sudo apt install pipewire-media-session wireplumber- pipewire-pulse-
systemctl --user unmask pulseaudio.service pulseaudio.socket
systemctl --user enable --now pulseaudio.service pulseaudio.socket
```

Ubuntu 24.04 używa PipeWire od razu, tam pomiń ten krok.

## 3. Uprawnienia czasu rzeczywistego

Domyślnie `ulimit -r` = 0, więc zwykły użytkownik nie może ustawić `SCHED_FIFO`. Nadaj limit grupie `audio` i dodaj się do niej:

```bash
printf '@audio - rtprio 95\n@audio - memlock unlimited\n' | sudo tee /etc/security/limits.d/99-audio-rt.conf
sudo usermod -aG audio $USER
```

Wyloguj się i zaloguj ponownie. Sprawdź:

```bash
ulimit -r    # 95
ulimit -l    # unlimited
```

## 4. Budowanie przykładów

```bash
make            # wszystko
make manpages   # tylko przykłady z man pages (nie wymagają libpipewire)
```

Binarki trafiają do `build/`. Przykład `tutorial4` wymaga PipeWire 0.3.49, więc w Ubuntu 22.04 `make` go pomija.
