# Instrukcje dla agenta AI (Cursor / Claude)

Zanim napiszesz nowy kod lub zmodyfikujesz istniejące pliki w tym repozytorium, zapoznaj się ze standardem kodowania i opisem platformy w katalogu `docs/agent/`. Przy przenoszeniu zasad do nowego projektu skopiuj katalog `docs/agent/`, plik `AGENTS.md` oraz `.cursor/rules/agent-style.mdc`, a następnie podmień wyłącznie `docs/agent/HARDWARE.md`.

## Spis plików reguł

- `docs/agent/HARDWARE.md` — opisuje mikrokontroler, płytkę, zegary, toolchain, mapę pinów i fizycznie podłączone moduły w tym konkretnym projekcie.
- `docs/agent/STYL.md` — określa nazewnictwo, formatowanie (2 spacje, K&R), język angielski w kodzie i Doxygenie, obowiązkowe komentarze funkcji oraz zapis warunków.
- `docs/agent/WZORCE.md` — definiuje budowę pseudoobiektowych sterowników, wstrzykiwanie sprzętu przez `*_Init()`, obsługę błędów i czystą warstwę protokołów.
- `docs/agent/EMBEDDED.md` — reguluje nieblokującą superpętlę, minimalne przerwania z buforami kołowymi, `volatile`, timeouty HAL, priorytety NVIC, watchdoga i brak sterty.
- `docs/agent/STRUKTURA.md` — ustala podział katalogów i warstw, zawartość `main.c`, zasady plików nagłówkowych oraz konfigurację `CMakeLists.txt`.

## Import kontekstu

@docs/agent/HARDWARE.md
@docs/agent/STYL.md
@docs/agent/WZORCE.md
@docs/agent/EMBEDDED.md
@docs/agent/STRUKTURA.md
