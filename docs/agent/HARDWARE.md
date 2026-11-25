Ten plik opisuje sprzęt, mapę pinów, zegary oraz konfigurację budowania zegara VFD IV-6 (V1).
Czytaj go przed każdą zmianą dotykającą peryferiów, GPIO, przerwań, DMA, oszczędzania energii lub plików CMake.
Aktualizuj go przy każdej zmianie schematu połączeń lub pliku `IV6_Clock.ioc`. Nie dobieraj samodzielnie pinów oznaczonych jako nieprzypisane.

# Sprzęt i platforma — IV-6 VFD clock (V1)

## Zakres V1
- Czas w formacie **HH:MM** na czterech lampach **IV-6** (dwie cyfry godzin, dwie cyfry minut), multipleks **1/4**.
- Jedynym źródłem czasu jest **DS3231**. Mikrokontroler nie prowadzi własnej rachuby czasu i nie używa wewnętrznego RTC.
- Wejście użytkownika: trzy przyciski `SET`, `+` i `–` (tryb ustawiania opisuje `EMBEDDED.md`).
- Poza V1: sekundy, alarm, regulacja jasności, animacje, komunikacja bezprzewodowa, watchdog i tryb `STOP`.

## Płytka, mikrokontroler i zasilanie
- **Mikrokontroler:** `STM32F103RBT6` (rdzeń ARM Cortex-M3, obudowa LQFP64, `128 KB` Flash, `20 KB` SRAM). W README występuje `STM32F103C8T6`; dla tego repozytorium obowiązuje `RBT6` z `IV6_Clock.ioc` (`ProjectManager.DeviceId=STM32F103RBTx`).
- **Zasilanie logiki:** `3.3 V`. Piny MCU nie wystawiają napięcia anod ani żarzenia.
- **Anody VFD:** około `30 V` DC (transformator, prostownik i filtr; przy transformatorze `12 V` — przetwornica podwyższająca). Wyjścia siatek rejestru sterują kluczami **N-MOSFET** (rezystor bramki i pull-down) pracującymi przy `25–30 V`.
- **Żarzenie:** AC około `1.1–1.3 V`. W V1 nie ma zasilania żarzenia napięciem stałym.
- **Pamięć w skrypcie linkera (`STM32F103XX_FLASH.ld`):** `_Min_Stack_Size = 0x400` (`1 KB`), `_Min_Heap_Size = 0x200` (`512 B`). Sterta jest tylko rezerwacją CubeMX — kod aplikacji jej nie używa.
- **Dioda `USER_LED`:** `PA5`, push-pull, stan początkowy niski. Polaryzacja diody nie jest opisana; nie zakładaj aktywnego poziomu sprzed odczytu schematu.

## Zegary i liczniki systemowe
- **Zegar faktycznie uruchamiany w `SystemClock_Config()`:** wewnętrzny `HSI = 8 MHz`, źródło PLL `HSI/2`, `PLLMUL = 16` → `SYSCLK = HCLK = 64 MHz`. `PCLK1 = 32 MHz` (timery APB1 taktowane `64 MHz`), `PCLK2 = 64 MHz` (timery APB2 taktowane `64 MHz`), `FLASH_LATENCY_2`.
- **Piny `PD0` / `PD1`:** w `.ioc` zablokowane jako zewnętrzne źródło HSE (bypass), ale kod startowy HSE nie włącza. Nie przełączaj drzewa zegara na HSE, dopóki schemat i `SystemClock_Config()` nie zostaną zmienione razem.
- **SysTick:** baza `HAL_GetTick()` (krok `1 ms`). Nie używaj go jako przerwania multipleksu.
- **RTC mikrokontrolera:** wyłączony. Pole `RCC.RTCClockSelection=LSE` w `.ioc` nie oznacza działającego LSE ani RTC. Czas pochodzi wyłącznie z `DS3231`.
- **Multipleks (docelowo, jeszcze nie w `.ioc`):** jeden timer ogólnego przeznaczenia, przerwanie około `1 kHz` (krok na jedną lampę). Cztery lampy dają wtedy około `250 Hz` na lampę, powyżej wymaganego `200 Hz`. Nie schodź z częstotliwością kroku poniżej `800 Hz`.

## Toolchain, biblioteki i budowanie
- **Generator projektu:** STM32CubeMX, pakiet `STM32Cube FW_F1 V1.8.7` (sterowniki HAL, bez warstwy LL). Plik konfiguracji: `IV6_Clock.ioc`.
- **System budowania:** `CMake >= 3.22` + `Ninja`, kompilator `arm-none-eabi-gcc`, standard C23 z rozszerzeniami GNU (`CMAKE_C_STANDARD 23`, `CMAKE_C_EXTENSIONS ON`), rdzeń `-mcpu=cortex-m3`.
- **Flagi linkera:** `--specs=nano.specs` (bez `_printf_float`), `-Wl,--gc-sections`, linkowanie z `-lm`, skrypt `STM32F103XX_FLASH.ld`.
- **Konfiguracje (`CMakePresets.json`):** `Debug` (`-O0 -g3`) oraz `Release` (`-Os -g0`).
- **Middleware:** brak. W V1 nie ma FatFs, UART, SPI, radia ani DMA.

## Mapa peryferiów i podłączonych modułów

Sygnały poniżej są w `IV6_Clock.ioc` i w `Core/Inc/main.h`.

| Peryferium / zasób | Piny MCU | Konfiguracja sprzętowa | Fizycznie podłączony układ |
|---|---|---|---|
| **74HC595** (segmenty i siatki) | `PA0` SER, `PA1` SRCLK, `PA6` RCLK, `PA7` SRCLR, `PA4` OE | GPIO push-pull, bit-bang na `GPIOA`, bez SPI. `OE` i `SRCLR` aktywne niskie. Start: `SRCLR = 1` (kasowanie puszczone), `OE = 0` (wyjścia włączone) | Jeden `74HC595`. Ramka 16 bitów, kolejność wysuwania: 8 bitów segmentów (MSB pierwszy), 4 bity nieużywane na stałe `1`, 4 bity siatek (`bit0`…`bit3` = lampa 0…3). Segmenty i siatki są aktywne niskie: wybrana siatka ma bit `0`, pozostałe `1`. Wyjścia siatek idą na klucze N-MOSFET anod. Ekspandera I²C segmentów w V1 nie ma |
| **74HC164** | `PB3` CLK, `PB4` DATA | GPIO push-pull, stan początkowy niski | Piny i sterownik `74hc164.c` są w drzewie, ale V1 nie używa ich do lamp. Nie przerzucaj na nie segmentów |
| **Przycisk `USER_BUTTON`** | `PC13` | `EXTI13`, zbocze narastające, `NOPULL`, `EXTI15_10` priorytet NVIC `0` | Jeden przycisk obecny w `.ioc`. Nie jest to jeszcze komplet `SET` / `+` / `–` |
| **`USER_LED`** | `PA5` | GPIO push-pull, stan początkowy niski | Dioda użytkownika; aktywny poziom nieustalony |
| **SWD** | `PA13` SWDIO, `PA14` SWCLK | Serial Wire Debug | Programator / debugger ST-Link |

### Ramka wyświetlacza
- Indeks w `IV6_t.DigitSegments[0..3]` jest tym samym numerem lampy co bit siatki `0..3`.
- Bufor czasu układany w `main.c`: `[0]` jedności minut, `[1]` dziesiątki minut, `[2]` jedności godzin, `[3]` dziesiątki godzin. Kropka (dwukropek) jest bitem `7` bajtu segmentów i jest aktywna niskim stanem; aplikacja zapala ją na indeksie `2`.
- Polaryzacja bramki N-MOSFET względem aktywnego niskiego bitu siatki nie jest opisana w firmware. Nie odwracaj `IV6_GridMask()` bez schematu.

### Sygnały V1 jeszcze nieprzypisane
Nie wybieraj instancji ani pinów poniżej na własną rękę. Najpierw dopisz je do `IV6_Clock.ioc` i do tabeli powyżej.

| Sygnał | Rola w V1 | Czego brakuje |
|---|---|---|
| **I2C + DS3231** | Odczyt i zapis czasu, adres 7-bit `0x68`, format 24 h. Transfery tylko z pętli głównej, timeout `DS3231_I2C_TIMEOUT` (`100 ms`) | Brak `I2C` w `.ioc` (`HAL_I2C` jest wyłączony w `stm32f1xx_hal_conf.h`). `main.c` woła `MX_I2C1_Init()` i `hi2c1`, ale pliku sterownika Cube dla I2C nie ma |
| **SQW 1 Hz** | Wyjście prostokąta `DS3231` (`INTCN = 0`, `RS2 = RS1 = 0`). `EXTI` na jednym zboczu tylko stawia flagę | Brak pinu. Makra `DS3231_SQW_PORT` / `DS3231_SQW_PIN` nie istnieją. SQW jest otwartym drenem — pin wymaga pull-upu |
| **TIMx ~1 kHz** | Jedno przerwanie = jeden krok multipleksu (`IV6_RefreshStep`) | Brak timera w `.ioc` (`HAL_TIM` wyłączony). Nie zastępuj go `SysTick` ani pętlą `HAL_GetTick()` |
| **`SET`, `+`, `–`** | Wejście i wyjście z ustawiania, wybór godzin/minut, zmiana wartości | Poza `PC13` żaden przycisk nie ma pinu, polaryzacji ani pull-upu |
