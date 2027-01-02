# ova-capture-daemon

Demon dla Linuxa, który na żywo przechwytuje dźwięk z mikrofonu i z wyjścia audio jako dwa osobne strumienie i przekazuje je do lokalnego rozpoznawania mowy (O.V.A). Czytelnik, który nie nadąża, dostaje dokładną liczbę próbek utraconych w buforze. Korzysta z szeregowania czasu rzeczywistego, blokady pamięci, pamięci współdzielonej i odcięcia od sieci.

**Stan:** demon nagrywa mikrofon i dźwięk wyjściowy do dwóch buforów w pamięci współdzielonej, a `ova-peek` pokazuje ich poziom i zapisuje je do WAV. O.V.A czyta te same bufory i zamienia dźwięk na tekst na żywo (`ova record --live`).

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

Priorytet `SCHED_FIFO` i blokada pamięci wymagają limitów z [docs/setup.md](docs/setup.md). Bez nich demon działa dalej i wypisuje ostrzeżenie. Przy limicie innym niż `unlimited` blokuje tylko pamięć zajętą przy starcie. Sprawdzenie:

```bash
chrt -a -p $(pidof ova-daemon)                # dwa wątki danych: SCHED_FIFO|SCHED_RESET_ON_FORK, priorytet 80
grep VmLck /proc/$(pidof ova-daemon)/status   # ile pamięci jest zablokowane
```

Demon sam odcina się od sieci filtrem seccomp: może tworzyć tylko gniazda AF_UNIX, potrzebne do PipeWire. Przy starcie próbuje otworzyć gniazdo sieciowe i wypisuje wynik. Jeśli filtra nie da się założyć, demon nie nagrywa. Sprawdzenie:

```bash
grep Seccomp: /proc/$(pidof ova-daemon)/task/*/status   # 2 = filtr działa w danym wątku
```

## Usługa systemd

```bash
make install                          # kopiuje programy do ~/.local/bin i usługę do ~/.config/systemd/user
systemctl --user start ova-daemon     # uruchamia demona w tle
systemctl --user status ova-daemon
journalctl --user -u ova-daemon -f    # logi na żywo
systemctl --user stop ova-daemon
make uninstall                        # zatrzymuje demona i usuwa wszystko
```

Po awarii systemd uruchamia demona ponownie po 3 sekundach. `systemctl --user enable ova-daemon` włącza go przy każdym logowaniu. Wtedy cały czas trzyma w pamięci ostatnie 30 sekund dźwięku.

Nie uruchamiaj jednocześnie usługi i `build/ova-daemon`: drugi demon zabiera pierwszemu bufory.

## Podgląd i zapis: ova-peek

Wymaga działającego demona, nie wymaga PipeWire do zbudowania.

```bash
make peek
build/ova-peek               # poziom i liczba utraconych próbek, Ctrl+C kończy
build/ova-peek -w spotkanie  # zapisuje też spotkanie-mic.wav i spotkanie-monitor.wav
```

`ova-peek` nie sprawdza bufora w pętli. Śpi na futeksie, a demon budzi go po każdym zapisie.

W miejsce utraconych próbek i przerw w strumieniu dłuższych niż pół sekundy do WAV trafia cisza, żeby oba pliki się nie rozjechały. Pliki są aktualizowane co sekundę, więc nagła awaria nie niszczy nagrania. Po awarii i ponownym starcie demona `ova-peek` sam przechodzi na nowe bufory. Istniejących plików `ova-peek` nie nadpisuje.

## Uruchomienie przykładów

```bash
build/tutorial1                        # wersje bibliotek PipeWire
build/tutorial2                        # lista obiektów w grafie PipeWire
build/tutorial4                        # odtwarza ton 440 Hz (wymaga PipeWire 0.3.49, nie działa w Ubuntu 22.04)
build/audio-capture                    # nagrywa mikrofon, wypisuje poziom
PIPEWIRE_PROPS='{ stream.capture.sink = true }' build/audio-capture   # to samo dla dźwięku z wyjścia (monitor)

build/pshm_ucase_bounce /myshm & build/pshm_ucase_send /myshm hello

build/seccomp 41 0xC000003E 1 /usr/bin/curl https://example.com   # socket() zablokowany

examples/run-tools.sh record | latency | netns
```
