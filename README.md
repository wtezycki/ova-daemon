# ova-capture-daemon

Demon dla Linuxa, który na żywo przechwytuje dźwięk z mikrofonu i z wyjścia audio jako dwa osobne strumienie i bez utraty próbek przekazuje je do lokalnego rozpoznawania mowy (O.V.A). Korzysta z szeregowania czasu rzeczywistego, blokady pamięci, pamięci współdzielonej i odcięcia od sieci.

**Stan:** demon nagrywa mikrofon i dźwięk wyjściowy do dwóch buforów w pamięci współdzielonej.

## Start

```bash
scripts/check-env.sh   # co jest, a czego brakuje
make                   # buduje demona i przykłady do build/
```

Instalacja i konfiguracja: [docs/setup.md](docs/setup.md).

## Uruchomienie demona

```bash
make daemon
build/ova-daemon       # Ctrl+C kończy
ls -l /dev/shm/ova-*   # w drugim terminalu: bufory mikrofonu i monitora
```

Priorytet `SCHED_FIFO` i blokada pamięci wymagają limitów z [docs/setup.md](docs/setup.md). Bez nich demon działa dalej i wypisuje ostrzeżenie. Sprawdzenie:

```bash
chrt -a -p $(pidof ova-daemon)                # dwa wątki danych: SCHED_FIFO, priorytet 80
grep VmLck /proc/$(pidof ova-daemon)/status   # ile pamięci jest zablokowane
```

## Uruchomienie przykładów

```bash
build/tutorial1                        # wersje bibliotek PipeWire
build/tutorial2                        # lista obiektów w grafie PipeWire
build/tutorial4                        # odtwarza ton 440 Hz
build/audio-capture                    # nagrywa mikrofon, wypisuje poziom
PIPEWIRE_PROPS='{ stream.capture.sink = true }' build/audio-capture   # to samo dla dźwięku z wyjścia (monitor)

build/pshm_ucase_bounce /myshm & build/pshm_ucase_send /myshm hello

build/seccomp 41 0xC000003E 1 /usr/bin/curl https://example.com   # socket() zablokowany

examples/run-tools.sh record | latency | netns
```
