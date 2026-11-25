Ten plik definiuje konwencje nazewnictwa, formatowania, języka, komentarzy i zapisu wyrażeń w języku C.
Czytaj go przed utworzeniem nowego pliku lub edycją istniejącego kodu w dowolnym projekcie.
Poprawiaj go wyłącznie wtedy, gdy świadomie zmieniasz swój osobisty standard kodowania.

# Styl kodu C

## Nazewnictwo
- **Pliki:** Nazywaj pliki źródłowe i nagłówkowe małymi literami w `snake_case`, poprzedzając pliki warstwy wspólnej krótkim prefiksem modułu.
  ```c
  /* radio_link.h, radio_link.c, sensor_sht31.h, sensor_sht31.c */
  ```
- **Funkcje publiczne i prywatne:** Nazywaj funkcje publiczne w formacie `Moduł_PascalCase`, a funkcje pomocnicze wewnątrz pliku `.c` deklaruj jako `static` i nazywaj w formacie `moduł_snake_case`.
  ```c
  Sensor_Status_t Sensor_ReadSample(Sensor_Handle_t *dev, int16_t *out_raw);
  static Sensor_Status_t sensor_write_reg(Sensor_Handle_t *dev, uint8_t reg, uint8_t val);
  ```
- **Typy i wyliczenia:** Twórz struktury i wyliczenia przez `typedef` z sufiksem `_t` w formacie `Moduł_Nazwa_t`, a stałe wewnątrz `enum` zapisuj w `MODUŁ_UPPER_SNAKE`.
  ```c
  typedef enum {
    SENSOR_OK = 0,
    SENSOR_ERR_BUS = 1,
    SENSOR_ERR_PARAM = 2
  } Sensor_Status_t;
  ```
- **Zmienne, parametry i pola struktur:** Nazywaj zmienne lokalne, parametry funkcji oraz wszystkie pola struktur konsekwentnie w `snake_case`.
  ```c
  typedef struct {
    uint32_t last_sample_tick; /**< Tick of the latest valid sample */
    uint8_t retry_count;       /**< Consecutive transfer failures */
  } Sensor_State_t;
  ```
- **Stałe `#define`:** Zapisuj makra i stałe w `UPPER_SNAKE_CASE` z prefiksem modułu oraz jawną jednostką na końcu nazwy (`_MS`, `_US`, `_HZ`, `_BYTES`, `_MAX`).
  ```c
  #define SENSOR_XFER_TIMEOUT_MS 25U
  ```

## Formatowanie
- **Wcięcia i klamry:** Używaj wcięć o szerokości **2 spacji** (nigdy tabulatorów), otwieraj klamrę `{` w tej samej linii co instrukcja lub sygnatura funkcji (K&R) i zawsze otaczaj klamrami ciało `if`, `else`, `for` oraz `while`.
  ```c
  if (0U == retry_left) {
    return SENSOR_ERR_BUS;
  } else {
    retry_left--;
  }
  ```

## Język i komentarze
- **Język kodu i dokumentacji:** Pisz wszystkie identyfikatory, komentarze w kodzie oraz opisy Doxygen wyłącznie po **angielsku**; język polski dopuszczaj jedynie w literałach tekstowych wyświetlanych użytkownikowi na ekranie UI.
  ```c
  /* Render user-facing menu label in Polish */
  Display_WriteString(disp, "Ustawienia");
  ```
- **Obowiązkowe komentarze funkcji i plików:** Zaczynaj każdy plik `.h` i `.c` nagłówkiem Doxygen (`@file`, `@brief`, `@details`), opisuj **każdą** funkcję (publiczną i `static`) komentarzem wyjaśniającym jej cel, parametry i wartość zwracaną, a pola struktur dokumentuj komentarzem `/**< ... */`.
  ```c
  /**
   * @brief Resets retry counter and marks device state as idle.
   * @param[in,out] state Pointer to runtime state structure.
   */
  static void sensor_reset_state(Sensor_State_t *state) {
    state->retry_count = 0U;
  }
  ```
- **Podział pliku na sekcje:** Rozdzielaj logiczne części dłuższych plików (stałe, typy, zmienne prywatne, helpery `static`, API publiczne) poziomymi banerami komentarzowymi.
  ```c
  /* ==========================================================================
   * PRIVATE HELPER FUNCTIONS
   * ======================================================================== */
  ```

## Typy liczbowe, wyrażenia i nagłówki
- **Typy o jawnej szerokości i literały:** Stosuj typy ze `<stdint.h>` (`uint8_t`, `int16_t`, `uint32_t`), `size_t` dla rozmiarów buforów i zawsze dodawaj sufiks `U` (`UL`) do stałych całkowitych bez znaku.
  ```c
  uint32_t mask = (1UL << channel_idx);
  ```
- **Porównania z `NULL` i nawiasowanie warunków:** W porównaniach ze wskaźnikiem pustym zapisuj `NULL` zawsze po lewej stronie (`NULL == ptr`, `NULL != ptr`), liczby bez znaku porównuj jawnie z `0U`, a każdy podwarunek w wyrażeniu złożonym otaczaj osobnym nawiasem.
  ```c
  if ((NULL == dev) || (NULL == out_val) || (dev->is_ready == 0U)) {
    return SENSOR_ERR_PARAM;
  }
  ```
- **Granice indeksów:** Sprawdzaj górny zakres indeksów tablic i wierszy/kolumn zawsze operatorem `>=` względem liczby elementów (`idx >= COUNT`).
  ```c
  if (node_idx >= APP_MAX_NODES) {
    return false;
  }
  ```
- **Zakaz skutków ubocznych w `?:`:** Używaj operatora trójargumentowego wyłącznie do wyboru czystej wartości bez modyfikowania zmiennych wewnątrz wyrażenia i nigdy nie stawiaj średnika bezpośrednio po `if (...)`.
  ```c
  ctx->cycle_id = (ctx->cycle_id >= CYCLE_ID_MAX) ? 0U : (uint16_t)(ctx->cycle_id + 1U);
  ```
- **Strażnicy nagłówków:** Zabezpieczaj każdy plik `.h` klasycznym `#ifndef NAZWA_PLIKU_H` / `#define NAZWA_PLIKU_H` / `#endif /* NAZWA_PLIKU_H */` zamiast `#pragma once`.
  ```c
  #ifndef SENSOR_SHT31_H
  #define SENSOR_SHT31_H
  /* ... */
  #endif /* SENSOR_SHT31_H */
  ```
