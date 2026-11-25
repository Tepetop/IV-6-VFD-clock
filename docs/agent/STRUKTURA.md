Ten plik określa układ katalogów, granice między warstwami, rolę pliku `main.c` oraz zasady konfiguracji CMake.
Czytaj go przed dodaniem nowego modułu, dołączeniem zewnętrznej biblioteki lub modyfikacją plików budowania.
Poprawiaj go, gdy zmieniasz strukturę katalogów bazowego szablonu projektu lub toolchain.

# Struktura projektu i organizacja plików

## Katalogi i warstwy
- **Podział katalogów źródłowych:** W projektach opartych o STM32CubeMX umieszczaj reużywalne sterowniki układów zewnętrznych w `Core/Inc/Drivers/` i `Core/Src/Drivers/` (lub w istniejącym `Sensors/`), logikę właściwą dla danej aplikacji w `Core/Inc/App/` i `Core/Src/App/` (lub katalogu nazwanym od urządzenia), a obcy kod źródłowy w `ThirdParty/` z zachowaniem oryginalnej licencji.
  ```text
  Core/Inc/Drivers/   Core/Src/Drivers/   # Reużywalne sterowniki układów (SPI/I2C/TIM)
  Core/Inc/App/       Core/Src/App/       # Logika domenowa, UI, protokoły, zasilanie
  ThirdParty/                             # Kod przejęty od innych autorów
  ```
- **Jednokierunkowe zależności między warstwami:** Zachowuj ścisły kierunek zależności `App` → `Drivers` → `HAL`; żaden plik w warstwie sterowników nie może `#include`-ować nagłówków aplikacji, UI ani menu.
  ```c
  /* W pliku Core/Src/Drivers/encoder.c — brak wiedzy o Menu_Context_t: */
  int32_t delta = Encoder_ConsumeSteps(&encoder);
  if (delta != 0) {
    Ui_OnEncoderSteps(&ui_ctx, delta);
  }
  ```

## Organizacja plików `.c` i `.h`
- **Rola `main.c` i sekcje generatora:** W `main.c` trzymaj wyłącznie inicjalizację peryferiów, powiązanie zależności modułów, wywołania zadań w `while (1)` oraz krótkie callbacki HAL przekierowujące zdarzenia do modułów; w plikach generowanych przez CubeMX dopisuj kod wyłącznie wewnątrz par `/* USER CODE BEGIN ... */` i `/* USER CODE END ... */`.
  ```c
  /* USER CODE BEGIN 3 */
  uint32_t now_tick = HAL_GetTick();
  App_ProcessTask(&app_ctx, &app_cfg, now_tick);
  /* USER CODE END 3 */
  ```
- **Kolejność `#include` w plikach `.c`:** Włączaj na samej górze pliku `.c` jego własny plik nagłówkowy (weryfikując, że kompiluje się samodzielnie), następnie nagłówki biblioteki standardowej C, a na końcu pozostałe nagłówki projektu.
  ```c
  #include "sd_logger.h"

  #include <stdio.h>
  #include <string.h>

  #include "debug_log.h"
  ```
- **Zakaz definicji zmiennych w zwykłych plikach `.h`:** W plikach nagłówkowych umieszczaj wyłącznie stałe `#define`, definicje typów i deklaracje `extern`; jeśli grupujesz globalne instancji aplikacji w pojedynczym pliku `*_config.h`, włączaj go wyłącznie w jednym pliku `.c` (`main.c`) i oznacz to ostrzeżeniem w komentarzu `@details`.
  ```c
  /* W zwykłym nagłówku modułu — tylko deklaracja extern: */
  extern App_UiContext_t g_app_ui;
  ```
- **Samowystarczalne sterowniki vs wspólne `app_utils` i brak martwych plików:** Drobne funkcje pomocnicze `static` w warstwie `Drivers/` trzymaj lokalnie w pliku sterownika (aby dało się go skopiować jako parę `.c/.h`), natomiast w warstwie `App/` wydzielaj helpery potrzebne w co najmniej dwóch modułach do `app_utils.c/.h` i od razu usuwaj wycofane, niekompilowane pliki z repozytorium.
  ```c
  /* Core/Inc/App/app_utils.h — wspólny helper dla modułów warstwy App */
  void AppUtils_FormatFixed(char *dst, size_t dst_size, float value, uint8_t decimals);
  ```

## Konfiguracja budowania CMake
- **Jawna lista źródeł i flagi ostrzeżeń:** Dopisuj każdy nowy plik `.c` ręcznie do `target_sources()` w `CMakeLists.txt` (nigdy nie używaj `file(GLOB ...)`) oraz włączaj ostrzeżenia `-Wall -Wextra` dla kodu własnego.
  ```cmake
  target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    Core/Src/App/app_utils.c
    Core/Src/Drivers/sensor_sht31.c
  )
  target_compile_options(${CMAKE_PROJECT_NAME} PRIVATE -Wall -Wextra)
  ```
