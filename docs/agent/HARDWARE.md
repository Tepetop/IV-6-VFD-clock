Ten plik opisuje sprzęt, mapę pinów, zegary oraz konfigurację budowania zegara VFD IV-6 (V1).
Czytaj go przed każdą zmianą dotykającą peryferiów, GPIO, przerwań, DMA, oszczędzania energii lub plików CMake.
Aktualizuj go przy każdej zmianie schematu połączeń lub pliku `IV6_Clock.ioc`.

# Sprzęt i platforma — IV-6 VFD clock (V1)

## Zakres V1
- Czas w formacie **HH:MM** na czterech lampach **IV-6** (dwie cyfry godzin, dwie cyfry minut), multipleks **1/4**.
- Jedynym źródłem czasu jest **DS3231**. Mikrokontroler nie prowadzi własnej rachuby czasu i nie używa wewnętrznego RTC.
- Wejście użytkownika: trzy przyciski `SET`, `+` i `–` (tryb ustawiania opisuje `EMBEDDED.md`).
- Poza V1: sekundy, alarm, regulacja jasności, animacje, komunikacja bezprzewodowa, watchdog i tryb `STOP`.

## Płytka, mikrokontroler i zasilanie
- **Mikrokontroler:** `STM32F103RBT6` (rdzeń ARM Cortex-M3, obudowa LQFP64, `128 KB` Flash, `20 KB` SRAM). W README występuje `STM32F103C8T6`; dla tego repozytorium obowiązuje `RBT6` z `IV6_Clock.ioc` (`ProjectManager.DeviceId=STM32F103RBTx`).
- **Zasilanie logiki:** `3.3 V`. Piny MCU nie wystawiają napięcia anod ani żarzenia.
- **Anody VFD:** około `30 V` DC (transformator, prostownik i filtr; przy transformatorze `12 V` — przetwornica podwyższająca). Siatki z `74HC595` wchodzą na **ULN2803A** (matryca Darlingtona). Wejście wysokie włącza klucz i ściąga anodę do masy, więc lampa gaśnie. **Stan `0` zapala lampę**, stan `1` ją gasi. `IV6_GridMask()` już tak koduje bit siatki; nie odwracaj tej maski.
- **Żarzenie:** AC około `1.1–1.3 V`. W V1 nie ma zasilania żarzenia napięciem stałym.
- **Pamięć w skrypcie linkera (`STM32F103XX_FLASH.ld`):** `_Min_Stack_Size = 0x400` (`1 KB`), `_Min_Heap_Size = 0x200` (`512 B`). Sterta jest tylko rezerwacją CubeMX — kod aplikacji jej nie używa.
- **Dioda `USER_LED`:** `PA5`, push-pull. Stan wysoki zapala, stan niski gasi. `MX_GPIO_Init()` zostawia pin w stanie niskim.
- **Płytka w CubeMX:** projekt jest oznaczony jako `NUCLEO-F103RB` (`board=NUCLEO-F103RB` w `IV6_Clock.ioc`).

## Zegary i liczniki systemowe
- **Zegar faktycznie uruchamiany w `SystemClock_Config()`:** wewnętrzny `HSI = 8 MHz`, źródło PLL `HSI/2`, `PLLMUL = 16` → `SYSCLK = HCLK = 64 MHz`. `PCLK1 = 32 MHz` (timery APB1 taktowane `64 MHz`), `PCLK2 = 64 MHz` (timery APB2 taktowane `64 MHz`), `FLASH_LATENCY_2`.
- **Piny `PD0` / `PD1`:** w `.ioc` zablokowane jako zewnętrzne źródło HSE (bypass), ale kod startowy HSE nie włącza. Nie przełączaj drzewa zegara na HSE, dopóki schemat i `SystemClock_Config()` nie zostaną zmienione razem.
- **SysTick:** baza `HAL_GetTick()` (krok `1 ms`), priorytet NVIC `15` (najniższy w grupie 4). Nie używaj go jako przerwania multipleksu i nie wyłączaj go.
- **RTC mikrokontrolera:** wyłączony. Pole `RCC.RTCClockSelection=LSE` w `.ioc` nie oznacza działającego LSE ani RTC. Czas pochodzi wyłącznie z `DS3231`.
- **Multipleks:** `TIM2`, zegar wewnętrzny, przerwanie aktualizacji. `Prescaler = 63`, `Period = 999`, `AutoReloadPreload` włączony → krok `1 kHz` przy zegarze timera `64 MHz`. Cztery lampy dają `250 Hz` na lampę. Nie schodź z częstotliwością kroku poniżej `800 Hz` i nie podłączaj do timera żadnego pinu.

## Toolchain, biblioteki i budowanie
- **Generator projektu:** STM32CubeMX `6.18.1`, pakiet `STM32Cube FW_F1 V1.8.7` (sterowniki HAL, bez warstwy LL). Plik konfiguracji: `IV6_Clock.ioc`.
- **System budowania:** `CMake >= 3.22` + `Ninja`, kompilator `arm-none-eabi-gcc`, standard C23 z rozszerzeniami GNU (`CMAKE_C_STANDARD 23`, `CMAKE_C_EXTENSIONS ON`), rdzeń `-mcpu=cortex-m3`.
- **Flagi linkera:** `--specs=nano.specs` (bez `_printf_float`), `-Wl,--gc-sections`, linkowanie z `-lm`, skrypt `STM32F103XX_FLASH.ld`.
- **Konfiguracje (`CMakePresets.json`):** `Debug` (`-O0 -g3`) oraz `Release` (`-Os -g0`).
- **Middleware:** brak. W V1 nie ma FatFs, UART, SPI, radia ani DMA.

## Mapa peryferiów i podłączonych modułów

Sygnały poniżej są w `IV6_Clock.ioc` i w `Core/Inc/main.h`.

| Peryferium / zasób | Piny MCU | Konfiguracja sprzętowa | Fizycznie podłączony układ |
|---|---|---|---|
| **74HC595** (segmenty i siatki) | `PA0` SER, `PA1` SRCLK, `PA6` RCLK, `PA7` SRCLR, `PA4` OE | GPIO push-pull, bit-bang na `GPIOA`, bez SPI. `OE` i `SRCLR` aktywne niskie. Start: `SRCLR = 1` (kasowanie puszczone), `OE = 0` (wyjścia włączone) | Jeden `74HC595`. Ramka 16 bitów, kolejność wysuwania: 8 bitów segmentów (MSB pierwszy), 4 bity nieużywane na stałe `1`, 4 bity siatek (`bit0`…`bit3` = lampa 0…3). Wybrana siatka ma bit `0` (lampa zapalona przez ULN2803A), pozostałe bity `1`. Ekspandera I²C segmentów w V1 nie ma |
| **I2C1 + DS3231** | `PB6` SCL, `PB7` SDA | `I2C1` Standard Mode `100 kHz`, GPIO alternate open-drain, transfery blokujące. W `.ioc` włączone są też `I2C1_EV` i `I2C1_ER` z priorytetem `3` | Moduł `DS3231`, adres 7-bit `0x68`, format 24 h. Linie wymagają pull-upu do `3.3 V`. Czas czyta i zapisuje wyłącznie pętla główna |
| **SQW 1 Hz** | `PA2` `SQW_IN` | GPIO EXTI, zbocze narastające, `NOPULL`, `EXTI2` włączone, priorytet NVIC `2`. Handler woła `HAL_GPIO_EXTI_IRQHandler(SQW_IN_Pin)` | Wyjście otwartego drenu `DS3231` (`INTCN = 0`, `RS2 = RS1 = 0`). Pin wymaga zewnętrznego pull-upu. W przerwaniu tylko flaga; odczyt I2C zostaje w pętli |
| **TIM2** | brak pinów | Preskaler `63`, okres `999`, przerwanie globalne, priorytet NVIC `1` | Krok multipleksu `1 kHz`. W przerwaniu tylko `IV6_RefreshStep()` |
| **Przyciski ustawiania** | `PA10` `SET_BUTTON`, `PA11` `DEC_BUTTON` (`–`), `PA12` `INC_BUTTON` (`+`) | GPIO input, `NOPULL`, bez EXTI | Odpytywane w pętli (`BUTTON_MODE_POLLING`). Sterownik uznaje wciśnięcie za stan niski, więc każdy przycisk potrzebuje pull-upu do `3.3 V` |
| **Przycisk `USER_BUTTON`** | `PC13` | `EXTI13`, zbocze narastające, `NOPULL`, `EXTI15_10` priorytet NVIC `4` | Osobny przycisk, nie należy do `SET` / `+` / `–` |
| **`USER_LED`** | `PA5` | GPIO push-pull, stan początkowy niski | Świeci stanem wysokim |
| **SWD** | `PA13` SWDIO, `PA14` SWCLK | Serial Wire Debug | Programator / debugger ST-Link |
| **74HC164 (do usunięcia)** | `PB3` `CLK_PIN`, `PB4` `DATA_A` | GPIO push-pull, stan początkowy niski | Zostaje w `.ioc` i w `CMakeLists.txt` do ręcznego skasowania. Nie pisz na te piny nowego kodu |

### Ramka wyświetlacza
- Indeks w `IV6_t.DigitSegments[0..3]` jest tym samym numerem lampy co bit siatki `0..3`.
- Bufor czasu układany w `main.c`: `[0]` jedności minut, `[1]` dziesiątki minut, `[2]` jedności godzin, `[3]` dziesiątki godzin. Kropka (dwukropek) jest bitem `7` bajtu segmentów i jest aktywna niskim stanem; aplikacja zapala ją na indeksie `2`.
- Bit siatki `0` zapala lampę, bit `1` ją gasi. Zostaw `IV6_GridMask()` bez negacji.
